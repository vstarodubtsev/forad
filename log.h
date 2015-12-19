#ifndef LOG_H_
#define LOG_H_
#include <sys/syslog.h>

extern int log_init(int debug);
extern void log_err(int level, const char *fname, int lineno, const char *fmt, ...);
extern void log_close(void);

#define DPRINTF(level, fmt, arg...) do { log_err(level, __FILE__, __LINE__, fmt, ##arg); } while (0)

#endif //LOG_H_
