#include "main.h"

#define MAIN_LOOP_PERIOD_US	100000
#define MAIN_LOOP_PERIOD_MS	100

static enum main_state_t state;
static int periods;

static int current_sess_id;
static struct cs_session* current_session;
static rfid_card_t rfid_id_for_new_session;

static int is_registration_passed;
static int is_blocked;

static int test_rccb_on;
static int automomous;

static int actuator_on_ms = 200;

/******************************************************/

/*
 * 100ms periods
 */
static int get_actuator_periods(void)
{
	int ret = actuator_on_ms/MAIN_LOOP_PERIOD_MS;

	if (ret < 1)
		return 1;

	if (ret > 25)
		return 25;

	return ret;
}

int set_actuator_periods(const char* time_ms)
{
	if (time_ms) {
		int tm = strtol(time_ms, NULL, 10);

		if (tm >= MAIN_LOOP_PERIOD_MS && tm <= 2500) {

			actuator_on_ms = tm;
			syslog(LOG_INFO, "actuator_on_time_ms set %d", actuator_on_ms);

			return 0;
		}
	}

	actuator_on_ms = 200;

	return -1;
}

static inline int rccb_ok(void)
{
	if (!test_rccb_on)
		return 1;

	return gpio_read(RCCB_PIN);
}

void set_rccb_config(int val)
{
	test_rccb_on = val;
	syslog(LOG_INFO, "Test RCCB %s", test_rccb_on ? "enabled" : "disabled");
}

void set_automomous(int val)
{
	automomous = val;
	syslog(LOG_INFO, "Autonomous mode %s", automomous ? "enabled" : "disabled");
}

int is_automomous(void)
{
	return automomous;
}

int is_session_active(void)
{
	if (current_sess_id)
		return 1;
	else
		return 0;
}


static void start_daemon(void)
{
	if (daemon(0, 0)) {
		DPRINTF(LOG_ERR, "Failed to daemonize: %s",
				strerror(errno));
		exit(-1);
	}

	//write pidfile
	FILE *fp = fopen(PID_FILE, "w");
	if (fp) {
		fprintf(fp, "%i\n", getpid());
		fclose(fp);
	} else {
		DPRINTF(LOG_ERR, "Unable to write pidfile: %s",
				strerror(errno));
		exit(-1);
	}
}


const char * get_state_txt(enum main_state_t state)
{
	switch (state) {
		case st_hello:                        return "st_hello";
		case st_rccb_test:                    return "st_rccb_test";
		case st_selftest:                     return "st_selftest";
		case st_wait_rfid:                    return "st_wait_rfid";
		case st_blocked:                      return "st_blocked";
		case st_rfid_ok:                      return "st_rfid_ok";
		case st_rfid_deny:                    return "st_rfid_deny";
		case st_auth_sending:                 return "st_auth_sending";
		case st_no_responce:                  return "st_no_responce";
		case st_wait_door_open:               return "st_wait_door_open";
		case st_wait_door_close:              return "st_wait_door_close";
		case st_charge:                       return "st_charge";
		case st_rfid_ok_after_charge:         return "st_rfid_ok_after_charge";
		case st_rfid_deny_after_charge:       return "st_rfid_deny_after_charge";
		case st_auth_sending_after_charge:    return "st_auth_sending_after_charge";
		case st_no_responce_after_charge:     return "st_no_responce_after_charge";
		case st_wait_door_open_after_charge:  return "st_wait_door_open_after_charge";
		case st_wait_door_close_after_charge: return "st_wait_door_close_after_charge";
		case st_charge_finish:                return "st_charge_finish";
	}

	return "UNK";
}


inline void change_state(enum main_state_t new_state)
{
	syslog(LOG_INFO, "%s => %s", get_state_txt(state), get_state_txt(new_state));
	state = new_state;
	periods = 0;
}


void on_rfid_card(rfid_card_t rfid_id)
{
	char id[ID_SIZE];

	rfid_id_to_str(rfid_id, id, ID_SIZE);

	//syslog(LOG_INFO, "rfid_card 0x%08x", rfid_id);
	if ( state == st_wait_rfid ) {

		if (current_sess_id != 0) {
			syslog(LOG_ERR, "%s wrong sess_id for new session %d", __func__, current_sess_id);
			return;
		}

		//check_card
		if (0 == check_tag(id)) {
			syslog(LOG_INFO, "rfid_card accepted by wl 0x%s", id);
			rfid_id_for_new_session = rfid_id;
			change_state(st_rfid_ok);

		} else if (!is_automomous()) {
			syslog(LOG_INFO, "rfid_card req auth 0x%s", id);
			rfid_id_for_new_session = rfid_id; //TODO move it to on_auth_result
			cs_enqueue_request(send_authorize_sh, id, 0, 0, 0);
			change_state(st_auth_sending);

		} else {
			syslog(LOG_INFO, "rfid_card deny 0x%s", id);
			change_state(st_rfid_deny);
		}
	}

	if ( state == st_charge ) {

		if (!current_sess_id || !current_session) {
			syslog(LOG_ERR, "%s when charge: no active session", __func__);
			return;
		}

		const char *idtag = cs_session_get_idtag(current_sess_id);

		if (!idtag) {
			syslog(LOG_ERR, "No started idtag for session %d", current_sess_id);
			return;

		} else if (!strcasecmp(id, idtag)) {
			syslog(LOG_INFO, "The same tags %s", idtag);
			cs_session_set_finish_idtag(current_sess_id, id);
			change_state(st_rfid_ok_after_charge);

		} else if (!is_automomous()) {
			syslog(LOG_INFO, "rfid_card req auth 0x%s", id);
			cs_enqueue_request(send_authorize_sh, id, current_sess_id, 0, 0);
			change_state(st_auth_sending_after_charge);

		} else {
			syslog(LOG_INFO, "rfid_card deny2 0x%s", id);
			change_state(st_rfid_deny_after_charge);
		}

	}

/*	if ( state == st_charge_finish) {
		gpio_write(PHASE3_SW, GPIO_LOW);
		gpio_write(PHASE1_SW, GPIO_LOW);

		change_state(st_rfid_ok);
		syslog(LOG_INFO, "rfid_card accepted 0x%08x", rfid_id);
	}
*/
}


void on_auth_result(int is_valid, const char* rfid_id, int sess_id)
{
	if ( state == st_auth_sending ) {

		if (sess_id) {
			syslog(LOG_ERR, "on_auth_result@start session exist");
			return;
		}

		if (is_valid) {
			change_state(st_rfid_ok);
			//start session
		} else {
			change_state(st_rfid_deny);
		}

	} else if (state == st_auth_sending_after_charge) {

		if (!sess_id) {
			syslog(LOG_ERR, "on_auth_result@stop  session do not exist");
			return;
		}

		if (sess_id != current_sess_id) {
			syslog(LOG_ERR, "session id mismatch %d %d", sess_id, current_sess_id);
			//return; //TODO check it and make strict
		}

		if (is_valid) {
			cs_session_set_finish_idtag(sess_id, rfid_id);
			change_state(st_rfid_ok_after_charge);
		} else {
			change_state(st_rfid_deny_after_charge);
		}

	}

}


enum cp__AvailabilityStatus on_change_availability(int connector_id, enum cp__AvailabilityType type)
{
	enum cp__AvailabilityStatus status = cp__AvailabilityStatus__Accepted;

	int is_blocked_new = -1;

	if (type == cp__AvailabilityType__Inoperative) {
		is_blocked_new = 1;
	} else if (type == cp__AvailabilityType__Operative) {
		is_blocked_new = 0;
	}

	if (is_blocked_new == -1) {
		status = cp__AvailabilityStatus__Rejected;

	} else if (is_blocked_new != is_blocked) {
		is_blocked = is_blocked_new;
		status = cp__AvailabilityStatus__Scheduled;
	}

	return status;
}


void on_boot_notification(int is_registered)
{
	is_registration_passed = is_registered;
}


enum cp__RemoteStartStopStatus on_remote_start_transaction(int connectorId, const char* rfid_id)
{
	enum cp__RemoteStartStopStatus ret = cp__RemoteStartStopStatus__Rejected;

	if ( state == st_wait_rfid ) {

		if (current_sess_id != 0) {
			syslog(LOG_ERR, "%s wrong sess_id for new session %d", __func__, current_sess_id);
			return ret;
		}

		rfid_card_t id = str_to_rfid_id(rfid_id);

		if (!id) {
			syslog(LOG_ERR, "%s wrong rfid id %s", __func__, rfid_id);
			return ret;
		}

		rfid_id_for_new_session = id;

		change_state(st_rfid_ok);

		ret = cp__RemoteStartStopStatus__Accepted;
	}

	return ret;
}


enum cp__RemoteStartStopStatus on_remote_stop_transaction(int tid)
{
	enum cp__RemoteStartStopStatus ret = cp__RemoteStartStopStatus__Rejected;

	if ( state == st_charge ) {

		if (!current_sess_id || !current_session) {
			syslog(LOG_ERR, "%s: no active session", __func__);
			return ret;
		}

		int curr_tid =  cs_session_get_tid(current_sess_id);

		if (curr_tid == -1) {
			syslog(LOG_ERR, "%s: undefined transaction id", __func__);
			return ret;
		}

		if (curr_tid != tid)
		{
			syslog(LOG_ERR, "%s:transaction id mismatch, expect %d got %d", __func__, curr_tid, tid);
			return ret;
		}

		cs_session_set_finish_idtag(current_sess_id, "remote_unlock");
		change_state(st_rfid_ok_after_charge);

		ret = cp__RemoteStartStopStatus__Accepted;
	}

	return ret;
}

enum cp__UnlockStatus on_unlock_connector(int cid)
{
	//TODO cid usage

	enum cp__UnlockStatus ret = cp__UnlockStatus__Rejected;

	if ( state == st_charge ) {

		if (!current_sess_id || !current_session) {
			syslog(LOG_ERR, "%s: no active session", __func__);
			return ret;
		}

		int curr_tid =  cs_session_get_tid(current_sess_id);

		if (curr_tid == -1) {
			syslog(LOG_ERR, "%s: undefined transaction id", __func__);
			return ret;
		}

		cs_session_set_finish_idtag(current_sess_id, "remote_stop");

		change_state(st_rfid_ok_after_charge);

		ret = cp__UnlockStatus__Accepted;
	}

	return ret;
}


enum error_codes_t perform_selftest(void)
{
	if (1 == gpio_read(POWER_PIN)) {
		display_set_buf(oled_no_power, strlen(oled_no_power));
		leds_set_mode(LEDS_RED_BLINK);
		return e_no_power;
	}

	if (e_rfid_no_responce == get_rfid_error()) {
		display_set_buf(oled_error_rfid, strlen(oled_error_rfid));
		leds_set_mode(LEDS_RED_BLINK);
	}

	switch (j1772_get_error()) {

	case e_j1772_no_responce:
		display_set_buf(oled_error_j1772, strlen(oled_error_j1772)); //TODO msg
		leds_set_mode(LEDS_RED_BLINK);
		return e_j1772_no_responce;

	case e_j1772_connected:
		display_set_buf(oled_error_j1772, strlen(oled_error_j1772));
		leds_set_mode(LEDS_RED_BLINK);
		return e_j1772_connected;

	case e_j1772:
		display_set_buf(oled_error_j1772, strlen(oled_error_j1772));
		leds_set_mode(LEDS_RED_BLINK);
		return e_j1772;

	case e_unknown:
		return e_unknown;

	case e_no_error:
	default:
		;

	}

	if ( is_door_open()
//	    || 0 == gpio_read(DOOR_PIN) //useless
	   )
	{
		display_set_buf(oled_close_door, strlen(oled_close_door));
		leds_set_mode(LEDS_RED_BLINK);
		return e_door_open;
	}

	if (0 == gpio_read(PHASE3_PIN) ) {
		usleep(20000);                    //костыль: ловится помеха от модема,
	    if (0 == gpio_read(PHASE3_PIN)) { //поэтому читаем два раза
			display_set_buf(oled_no_3phase, strlen(oled_no_3phase));
			leds_set_mode(LEDS_RED_BLINK);
			return e_3phase_swich_off;
		}
	}

	if (0 == gpio_read(PHASE1_PIN) &&
	    0 == gpio_read(PHASE1_PIN)) {
		display_set_buf(oled_no_1phase, strlen(oled_no_1phase));
		leds_set_mode(LEDS_RED_BLINK);
		return e_1phase_swich_off;
	}

	if ( !socket_locked() ) {
		display_set_buf(oled_3phase_not_blocked, strlen(oled_3phase_not_blocked));
		leds_set_mode(LEDS_RED_BLINK);
		return e_sock_not_blocked;
	}

	if ( !rccb_ok() ) {
		//display_set_msg_utf8("             УЗО    отключено");
		display_set_msg_utf8("            Ошибка     УЗО 1");
		leds_set_mode(LEDS_RED_BLINK);
		return e_rccb_off;
	}

	if (!is_registration_passed && !is_automomous()) {
		display_set_buf(oled_no_resp, strlen(oled_no_resp));
		leds_set_mode(LEDS_RED_BLINK);
		return e_unregisted;
	}

	return e_no_error;
}


static enum rccb_state_t perform_rccb_test(int init)
{
	static enum rccb_state_t rccb_state;
	static int timer; //100ms periods

	if (init) {
		timer = 0;
		syslog(LOG_DEBUG, "init rccb_wait_mcb3");
		rccb_state = rccb_wait_mcb3;
	}

	timer++;

	switch (rccb_state)	{

	case rccb_wait_mcb3:

		if (gpio_read(PHASE3_PIN)) {
			timer = 0;
			rccb_state = rccb_wait_up;
			syslog(LOG_DEBUG, "rccb_wait_mcb3 => rccb_wait_up");
		}

		break;

	case rccb_wait_up:

		if (rccb_ok()) {
			timer = 0;
			rccb_state = rccb_force_down;
			syslog(LOG_DEBUG, "rccb_wait_up => rccb_force_down");
		} else if (timer > 300) {
			timer = 0;
			rccb_state = rccb_wait_up_timeout;
			syslog(LOG_DEBUG, "rccb_wait_up => rccb_wait_up_timeout");
		}

		break;

	case rccb_wait_up_timeout:

		rccb_state = rccb_broken;
		break;

	case rccb_force_down:

		gpio_write(RCCB_TEST, GPIO_HIGH);

		if (!rccb_ok()) {
			gpio_write(RCCB_TEST, GPIO_LOW);
			timer = 0;
			rccb_state = rccb_wait_restart;
			syslog(LOG_DEBUG, "rccb_force_down => rccb_wait_restart");

		} else if (timer > 10) {
			timer = 0;
			rccb_state = rccb_force_down_timeout;
			syslog(LOG_DEBUG, "rccb_force_down => rccb_force_down_timeout");
		}

		break;

	case rccb_force_down_timeout:

		rccb_state = rccb_broken;
		break;

	case rccb_wait_restart:

		if (rccb_ok()) {
			timer = 0;
			rccb_state = rccb_test_passed;
			syslog(LOG_DEBUG, "rccb_wait_restart => rccb_test_passed");
		} else if (timer > 300) {
			timer = 0;
			rccb_state = rccb_wait_restart_timeout;
			syslog(LOG_DEBUG, "rccb_wait_restart => rccb_wait_restart_timeout");
		}

		break;

	case rccb_wait_restart_timeout:

		rccb_state = rccb_broken;
		break;

	case rccb_broken:

		break;

	case rccb_test_passed:

		break;
	}

	return rccb_state;
}


void avail_changed(enum error_codes_t selftest_result)
{
	static enum error_codes_t last_result = e_unknown;
	if (last_result == selftest_result)
		return; //Nothing changed;

	enum cs__ChargePointStatus cp_status = cs__ChargePointStatus__Available;
	enum cs__ChargePointErrorCode cp_error = cs__ChargePointErrorCode__NoError;
	static int is_ok = 0;

	if (selftest_result == e_blocked && is_ok) {
		is_ok = 0;
		cp_status = cs__ChargePointStatus__Unavailable;
		cp_error = cs__ChargePointErrorCode__NoError;

	} else if (selftest_result != e_no_error && is_ok) {
		is_ok = 0;
		syslog(LOG_ERR, "selftest_result %d", selftest_result);
		cp_status = cs__ChargePointStatus__Unavailable;
		cp_error = cs__ChargePointErrorCode__ConnectorLockFailure;

	} else if (selftest_result == e_no_error && !is_ok) {
		is_ok = 1;
		//cp_status = cs__ChargePointStatus__Available;
		//cp_error = cs__ChargePointErrorCode__NoError;

	} else {
		return; //Status not changed
	}

	cs_enqueue_request(send_status_sh, NULL , 1, (int)cp_status, (int)cp_error); //TODO connector id
}


void avail_changed_occupation(int is_occupied)
{
	static int is_occupied_last = 0;

	if (is_occupied == is_occupied_last)
		return; //Nothing changed
	else
		is_occupied_last = is_occupied;

	enum cs__ChargePointStatus cp_status;
	enum cs__ChargePointErrorCode cp_error = cs__ChargePointErrorCode__NoError;

	if (is_occupied) {
		cp_status = cs__ChargePointStatus__Occupied;
	} else {
		cp_status = cs__ChargePointStatus__Available;
	}

	cs_enqueue_request(send_status_sh, NULL , 1, (int)cp_status, (int)cp_error);
}


int main(int argc, char *argv[])
{
	log_init(1);
	set_timezone();

	wl_init();

	readoptionsfile(CONF_FILE);

	start_daemon();

	factory_init();

	check_gpio_defaults();

	syslog(LOG_INFO, "forad [%s] started", get_fw_version());

	if (j1772_thread_create())
		return -1;

	if (rfid_thread_create())
		return -1;

	if (display_thread_create())
		return -1;

	if (leds_thread_create())
		return -1;

	if (cs_thread_create())
		return -1;

	if (cp_server_thread_create())
		return -1;

	cs_enqueue_request(send_boot_notify_sh, NULL, 0, 0, 0);

	state = st_hello;
	periods = 0;

	leds_set_mode(LEDS_GREEN_BLINK);
	display_set_buf(oled_start, strlen(oled_start));

	while(1) {
		int changed = 0;
		int watt_changed = 0;
		enum error_codes_t selftest_result;
		enum rccb_state_t rccb_test_result;

		switch (state) {
		case st_hello:

			if (periods++ > 10) {
				change_state( test_rccb_on ? st_rccb_test : st_selftest );
			}

		break;

		case st_rccb_test:

			rccb_test_result = perform_rccb_test(periods++ == 0);

			if (rccb_test_result == rccb_broken) {
				leds_set_mode(LEDS_RED_BLINK);
				display_set_msg_utf8("            Ошибка     УЗО 2");
				sleep(10);
				periods = 0; //check again

			} else if (rccb_test_result == rccb_test_passed) {
				change_state(st_selftest);

			} else if (rccb_test_result == rccb_wait_mcb3) {
				leds_set_mode(LEDS_RED_BLINK);
				display_set_buf(oled_no_3phase, strlen(oled_no_3phase));

			} else {
				leds_set_mode(LEDS_GREEN_BLINK);
				display_set_msg_utf8("Тест УЗО  Доступ    запрещен");
			}

		break;

		case st_selftest:

			selftest_result = perform_selftest();
			if (e_no_error == selftest_result) {
				change_state(st_wait_rfid);
			}

			avail_changed(selftest_result);

		break;

		case st_wait_rfid:
			leds_set_mode(LEDS_GREEN);
			print_time();

			selftest_result = perform_selftest();

			if (e_no_error != selftest_result) {
				syslog(LOG_ERR, "error %d", selftest_result);
				change_state(st_selftest);
			}

			if (is_blocked) {
				avail_changed(e_blocked);
				change_state(st_blocked);
			}

			//@ on_rfid_card
			//@ on_change_availability
		break;

		case st_blocked:
			leds_set_mode(LEDS_OFF);
			display_set_buf(oled_blocked, strlen(oled_blocked));

			if (!is_blocked) {
				change_state(st_selftest);
			}

			//@ on_change_availability
		break;

		case st_rfid_ok: //st_start_transaction
			leds_set_mode(LEDS_GREEN_BLINK);

			if (!rfid_id_for_new_session)
				syslog(LOG_ERR, "not empty id for new session");

			print_rfid_uid(rfid_id_for_new_session);

			if (periods++ > 20) {

				char id[ID_SIZE];

				rfid_id_to_str(rfid_id_for_new_session, id, ID_SIZE);

				rfid_id_for_new_session = 0;

				//alloc new session
				current_sess_id = start_new_session(id);
				current_session = find_session(current_sess_id);
				syslog(LOG_INFO, "start_new_session %d", current_sess_id);

				cs_enqueue_request(start_transaction_sh, NULL, 1, current_sess_id, 0);
				avail_changed_occupation(1);

				change_state(st_wait_door_open);
			}

		break;

		case st_rfid_deny:
			leds_set_mode(LEDS_GREEN_BLINK);
			display_set_buf(oled_rfid_deny, strlen(oled_rfid_deny));

			if (periods++ > 20) {

				change_state(st_wait_rfid);
			}

		break;

		case st_auth_sending:
			leds_set_mode(LEDS_GREEN_BLINK);
			display_set_buf(oled_cs_send, strlen(oled_cs_send));

			//@ on_auth_result

			if (periods++ > 80) { //timeout

				change_state(st_no_responce);
			}

		break;

		case st_no_responce:
			leds_set_mode(LEDS_GREEN);
			display_set_buf(oled_no_resp, strlen(oled_no_resp));

			if (periods++ > 40) { //timeout

				change_state(st_wait_rfid);
			}

		break;

		case st_wait_door_open:
			leds_set_mode(LEDS_GREEN_BLINK);
			display_set_buf(oled_open_door, strlen(oled_open_door));

			periods++;

			if (periods <= get_actuator_periods()) {
				gpio_write(DOOR_MOTOR, GPIO_HIGH);

			} else if (periods < 50) {
				gpio_write(DOOR_MOTOR, GPIO_LOW);

			} else {
				periods = 0;
			}

			if (is_door_open()) {
				gpio_write(DOOR_MOTOR, GPIO_LOW);

				socket_unlock();
				change_state(st_wait_door_close);
			}

		break;

		case st_wait_door_close:
			leds_set_mode(LEDS_GREEN_BLINK);
			display_set_buf(oled_connect_cable, strlen(oled_connect_cable));

			if (!is_door_open()) {
				socket_lock();
				change_state(st_charge);
			}

			if (periods++ > 600) { //1 min timeout
				cs_session_set_finish_idtag(current_sess_id, "door_open_timeout");
				change_state(st_rfid_ok_after_charge);
			}

		break;

		case st_charge:

			if (!rccb_ok()) {
				display_set_msg_utf8("Срабатывание УЗО    Подождите");
				leds_set_mode(LEDS_RED_BLINK);
				periods = 0;
				break;
			}

			if (0 == gpio_read(PHASE3_PIN)) {
				display_set_buf(oled_no_3phase, strlen(oled_no_3phase));
				leds_set_mode(LEDS_RED_BLINK);
				periods = 0;
				break;
			}

			if (0 == gpio_read(PHASE1_PIN) &&
				0 == gpio_read(PHASE1_PIN)) {
				display_set_buf(oled_no_1phase, strlen(oled_no_1phase));
				leds_set_mode(LEDS_RED_BLINK);
				periods = 0;
				break;
			}

			if (1 == gpio_read(POWER_PIN)) {
				display_set_buf(oled_no_power, strlen(oled_no_power));
				leds_set_mode(LEDS_RED_BLINK);
				periods = 0;
				break;
			}

			switch (j1772_get_state(NULL))
			{
			case j1772_st_Z:	//is_door_open()
				gpio_write(PHASE3_SW, GPIO_LOW);
				gpio_write(PHASE1_SW, GPIO_LOW);
				//socket_unlock();
				change_state(st_wait_door_close);
			break;

			case j1772_st_A:	//not connected, non j1772 vehicle
				gpio_write(PHASE1_SW, GPIO_HIGH);
				gpio_write(PHASE3_SW, GPIO_LOW);

				if (print_watts() && periods) { //changed
					periods = 1;
					leds_set_mode(LEDS_BLUE);

				} else if (periods++ > 6000 && !get_wh()) { //10min timeout + no watts
					gpio_write(PHASE3_SW, GPIO_LOW);
					gpio_write(PHASE1_SW, GPIO_LOW);
					cs_session_set_finish_idtag(current_sess_id, "no_act");
					change_state(st_rfid_ok_after_charge);

				} else if (periods++ > 600) { //1min
					leds_set_mode(LEDS_BLUE_BLINK);

				} else {
					leds_set_mode(LEDS_BLUE);
				}

				//@ on_rfid_card
			break;

			case j1772_st_C:	//Charge
			case j1772_st_D:	//Charge+vent
				gpio_write(PHASE1_SW, GPIO_LOW);
				gpio_write(PHASE3_SW, GPIO_HIGH);

				if (print_watts() && periods) { //changed
					periods = 1;
					leds_set_mode(LEDS_BLUE);

				} else if (periods++ > 600) { //1min
					leds_set_mode(LEDS_BLUE_BLINK);

				} else {
					leds_set_mode(LEDS_BLUE);
				}

				//@ on_rfid_card
			break;

			case j1772_st_B:	//Ready
				//charge finished
				gpio_write(PHASE1_SW, GPIO_LOW);
				gpio_write(PHASE3_SW, GPIO_LOW);

				leds_set_mode(LEDS_GREEN);
				print_watts();
				periods = 0;
				//display_set_buf(oled_charge_finished, strlen(oled_charge_finished));

				//@ on_rfid_card
			break;

			case j1772_st_E:	//Error
			case j1772_st_F:	//Unk.Error
				gpio_write(PHASE3_SW, GPIO_LOW);
				gpio_write(PHASE1_SW, GPIO_LOW);
				leds_set_mode(LEDS_RED_BLINK);
				display_set_buf(oled_error_j1772, strlen(oled_error_j1772));
				periods = 0;
				//change_state(...); //TODO error condition
			break;

			}

			//@ on_rfid_card

		break;

		case st_rfid_deny_after_charge:

			leds_set_mode(LEDS_RED_BLINK);
			display_set_buf(oled_rfid_deny, strlen(oled_rfid_deny));

			if (periods++ > 20) {

				change_state(st_charge);
			}

		break;

		case st_rfid_ok_after_charge: //st_stop_session

			leds_set_mode(LEDS_GREEN_BLINK);
			gpio_write(PHASE3_SW, GPIO_LOW);
			gpio_write(PHASE1_SW, GPIO_LOW);

			if (current_session && current_session->fin_idtag) {

				if (!strcmp(current_session->fin_idtag, "remote_unlock"))
					display_set_msg_utf8("Удаленная  разблокир.");

				else if (!strcmp(current_session->fin_idtag, "remote_stop"))
					display_set_msg_utf8("Удаленная  остановка");

				else if (!strcmp(current_session->fin_idtag, "door_open_timeout"))
					;

				else if (!strcmp(current_session->fin_idtag, "no_act"))
					;

				else
					print_rfid_uid_s(current_session->fin_idtag);

			} else {
				syslog(LOG_ERR, "st_stop_session: fin_idtag not set");
				print_rfid_uid(0xFFFFFFFF);
			}

			if (periods++ > 20) {

				if (current_sess_id) {
					syslog(LOG_INFO, "st_stop_session: destroy sesson %d", current_sess_id);
					cs_enqueue_request(stop_transaction_sh, current_session->fin_idtag, current_session->tid, get_wh(), current_sess_id);
					avail_changed_occupation(0);
					current_sess_id = 0;
					current_session = NULL;

				} else {
					syslog(LOG_ERR, "st_stop_session: session not found");
				}

				change_state(st_wait_door_open_after_charge);
			}

		break;

		case st_auth_sending_after_charge:
			leds_set_mode(LEDS_GREEN_BLINK);
			display_set_buf(oled_cs_send, strlen(oled_cs_send));

			//@ on_auth_result

			if (periods++ > 80) { //timeout

				change_state(st_no_responce_after_charge);
			}

		break;

		case st_no_responce_after_charge:
			leds_set_mode(LEDS_GREEN);
			display_set_buf(oled_no_resp, strlen(oled_no_resp));

			if (periods++ > 40) { //timeout

				change_state(st_charge);
			}

		break;

		case st_wait_door_open_after_charge:
			leds_set_mode(LEDS_GREEN_BLINK);
			display_set_buf(oled_open_door, strlen(oled_open_door));

			periods++;

			if (periods <= get_actuator_periods()) {

				gpio_write(DOOR_MOTOR, GPIO_HIGH);

			} else if (periods < 50) {
				gpio_write(DOOR_MOTOR, GPIO_LOW);

			} else {
				periods = 0;
			}

			if (is_door_open()) {
				gpio_write(DOOR_MOTOR, GPIO_LOW);

				socket_unlock();

				change_state(st_wait_door_close_after_charge);
			}

		break;

		case st_wait_door_close_after_charge:
			leds_set_mode(LEDS_GREEN_BLINK);
			display_set_buf(oled_disconnect_cable, strlen(oled_disconnect_cable));

			switch (j1772_get_state(NULL))
			{
			case j1772_st_Z:	//is_door_open()
				; //wait
			break;

			case j1772_st_A:	//not connected, non j1772 vehicle
				socket_lock();
				change_state(st_charge_finish);
			break;

			case j1772_st_B:	//Ready
			case j1772_st_C:	//Charge
			case j1772_st_D:	//Charge+vent
				//vehicle connected

				socket_unlock();
				change_state(st_wait_door_open_after_charge);
			break;

			case j1772_st_E:	//Error
			case j1772_st_F:	//Unk.Error
				//TODO error handling
				socket_unlock();
				change_state(st_wait_door_open_after_charge);
			break;

			}

			if (periods++ > 300) { //TODO make configurable
				leds_set_mode(LEDS_RED_BLINK);
			}

		break;

		case st_charge_finish:
			leds_set_mode(LEDS_GREEN);
			//display_set_buf(oled_charge_finished, strlen(oled_charge_finished));

			//if (periods++ > 20) {
				change_state(st_wait_rfid);
			//}

		break;

		}

		usleep(MAIN_LOOP_PERIOD_US);
	}


exit:
	wl_dump_rom();
	wl_destroy();
	cs_thread_stop();
	j1772_thread_stop();
	display_thread_stop();
	rfid_thread_stop();
	leds_thread_stop();
	DPRINTF(LOG_INFO, "forad exit");
	unlink(PID_FILE);
	exit(0);
	return 0;
}
