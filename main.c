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

void on_rfid_card(unsigned int rfid_id)
{
	//syslog(LOG_INFO, "rfid_card 0x%08x", rfid_id);
	if ( state == st_wait_rfid ) {

		state = st_show_rfid;
		syslog(LOG_INFO, "rfid_card accepted on st_wait_rfid => st_wait_rfid 0x%08x", rfid_id);
	}

	if ( state == st_charge ) {

		state = st_wait_door_open_after_charge; //wait door open after charge
		syslog(LOG_INFO, "rfid_card accepted on st_charge => st_wait_door_open_after_charge 0x%08x", rfid_id);
	}

}


int perform_selftest(void)
{
	//check door
	//check power
	//check switches
	return 0;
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


int main(int argc, char *argv[])
{
	log_init(1);
	//start_daemon();

	DPRINTF(LOG_INFO, "forad started");

#if 1
	if (j1772_thread_create())
		return -1;

	if (rfid_thread_create())
		return -1;

	if (display_thread_create())
		return -1;

	if (leds_thread_create())
		return -1;

	int periods = 0;
	unsigned long int watts = 0;

	perform_selftest();

	state = st_hello;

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

			if (periods++ > 50) {
				periods = 0;
				syslog(LOG_INFO, "st_hello => st_wait_rfid");
				state = st_wait_rfid;
			}

		break;

		case st_wait_rfid:
			leds_set_mode(LEDS_GREEN);
			print_time();
			//@ on_rfid_card
		break;

		case st_show_rfid:
			leds_set_mode(LEDS_GREEN_BLINK);
			print_rfid_uid(get_latest_rfid(), oled_rfid_ok_id);

			if (periods++ > 20) {
				periods = 0;
				syslog(LOG_INFO, "st_show_rfid => st_wait_door_open");
				state = st_wait_door_open;
			}

		break;

		case st_wait_door_open:
			leds_set_mode(LEDS_GREEN_BLINK);
			display_set_buf(oled_connect_cable, strlen(oled_connect_cable));

			gpio_write(DOOR_MOTOR, GPIO_HIGH);
			if (is_door_open()) {
				gpio_write(DOOR_MOTOR, GPIO_LOW);
				syslog(LOG_INFO, "st_wait_door_open => st_wait_door_close");
				state = st_wait_door_close;
			}

		break;

		case st_wait_door_close:
			leds_set_mode(LEDS_GREEN_BLINK);
			display_set_buf(oled_connect_cable, strlen(oled_connect_cable));

			if (!is_door_open()) {
				state = st_charge;
			}

		break;

		case st_charge:
			leds_set_mode(LEDS_BLUE_BLINK);
			watts =  get_watt_counter(0, NULL);
			//recalculate watts
			display_set_buf(oled_watts_below10, strlen(oled_watts_below10));

			//switch on phases

			if (is_door_open()) {
				state = st_charge_finish;
				//switch off phases
				syslog(LOG_INFO, "st_charge => st_charge_finish");
			}

			//@ on_rfid_card

		break;

		case st_wait_door_open_after_charge:
			leds_set_mode(LEDS_GREEN_BLINK);
			display_set_buf(oled_disconnect_cable, strlen(oled_disconnect_cable));

			gpio_write(DOOR_MOTOR, GPIO_HIGH);

			if (is_door_open()) {
				gpio_write(DOOR_MOTOR, GPIO_LOW);
				syslog(LOG_INFO, "st_wait_door_open => st_charge_finish");
				state = st_charge_finish;
			}

		break;

		case st_charge_finish:
			leds_set_mode(LEDS_GREEN);
			display_set_buf(oled_charge_finished, strlen(oled_charge_finished));

/*			if (!is_door_open()) {
				state = st_wait_rfid;
				display_set_buf(oled_charge_finished, strlen(oled_charge_finished)); //todo state
				//switch off phases
				syslog(LOG_INFO, "st_charge_finish => st_wait_rfid");
			}
*/
			if (periods++ > 10) {
				periods = 0;
				syslog(LOG_INFO, "st_charge_finish => st_wait_rfid");
				state = st_wait_rfid;
			}

		break;

		}

		usleep(100000);//
	}
#endif

#if 0	//display test
	if (rfid_thread_create())
		return -1;

	if (display_thread_create())
		return -1;

	sleep(2);

	while(1) {
		display_set_buf(oled_start, strlen(oled_start));
		sleep(5);
		display_set_buf(oled_close_door, strlen(oled_close_door));
		sleep(5);
		display_set_buf(oled_rfid_ok_id, strlen(oled_rfid_ok_id));
		sleep(5);
		display_set_buf(oled_rfid_deny, strlen(oled_rfid_deny));
		sleep(5);
		display_set_buf(oled_connect_cable, strlen(oled_connect_cable));
		sleep(5);
		display_set_buf(oled_disconnect_cable, strlen(oled_disconnect_cable));
		sleep(5);
		display_set_buf(oled_charge_finished, strlen(oled_charge_finished));
		sleep(5);
		display_set_buf(oled_watts_below10, strlen(oled_watts_below10));
		sleep(5);
		display_set_buf(oled_watts_above10, strlen(oled_watts_above10));
		sleep(5);
		display_set_buf(oled_date_time, strlen(oled_date_time));
		sleep(5);

	}
#endif //display test

#if 0 //rfid test
	if (rfid_thread_create())
		return -1;

	while(1) {
		sleep(1); //do nothing
	}
#endif //rfid test

#if 0 //leds test
	if (leds_thread_create())
		return -1;

	int mode = 0;
	while (1) {

		if (mode < LEDS_MAX)
			mode++;
		else
			mode = 0;

		leds_set_mode((enum leds_state_t)mode);

		sleep(10);
	}
#endif //leds test

exit:
	j1772_thread_stop();
	display_thread_stop();
	rfid_thread_stop();
	leds_thread_stop();
	DPRINTF(LOG_INFO, "forad exit");
	//unlink(PID_FILE);
	exit(0);
	return 0;
}
