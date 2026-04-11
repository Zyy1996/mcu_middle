#include "sleep_mgr_task.h"
#include "event.h"
#include "imi_log.h"
#include "imi_sys.h"
#include "task_mgr.h"

enum { TASK_SLEEP_MGR_STATUS_INIT, TASK_SLEEP_MGR_STATUS_CHECK_TIME, TASK_SLEEP_MGR_STATUS_WAIT_TIME };
static void sleep_mgr_task_init(struct task *task_handler);
static void sleep_mgr_task_run_loop(struct task *task_handler);

task_t sleep_mgr_task = {.task_init = sleep_mgr_task_init, .task_run_loop = sleep_mgr_task_run_loop};

static unsigned int start_timestamp = 0;
static unsigned char sleep_mgr_status = 0;

static void sleep_mgr_task_init(struct task *task_handler) {
    task_handler->state = TASK_STATE_IDLE;
    task_handler->event_handler = NULL;
    sleep_mgr_status = TASK_SLEEP_MGR_STATUS_INIT;
    imi_log_info("sleep_mgr task init");
};

static void sleep_mgr_task_run_loop(struct task *task_handler) {
    unsigned int curr_timestamp = 0;
    static unsigned char last_sleep_mgr_status = -1;
    if (last_sleep_mgr_status != sleep_mgr_status) {
        imi_log_debug("sleep mgr status:%d", sleep_mgr_status);
        last_sleep_mgr_status = sleep_mgr_status;
    }
    switch (sleep_mgr_status) {
    case TASK_SLEEP_MGR_STATUS_INIT:
        sleep_mgr_status = TASK_SLEEP_MGR_STATUS_CHECK_TIME;
        start_timestamp = task_get_tick_ms();
        break;
    case TASK_SLEEP_MGR_STATUS_CHECK_TIME: {
        curr_timestamp = task_get_tick_ms();
        unsigned int interval = curr_timestamp - start_timestamp;
        if (interval > CHECK_SLEEP_TIME) {
            if (task_all_idle()) {
                sleep_mgr_status = TASK_SLEEP_MGR_STATUS_WAIT_TIME;
            }
            start_timestamp = curr_timestamp;
        }
    }
    case TASK_SLEEP_MGR_STATUS_WAIT_TIME: {
        curr_timestamp = task_get_tick_ms();
        unsigned int interval = curr_timestamp - start_timestamp;
        if (interval > WAIT_SLEEP_TIME) {
            if (task_all_idle()) {
                sys_in_sleep();
            }
            sleep_mgr_status = TASK_SLEEP_MGR_STATUS_INIT;
        }
    } break;
        break;
    default:
        break;
    }
}
