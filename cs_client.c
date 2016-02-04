#include "ocpp12.nsmap"
#include "main.h"

#define SOAP_ADD_ANINYMOUS  "http://www.w3.org/2005/08/addressing/anonymous"

static int create_soap_client_header(struct soap *soap1, const char* action);
static void destroy_soap_client(struct soap *soap1);

static struct soap * init_soap_client(const char* action)
{
	struct soap *soap1 = soap_new(); // allocate and initalize a context

	if (!soap1) {
		syslog(LOG_ERR, "unable to alloc soap cli\n");
		return NULL;
	}

	//tune socket
	soap1->recv_timeout = 30;		/* when > 0, gives socket recv timeout in seconds, < 0 in usec */
	soap1->send_timeout = 30;
	soap1->connect_timeout = 30;
	strcpy(soap1->endpoint, factory_get_server_url());

	soap_clr_imode(soap1, SOAP_IO_CHUNK);
	soap_set_imode(soap1, SOAP_IO_STORE);
	soap_clr_omode(soap1, SOAP_IO_CHUNK);
	soap_set_omode(soap1, SOAP_IO_STORE);

	if (create_soap_client_header(soap1, action))
		destroy_soap_client(soap1);

	return soap1;
}

static void destroy_soap_client(struct soap *soap1)
{
	if (!soap1)
		return;

	soap_destroy(soap1);
	soap_end(soap1);
	soap_free(soap1);
	soap1 = NULL;
}

static int create_soap_client_header(struct soap *soap1, const char* action)
{
	struct SOAP_ENV__Header *header = (struct SOAP_ENV__Header *)soap_malloc(soap1, sizeof(struct SOAP_ENV__Header));

	memset(header, 0, sizeof(struct SOAP_ENV__Header));

	header->cs__chargeBoxIdentity = soap_strdup(soap1, factory_get_chargeboxident());
	header->wsa5__To = soap_strdup(soap1, soap1->endpoint);

	header->wsa5__ReplyTo = soap_malloc(soap1, sizeof(struct wsa5__EndpointReferenceType));
	memset(header->wsa5__ReplyTo, 0, sizeof(struct wsa5__EndpointReferenceType));
	header->wsa5__ReplyTo->Address = soap_strdup(soap1, SOAP_ADD_ANINYMOUS);

	header->wsa5__MessageID = soap_strdup(soap1, generate_uuid_v4());
	header->wsa5__Action = soap_strdup(soap1, action);

	header->wsa5__From = soap_malloc(soap1, sizeof(struct wsa5__EndpointReferenceType));
	memset(header->wsa5__From, 0, sizeof(struct wsa5__EndpointReferenceType));
	header->wsa5__From->Address = soap_strdup(soap1, get_souce_url());

	soap1->header = header;

	return 0;
}

int send_boot_notify(void)
{
	struct soap *soap1 = init_soap_client("/BootNotification");

	if (!soap1)
		return -1;

	int ret;
	struct cs__BootNotificationRequest breq1;
	memset(&breq1, 0 , sizeof breq1);
	struct cs__BootNotificationResponse bresp1;

	breq1.chargePointVendor = soap_strdup(soap1, factory_get_vendor());
	breq1.chargePointModel = soap_strdup(soap1, factory_get_model());
	breq1.chargePointSerialNumber = soap_strdup(soap1, factory_get_serial());
	breq1.chargeBoxSerialNumber = soap_strdup(soap1, factory_get_box_serial());
	breq1.firmwareVersion = soap_strdup(soap1, get_fw_version());
	breq1.iccid = NULL; //see AT+GSN + chat REPORT file.
	breq1.imsi = NULL;
	breq1.meterType = NULL;
	breq1.meterSerialNumber = NULL;

	if (soap_call___cs__BootNotification(soap1, factory_get_server_url(), NULL, &breq1, &bresp1) == SOAP_OK) {

		time_t cur_time = 0;

		if (bresp1.currentTime) {
			cur_time = *bresp1.currentTime;
			sync_time(cur_time);
		}

		if (bresp1.heartbeatInterval)
			set_hb_interval(*bresp1.heartbeatInterval);

		syslog(LOG_INFO, "boot status %s time %ld hb_int %d\n",
			soap_cs__RegistrationStatus2s(soap1, bresp1.status),
			cur_time,
			bresp1.heartbeatInterval? *bresp1.heartbeatInterval: 0);

		on_boot_notification(bresp1.status == cs__RegistrationStatus__Accepted);

		ret = 0;
	} else {
		syslog(LOG_ERR, "boot FAIL\n");
		soap_print_fault(soap1, stderr);
		ret = -1;
	}

	destroy_soap_client(soap1);

	return ret;
}


int send_authorize(const char *idtag, int sess_id)
{
	struct soap *soap1 = init_soap_client("/Authorize");

	if (!soap1)
		return -1;

	int ret;
	int is_valid;
	time_t expiryDate;
	struct cs__AuthorizeRequest req1;
	struct cs__AuthorizeResponse resp1;

	req1.idTag = soap_strdup(soap1, idtag);

	if (soap_call___cs__Authorize(soap1, factory_get_server_url(), NULL, &req1, &resp1) == SOAP_OK) {

		expiryDate = resp1.idTagInfo->expiryDate? *resp1.idTagInfo->expiryDate : 0;

		syslog(LOG_INFO, "auth %s idtag %s parent %s time %ld valid %lds\n",
			soap_cs__AuthorizationStatus2s(soap1, resp1.idTagInfo->status),
			idtag,
			resp1.idTagInfo->parentIdTag,
			expiryDate,
			expiryDate - time(NULL)
		);

		is_valid = update_white_list(idtag, resp1.idTagInfo->status, resp1.idTagInfo->expiryDate);
		on_auth_result(is_valid, idtag, sess_id);

		ret = 0;
	} else {
		syslog(LOG_ERR, "auth FAIL\n");
		soap_print_fault(soap1, stderr);
		ret = -1;
	}

	destroy_soap_client(soap1);

	return ret;
}


int send_heartbeat(void)
{
	struct soap *soap1 = init_soap_client("/Heartbeat");

	if (!soap1)
		return -1;

	int ret;
	struct cs__HeartbeatRequest hreq1;
	struct cs__HeartbeatResponse hresp1;

	memset(&hreq1,0,sizeof hreq1);

	if (soap_call___cs__Heartbeat(soap1, factory_get_server_url(), NULL, &hreq1, &hresp1) == SOAP_OK) {
		syslog(LOG_INFO, "HB OK time %ld\n",  hresp1.currentTime);

		sync_time(hresp1.currentTime);

		ret = 0;

	} else {
		syslog(LOG_ERR, "HB FAIL\n");
		soap_print_fault(soap1, stderr);
		ret = -1;
	}

	destroy_soap_client(soap1);

	return ret;
}


int send_metervalues(int connector_id, int meterval )
{
	struct soap *soap1 = init_soap_client("/MeterValues");

	if (!soap1)
		return -1;

	int ret;
	struct cs__MeterValuesRequest  mreq1;
	struct cs__MeterValuesResponse mresp1;

	//memset(&mreq1,0,sizeof mreq1);
	//memset(&mval1,0,sizeof mval1);

	mreq1.connectorId = connector_id;
	mreq1.__sizevalues = 1;

	struct cs__MeterValue *mval1 = soap_malloc(soap1, sizeof (struct cs__MeterValue) * mreq1.__sizevalues);
	mreq1.values = mval1;

	int i;
	for (i = 0; i < mreq1.__sizevalues; i++) {
		mval1[i].timestamp = time(NULL);
		mval1[i].value = meterval;
	}

	if (soap_call___cs__MeterValues(soap1, factory_get_server_url(), NULL, &mreq1, &mresp1) == SOAP_OK) {
		syslog(LOG_INFO, "MV OK\n");
		ret = 0;
	} else {
		syslog(LOG_ERR, "MV FAIL\n");
		soap_print_fault(soap1, stderr);
		ret = -1;
	}

	destroy_soap_client(soap1);

	return ret;
}


int start_transaction(int connector_id, const char *id_tag)
{
	struct soap *soap1 = init_soap_client("/StartTransaction");

	if (!soap1)
		return -1;

	int ret;
	struct cs__StartTransactionRequest  startreq1;
	struct cs__StartTransactionResponse startresp1;

	startreq1.connectorId = connector_id;
	startreq1.idTag = soap_strdup(soap1, id_tag);
	startreq1.timestamp = time(NULL);
	startreq1.meterStart = 0;

	if (soap_call___cs__StartTransaction(soap1, factory_get_server_url(), NULL, &startreq1, &startresp1) == SOAP_OK) {
		syslog(LOG_INFO, "start transaction id %d status %s parent %s time %ld valid %ld\n",
			startresp1.transactionId,
			soap_cs__AuthorizationStatus2s(soap1, startresp1.idTagInfo->status),
			startresp1.idTagInfo->parentIdTag,
			startresp1.idTagInfo->expiryDate? *startresp1.idTagInfo->expiryDate: 0,
			startresp1.idTagInfo->expiryDate? *startresp1.idTagInfo->expiryDate - time(NULL): 0);

		ret = startresp1.transactionId;

		update_white_list(id_tag, startresp1.idTagInfo->status, startresp1.idTagInfo->expiryDate);

	} else {
		syslog(LOG_ERR, "StartT FAIL\n");
		soap_print_fault(soap1, stderr);
		ret = -1;
	}

	destroy_soap_client(soap1);

	return ret;
}


int stop_transaction(int tid, const char *id_tag, int meterval, int sess_id)
{
	struct soap *soap1 = init_soap_client("/StopTransaction");

	if (!soap1)
		return -1;

	int ret;
	struct cs__StopTransactionRequest stopreq1;
	struct cs__StopTransactionResponse stopresp1;

	stopreq1.transactionId = tid;
	stopreq1.idTag = soap_strdup(soap1, id_tag);
	stopreq1.timestamp = time(NULL);
	stopreq1.meterStop = meterval;

	if (soap_call___cs__StopTransaction(soap1, factory_get_server_url(), NULL, &stopreq1, &stopresp1) == SOAP_OK) {
		syslog(LOG_INFO, "stop transaction status %s parent %s time %ld valid %ld\n",
			soap_cs__AuthorizationStatus2s(soap1, stopresp1.idTagInfo->status),
			stopresp1.idTagInfo->parentIdTag,
			stopresp1.idTagInfo->expiryDate? *stopresp1.idTagInfo->expiryDate: 0,
			stopresp1.idTagInfo->expiryDate? *stopresp1.idTagInfo->expiryDate - time(NULL): 0);
		ret = 0;
	} else {
		syslog(LOG_ERR, "StopT FAIL\n");
		soap_print_fault(soap1, stderr);
		ret = -1;
	}

	destroy_soap_client(soap1);

	return ret;
}


int send_status(int connector_id, enum cs__ChargePointStatus status,	enum cs__ChargePointErrorCode errorcode)
{
	struct soap *soap1 = init_soap_client("/StatusNotification");

	if (!soap1)
		return -1;

	int ret;
	struct cs__StatusNotificationRequest sreq1;
	struct cs__StatusNotificationResponse sresp1;

	sreq1.connectorId = connector_id;
	sreq1.status = status;
	sreq1.errorCode = errorcode;

	if (soap_call___cs__StatusNotification(soap1, factory_get_server_url(), NULL, &sreq1, &sresp1) == SOAP_OK) {
		syslog(LOG_INFO, "SN OK\n");
		ret = 0;
	} else {
		syslog(LOG_ERR, "SN FAIL\n");
		soap_print_fault(soap1, stderr);
		ret = -1;
	}

	destroy_soap_client(soap1);

	return ret;
}


int send_fw_status(enum cs__FirmwareStatus status)
{
	struct soap *soap1 = init_soap_client("/FirmwareStatusNotification");

	if (!soap1)
		return -1;

	int ret;
	struct cs__FirmwareStatusNotificationRequest freq1;
	struct cs__FirmwareStatusNotificationResponse fresp1;

	freq1.status = status;

	if (soap_call___cs__FirmwareStatusNotification(soap1, factory_get_server_url(), NULL, &freq1, &fresp1 ) == SOAP_OK) {
		syslog(LOG_INFO, "FW OK\n");
		ret = 0;
	} else {
		syslog(LOG_ERR, "FW FAIL\n");
		soap_print_fault(soap1, stderr);
		ret = -1;
	}

	destroy_soap_client(soap1);

	return ret;
}


int send_diag_status(enum cs__DiagnosticsStatus status)
{
	struct soap *soap1 = init_soap_client("/DiagnosticsStatusNotification");

	if (!soap1)
		return -1;

	int ret;
	struct cs__DiagnosticsStatusNotificationRequest dreq1;
	struct cs__DiagnosticsStatusNotificationResponse dresp1;

	dreq1.status = status;

	if (soap_call___cs__DiagnosticsStatusNotification(soap1, factory_get_server_url(), NULL, &dreq1, &dresp1) == SOAP_OK) {
		syslog(LOG_INFO, "Diag OK\n");
		ret = 0;
	} else {
		syslog(LOG_ERR, "Diag FAIL\n");
		soap_print_fault(soap1, stderr);
		ret = -1;
	}

	destroy_soap_client(soap1);

	return ret;
}
