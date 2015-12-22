#ifndef SERIAL_H_
#define SERIAL_H_
#include <termios.h>

extern int open_port(const char* portname, speed_t baudrate);
extern int close_port(int fd);
extern int configure_port(int fd, speed_t baudrate);
extern int read_port_no_request(int fd, char* responce, int size, ssize_t* bytes_read, int timeout_ms);
extern int query_port_no_responce(int fd, const char * message, int len);
extern int query_port(int fd, const char* req, int req_size, char* resp, int resp_size, ssize_t* bytes_read, int timeout_ms);

#endif //SERIAL_H_
