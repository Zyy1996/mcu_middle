#include "task_mgr.h"
#include "imi_log.h"
#include "imi_timer.h"
#include <stdint.h>
#include <stdio.h>
#ifdef LINUX_PLATFORM
#include <sys/time.h>
#endif

static task_t *task[TASK_ID_MAX_NUM] = {[TASK_ID_LED_CTL] = &led_ctl_task,     // &led_ctl_task,
                                        [TASK_ID_SLEEP_MGR] = &sleep_mgr_task, // &sleep_mgr_task,
                                        [TASK_ID_KEY_CTL] = &key_ctl_task,
                                        [TASK_ID_UART_4G] = NULL,
                                        [TASK_ID_UART_T33] = NULL,
                                        [TASK_ID_UART_LOG] = NULL,
                                        [TASK_ID_CHARGING_MGR] = NULL,
                                        [TASK_ID_POWER_MGR] = NULL};

static char *task_id_str[TASK_ID_MAX_NUM] = {
    [TASK_ID_LED_CTL] = "task_led",         [TASK_ID_KEY_CTL] = "task_key",
    [TASK_ID_UART_4G] = "task_uart_4g",     [TASK_ID_UART_T33] = "task_uart_t33",
    [TASK_ID_UART_LOG] = "task_uart_log",   [TASK_ID_CHARGING_MGR] = "task_charging_mgr",
    [TASK_ID_POWER_MGR] = "task_power_mgr", [TASK_ID_SLEEP_MGR] = "task_sleep_mgr"};

int task_push_event(TASK_ID task_id, unsigned char event_id, void *data, int focus) {
    if (task[task_id]->event_handler != NULL) {
        imi_log_debug("task:%s addr:%p add event:%d %d", task_id_str[task_id], task[task_id]->event_handler, event_id,
                      focus);
        int ret = event_push(task[task_id]->event_handler, event_id, data, focus);
        if (ret != 0) {
            imi_log_error("add event err");
            return -1;
        } else {
            return 0;
        }
    } else {
        return -1;
    }
}

void task_init() {
    for (int i = 0; i < TASK_ID_MAX_NUM; i++) {
        if (task[i] != NULL && task[i]->task_init != NULL) {
            task[i]->task_init(task[i]);
        }
    }
}

int task_run_loop() {
    for (int i = 0; i < TASK_ID_MAX_NUM; i++) {
        if (task[i] != NULL && task[i]->task_run_loop != NULL) {
            task[i]->task_run_loop(task[i]);
        }
    }
    return 0;
}

unsigned int task_get_tick_ms() {
#ifdef LINUX_PLATFORM
    struct timeval tv;
    gettimeofday(&tv, NULL);
    int64_t timestamp_ms = (int64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
    return (unsigned int)timestamp_ms;
#else
    return sys_tick_ms;
#endif
}

int task_all_idle() {
    for (int i = 0; i < TASK_ID_MAX_NUM; i++) {
        if (task[i] != NULL && task[i]->state != TASK_STATE_IDLE) {
            return 0;
        }
    }
    return 1;
}
