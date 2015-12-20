#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <termios.h>
#include <time.h>
#include <poll.h>
#include "serial.h"
#include "log.h"

int open_port(const char* portname, speed_t baudrate)
{
	int fd = open(portname, O_RDWR | O_NOCTTY | O_NDELAY);

	if(fd == -1) {
		DPRINTF(LOG_ERR, "open_port: Unable to open %s %s", portname,
				strerror(errno));
	} else {
		fcntl(fd, F_SETFL, 0);
	}

	configure_port(fd, baudrate);

	return(fd);
}


int configure_port(int fd, speed_t baudrate)
{
	struct termios port_settings;      // structure to store the port settings in

	cfsetispeed(&port_settings, baudrate);    // set baud rates
	cfsetospeed(&port_settings, baudrate);

	port_settings.c_cflag &= ~PARENB;    // set no parity, stop bits, data bits
	port_settings.c_cflag &= ~CSTOPB;
	port_settings.c_cflag &= ~CSIZE;
	port_settings.c_cflag |= CS8;

	cfmakeraw(&port_settings);
	tcsetattr(fd, TCSANOW, &port_settings);    // apply the settings to the port

	return 0;
}

int query_port_no_responce(int fd, const char * message)
{
	return write(fd, message, strlen(message));
}

int query_port(int fd, const char* request, char* responce, int size, int timeout)
{
	//TODO
	return 0;
}

int read_port_no_request(int fd, char* responce, int size, ssize_t* bytes_read, int timeout_ms)
{
    struct pollfd fds[1];
    fds[0].fd = fd;
    fds[0].events = POLLIN ;
    int pollrc=-1;

	//tcflush(fd, TCIFLUSH); //flush buffer

	pollrc = poll( fds, 1, timeout_ms);
	if (pollrc < 0)
	{
		DPRINTF(LOG_ERR, "poll %s\n", strerror(errno));
	}
	else if( pollrc > 0)
	{
		if( fds[0].revents & POLLIN )
		{
			ssize_t rc = read(fd, responce, size );

			if (bytes_read)
				*bytes_read = rc;

			if (rc > 0)
			{
				responce[size-1] = 0;
				//DPRINTF(LOG_INFO, "RX%d: %s", rc, responce);
			}

		}
	} else {
		DPRINTF(LOG_ERR, "poll timeout\n");
	}

	return pollrc;
}
