#ifndef GPIO_H_
#define GPIO_H_

#define GPIO_DIR_IN    0
#define GPIO_DIR_OUT   1

#define GPIO_LOW       0
#define GPIO_HIGH      1

extern int gpio_export(int pin);
extern int gpio_unexport(int pin);
extern int gpio_direction(int pin, int dir);
extern int gpio_read(int pin);
extern int gpio_write(int pin, int value);

extern inline void socket_motor_off(void);
extern inline int  socket_locked(void);
extern inline void socket_lock(void);
extern inline void socket_unlock(void);
extern inline int rccb_ok(void);

extern int check_gpio_defaults (void);

#endif
