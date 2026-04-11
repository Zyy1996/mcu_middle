#ifndef _LED_CTL_TASK_H_
#define _LED_CTL_TASK_H_

#define EVENT_LEN_NUM 3 // 事件个数

typedef enum {
    LED_CTL_EVENT_EFFECT_ONLY,
    LED_CTL_EVENT_MAX_LEN,
} LED_CTL_EVENT;

typedef enum {
    LED_CTL_EFFECT_BLUE_SLOW_FLASH_5_MIN, // 亮1s，灭1s，形成0.5次/s的删除频率，闪烁5分钟
    LED_CTL_EFFECT_BLUE_CONSTANT_LIGHT,   // 蓝色常亮
    LED_CTL_EFFECT_NONE,                  // 没有灯效
    LED_CTL_EFFECT_MAX_NUM = LED_CTL_EFFECT_NONE
} LED_CTL_EFFECT;

#endif