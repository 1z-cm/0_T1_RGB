#include "ir_remote.h"

#include <stdio.h>
#include <stdlib.h>

#include "tkl_gpio.h"
#include "tkl_output.h"
#include "tkl_thread.h"


uint64_t cal_get_time_us(void);
#define GET_US() (cal_get_time_us())

// static uint8_t ir_is_init = 0;
static volatile uint8_t ir_is_init = 0;
static ir_remote_cb_t ir_remote_cb = NULL;

// static uint32_t _ir_data = 0;
// static uint16_t _ir_repeat = 0;
// static uint32_t _ir_last_data = 0;
static volatile uint32_t _ir_data = 0;
static volatile uint16_t _ir_repeat = 0;
static volatile uint32_t _ir_last_data = 0;

#define IR_NEC_ENABLED_REPEAT   1

#define IR_NEC_STATE_IDLE       0
#define IR_NEC_STATE_PRE        1
#define IR_NEC_STATE_CMD        2
#define IR_NEC_STATE_REPEAT     3

#define IR_NEC_BIT_NUM          8
#define IR_NEC_TM_PRE_US        13500
#define IR_NEC_TM_PRE_MIN_US    12500
#define IR_NEC_TM_PRE_MAX_US    14500
#define IR_NEC_D1_TM_US         2250
#define IR_NEC_D0_TM_US         1120
#define IR_NEC_DATA_MIN_US      800
#define IR_NEC_DATA_MAX_US      2800
#define IR_NEC_DATA_TH_US       1680
#define IR_NEC_REP_TM1_US       20000
#define IR_NEC_REP_TM1_MIN_US   18000
#define IR_NEC_REP_TM1_MAX_US   160000
#define IR_NEC_REP_TM2_US       11250
#define IR_NEC_REP_TM2_MIN_US   10250
#define IR_NEC_REP_TM2_MAX_US   12300
#define IR_REMOTE_QUEUE_SIZE    8
#define IR_REMOTE_LOOP_SLEEP_MS 15

typedef struct {
    uint32_t data;
    uint16_t repeat;
} ir_remote_frame_t;

static uint64_t time_us_stamp = 0;
static uint64_t system_tick_count = 0;
static volatile uint8_t sg_ir_queue_head = 0;
static volatile uint8_t sg_ir_queue_tail = 0;
static ir_remote_frame_t sg_ir_queue[IR_REMOTE_QUEUE_SIZE];
static volatile uint32_t sg_irq_edge_cnt = 0;
static volatile uint32_t sg_frame_ok_cnt = 0;
static volatile uint32_t sg_frame_check_fail_cnt = 0;
static volatile uint32_t sg_frame_reset_cnt = 0;
static volatile uint32_t sg_queue_drop_cnt = 0;
static volatile uint32_t sg_repeat_frame_cnt = 0;

static void __loop(void *arg);
static void __queue_push(uint32_t data, uint16_t repeat);
static int __queue_pop(ir_remote_frame_t *frame);
static inline int __is_in_range(uint64_t value, uint32_t min, uint32_t max);


static int data_check(uint32_t data)
{
    uint16_t hdata = 0;
    uint16_t ldata = 0;

    hdata = ((data >> 24) & 0xff) ^ ((data >> 16) & 0xff);
    ldata = ((data >> 8) & 0xff) ^ (data & 0xff);
    
    //用户编码 不用验证反码 可能只是高8低8
    ldata = 0xff;

    if (hdata == 0xff && ldata == 0xff) {
        return 0;
    } else {
        return -1;
    }
}

static inline int ir_get_addr(uint32_t val)
{
    return (val & 0xFFFF);
}

static inline int ir_get_cmd(uint32_t val)
{
    return ((val & 0xFF0000) >> 16);
}

void system_tick_clear()
{
	system_tick_count = GET_US();
}

void ststem_tick_init()
{
	system_tick_count = GET_US();
}

uint64_t system_tick_get()
{
    return GET_US()-system_tick_count;
}

void system_tick_start()
{
	system_tick_count = GET_US();
}

static inline int __is_in_range(uint64_t value, uint32_t min, uint32_t max)
{
    return (value >= min && value <= max);
}

static void __queue_push(uint32_t data, uint16_t repeat)
{
    uint8_t head = sg_ir_queue_head;
    uint8_t next = (uint8_t)((head + 1) % IR_REMOTE_QUEUE_SIZE);

    if (next == sg_ir_queue_tail) {
        sg_queue_drop_cnt++;
        return;
    }

    sg_ir_queue[head].data = data;
    sg_ir_queue[head].repeat = repeat;
    sg_ir_queue_head = next;
}

static int __queue_pop(ir_remote_frame_t *frame)
{
    uint8_t tail = sg_ir_queue_tail;

    if (tail == sg_ir_queue_head) {
        return 0;
    }

    *frame = sg_ir_queue[tail];
    sg_ir_queue_tail = (uint8_t)((tail + 1) % IR_REMOTE_QUEUE_SIZE);

    return 1;
}

void sw_ir_interrupt_callback(void *pstnode)
{
    static int cnt = 0;
    static uint64_t t_h = 0;
    static uint32_t data = 0;
    static uint8_t rep_flg = 0;
    static int ir_state = IR_NEC_STATE_IDLE;

    t_h = system_tick_get();
    sg_irq_edge_cnt++;

    switch(ir_state){
        case IR_NEC_STATE_IDLE:
            if (__is_in_range(t_h, IR_NEC_TM_PRE_MIN_US, IR_NEC_TM_PRE_MAX_US)) {
                ir_state=IR_NEC_STATE_CMD;
                system_tick_clear();
            }
            else if (t_h < IR_NEC_TM_PRE_MIN_US) {

            }
            else{
                system_tick_clear();
            }
            break;

        case IR_NEC_STATE_CMD:
            if (__is_in_range(t_h, IR_NEC_DATA_MIN_US, IR_NEC_DATA_MAX_US)) {
                system_tick_clear();
                if (t_h > IR_NEC_DATA_TH_US) {
                    data = (data>>1)|( 0x1<<(IR_NEC_BIT_NUM*4-1) );
                } else {
                    data = (data>>1);
                }
                cnt++;
            } else if (t_h < IR_NEC_DATA_MIN_US) {

            } else {
                goto RESET_STATUS;
            }
            if(cnt==IR_NEC_BIT_NUM*4){
            	if(data_check(data) == 0){
            		rep_flg=0;
            		ir_state=IR_NEC_STATE_REPEAT;
                    _ir_repeat = 0;
                    _ir_data = data;
                    _ir_last_data = _ir_data;
                    sg_frame_ok_cnt++;
                    __queue_push(data, 0);
                    cnt = 0;
                    data = 0;
            	}else{
                    sg_frame_check_fail_cnt++;
                    goto RESET_STATUS;
                }
            }
            break;
        case IR_NEC_STATE_REPEAT:
            system_tick_clear();
            if(rep_flg==0){
                if (__is_in_range(t_h, IR_NEC_REP_TM1_MIN_US, IR_NEC_REP_TM1_MAX_US)) {
                    rep_flg=1;
                }else{
                    goto RESET_STATUS;
                }
            }else if(rep_flg==1){
                if (__is_in_range(t_h, IR_NEC_REP_TM2_MIN_US, IR_NEC_REP_TM2_MAX_US)) {
                    rep_flg=0;
                    _ir_repeat++;
                    sg_repeat_frame_cnt++;
#if IR_NEC_ENABLED_REPEAT
                    _ir_data = _ir_last_data;
                    __queue_push(_ir_last_data, _ir_repeat);
#endif
                } else if (t_h < IR_NEC_REP_TM2_MIN_US) {

                }else{
                    goto RESET_STATUS;
                }
            }else{
            }
            break;
        default: break;

RESET_STATUS:
        sg_frame_reset_cnt++;
        ir_state=IR_NEC_STATE_IDLE;
        cnt=0;
        data=0;
        rep_flg=0;
    }
}

void ir_remote_init(uint8_t gpio, ir_remote_cb_t callback){

    OPERATE_RET rt = OPRT_OK;

    ir_remote_cb = callback;
    system_tick_clear();

    TUYA_GPIO_IRQ_T gpio_irq_cfg = {
        .mode = TUYA_GPIO_IRQ_FALL,
        .cb = sw_ir_interrupt_callback,
        .arg = NULL,
    };
    rt = tkl_gpio_irq_init(gpio, &gpio_irq_cfg);
    if (OPRT_OK != rt) {
        tkl_log_output("gpio irq init err\r\n");
        return;
    }
    
    rt = tkl_gpio_irq_enable(gpio);
    if (OPRT_OK != rt) {
        tkl_log_output("enable gpio irq err\r\n");
    }

    ir_is_init = 1;

    static TKL_THREAD_HANDLE _handle;
    tkl_thread_create(&_handle, "irled_update", 4*1024, 2, __loop, NULL);
}

uint16_t ir_long_time = 3000;

void ir_remote_set_long_press_time(uint16_t time_ms){
    ir_long_time = time_ms;
}

static void __loop(void *arg){

    static uint16_t ir_long_repeat = 0;
    static uint16_t ir_tick = 0;
    static uint32_t press_tick = 0;

    static unsigned long data = 0;
    static unsigned long last_data = 0;
    static uint32_t debug_loop_cnt = 0;
    ir_remote_frame_t frame = {0};

    if(ir_is_init == 0){
        return;
    }

    while(1){
        while (__queue_pop(&frame)) {
            data = frame.data;
            _ir_data = 0;

            ir_tick = 1;

            if(press_tick > 0 && last_data != data){
				ir_tick = 13;
				goto exit;
			}

            last_data = data;

            if(frame.repeat == 0){
                press_tick = 1;
                ir_long_repeat = 0;
                if(ir_remote_cb != NULL){
                    ir_remote_cb(IR_REMOTE_PRESS_START, ir_get_addr(data), ir_get_cmd(data), 0);
                }
            }else if(frame.repeat >= 2){
                if(ir_remote_cb != NULL){
                    ir_remote_cb(IR_REMOTE_PRESS_REPEAT, ir_get_addr(data), ir_get_cmd(data), frame.repeat - 2);
                }

                if(ir_long_repeat == 0 && press_tick > (ir_long_time/20)){
					ir_long_repeat = frame.repeat;
					if(ir_remote_cb){
						ir_remote_cb(IR_REMOTE_PRESS_LONG_START, ir_get_addr(data), ir_get_cmd(data), 0);
					}
				}
            }
        }

        if(ir_tick >= 1){
            ir_tick++;
        }

        if(press_tick >= 1){
            press_tick++;
        }

exit:
        if(ir_tick > 7){
			if(ir_long_repeat){
				if(ir_remote_cb){
					ir_remote_cb(IR_REMOTE_PRESS_LONG_UP, ir_get_addr(last_data), ir_get_cmd(last_data), 0);
				}
			}else if(press_tick < (1000/20)){
				if(ir_remote_cb){
					ir_remote_cb(IR_REMOTE_PRESS_CLICK, ir_get_addr(last_data), ir_get_cmd(last_data), 0);
				}
			}

			if(press_tick > 0 && last_data != data){
				last_data = data;
				ir_tick = 1;
				press_tick = 1;
				ir_long_repeat = 0;
				if(ir_remote_cb){
					ir_remote_cb(IR_REMOTE_PRESS_START, ir_get_addr(data), ir_get_cmd(data), 0);
				}
			}else{
				ir_tick = 0;
				press_tick = 0;
				ir_long_repeat = 0;
			}
		}

        debug_loop_cnt++;
        if ((debug_loop_cnt % 200) == 0) {
            tkl_log_output("ir stats edge=%lu ok=%lu chk_fail=%lu reset=%lu repeat=%lu qdrop=%lu\r\n",
                           sg_irq_edge_cnt, sg_frame_ok_cnt, sg_frame_check_fail_cnt,
                           sg_frame_reset_cnt, sg_repeat_frame_cnt, sg_queue_drop_cnt);
        }

        tkl_system_sleep(IR_REMOTE_LOOP_SLEEP_MS);
    }
}
