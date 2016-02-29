#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <net/if.h>
#include <arpa/inet.h>

#include "main.h"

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

void set_timezone(void)
{
	setenv("TZ", "MSK-3", 0);
}

void sync_time(time_t server_time)
{
	time_t now = time(NULL);

	struct timespec tp;
	tp.tv_sec = server_time;
	tp.tv_nsec = 0;

	if (clock_settime( CLOCK_REALTIME, &tp ))
		syslog(LOG_ERR, "Unable to set time: %s", strerror(errno));

	time_t delt;

	if (now > server_time)
		delt = now - server_time;
	else
		delt = server_time - now;

	//syslog(LOG_INFO,"%s: delt %ld", __func__, delt);

	if (delt < 5)
		return;

	if (system("hwclock --systohc")) //synchonize hw_clock
		syslog(LOG_ERR, "Unable to set hw time");

}

const char* get_ip4(const char* ifname)
{
	static char buf[INET_ADDRSTRLEN];

	if (!ifname)
		return NULL;

	int fd;
	struct ifreq ifr;

	fd = socket(AF_INET, SOCK_DGRAM, 0);

	ifr.ifr_addr.sa_family = AF_INET;

	strncpy(ifr.ifr_name, ifname, IFNAMSIZ-1);

	int ret = ioctl(fd, SIOCGIFADDR, &ifr);

	close(fd);

	if (ret)
		return NULL;

	struct sockaddr_in* ipaddr = (struct sockaddr_in*)&ifr.ifr_addr;
	struct in_addr *act = &(ipaddr->sin_addr);

	strncpy(buf, inet_ntoa(*act), INET_ADDRSTRLEN-1);

	buf[INET_ADDRSTRLEN-1] = 0;

	return buf;
}

const char* get_gateway_iface(void)
{
	static char gateway[IFNAMSIZ];

	FILE* fp = popen("route -n | grep '^0.0.0.0' | awk '{print $8}'", "r");
	char line[IFNAMSIZ];

	if (!fp)
		return NULL;

	int exists = 0;

	while(fgets(line, sizeof(line), fp) != NULL) {
		strncpy(gateway, line, IFNAMSIZ-1);
		gateway[IFNAMSIZ-1] = 0;

		char *pos = strchr(gateway, '\n');
		if (pos)
			*pos = 0;

		exists++;
		break;
	}

	pclose(fp);

	if (exists)
		return gateway;
	else
		return NULL;
}
