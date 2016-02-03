#ifndef CS_SCHED_H_
#define CS_SCHED_H_

#include <time.h>
#include "soapH.h"

struct cs_list_item {
	int (*method)(const char *s1, int p1, int p2, int p3);
	char *sparam; //must be freed
	int   param1;
	int   param2;
	int   param3;

	int attemps_count;
	int retry_timeout;
	struct cs_list_item *next, *prev;
};

struct cs_list_ctx {
	struct cs_list_item *first;
	struct cs_list_item *last;
	int items_count;
};

struct cs_session {
	int sess_id;		//internal session id
	char *idtag;			//fill by authorize req
	//char *parent_idtag;		//fill by authorize req
	char *fin_idtag;
	int tid; //transaction id
	int meterval;			//fill by stop trans req
	time_t start_time;
	struct cs_session *next, *prev;
};

struct cs_session_ctx {
	struct cs_session *first;
	struct cs_session *last;
	int items_count;
};


extern int send_boot_notify_sh(const char *unused, int unused1, int unused2, int unused3);
extern int send_authorize_sh(const char *idtag, int sess_id, int unused1, int unused2);
extern int start_transaction_sh(const char *unused, int connector_id, int sess_id, int unused2);
extern int stop_transaction_sh(const char *id_tag, int tid, int meterval, int sess_id);
extern int send_status_sh(const char *unused, int connector_id, int cp_status, int cp_errorcode);

extern int cs_thread_create(void);
extern int cs_thread_stop(void);

extern int cs_enqueue_request(int (*method)(const char *s1, int  p1, int  p2, int p3), const char *str1, int param1, int param2, int param3);
extern void cs_print_queue(void);

extern void set_hb_interval(int interval);
extern int  get_hb_interval(void);


extern int start_new_session(const char* idtag);
extern int finish_session(int sess_id);

extern int cs_session_get_tid(int sess_id);
extern const char* cs_session_get_idtag(int sess_id);

extern int cs_session_set_meter(int sess_id, int meterval);
extern int cs_session_set_tid(int sess_id, int tid);
extern int cs_session_set_finish_idtag(int sess_id, const char* fin_idtag);

struct cs_session* find_session(int sess_id);


#endif //CS_SCHED_H_

