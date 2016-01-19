#ifndef CS_CLIENT_H_
#define CS_CLIENT_H_

#include "soapH.h"

extern int  init_soap_client(void);
extern void destroy_soap_client(void);

extern int send_boot_notify(void);
extern int send_authorize(const char *idtag);
extern int send_heartbeat(void);
extern int send_metervalues(int connector_id, int meterval);
extern int start_transaction(int connector_id, const char *id_tag);
extern int stop_transaction(int tid, const char *id_tag, int meterval);
extern int send_status(int connector_id, enum cs__ChargePointStatus status, enum cs__ChargePointErrorCode errorcode);
extern int send_fw_status(enum cs__FirmwareStatus status);
extern int send_diag_status(enum cs__DiagnosticsStatus status);



#endif //CS_CLIENT_H_
