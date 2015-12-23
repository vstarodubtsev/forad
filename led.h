#ifndef LED_H_
#define LED_H_

//states
enum leds_state_t {
	LEDS_OFF = 0,
	LEDS_RED,
	LEDS_GREEN,
	LEDS_BLUE,
	LEDS_RED_BLINK,
	LEDS_GREEN_BLINK,
	LEDS_BLUE_BLINK,
	LEDS_MAX
};

#define LEDS_BLINK_PERIODE_US   500000

extern int leds_thread_create(void);
extern int leds_thread_stop(void);

extern void leds_set_mode(enum leds_state_t state);
extern enum leds_state_t leds_get_mode(void);

#endif //LED_H_
