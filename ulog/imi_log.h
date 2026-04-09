#ifndef _IMI_LOG_H_
#define _IMI_LOG_H_

#include "imi_base.h"
#include "ulog.h"

#define imi_log_info(fmt, ...)                                                                                         \
    ulog_message("%d:%3d|I|%s:%d" fmt "\r\n", sys_tick_ms / 1000, sys_tick_ms % 1000, __func__, __LINE__, ##__VA_ARGS__)
#define imi_log_debug(fmt, ...)                                                                                        \
    ulog_message("%d:%3d|D|%s:%d" fmt "\r\n", sys_tick_ms / 1000, sys_tick_ms % 1000, __func__, __LINE__, ##__VA_ARGS__)
#define imi_log_warn(fmt, ...)                                                                                         \
    ulog_message("%d:%3d|W|%s:%d" fmt "\r\n", sys_tick_ms / 1000, sys_tick_ms % 1000, __func__, __LINE__, ##__VA_ARGS__)
#define imi_log_error(fmt, ...)                                                                                        \
    ulog_message("%d:%3d|E|%s:%d" fmt "\r\n", sys_tick_ms / 1000, sys_tick_ms % 1000, __func__, __LINE__, ##__VA_ARGS__)
void imi_log_init();

#endif
