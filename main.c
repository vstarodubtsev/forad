#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include "board.h"
#include "gpio.h"
#include "log.h"
#include "serial.h"
#include "j1772.h"

#define PID_FILE "/var/run/forad.pid"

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

int main(int argc, char *argv[])
{
	log_init(1);
	//start_daemon();

	DPRINTF(LOG_INFO, "forad started");

	int j1772_fd = open_port(J1772_DEV, J1772_BAUD);

	if (j1772_fd == -1)
		goto exit;

	while(1) {
		char buf[96];
		int ret = read_port_no_request(j1772_fd, buf, 96, NULL, 2000);

		if (ret <= 0)
			continue;

		//syslog(LOG_INFO, "raw %d: %s \n", ret, buf);

		if (parce_j1772_responce(buf))
			syslog(LOG_ERR, "j1772 parcer failed\n");

		int changed;
		int state = (int)j1772_get_state(&changed);

		syslog(LOG_INFO, "door %d: w=%lu, st%d changed%d\n", is_door_open(), get_watt_counter(0), state, changed);

	}

exit:
	DPRINTF(LOG_INFO, "forad exit");
	//unlink(PID_FILE);
	exit(0);
	return 0;
}
