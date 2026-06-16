#ifndef __IR_REMOTE_H__
#define __IR_REMOTE_H__

#include <stdint.h>

typedef enum
{
    IR_REMOTE_PRESS_START = 0,
    IR_REMOTE_PRESS_CLICK,
    IR_REMOTE_PRESS_REPEAT,
    IR_REMOTE_PRESS_DOUBLE_CLICK,
    IR_REMOTE_PRESS_REPEAT_CLICK,
    IR_REMOTE_PRESS_LONG_START,
    IR_REMOTE_PRESS_LONG_UP,
    IR_REMOTE_PRESS_NONE,
} ir_remote_event_t;

typedef void (*ir_remote_cb_t)(ir_remote_event_t event, uint32_t remote_addr, uint16_t remote_code, uint16_t repeat);

void ir_remote_init(uint8_t gpio, ir_remote_cb_t callback);
// void ir_remote_set_long_press_time(uint8_t time);
void ir_remote_set_long_press_time(uint16_t time_ms);

#endif