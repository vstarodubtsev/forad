#include "main.h"

static pthread_t leds_thread;
static int changed;
static enum leds_state_t leds_state;

void* leds_poll_thread(void *arg);

static inline int leds_set_off(void)
{
	int ret;
	ret  = gpio_write(RED_LED,   GPIO_LOW);
	ret += gpio_write(GREEN_LED, GPIO_LOW);
	ret += gpio_write(BLUE_LED,  GPIO_LOW);
	return ret;
}

static inline int leds_set_red(void)
{
	int ret;
	ret  = gpio_write(RED_LED,   GPIO_HIGH);
	ret += gpio_write(GREEN_LED, GPIO_LOW);
	ret += gpio_write(BLUE_LED,  GPIO_LOW);
	return ret;
}

static inline int leds_set_green(void)
{
	int ret;
	ret  = gpio_write(RED_LED,   GPIO_LOW);
	ret += gpio_write(GREEN_LED, GPIO_HIGH);
	ret += gpio_write(BLUE_LED,  GPIO_LOW);
	return ret;
}

static inline int leds_set_blue(void)
{
	int ret;
	ret  = gpio_write(RED_LED,   GPIO_LOW);
	ret += gpio_write(GREEN_LED, GPIO_LOW);
	ret += gpio_write(BLUE_LED,  GPIO_HIGH);
	return ret;
}

void leds_set_mode(enum leds_state_t state)
{
	if (leds_state != state) {
		changed = 1;
		leds_state = state;
	}
}

enum leds_state_t leds_get_mode(void)
{
	return leds_state;
}

int leds_thread_create(void)
{
	leds_state = LEDS_OFF;

	int result = pthread_create(&leds_thread, NULL, leds_poll_thread, NULL);
	if (result != 0) {
		syslog(LOG_INFO, "Creating j1772 thread %s", strerror(errno));
		return -1;
	}

	return 0;
}

int leds_thread_stop(void)
{
	leds_set_off();

	return pthread_join(leds_thread, NULL);
}


void* leds_poll_thread(void *arg)
{
	unsigned char cnt = 0;
	while(1) {
		usleep(LEDS_BLINK_PERIODE_US);

		switch (leds_state) {

		case LEDS_RED:
			leds_set_red();
			break;
		case LEDS_GREEN:
			leds_set_green();
			break;
		case LEDS_BLUE:
			leds_set_blue();
			break;
		case LEDS_RED_BLINK:
			if (cnt & 0x01)
				leds_set_red();
			else
				leds_set_off();

			break;
		case LEDS_GREEN_BLINK:
			if (cnt & 0x01)
				leds_set_green();
			else
				leds_set_off();

			break;
		case LEDS_BLUE_BLINK:
			if (cnt & 0x01)
				leds_set_blue();
			else
				leds_set_off();

			break;

		case LEDS_OFF:
		default:
			leds_set_off();
		}

		cnt++;

	}

	return NULL;
}
