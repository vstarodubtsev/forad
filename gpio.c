#include "main.h"

#define BUFFER_MAX 3
#define DIRECTION_MAX 35

int gpio_export(int pin)
{
	char buffer[BUFFER_MAX];
	ssize_t bytes_written;
	int fd;

	fd = open("/sys/class/gpio/export", O_WRONLY);
	if (-1 == fd) {
		DPRINTF(LOG_ERR, "failed to open export for writing: %s\n", strerror(errno));
		return(-1);
	}

	bytes_written = snprintf(buffer, BUFFER_MAX, "%d", pin);
	if (1 != write(fd, buffer, bytes_written)) {
		DPRINTF(LOG_ERR,  "gpio_export failed to write: %s\n", strerror(errno));
		close(fd);
		return(-1);
	}
	close(fd);

	return(0);
}

int gpio_unexport(int pin)
{
	char buffer[BUFFER_MAX];
	ssize_t bytes_written;
	int fd;

	fd = open("/sys/class/gpio/unexport", O_WRONLY);
	if (-1 == fd) {
		DPRINTF(LOG_ERR, "failed to open unexport for writing!\n");
		return(-1);
	}

	bytes_written = snprintf(buffer, BUFFER_MAX, "%d", pin);
	if (1 != write(fd, buffer, bytes_written)) {
		DPRINTF(LOG_ERR, "gpio_unexport failed to write: %s\n", strerror(errno));
		close(fd);
		return(-1);
	}
	close(fd);
	return(0);
}

int gpio_direction(int pin, int dir)
{

	char path[DIRECTION_MAX];
	int fd;

	snprintf(path, DIRECTION_MAX, "/sys/class/gpio/gpio%d/direction", pin);
	fd = open(path, O_WRONLY);
	if (-1 == fd) {
		DPRINTF(LOG_ERR, "failed to open gpio direction for writing: %s\n", strerror(errno));
		return(-1);
	}

	if (-1 == write(fd, (GPIO_DIR_IN == dir) ? "in":"out", (GPIO_DIR_IN == dir) ? 2 : 3)) {
		DPRINTF(LOG_ERR, "gpio_direction failed: %s\n", strerror(errno));
		close(fd);
		return(-1);
	}

	close(fd);
	return(0);
}

int gpio_read(int pin)
{
#define VALUE_MAX 30
	char path[VALUE_MAX];
	char value_str[3];
	int fd;

	snprintf(path, VALUE_MAX, "/sys/class/gpio/gpio%d/value", pin);
	fd = open(path, O_RDONLY);
	if (-1 == fd) {
		DPRINTF(LOG_ERR, "failed to open gpio value for reading: %s\n", strerror(errno));
		return(-1);
	}

	if (-1 == read(fd, value_str, 3)) {
		DPRINTF(LOG_ERR, "gpio_read failed: %s\n", strerror(errno));
		close(fd);
		return(-1);
	}

	close(fd);

	return(atoi(value_str));
}

int gpio_write(int pin, int value)
{
	char path[VALUE_MAX];
	int fd;

	snprintf(path, VALUE_MAX, "/sys/class/gpio/gpio%d/value", pin);
	fd = open(path, O_WRONLY);
	if (-1 == fd) {
		DPRINTF(LOG_ERR, "failed to open gpio value for writing: %s\n", strerror(errno));
		return(-1);
	}

	if (1 != write(fd, (GPIO_LOW == value) ? "0" : "1", 1)) {
		DPRINTF(LOG_ERR, "gpio_write failed: %s\n", strerror(errno));
		close(fd);
		return(-1);
	}

	close(fd);
	return(0);
}


inline void socket_motor_off(void)
{
	gpio_write(SOCKET_MOTOR1, GPIO_HIGH);
	gpio_write(SOCKET_MOTOR2, GPIO_HIGH);
}

inline int socket_locked(void)
{
	return gpio_read(SOCKET_PIN);
}

inline void socket_lock(void)
{
	if (socket_locked())
		return;

	gpio_write(SOCKET_MOTOR1, GPIO_HIGH);
	gpio_write(SOCKET_MOTOR2, GPIO_LOW);

	usleep(100000);

	socket_motor_off();
}

inline void socket_unlock(void)
{
	if (!socket_locked())
		return;

	gpio_write(SOCKET_MOTOR1, GPIO_LOW);
	gpio_write(SOCKET_MOTOR2, GPIO_HIGH);

	usleep(100000);

	socket_motor_off();
}

inline int rccb_ok(void)
{
	return gpio_read(RCCB_PIN);
}

int check_gpio_defaults (void)
{
	gpio_write(PHASE3_SW, GPIO_LOW);
	gpio_write(PHASE1_SW, GPIO_LOW);
	gpio_write(RCCB_FRESET, GPIO_LOW);
	gpio_write(RCCB_TEST, GPIO_LOW);

	socket_motor_off();

	if (!socket_locked())
		socket_lock();

	return 0;
}
