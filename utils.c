#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>
#include "utils.h"

//Version 4 (random)
const char *generate_uuid_v4(void)
{
	struct timeval time;
	gettimeofday(&time,NULL);

	srand(clock() + (time.tv_sec * 1000) + (time.tv_usec / 1000));

	static char uuid[UUUID_SIZE + 1];
	int t;
	const char *szTemp = "urn:uuid:xxxxxxxx-xxxx-4xxx-yxxx-xxxxxxxxxxxx";
	const char *szHex = "0123456789abcdef-";

	int nLen = strlen (szTemp);

	for (t = 0; t < nLen; t++)
	{
		int r = rand()%16;

		switch (szTemp[t])
		{
			case 'x':
				uuid[t] = szHex [r];
			break;

			case 'y':
				uuid[t] = szHex [(r & 0x03) | 0x08];
			break;

			default:
				uuid[t] = szTemp[t];
			break;
		}

	}

	uuid[UUUID_SIZE] = 0;

	return uuid;
}
