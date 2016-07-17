#include "main.h"

const char sessions_ram[] = "/tmp/sessions.txt";

static pthread_t cs_thread;
static pthread_mutex_t cs_mutex;
static volatile int cs_terminate;
static int hb_interval = -1;
static int hb_timer = -1;
static int sess_id_cnt = 100000;

static struct cs_list_ctx cs_list1;
static struct cs_list_ctx *cs_list = &cs_list1;

static struct cs_session_ctx cs_session1;
static struct cs_session_ctx *cs_sessions = &cs_session1;

static void * cs_thread_handler(void *arg);
static int cs_exec_request(void);
static void cs_flush_queue(void);
const char* methodname(int (*method)(const char* s1, int p1, int p2, int p3));

static void cs_session_dumpf(const char* filename, struct cs_session* current);

void set_hb_interval(int interval)
{
	hb_interval = interval;
}


int get_hb_interval(void)
{
	return hb_interval;
}


int send_boot_notify_sh(const char *unused, int unused1, int unused2, int unused3)
{
	return send_boot_notify();
}


int send_authorize_sh(const char *idtag, int sess_id, int unused1, int unused2)
{
	return send_authorize(idtag, sess_id);
}


int start_transaction_sh(const char *unused, int connector_id, int sess_id, int unused2)
{
	struct cs_session *current = find_session(sess_id);
	if (!current) {
		syslog(LOG_ERR, "%s no session %d", __func__, sess_id);
		return 0; //drop transmission
	}

	int tid = start_transaction(connector_id, current->idtag);

	if (tid == -1)
		return -1;

	current->tid = tid;

	return 0;
}


int stop_transaction_sh(const char *id_tag, int tid, int meterval, int sess_id)
{
	int ret = stop_transaction(cs_session_get_tid(sess_id), id_tag, meterval, sess_id);

	if (0 == ret)
		finish_session(sess_id);

	return ret;
}


int send_status_sh(const char *unused, int connector_id, int cp_status, int cp_errorcode)
{
	return send_status(connector_id, (enum cs__ChargePointStatus)cp_status, (enum cs__ChargePointErrorCode)cp_errorcode);
}


int cs_thread_create(void)
{
	memset(cs_list, 0, sizeof(struct cs_list_ctx));
	memset(cs_sessions, 0, sizeof(struct cs_session_ctx));

	int result = pthread_create(&cs_thread, NULL, cs_thread_handler, NULL);
	if (result != 0) {
		syslog(LOG_DEBUG, "Creating cs thread %s", strerror(errno));
		return -1;
	}

	cs_terminate = 0;
	hb_timer = -1;

	pthread_mutex_init(&cs_mutex, NULL);

	return 0;
}


int cs_thread_stop(void)
{
	cs_terminate = 1;

	syslog(LOG_DEBUG, "%s\n",  __func__);
	int ret = pthread_join(cs_thread, NULL);

	cs_flush_queue();

	return ret;
}


static void * cs_thread_handler(void *arg)
{
	while (!cs_terminate) {

		int ret = cs_exec_request();
		if (0 == ret) {
			hb_timer = get_hb_interval();
		} else if (ret > 0) { //returned next packet delay
			sleep(ret);
		}

		if (hb_timer > 0) {
			hb_timer--;
		} else if (hb_timer == 0){
			hb_timer = get_hb_interval();

			if (is_session_active()) {
				int wh = get_wh();
				send_metervalues(1, wh);
				syslog(LOG_DEBUG, "%s\n send_metervalues by timeout %dwh", __func__, wh);
			} else {
				send_heartbeat();
				syslog(LOG_DEBUG, "%s\n send_heartbeat by timeout", __func__);
			}

		} //else unset yet

		sleep(1);
	}


	return NULL;
}


int cs_enqueue_request(int (*method)(const char *s1, int  p1, int  p2, int p3), const char *str1, int param1, int param2, int param3)
{
	if (is_automomous())
		return 0;

	struct cs_list_item *current = (struct cs_list_item* ) malloc( sizeof( struct cs_list_item ) );
	if ( current == NULL ) {
		syslog(LOG_ERR, "cs add: unable to malloc\n");
		return -1;
	}

	memset(current, 0, sizeof( struct cs_list_item ));

	current->method = method;
	current->sparam = str1? strdup(str1):NULL;
	current->param1 = param1;
	current->param2 = param2;
	current->param3 = param3;

	current->retry_timeout = 1;

	pthread_mutex_lock(&cs_mutex);

	current->prev = cs_list->last;
	current->next = NULL;
	if ( cs_list->last != NULL )
		cs_list->last->next = current;
	if ( cs_list->first == NULL )
		cs_list->first = current;

	cs_list->items_count++;

	cs_list->last = current;

	pthread_mutex_unlock(&cs_mutex);

	return 0;
}

static int cs_exec_request(void)
{
	if (!cs_list->first) //global list
		return -1; //no tasks

	struct cs_list_item *current = cs_list->first;
	int (*method)(const char* s1, int p1, int p2, int p3);

	method = current->method;

	if ( 0 != method(current->sparam, current->param1, current->param2, current->param3) ) {
		current->attemps_count++;

		if (current->retry_timeout <= 64)
			current->retry_timeout<<=1;

		syslog(LOG_DEBUG, "%s failed %d attempts delay %d\n", methodname(current->method), current->attemps_count, current->retry_timeout);
		return current->retry_timeout;
	}

	syslog(LOG_DEBUG, "%s send after %d attempts\n", methodname(current->method), current->attemps_count);

	//delete item
	pthread_mutex_lock(&cs_mutex);
	cs_list->first = current->next;

	if ( cs_list->last == current )
		cs_list->last = current->prev;

	if ( current->next != NULL )
		current->next->prev = current->prev;

	if ( current->prev != NULL )
		current->prev->next = current->next;

	if (cs_list->items_count) {
		cs_list->items_count--;
		//printf("sched has %d tasks\n", cs_list->items_count);
	} else {
		syslog(LOG_ERR, "sched counter err\n");
	}

	pthread_mutex_unlock(&cs_mutex);

	free(current->sparam);

	free(current);

	return 0;
}


int dumpf_request(const char* filename)
{
	return 0;
}


const char* methodname(int (*method)(const char* s1, int p1, int p2, int p3))
{
	if (method == send_authorize_sh) {
		return "send_authorize";
	} else if (method == send_boot_notify_sh) {
		return "send_boot_notify";
	} else if (method == start_transaction_sh) {
		return "start_transaction";
	} else if (method == stop_transaction_sh) {
		return "stop_transaction";
	} else if (method == send_status_sh) {
		return "send_status";
	} else {
		return "UNK";
	}
}


void cs_print_queue(void)
{
	struct cs_list_item *current = cs_list->first;
	if ( current == NULL ) {
		syslog(LOG_DEBUG, "No calls in queue\n");
		return;
	}

	while( current != NULL ) {
		syslog(LOG_DEBUG, "\t=>%s\t\"%s\"\t p1=%d p2=%d p3=%d\n",
			methodname(current->method),
			current->sparam? current->sparam:"unset",
			current->param1,
			current->param2,
			current->param3
		);

		current = current->next;
	}

}


static void cs_flush_queue(void)
{
	//pthread_mutex_lock(&cs_mutex);
	struct cs_list_item *current = cs_list->first, *next_current = NULL;
	while (current != NULL) {
		next_current = current->next;
		free(current->sparam);
		free(current);
		current = next_current;
	}

	cs_list->first = NULL;
	cs_list->last = NULL;
	cs_list->items_count = 0;
	pthread_mutex_unlock(&cs_mutex);

	//printf("cs queue flushed\n");
}


int start_new_session (const char* idtag)
{
	if (!idtag)
		return -1;

	sess_id_cnt++;

	struct cs_session *current = (struct cs_session* ) malloc( sizeof( struct cs_session ) );
	if ( current == NULL ) {
		syslog(LOG_ERR, "cs add: unable to malloc\n");
		return -1;
	}

	memset(current, 0, sizeof( struct cs_session ));

	current->sess_id = sess_id_cnt;
	current->idtag = strdup(idtag);
	current->start_time = time(NULL);

	//lock
	current->prev = cs_sessions->last;
	current->next = NULL;
	if ( cs_sessions->last != NULL )
		cs_sessions->last->next = current;
	if ( cs_sessions->first == NULL )
		cs_sessions->first = current;

	cs_sessions->items_count++;

	cs_sessions->last = current;
	//unlock

	return current->sess_id;
}


int finish_session(int sess_id)
{
	struct cs_session* current = find_session(sess_id);

	if (!current)
		return -1;

	//lock
	if ( cs_sessions->first == current )
		cs_sessions->first = current->next;

	if ( cs_sessions->last == current )
		cs_sessions->last = current->prev;

	if ( current->next != NULL )
		current->next->prev = current->prev;

	if ( current->prev != NULL )
		current->prev->next = current->next;

	if (cs_sessions->items_count)
		cs_sessions->items_count--;
	else
		syslog (LOG_ERR, "sessions items_count err");
	//unlock

	cs_session_dumpf(sessions_ram, current);

	free( current->idtag );
	free( current->fin_idtag );
	free( current );

	return 0;
}


struct cs_session* find_session(int sess_id)
{
	struct cs_session* current = cs_sessions->first;
	while( current != NULL ) {
		if ( current->sess_id == sess_id )
			return current;
		current = current->next;
	}

	return NULL;
}


int cs_session_set_tid(int sess_id, int tid)
{
	struct cs_session* current = find_session(sess_id);

	if (!current)
		return -1;

	current->tid = tid;

	return 0;
}


int cs_session_set_finish_idtag(int sess_id, const char* fin_idtag)
{
	struct cs_session* current = find_session(sess_id);

	if (!current || !fin_idtag)
		return -1;

	current->fin_idtag = strdup(fin_idtag);

	return 0;
}


int cs_session_set_meter(int sess_id, int meterval)
{
	struct cs_session* current = find_session(sess_id);

	if (!current)
		return -1;

	current->meterval = meterval;

	return 0;
}


int cs_session_get_tid(int sess_id)
{
	struct cs_session* current = find_session(sess_id);

	if (!current)
		return -1;

	return current->tid;
}


const char* cs_session_get_idtag(int sess_id)
{
	struct cs_session* current = find_session(sess_id);

	if (!current)
		return NULL;

	return current->idtag;
}


void cs_session_dumpf(const char* filename, struct cs_session* current)
{
	if (!filename || current == NULL)
		return;

	FILE *fd = fopen(filename, "a");

	if (!fd) {
		syslog (LOG_ERR, "Unable to dump sessions to file %s", filename);
		return;
	}

	fprintf(fd, "id%d tag %s ftag%s tid %d meter %d time started %ld finished %ld\n",
		current->sess_id,
		current->idtag,
		current->fin_idtag,
		current->tid,
		current->meterval,
		current->start_time,
		time(NULL)
	);
	fprintf(fd, "=========end=================\n");

	fclose(fd);
}
