#ifndef _TASK_MGR_H_
#define _TASK_MGR_H_

#include "event.h"
#include <stdio.h>

#ifdef LINUX_PLATFORM

/**
 * 日志打印使用该宏定义
 *
 */
#define imi_log_info(fmt, ...) printf("[%s:%d] [I] " fmt "\r\n", __FILE__, __LINE__, ##__VA_ARGS__)
#define imi_log_debug(fmt, ...) printf("[%s:%d] [D] " fmt "\r\n", __FILE__, __LINE__, ##__VA_ARGS__)
#define imi_log_warn(fmt, ...) printf("[%s:%d] [W] " fmt "\r\n", __FILE__, __LINE__, ##__VA_ARGS__)
#define imi_log_error(fmt, ...) printf("[%s:%d] [E] " fmt "\r\n", __FILE__, __LINE__, ##__VA_ARGS__)
#endif

typedef enum {
    TASK_ID_LED_CTL,
    TASK_ID_KEY_CTL,
    TASK_ID_UART_4G,
    TASK_ID_UART_T33,
    TASK_ID_UART_LOG,
    TASK_ID_CHARGING_MGR, // 电量计管理
    TASK_ID_POWER_MGR,    // 管理充电逻辑
    TASK_ID_SLEEP_MGR,    // 休眠管理，控制芯片进入休眠，退出休眠
    TASK_ID_MAX_NUM
} TASK_ID;

typedef enum {
    // TASK_STATE_INIT,
    TASK_STATE_IDLE,
    TASK_STATE_RUNNING
    // TASK_STATE_BLOCK,
} TASK_STATE;

typedef struct task {
    TASK_STATE state; // 运行状态
    // unsigned int block_start_timestamp;
    // unsigned int block_duration;
    event_handler_t *event_handler;
    void (*task_init)(struct task *task_handler);
    void (*task_run_loop)(struct task *task_handler);
} task_t;

extern task_t led_ctl_task;
extern task_t sleep_mgr_task;
extern task_t key_ctl_task;

unsigned int task_get_tick_ms();
int task_push_event(TASK_ID task_id, unsigned char event_id, void *data, int focus);
int task_all_idle();
void task_init();
int task_run_loop();

#endif