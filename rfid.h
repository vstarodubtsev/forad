#ifndef RFID_H_
#define RFID_H_

extern int package_hexdump(const char * packet, int size);

extern enum error_codes_t get_rfid_error(void);
extern unsigned int get_latest_rfid(void);

extern int rfid_thread_create(void);
extern int rfid_thread_stop(void);
extern void* rfid_poll_thread(void *arg);


#endif //RFID_H_
