#ifndef BOARD_H_
#define BOARD_H_
#include <termios.h>

//uarts
#define RFID_DEV	"/dev/ttySP4"
#define RFID_BAUD	B115200

#define DISP_DEV	"/dev/ttySP2"
#define DISP_BAUD	B9600

#define J1772_DEV	"/dev/ttySP0"
//#define J1772_DEV	"/dev/ttyUSB0"
#define J1772_BAUD	B38400

#define MODEM_DEV	"/dev/ttySP1"
#define MODEM_BAUD	B115200

//gpio outputs
//NUM = bank*32 + num
#define MODEM_POWER		71	//PINID_SSP0_DATA7	2.7
#define MODEM_PWRKEY	88	//PINID_SSP3_SCK	2.24

#ifdef DEVBOARD_SCHEMATIC
#define RED_LED			51	//PINID_LCD_D19		1.19
#define GREEN_LED		59	//PINID_LCD_CS		1.27
#define BLUE_LED		50	//PINID_LCD_D18		1.18
#define PHASE3_SW		53	//PINID_LCD_D21		1.21
#define PHASE1_SW		54	//PINID_LCD_D22		1.22
#define RCCB_TEST		52	//PINID_LCD_D20		1.20
#define RCCB_FRESET		55	//PINID_LCD_D23		1.23
#else //latest schematic
#define RED_LED			52	//PINID_LCD_D20		1.20
#define GREEN_LED		51	//PINID_LCD_D19		1.19
#define BLUE_LED		59	//PINID_LCD_CS		1.27
#define PHASE3_SW		54	//PINID_LCD_D22		1.22
#define PHASE1_SW		55	//PINID_LCD_D23		1.23
#define RCCB_TEST		50	//PINID_LCD_D18		1.18
#define RCCB_FRESET		53	//PINID_LCD_D21		1.21
#endif

#define DOOR_MOTOR		56	//PINID_LCD_D24		1.24
#define SOCKET_MOTOR1	48	//PINID_LCD_D16		1.16
#define SOCKET_MOTOR2	47	//PINID_LCD_D15		1.15

//gpio inputs
#define PHASE3_PIN		43	//PINID_LCD_D11		1.11
#define PHASE1_PIN		44	//PINID_LCD_D12		1.12
#define POWER_PIN		46	//PINID_LCD_D14		1.14
#define DOOR_PIN		45	//PINID_LCD_D13		1.13
#define SOCKET_PIN		49	//PINID_LCD_D17		1.17
#define RCCB_PIN		41	//PINID_LCD_D09		1.9

#endif //BOARD_H_
