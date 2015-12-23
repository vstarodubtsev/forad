#include "main.h"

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

void on_rfid_card(int rfid_id)
{
	syslog(LOG_INFO, "rfid_card 0x%08x", rfid_id);
}


int main(int argc, char *argv[])
{
	log_init(1);
	//start_daemon();

	DPRINTF(LOG_INFO, "forad started");

#if 0	//j1772 test
	if (j1772_thread_create())
		return -1;

	while(1) {
		int changed = 0;
		int watt_changed = 0;
		int state = (int)j1772_get_state(&changed);
		unsigned long int watt = get_watt_counter(0, &watt_changed);

		if (changed || watt_changed)
			syslog(LOG_INFO, "door %d: w=%lu, st%d changed%d %d\n", is_door_open(), watt, state, changed, watt_changed);

		usleep(500000);
	}
#endif //j1772 test

#if 0	//display test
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

#if 1 //leds test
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
