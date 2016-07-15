#ifndef DISPLAY_H_
#define DISPLAY_H_

#include "rfid.h"

#define BLANK_SYMBOL   0x3E
#define DISP_BUF_SIZE  40

extern char oled_start[DISP_BUF_SIZE];
extern char oled_end_close_door[DISP_BUF_SIZE];
extern char oled_close_door[DISP_BUF_SIZE];
extern char oled_rfid_ok_id[DISP_BUF_SIZE];
extern char oled_rfid_deny[DISP_BUF_SIZE];
extern char oled_connect_cable[DISP_BUF_SIZE];
extern char oled_disconnect_cable[DISP_BUF_SIZE];
extern char oled_charge_finished[DISP_BUF_SIZE];
extern char oled_watts_below10[DISP_BUF_SIZE];
extern char oled_watts_above10[DISP_BUF_SIZE];
extern char oled_date_time[DISP_BUF_SIZE];

extern char oled_open_door[DISP_BUF_SIZE];
extern char oled_no_3phase[DISP_BUF_SIZE];
extern char oled_no_1phase[DISP_BUF_SIZE];
extern char oled_no_power[DISP_BUF_SIZE];
extern char oled_3phase_not_blocked[DISP_BUF_SIZE];
extern char oled_error_j1772[DISP_BUF_SIZE];
extern char oled_error_rfid[DISP_BUF_SIZE];

extern char oled_cs_send[DISP_BUF_SIZE];
extern char oled_no_resp[DISP_BUF_SIZE];
extern char oled_blocked[DISP_BUF_SIZE];

extern int   display_set_buf(const char* buf, int actual_size);
extern int   display_set_msg_utf8(const char* buf);

extern int   display_thread_create(void);
extern int   display_thread_stop(void);
extern void* display_put_thread(void *arg);

extern int print_time(void);
extern void print_rfid_uid(rfid_card_t rfid_id, char* msgbuf);
extern void print_rfid_uid_s(const char* rfid_id, char* msgbuf);
extern int print_watts(void);


#endif //DISPLAY_H_
