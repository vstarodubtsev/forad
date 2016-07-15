#ifndef RFID_H_
#define RFID_H_

#include <stdint.h>

typedef unsigned long long rfid_card_t;

extern int package_hexdump(const char * packet, int size);

extern enum error_codes_t get_rfid_error(void);
extern rfid_card_t get_latest_rfid(void);

extern int         rfid_id_to_str(rfid_card_t rfid_id, char* buf, int size);
extern rfid_card_t str_to_rfid_id(const char* buf);

extern int rfid_thread_create(void);
extern int rfid_thread_stop(void);
extern void* rfid_poll_thread(void *arg);

#endif //RFID_H_
