#include "main.h"

volatile unsigned long int watt_counter;
unsigned long int last_captured;
volatile enum j1772_state_t cur_state;
volatile unsigned int state_changed;

static pthread_t j1772_thread;
static enum error_codes_t link_state = e_no_error;

int is_door_open(void)
{
	if (cur_state == j1772_st_Z)
		return 1;
	else
		return 0;
}

enum j1772_state_t j1772_get_state(int* changed)
{
	if (changed) {
		if (state_changed)
			*changed = 1;
		else
			*changed = 0;

		state_changed = 0;
	}

	return cur_state;
}

enum error_codes_t j1772_get_error(void)
{
	if (link_state == e_j1772_no_responce)
		return e_j1772_no_responce;

	switch (cur_state) {

	case j1772_st_Z:	//door open
	//	return e_door_open;

	case j1772_st_A:	//not connected
		return e_no_error;

	case j1772_st_B:	//Ready
	case j1772_st_C:	//Charge
	case j1772_st_D:	//Charge+vent
		return e_j1772_connected;

	case j1772_st_E:	//Error
	case j1772_st_F:	//Unk.Error
		return e_j1772;

	default:
		;
	}

	syslog (LOG_ERR, "unhandled error condition j1772");

	return e_unknown;
}

unsigned long int get_watt_counter(unsigned long int offset, int* changed)
{
	if (changed)
	{
		if (last_captured != watt_counter)
			*changed = 1;
		else
			*changed = 0;

		last_captured = watt_counter;
	}

	if (offset > watt_counter)
		return 0;

	return watt_counter - offset;
}

int get_wh(void)
{
	 long int pulses = get_watt_counter(0, NULL);

	 long int wh = (pulses * 10) / PULSES_PER_10WH;

	 return (int)wh;
}

int parce_j1772_responce(char * responce)
{
	int i, val;
	char* eq;

	int len = strlen(responce);

	if (!len)
		return -1;

	//find message start
	char* pos = strchr(responce, '[');

	if (!pos)
		return -1;

	char* flag = pos+1;

	//find message end
	char* posend = strchr(pos, '\n');

	if (!posend) {
		//syslog(LOG_ERR, "no end of packet j1772");
		return -2;
	}

	posend[0] = 0;

	switch (flag[0]) {

	case J1772_WATT_FLAG:
		//[W]counter=0\n\r
		eq = strchr(pos, '=');

		if (!eq)
			return -1;

		if (eq >= posend)
			return -1;

		watt_counter = strtoul(eq+1, NULL, 10);

		//syslog(LOG_INFO, "j1772 watt: %lu\n", watt_counter);
	break;

	case J1772_CHANGE_FLAG:
		state_changed++;
	case J1772_PERIODIC_FLAG:
		//[P]1_unpluged\n\r

		val = (int)(pos[3] - '0');

		//check range
		if (val < j1772_st_Z || val > j1772_st_F)
			return -1;

		//syslog(LOG_INFO, "j1772 val: %d\n", val);

		cur_state = (enum j1772_state_t)val;
	break;

	case J1772_START_FLAG:
		;//hello message and unexpected reboot
	break;

	}

	return 0;
}

int j1772_thread_create(void)
{
	int result = pthread_create(&j1772_thread, NULL, j1772_poll_thread, NULL);
	if (result != 0) {
		syslog(LOG_INFO, "Creating j1772 thread %s", strerror(errno));
		return -1;
	}

	return 0;
}

int j1772_thread_stop(void)
{
	return pthread_join(j1772_thread, NULL);
}

void* j1772_poll_thread(void *arg)
{
	char buf[96];
	int ret;
	ssize_t bytes_read;
	int offset = 0;
	int no_resp_cnt = 0;
	int j1772_fd = open_port(J1772_DEV, J1772_BAUD);

	if (j1772_fd == -1)
		return NULL;

	while (1) {

		ret = read_port_no_request(j1772_fd, buf+offset, sizeof(buf)-offset, &bytes_read, J1772_WAIT_DELAY_MS);

		if (ret <= 0) {
			if (no_resp_cnt++ > 3)
				link_state = e_j1772_no_responce;
			continue;
		} else {
			no_resp_cnt = 0;
			link_state = e_no_error;
		}

		buf[offset + bytes_read] = 0;

		//syslog(LOG_INFO, "raw %d: %s \n", bytes_read, buf + offset);

		if (parce_j1772_responce(buf)) {
			//syslog(LOG_ERR, "j1772 parcer failed [%s]\n", buf);
			offset=bytes_read;
		} else {
			offset=0;
		}
	}

	close_port(j1772_fd);

	return NULL;
}

