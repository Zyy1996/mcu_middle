#include "imi_log.h"
#include <stdio.h>

void ulog_print(ulog_level_t severity, char *msg) { printf("%s", msg); }

void imi_log_init() {
    ulog_init();
    ulog_subscribe(ulog_print, ULOG_DEBUG_LEVEL);
}