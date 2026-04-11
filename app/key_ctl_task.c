#include "imi_key_ctl.h"
#include "imi_log.h"
#include "led_ctl_task.h"
#include "task_mgr.h"

static void key_task_init(struct task *task_handler);
static void key_task_run_loop(struct task *task_handler);

task_t key_ctl_task = {.task_init = key_task_init, .task_run_loop = key_task_run_loop};

static unsigned char key_ctl_status = 0;
static unsigned int start_timestmap = 0;

static void key_task_init(struct task *task_handler) {
    task_handler->event_handler = NULL;
    task_handler->state = TASK_STATE_IDLE;
    start_timestmap = 0;
    imi_log_info("key task init");
}

static void key_task_run_loop(struct task *task_handler) {
    KEY_ID key_id;
    key_ctl_status = 0;
    if (key_pressed_flag(&key_id)) {
        task_handler->state = TASK_STATE_RUNNING;
        key_clear_pressed_flag(key_id);
        imi_log_info("pressed");
        task_push_event(TASK_ID_LED_CTL, LED_CTL_EVENT_EFFECT_ONLY, (void *)LED_CTL_EFFECT_BLUE_SLOW_FLASH_5_MIN, 1);
        task_handler->state = TASK_STATE_IDLE;
    }
}