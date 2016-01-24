#include "main.h"

static enum main_state_t state;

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
		case st_selftest:                     return "st_selftest";
		case st_wait_rfid:                    return "st_wait_rfid";
		case st_show_rfid:                    return "st_show_rfid";
		case st_wait_door_open:               return "st_wait_door_open";
		case st_wait_door_close:              return "st_wait_door_close";
		case st_charge:                       return "st_charge";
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
}

void on_rfid_card(unsigned int rfid_id)
{
	//syslog(LOG_INFO, "rfid_card 0x%08x", rfid_id);
	if ( state == st_wait_rfid ) {

		change_state(st_show_rfid);
		syslog(LOG_INFO, "rfid_card accepted 0x%08x", rfid_id);
	}

	if ( state == st_charge ) { //TODO check rfid id
		gpio_write(PHASE3_SW, GPIO_LOW);
		gpio_write(PHASE1_SW, GPIO_LOW);

		change_state(st_wait_door_open_after_charge);
		syslog(LOG_INFO, "rfid_card accepted 0x%08x", rfid_id);
	}

/*	if ( state == st_charge_finish) {
		gpio_write(PHASE3_SW, GPIO_LOW);
		gpio_write(PHASE1_SW, GPIO_LOW);

		change_state(st_show_rfid);
		syslog(LOG_INFO, "rfid_card accepted 0x%08x", rfid_id);
	}
*/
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

	return e_no_error;
}

int print_time(void)
{
	time_t time_raw_format;
	struct tm tm_time;


	time(&time_raw_format);

	localtime_r(&time_raw_format, &tm_time);

	tm_time.tm_hour+3;
	tm_time.tm_year+=1900;
	tm_time.tm_mon+=1;
/*
	char buf[128];

	snprintf(buf, sizeof buf,
		"%4d-%02d-%02d %02d:%02d:%02d",
		tm_time.tm_year,
		tm_time.tm_mon,
		tm_time.tm_mday,
		tm_time.tm_hour,
		tm_time.tm_min,
		tm_time.tm_sec
	);

	syslog(LOG_INFO, "date %s", buf);
*/

	oled_date_time[11] = tm_time.tm_hour/10 + 0x26;
	oled_date_time[12] = tm_time.tm_hour%10 + 0x26;
	oled_date_time[14] = tm_time.tm_min/10 + 0x26;
	oled_date_time[15] = tm_time.tm_min%10 + 0x26;
	oled_date_time[17] = tm_time.tm_sec/10 + 0x26;
	oled_date_time[18] = tm_time.tm_sec%10 + 0x26;

	oled_date_time[21] = tm_time.tm_mday/10 + 0x26;
	oled_date_time[22] = tm_time.tm_mday%10 + 0x26;
	oled_date_time[24] = tm_time.tm_mon/10 + 0x26;
	oled_date_time[25] = tm_time.tm_mon%10 + 0x26;
	oled_date_time[27] = (tm_time.tm_year%100)/10 + 0x26;
	oled_date_time[28] = (tm_time.tm_year%100)%10 + 0x26;

	display_set_buf(oled_date_time, strlen(oled_date_time));

	return 0;
}

void print_rfid_uid(unsigned int rfid_id, char* msgbuf)
{
	int i;
	for (i = 0; i < 8; i++) {
		unsigned char symbol = rfid_id & 0xF;
		rfid_id >>=4;
		if (symbol >= 10)
			symbol = symbol + 0x37; //0x41
		else
			symbol = symbol + 0x26;

		msgbuf[(7-i)+31] = symbol;
	}

	display_set_buf(msgbuf, strlen(msgbuf));
}

#define PULSES_PER_KWH    1600
#define PULSES_PER_10WH   16

void print_watts(void)
{
	char* msgbuf = oled_watts_below10;
	unsigned long int pulses =  get_watt_counter(0, NULL);

	//for testing purpose
	//pulses += 8544; //5.34
	//pulses += 25424; //15.89

	unsigned long int w100h = pulses / PULSES_PER_10WH;

	if (w100h < 1000) { //less than 10kWh
		msgbuf[1] =  w100h/100 + 0x30;
		msgbuf[4] = (w100h/10)%10 + 0x30;
		msgbuf[6] =  w100h%10 + 0x30;

	} else { //above 10kWh
		msgbuf = oled_watts_above10;
		w100h/=10;
		msgbuf[1] =  w100h/100 + 0x30;
		msgbuf[3] = (w100h/10)%10 + 0x30;
		msgbuf[6] =  w100h%10 +  0x30;
	}

	display_set_buf(msgbuf, strlen(msgbuf));
}

int main(int argc, char *argv[])
{
	log_init(1);
	start_daemon();

	factory_init();

	check_gpio_defaults ();

	DPRINTF(LOG_INFO, "forad [%s] started", get_fw_version());

	if (j1772_thread_create())
		return -1;

	if (rfid_thread_create())
		return -1;

	if (display_thread_create())
		return -1;

	if (leds_thread_create())
		return -1;

	int periods = 0;
	enum error_codes_t selftest_result = e_no_error;

	perform_selftest();

	cp_server_thread_create();

	state = st_hello;
	leds_set_mode(LEDS_GREEN_BLINK);
	display_set_buf(oled_start, strlen(oled_start));

	send_boot_notify();
	send_status(0, cs__ChargePointStatus__Available, cs__ChargePointErrorCode__NoError);

	while(1) {
		int changed = 0;
		int watt_changed = 0;
		int j1772_state = (int)j1772_get_state(&changed);
		unsigned long int watt = get_watt_counter(0, &watt_changed);

		if (changed || watt_changed)
			syslog(LOG_INFO, "door %d: w=%lu, st%d changed%d %d\n", is_door_open(), watt, j1772_state, changed, watt_changed);

		//syslog(LOG_INFO, "state %d", (int)state);

		switch (state) {
		case st_hello:
			leds_set_mode(LEDS_GREEN_BLINK);
			display_set_buf(oled_start, strlen(oled_start));

			if (periods++ > 30) {
				periods = 0;
				change_state(st_selftest);
			}

		break;

		case st_selftest:
			if (e_no_error == perform_selftest()) {

				change_state(st_wait_rfid);
			}

		break;

		case st_wait_rfid:
			leds_set_mode(LEDS_BLUE);
			print_time();

			selftest_result = perform_selftest();

			if (e_no_error != selftest_result) {
				syslog(LOG_ERR, "error %d", selftest_result);
				change_state(st_selftest);
			}

			//@ on_rfid_card
		break;

		case st_show_rfid:
			leds_set_mode(LEDS_GREEN_BLINK);
			print_rfid_uid(get_latest_rfid(), oled_rfid_ok_id);

			if (periods++ > 20) {
				periods = 0;

				change_state(st_wait_door_open);
			}

		break;

		case st_wait_door_open:
			leds_set_mode(LEDS_GREEN_BLINK);
			display_set_buf(oled_open_door, strlen(oled_open_door));

			periods++;

			if (periods < 3) {
				gpio_write(DOOR_MOTOR, GPIO_HIGH);

			} else if (periods < 50) {
				gpio_write(DOOR_MOTOR, GPIO_LOW);

			} else {
				periods = 0;
			}

			if (is_door_open()) {
				periods = 0;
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

		break;

		case st_charge:

			switch (j1772_get_state(NULL))
			{
			case j1772_st_Z:	//is_door_open()
				gpio_write(PHASE3_SW, GPIO_LOW);
				gpio_write(PHASE1_SW, GPIO_LOW);
				socket_unlock();
				change_state(st_wait_door_close_after_charge);
			break;

			case j1772_st_A:	//not connected, non j1772 vehicle
			case j1772_st_C:	//Charge
			case j1772_st_D:	//Charge+vent
				gpio_write(PHASE1_SW, GPIO_HIGH);
				gpio_write(PHASE3_SW, GPIO_HIGH);
				leds_set_mode(LEDS_BLUE_BLINK);
				print_watts();

				//@ on_rfid_card
			break;

			case j1772_st_B:	//Ready
				//charge finished
				gpio_write(PHASE3_SW, GPIO_LOW);
				gpio_write(PHASE1_SW, GPIO_LOW);

				leds_set_mode(LEDS_GREEN);
				display_set_buf(oled_charge_finished, strlen(oled_charge_finished));

				//@ on_rfid_card
			break;

			case j1772_st_E:	//Error
			case j1772_st_F:	//Unk.Error
				gpio_write(PHASE3_SW, GPIO_LOW);
				gpio_write(PHASE1_SW, GPIO_LOW);
				change_state(st_wait_door_close_after_charge); //TODO error condition
			break;

			}

			//@ on_rfid_card

		break;

		case st_wait_door_open_after_charge:
			leds_set_mode(LEDS_GREEN_BLINK);
			display_set_buf(oled_open_door, strlen(oled_open_door));

			periods++;

			if (periods < 3) {

				gpio_write(DOOR_MOTOR, GPIO_HIGH);

			} else if (periods < 50) {
				gpio_write(DOOR_MOTOR, GPIO_LOW);

			} else {
				periods = 0;
			}

			if (is_door_open()) {
				periods = 0;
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
				socket_lock();
				change_state(st_charge_finish);
			break;

			}

		break;

		case st_charge_finish:
			leds_set_mode(LEDS_GREEN);
			display_set_buf(oled_charge_finished, strlen(oled_charge_finished)); //++show result

			if (periods++ > 20) {
				periods = 0;
				change_state(st_wait_rfid);
			}

		break;

		}

		usleep(100000);//100ms
	}


exit:
	j1772_thread_stop();
	display_thread_stop();
	rfid_thread_stop();
	leds_thread_stop();
	DPRINTF(LOG_INFO, "forad exit");
	unlink(PID_FILE);
	exit(0);
	return 0;
}
