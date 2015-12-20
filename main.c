#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>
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

	pthread_t j1772_thread;
	int result = pthread_create(&j1772_thread, NULL, j1772_poll_thread, NULL);
	if (result != 0) {
		syslog(LOG_INFO, "Creating j1772 thread %s", strerror(errno));
		return EXIT_FAILURE;
	}

	while(1) {
		int changed = 0;
		int watt_changed = 0;
		int state = (int)j1772_get_state(&changed);
		unsigned long int watt = get_watt_counter(0, &watt_changed);

		if (changed || watt_changed)
			syslog(LOG_INFO, "door %d: w=%lu, st%d changed%d %d\n", is_door_open(), watt, state, changed, watt_changed);

		usleep(500000);
	}

exit:
	pthread_join(j1772_thread, NULL);

	DPRINTF(LOG_INFO, "forad exit");
	//unlink(PID_FILE);
	exit(0);
	return 0;
}
