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

#endif //J1772_H_
