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

#endif //MAIN_H_
