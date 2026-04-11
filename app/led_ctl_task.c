#include "led_ctl_task.h"
#include "imi_led_ctl.h"
#include "imi_log.h"
#include "task_mgr.h"

enum { LED_ID_BLUE, LED_ID_GREEN };

typedef enum { LED_EFFECT_STATUS_END, LED_EFFECT_STATUS_RUNNIG } LED_EFFECT_STAUS;

typedef struct {
    unsigned int start_timestamp;
} led_effect_data_t;

typedef struct {
    void (*led_effect_start)(led_effect_data_t *data);
    LED_EFFECT_STAUS (*led_effect_run)(led_effect_data_t *data);
} led_effect_func_t;

static void led_ctl_task_init(struct task *task_handler);
static void led_ctl_task_run_loop(struct task *task_handler);

static led_effect_data_t led_effect_data = {0};
static unsigned short led_event_attr[LED_CTL_EVENT_MAX_LEN] = {[LED_CTL_EVENT_EFFECT_ONLY] = 0};

task_t led_ctl_task = {.task_init = led_ctl_task_init, .task_run_loop = led_ctl_task_run_loop};
static event_node_t events_list[EVENT_LEN_NUM] = {0};

static LED_EFFECT_STAUS curr_led_effect_status = LED_EFFECT_STATUS_END;
static LED_CTL_EFFECT curr_led_effect_chose = LED_CTL_EFFECT_NONE;

static void blue_slow_flash_start(led_effect_data_t *data);
static LED_EFFECT_STAUS blue_slow_flash_run(led_effect_data_t *data);

static led_effect_func_t led_effect_func[LED_CTL_EFFECT_MAX_NUM] = {
    [LED_CTL_EFFECT_BLUE_SLOW_FLASH_5_MIN] = {.led_effect_run = blue_slow_flash_run,
                                              .led_effect_start = blue_slow_flash_start},
    [LED_CTL_EFFECT_BLUE_CONSTANT_LIGHT] = {.led_effect_run = NULL, .led_effect_start = NULL},
};

static void blue_slow_flash_start(led_effect_data_t *data) {
    led_on(LED_ID_BLUE);
    led_off(LED_ID_GREEN);
    data->start_timestamp = task_get_tick_ms();
    imi_log_info("slow_flash start");
}

static LED_EFFECT_STAUS blue_slow_flash_run(led_effect_data_t *data) {
    unsigned int curr_timestamp = task_get_tick_ms();
    unsigned int duration = curr_timestamp - data->start_timestamp;
    duration = duration / 500;
    if (duration < 60 * 5) {
        if (duration % 2 == 0) {
            if (led_read(LED_ID_BLUE) == LED_OFF) {
                led_on(LED_ID_BLUE);
            }
        } else {
            if (led_read(LED_ID_BLUE) == LED_ON) {
                led_off(LED_ID_BLUE);
            }
        }
        return LED_EFFECT_STATUS_RUNNIG;
    } else {
        led_off(LED_ID_BLUE);
        imi_log_info("slow_flash end");
        return LED_EFFECT_STATUS_END;
    }
}

static event_handler_t led_event_handler = {0};

static void led_ctl_task_init(struct task *task_handler) {
    task_handler->state = TASK_STATE_IDLE;
    task_handler->event_handler = &led_event_handler;
    event_init(task_handler->event_handler, led_event_attr, LED_CTL_EVENT_MAX_LEN, events_list, EVENT_LEN_NUM);
    // task_handler->block_duration = 0;
    // task_handler->block_start_timestamp = 0;
    curr_led_effect_status = LED_EFFECT_STATUS_END;
    curr_led_effect_chose = LED_CTL_EFFECT_NONE;
    imi_log_info("led_ctl task init");
}

static void led_ctl_task_run_loop(struct task *task_handler) {
    event_info_t event_info;
    LED_CTL_EFFECT effect;
    int light_flag = 0;
    int is_start = 0;
    int ret = event_pop(task_handler->event_handler, &event_info);
    if (ret == 0) {
        imi_log_debug("get led event ret:%d", ret);
        if (event_info.event_id == LED_CTL_EVENT_EFFECT_ONLY) {
            effect = (LED_CTL_EFFECT)event_info.data;
            if (effect >= LED_CTL_EFFECT_BLUE_SLOW_FLASH_5_MIN && effect < LED_CTL_EFFECT_MAX_NUM) {
                curr_led_effect_chose = effect;
                light_flag = 1;
                is_start = 1;
                imi_log_info("led effect:%d start", effect);
            } else {
                imi_log_error("led effect:%d err", effect);
            }
        } else {
            task_handler->state = TASK_STATE_IDLE;
            curr_led_effect_status = LED_EFFECT_STATUS_END;
            curr_led_effect_chose = LED_CTL_EFFECT_NONE;
            imi_log_error("led event_id:%d not support", event_info.event_id);
        }
    } else {
        if (task_handler->state == TASK_STATE_IDLE) {
            light_flag = 0;
        } else {
            light_flag = 1;
        }
    }
    if (light_flag == 1) {
        switch (event_info.event_id) {
        case LED_CTL_EVENT_EFFECT_ONLY:
            if (is_start == 1) {
                led_effect_func[curr_led_effect_chose].led_effect_start(&led_effect_data);
            }
            if (led_effect_func[curr_led_effect_chose].led_effect_run != NULL) {
                curr_led_effect_status = led_effect_func[curr_led_effect_chose].led_effect_run(&led_effect_data);
                if (curr_led_effect_status == LED_EFFECT_STATUS_END) {
                    task_handler->state = TASK_STATE_IDLE;
                } else {
                    task_handler->state = TASK_STATE_RUNNING;
                }
            } else {
                task_handler->state = TASK_STATE_IDLE;
                curr_led_effect_status = LED_EFFECT_STATUS_END;
                curr_led_effect_chose = LED_CTL_EFFECT_NONE;
            }
            break;
        default:
            break;
        }
    }
}
