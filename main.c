#include <stdio.h>
#include "board.h"
#include "gpio.h"
#include "log.h"

int main(int argc, char *argv[])
{
	log_init(1);

	DPRINTF(LOG_ERR, "forad started");

	return 0;
}
