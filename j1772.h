#ifndef J1772_H_
#define J1772_H_

//states
enum   j1772_state_t {  //              Hi  Low     Freq    Message
		j1772_st_Z = 0, //Forbidden     -12 -12     DC      0_door_open
		j1772_st_A,     //No connected  +12 N/A     DC      1_unpluged
		j1772_st_B,     //Ready         +9  -12     1kHz    2_ready
		j1772_st_C,     //Charge        +6  -12     1kHz    3_charge
		j1772_st_D,     //Charge+vent   +3  -12     1kHz    4_charge+vent
		j1772_st_E,     //Error         +0  N/A     N/A     5_error
		j1772_st_F      //Unk.Error     N/A -12     N/A     6_unknown error
};

#define J1772_WATT_FLAG        'W'
#define J1772_CHANGE_FLAG      'C'
#define J1772_PERIODIC_FLAG    'P'
#define J1772_START_FLAG       'S'

#define J1772_WAIT_DELAY_MS		2000

extern int parce_j1772_responce(char * responce);

extern enum j1772_state_t j1772_get_state(int *changed);

extern int is_door_open(void);
extern enum error_codes_t j1772_get_error(void);

extern int j1772_thread_create(void);
extern int j1772_thread_stop(void);
extern void* j1772_poll_thread(void *arg);


#define PULSES_PER_KWH    1600
#define PULSES_PER_10WH   16
extern void reset_watt_counter(void);
extern unsigned long int get_watt_counter(unsigned long int offset, int* changed);
extern int get_wh(void);

#endif //J1772_H_
