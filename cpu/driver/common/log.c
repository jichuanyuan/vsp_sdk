#include "osdep.h"
#include "log.h"

static LOG_LEVEL  level  = 0xffff;

void LogFormat(LOG_LEVEL l, const char* fmt, ...)
{
	va_list args;
	const char *lString  = NULL;

	switch (l & level) {
	case INFO:
		lString = "VSP INFO";
		break;
	case WARNING:
		lString = "VSP WARN";
		break;
	case ERROR:
		lString = "VSP ERROR";
		break;
	case DEBUG:
		lString = "VSP DEBUG";
		break;
	default:
		return;
	}

	gx_printf("[%s]: ", lString);
	va_start(args, fmt);
	gx_vprintf(fmt, args);
	va_end(args);
	return;
}

void LogSetLevel (LOG_LEVEL  l)
{
	level = l;
}
