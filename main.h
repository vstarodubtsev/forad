#ifndef MAIN_H_
#define MAIN_H_

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>
#include <poll.h>
#include <termios.h>
#include <fcntl.h>
#include "board.h"
#include "gpio.h"
#include "log.h"
#include "serial.h"
#include "j1772.h"
#include "display.h"
#include "rfid.h"
#include "led.h"
#include "factory.h"
#include "cp_server.h"
#include "cs_client.h"
#include "utils.h"
#include "white_list.h"
#include "cs_sched.h"
#include "options.h"


#define PID_FILE "/var/run/forad.pid"
#define CONF_FILE "/etc/fora.conf"

//states
enum main_state_t {
		st_hello = 0,
		st_rccb_test,
		st_selftest,
		st_wait_rfid,
		st_blocked,
		st_rfid_ok,
		st_rfid_deny,
		st_auth_sending,
		st_no_responce,
		st_wait_door_open,
		st_wait_door_close,
		st_charge,
		st_rfid_ok_after_charge,
		st_rfid_deny_after_charge,
		st_auth_sending_after_charge,
		st_no_responce_after_charge,
		st_wait_door_open_after_charge,
		st_wait_door_close_after_charge,
		st_charge_finish
};

enum error_codes_t {
	e_no_error = 0,         //everything is ok
	e_unknown,              //nobody knows what happened
//peripheral hardware errors
	e_no_power,             //no power
	e_3phase_swich_off,     //switch turned off
	e_1phase_swich_off,     //switch turned off
	e_rccb_off,             //rccb   turned off
	e_j1772_no_responce,    //j1772 no responce
	e_j1772,                //j1772 generic error
	e_j1772_connected,      //j1772 has conneced vehicle
	e_rfid_no_responce,     //no responce from rfid
	e_rfid_no_card,         //no card present
	e_door_open,            //door open
	e_sock_not_blocked,     //j1772 socket not blocked

//OCPP conditions
	e_unregisted,
	e_blocked,

//network errors
	e_no_connection,
	e_no_serv_resp,

//alhoritmic errors
	e_wrong_rfid_id

};

enum rccb_state_t {
	rccb_wait_mcb3 = 0,
	rccb_wait_up,
	rccb_wait_up_timeout,
	rccb_force_down,
	rccb_force_down_timeout,
	rccb_wait_restart,
	rccb_wait_restart_timeout,
	rccb_broken,
	rccb_test_passed
};

extern void on_rfid_card(rfid_card_t rfid_id);
extern void on_auth_result(int is_valid, const char* rfid_id, int sess_id);
extern enum cp__AvailabilityStatus on_change_availability(int connector_id, enum cp__AvailabilityType type);
extern void on_boot_notification(int is_registered);

extern enum cp__RemoteStartStopStatus on_remote_start_transaction(int connectorId, const char* rfid_id);
extern enum cp__RemoteStartStopStatus on_remote_stop_transaction(int tid);
extern enum cp__UnlockStatus on_unlock_connector(int cid);

extern int is_session_active(void);

extern void set_rccb_config(int val);

extern void set_automomous(int val);
extern int is_automomous(void);

extern int set_actuator_periods(const char* time_ms);

#endif //MAIN_H_
