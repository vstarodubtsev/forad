#ifndef UTILS_H_
#define UTILS_H_

#include <time.h>

#define UUUID_SIZE 45

//Version 4 (random)
extern const char *generate_uuid_v4(void);

extern void set_timezone(void);
extern void sync_time(time_t server_time);

static inline void strncpyt(char *dst, const char *src, size_t len)
{
	strncpy(dst, src, len);
	dst[len-1] = '\0';
}

#endif //UTILS_H_
