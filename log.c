#define _GNU_SOURCE
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include <sys/syslog.h>

#include "log.h"



int log_init(int debug)
{
	int openlog_option = 0;

	openlog_option = LOG_CONS;
	//  openlog_option |= LOG_PID;      /* add pid in log */
	openlog_option |= LOG_PERROR;       /* also log on stderr */

	if (!debug)
		setlogmask(LOG_UPTO(LOG_NOTICE));

	openlog("forad", openlog_option, LOG_DAEMON);

	return 0;
}

void log_err(int level, const char *fname, int lineno, const char *fmt, ...)
{
	char * errbuf;
	va_list ap;

	va_start(ap, fmt);
	if (vasprintf(&errbuf, fmt, ap) == -1) {
		va_end(ap);
		return;
	}
	va_end(ap);

	syslog(level, "%s:%d: %s", fname, lineno, errbuf);

	free(errbuf);
}
