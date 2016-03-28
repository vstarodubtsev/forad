#include "soapH.h"
#include "main.h"

static pthread_t cp_server_thread;
static struct soap *cp_soap;

static void* cp_server_poll_thread(void *arg);

static int create_soap_header_server(struct soap *soap1, const char* action)
{
	struct SOAP_ENV__Header *header = (struct SOAP_ENV__Header *)soap_malloc(soap1, sizeof(struct SOAP_ENV__Header));

	//soap_default_SOAP_ENV__Header(soap1, header);
	memset(header, 0, sizeof(struct SOAP_ENV__Header));

	if (soap1->header) {

		if (soap1->header->cp__chargeBoxIdentity) //TODO compare with station id
			header->cp__chargeBoxIdentity = soap_strdup(soap1, soap1->header->cp__chargeBoxIdentity);

		if (soap1->header->wsa5__ReplyTo && soap1->header->wsa5__ReplyTo->Address)
			header->wsa5__To = soap_strdup(soap1, soap1->header->wsa5__ReplyTo->Address);

	}

	//header->wsa5__From = soap_malloc(soap1, sizeof(struct wsa5__EndpointReferenceType));
	//memset(header->wsa5__From, 0, sizeof(struct wsa5__EndpointReferenceType));
	//header->wsa5__From->Address = soap_strdup(soap1, source);

	header->wsa5__Action = soap_strdup(soap1, action);

	soap1->header = header;

	return 0;
}

static int check_chargeBox_id(struct soap *soap1)
{
	if (!soap1 || !soap1->header)
		return SOAP_ERR;

	const char *id = soap1->header->cp__chargeBoxIdentity;

	if (!id)
		return SOAP_ERR;

	if (strcmp(id, factory_get_chargeboxident()))
		return SOAP_MISSING_ID;

	return SOAP_OK;
}

SOAP_FMAC5 int SOAP_FMAC6 SOAP_ENV__Fault(struct soap *soap1,
	char *faultcode,
	char *faultstring,
	char *faultactor,
	struct SOAP_ENV__Detail *detail,
	struct SOAP_ENV__Code *SOAP_ENV__Code,
	struct SOAP_ENV__Reason *SOAP_ENV__Reason,
	char *SOAP_ENV__Node,
	char *SOAP_ENV__Role,
	struct SOAP_ENV__Detail *SOAP_ENV__Detail)
{
	syslog(LOG_ERR, "SOAP_ENV__Fault\n");
	return SOAP_NO_METHOD;
}

SOAP_FMAC5 int SOAP_FMAC6 __cp__UnlockConnector(struct soap *soap1,
	struct cp__UnlockConnectorRequest *cp__unlockConnectorRequest,
	struct cp__UnlockConnectorResponse *cp__unlockConnectorResponse)
{
	//TODO check chargeBoxIdentity

	cp__unlockConnectorResponse->status = on_unlock_connector(cp__unlockConnectorRequest->connectorId);

	syslog(LOG_INFO,
		"UnlockConnector req:\n  chargeboxId %s\n  connectorId: %d\n  Returned status %s\n\n",
		soap1->header->cp__chargeBoxIdentity,
		cp__unlockConnectorRequest->connectorId,
		soap_cp__UnlockStatus2s(soap1, cp__unlockConnectorResponse->status)
	);

	create_soap_header_server(soap1, "/UnlockConnectorResponse");

	return SOAP_OK;
}

SOAP_FMAC5 int SOAP_FMAC6 __cp__Reset(struct soap *soap1,
	struct cp__ResetRequest *cp__resetRequest,
	struct cp__ResetResponse *cp__resetResponse)
{
	switch(cp__resetRequest->type) {

		case cp__ResetType__Hard:
			cp__resetResponse->status = cp__ResetStatus__Accepted;
			if (system("sleep 5 && reboot"))
				syslog(LOG_ERR, "Unable to hard reboot");
		break;

		case cp__ResetType__Soft:
			cp__resetResponse->status = cp__ResetStatus__Rejected;	//TODO
		break;
	}

	return SOAP_OK;
}

SOAP_FMAC5 int SOAP_FMAC6 __cp__ChangeAvailability(struct soap *soap1,
	struct cp__ChangeAvailabilityRequest *cp__changeAvailabilityRequest,
	struct cp__ChangeAvailabilityResponse *cp__changeAvailabilityResponse)
{
	cp__changeAvailabilityResponse->status =
		on_change_availability(cp__changeAvailabilityRequest->connectorId, cp__changeAvailabilityRequest->type);

	syslog(LOG_INFO,
		"ChangeAvailability req:\n  connectorId: %d type %s\n  Returned status %s\n\n",
		cp__changeAvailabilityRequest->connectorId,
		soap_cp__AvailabilityType2s(soap1, cp__changeAvailabilityRequest->type),
		soap_cp__AvailabilityStatus2s(soap1, cp__changeAvailabilityResponse->status)
	);

	create_soap_header_server(soap1, "/ChangeAvailabilityResponse");

	return SOAP_OK;
}

SOAP_FMAC5 int SOAP_FMAC6 __cp__GetDiagnostics(struct soap *soap1,
	struct cp__GetDiagnosticsRequest *cp__getDiagnosticsRequest,
	struct cp__GetDiagnosticsResponse *cp__getDiagnosticsResponse)
{
	return SOAP_NO_METHOD;
}

SOAP_FMAC5 int SOAP_FMAC6 __cp__ClearCache(struct soap *soap1,
	struct cp__ClearCacheRequest *cp__clearCacheRequest,
	struct cp__ClearCacheResponse *cp__clearCacheResponse)
{
	return SOAP_NO_METHOD;
}

SOAP_FMAC5 int SOAP_FMAC6 __cp__UpdateFirmware(struct soap *soap1,
	struct cp__UpdateFirmwareRequest *cp__updateFirmwareRequest,
	struct cp__UpdateFirmwareResponse *cp__updateFirmwareResponse)
{
	return SOAP_NO_METHOD;
}

SOAP_FMAC5 int SOAP_FMAC6 __cp__ChangeConfiguration(struct soap *soap1,
	struct cp__ChangeConfigurationRequest *cp__changeConfigurationRequest,
	struct cp__ChangeConfigurationResponse *cp__changeConfigurationResponse)
{
	return SOAP_NO_METHOD;
}

SOAP_FMAC5 int SOAP_FMAC6 __cp__RemoteStartTransaction(struct soap *soap1,
	struct cp__RemoteStartTransactionRequest *cp__remoteStartTransactionRequest,
	struct cp__RemoteStartTransactionResponse *cp__remoteStartTransactionResponse)
{
	cp__remoteStartTransactionResponse->status = cp__RemoteStartStopStatus__Rejected;

	const char *id_tag = cp__remoteStartTransactionRequest->idTag;
	int connectorId = cp__remoteStartTransactionRequest->connectorId? *cp__remoteStartTransactionRequest->connectorId: 0;

	if (id_tag)
		cp__remoteStartTransactionResponse->status = on_remote_start_transaction(connectorId, id_tag);

	syslog(LOG_INFO,
		"RemoteStartTransaction req:\n  idtag %X connectorId: %d\n  Returned status %s\n\n",
		cp__remoteStartTransactionRequest->idTag ? *cp__remoteStartTransactionRequest->idTag : 0, 
		cp__remoteStartTransactionRequest->connectorId? * cp__remoteStartTransactionRequest->connectorId: -1,
		soap_cp__RemoteStartStopStatus2s(soap1, cp__remoteStartTransactionResponse->status)
	);

	create_soap_header_server(soap1, "/RemoteStartTransactionResponse");

	return SOAP_OK;
}

SOAP_FMAC5 int SOAP_FMAC6 __cp__RemoteStopTransaction(struct soap *soap1,
	struct cp__RemoteStopTransactionRequest *cp__remoteStopTransactionRequest,
	struct cp__RemoteStopTransactionResponse *cp__remoteStopTransactionResponse)
{
	cp__remoteStopTransactionResponse->status =
		on_remote_stop_transaction(cp__remoteStopTransactionRequest->transactionId);

	syslog(LOG_INFO,
		"RemoteStopTransaction req:\n  transaction id %d\n  Returned status %s\n\n",
		cp__remoteStopTransactionRequest->transactionId,
		soap_cp__RemoteStartStopStatus2s(soap1, cp__remoteStopTransactionResponse->status)
	);

	create_soap_header_server(soap1, "/RemoteStopTransactionResponse");

	return SOAP_OK;
}


int cp_server_thread_create(void)
{
	cp_soap = soap_new1(SOAP_XML_INDENT);

	if (!soap_valid_socket(soap_bind(cp_soap, NULL, get_source_port(), 100))) {
		soap_print_fault(cp_soap, stderr);
		soap_destroy(cp_soap);
		soap_end(cp_soap);
		soap_free(cp_soap);
		syslog(LOG_INFO, "Creating cp server thread %s", strerror(errno));
		return -1;
	}

	cp_soap->send_timeout = 10;
	cp_soap->recv_timeout = 30;
	//cp_soap->accept_timeout = 5;

	int result = pthread_create(&cp_server_thread, NULL, cp_server_poll_thread, NULL);
	if (result != 0) {
		syslog(LOG_INFO, "Creating cp server thread %s", strerror(errno));
		return -1;
	}

	return 0;
}

int cp_server_thread_stop(void)
{
	pthread_join(cp_server_thread, NULL);

	soap_free(cp_soap);

	return 0;
}

static void* cp_server_poll_thread(void *arg)
{
	while (1) {
		if (!soap_valid_socket(soap_accept(cp_soap)))
		{
			soap_print_fault(cp_soap, stderr);
			continue;
		}

		struct in_addr ip4;
		ip4.s_addr= htonl((uint32_t)cp_soap->ip);

		syslog(LOG_DEBUG,
			"cp server accepted connection from IP=%s\n",
			inet_ntoa(ip4));

		if (soap_serve(cp_soap) != SOAP_OK)
			soap_print_fault(cp_soap, stderr);

		soap_destroy(cp_soap);
		soap_end(cp_soap);
	}

	return NULL;
}
