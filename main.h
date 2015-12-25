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


#define PID_FILE "/var/run/forad.pid"


//states
enum   main_state_t {
		st_hello = 0,
		st_selftest,
		st_wait_rfid,
		st_show_rfid,
		st_wait_door_open,
		st_wait_door_close,
		st_charge,
		st_wait_door_open_after_charge,
		st_wait_door_close_after_charge,
		st_charge_finish
};

extern void on_rfid_card(unsigned int rfid_id);

#endif //MAIN_H_
