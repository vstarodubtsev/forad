#ifndef RFID_H_
#define RFID_H_

int package_hexdump(const char * packet, int size);


extern int rfid_thread_create(void);
extern int rfid_thread_stop(void);
extern void* rfid_poll_thread(void *arg);


#endif //RFID_H_
