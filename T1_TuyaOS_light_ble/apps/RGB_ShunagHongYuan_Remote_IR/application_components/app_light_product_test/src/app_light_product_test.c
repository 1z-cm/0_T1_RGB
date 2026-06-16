/**
 * @file app_light_product_test.c
 * @author www.tuya.com
 * @brief app_light_product_test module is used to process light products test
 * @version 0.1
 * @date 2023-02-14
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#include "tuya_app_config.h"
#include "ty_sys.h"

#if defined(ENABLE_LIGHT_PRODUCT_TEST) && (ENABLE_LIGHT_PRODUCT_TEST) 

#include "tdu_light_types.h"

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER) 
#include "tdl_dimmer_manage.h"
#endif

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS) 
#include "tdl_pixel_color_manage.h"
#endif

#if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
#include "tkl_gpio.h"
#endif

#include "tbs_color_calc.h"
#include "tbs_light_color_converter.h"

#include "app_light_product_test_private.h"
/***********************************************************
*********************** macro define ***********************
***********************************************************/
#define LIGHT_NIGHT_BIT                        0x20

#define LIGHT_COLOR_WAYS_NUM_MAX               6 //  r/g/b/c/w/n //5   //  r/g/b/c/w
#define LIGHT_COLOR_MAX_WAY                    LIGHT_NIGHT_BIT//LIGHT_W_BIT
#define LIGHT_COLOR_MIN_WAY                    LIGHT_R_BIT
#define LIGHT_COLOR_MAX_MASK                   (LIGHT_DRV_COLOR_CH_RGBCW | LIGHT_NIGHT_BIT)
#define GET_COLOR_NEXT_WAY(way)               (((way) & LIGHT_COLOR_MAX_WAY) ? LIGHT_COLOR_MIN_WAY : ((way)<<1))

//timer base interval ms
#define PROD_TEST_TIME_INTERVAL                10
#define IR_RESP_ONE_WAY_TIME             500
#define IR_RESP_CNT                         3
#define LIGHT_COLOR_OFF                         0

// weak signal
#define WEAK_BREATH_HALF_PERIOD                1500
#define WEAK_BLINK_HALF_PERIOD                 250
#define WEAK_BLINK_CNT                         2

// unauthorized
#define UNAUTHOR_BLINK_HALF_PERIOD             3000

//cycle breath
#define PROD_CYCLE_BREATH_HALF_PERIOD          1000 

//response external trigger 
#define PROD_TEST_RESP_TRIGGER_TIME            3000u
/***********************************************************
********************** typedef define **********************
***********************************************************/
typedef UCHAR_T RESP_TRIG_COLOR_TP_E;
#define RESP_TRIG_COLOR_YELLOW              (LIGHT_R_BIT|LIGHT_G_BIT)
#define RESP_TRIG_COLOR_CYAN                (LIGHT_G_BIT|LIGHT_B_BIT)
#define RESP_TRIG_COLOR_PURPLE              (LIGHT_R_BIT|LIGHT_B_BIT)
#define RESP_TRIG_COLOR_RGB                 (LIGHT_R_BIT|LIGHT_G_BIT|LIGHT_B_BIT)

typedef UCHAR_T WEAK_SIGNAL_STATUS_E;
#define WS_IDLE_STATE                  0x00     
#define WS_BREATH_UP                   0x01
#define WS_BREATH_DOWN                 0x02
#define WS_BLINK_ON                    0x03
#define WS_BLINK_OFF                   0x04

typedef struct {
    USHORT_T                 max;
    USHORT_T                 min;
    USHORT_T                 step;   
}LIG_BREATH_PAR_T;

typedef struct {
    BOOL_T                   state;
    USHORT_T                 count;
}LIG_UNAUTHOR_T;

typedef struct {
    WEAK_SIGNAL_STATUS_E     state;
    UCHAR_T                  way;   
    USHORT_T                 val;
    USHORT_T                 count;
    USHORT_T                 blink_cnt;
    LIG_BREATH_PAR_T         breath;
}LIG_WEAK_SIGNAL_T;

typedef struct {
    UCHAR_T                  is_init;
    UCHAR_T                  is_up;
    UCHAR_T                  way;   
    USHORT_T                 val;
    USHORT_T                 count;
    LIG_BREATH_PAR_T         breath;
}LIG_CYCLE_BREATH_T;

typedef struct {
    LIG_PROD_TEST_STATUS_E   state;
    BOOL_T                   is_resp_trig;
    UCHAR_T                  resp_way;
}LIG_PRODUCT_TEST_T; 

#if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
typedef struct {
    BOOL_T   enable;
    UCHAR_T  pin;
    BOOL_T   active_lv;
}APP_NIGHT_TEST_T;
#endif

/***********************************************************
********************** variable define *********************
***********************************************************/
STATIC LIG_PRODUCT_TEST_T  sg_prod_test = {0};
#if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
STATIC APP_NIGHT_TEST_T  sg_night_test = {
    .enable    = ENABLE_LIGHT_NIGHT,
    .pin       = LIGHT_NIGHT_PIN,
    .active_lv = LIGHT_NIGHT_PIN_LEVEL
};
#endif

#if defined (ENABLE_COLOR_TEMPER_MIX) && (ENABLE_COLOR_TEMPER_MIX)
LIGHT_MIX_TYPE_E sg_mix_tp = LIGHT_MIX_TP_NONE;
#endif

STATIC TIMER_ID sg_unauthorized_timer = NULL;
STATIC TIMER_ID sg_weak_signal_timer  = NULL;
STATIC TIMER_ID sg_cycle_breath_timer = NULL;
STATIC TIMER_ID sg_resp_trigger_timer = NULL;
STATIC TIMER_ID sg_ir_trigger_timer   = NULL;

/***********************************************************
********************** function define *********************
***********************************************************/

STATIC OPERATE_RET __app_light_set_rgbcw(LIGHT_RGBCW_T *p_rgbcw)
{
    OPERATE_RET rt = OPRT_OK;

    if(NULL == p_rgbcw) {
        return OPRT_INVALID_PARM;
    }

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER) 
    TDL_DIMMER_HANDLE dimmer_handle = NULL;

    TUYA_CALL_ERR_RETURN(tdl_dimmer_find(LIGHT_DEV_NAME, &dimmer_handle));
    TUYA_CALL_ERR_RETURN(tdl_dimmer_output(dimmer_handle, p_rgbcw));
#endif

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS) 
    PIXEL_HANDLE_T pixel_handle = NULL;

    TUYA_CALL_ERR_RETURN(tdl_pixel_dev_find(LIGHT_DEV_NAME, &pixel_handle));
    TUYA_CALL_ERR_RETURN(tdl_pixel_set_single_color_all(pixel_handle, p_rgbcw));
    TUYA_CALL_ERR_RETURN(tdl_pixel_set_single_white_all(pixel_handle, p_rgbcw));
    TUYA_CALL_ERR_RETURN(tdl_pixel_dev_refresh(pixel_handle));
#endif

    return OPRT_OK;
}

// 顺序: off->r->g->b->c->w->r... 
// 如果仅一个通道 则 on -> off
STATIC UCHAR_T __get_device_next_color_way(UCHAR_T curr_way)
{
    UINT_T i = 0;
    UCHAR_T nxt_way = 0;
    LIGHT_DRV_COLOR_CH_E drv_color_ways = LIGHT_DRV_COLOR_CH_RGB;

    drv_color_ways = app_get_drv_color_ways();
    #if defined (ENABLE_COLOR_TEMPER_MIX) && (ENABLE_COLOR_TEMPER_MIX)
        if(LIGHT_MIX_TP_4MIX5 == sg_mix_tp){
            drv_color_ways &= ~LIGHT_W_BIT;
        }else if(LIGHT_MIX_TP_3MIX5 == sg_mix_tp || LIGHT_MIX_TP_3MIX4 == sg_mix_tp){
            drv_color_ways &= ~LIGHT_W_BIT;
            drv_color_ways &= ~LIGHT_C_BIT;
        }
    #endif


#if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
    if(sg_night_test.enable) {
        drv_color_ways |= LIGHT_NIGHT_BIT; //产测增加夜灯通道
    }
#endif
    if (0 == (curr_way & LIGHT_COLOR_MAX_MASK)) {
        nxt_way = LIGHT_R_BIT;
    }else {
        nxt_way = GET_COLOR_NEXT_WAY(curr_way);
    }

    for(i=0; i<LIGHT_COLOR_WAYS_NUM_MAX; i++) {
        if(drv_color_ways & nxt_way) {
            return (curr_way == nxt_way) ? 0 : nxt_way; //如果只有一路 on->off
        }

        nxt_way = GET_COLOR_NEXT_WAY(nxt_way);
    }

    return 0;
}

STATIC UCHAR_T __get_next_color_way_breath_param(UCHAR_T curr_way, USHORT_T half_period, LIG_BREATH_PAR_T *p_breath)
{    
    UCHAR_T nxt_way = 0;
    USHORT_T bright_max = 0, bright_min = 0;

    nxt_way = __get_device_next_color_way(curr_way);
    if(0 == nxt_way) {
        nxt_way = curr_way; 
    }

    if(p_breath) {
        if(nxt_way & (LIGHT_C_BIT|LIGHT_W_BIT)) {
            tbs_light_get_white_bright_limit(LIGHT_DEV_NAME, &bright_max, &bright_min);
        }else {
            tbs_light_get_color_bright_limit(LIGHT_DEV_NAME, &bright_max, &bright_min);
        }

        p_breath->max  = bright_max;
        p_breath->min  = bright_min;
        p_breath->step = (bright_max - bright_min)/(half_period/PROD_TEST_TIME_INTERVAL);
    }

    return nxt_way;
}

STATIC UCHAR_T __get_resp_trig_next_color_way_val(UCHAR_T curr_way, OUT USHORT_T *p_val)
{
    LIGHT_DRV_COLOR_CH_E drv_color_ways = LIGHT_DRV_COLOR_CH_RGB;
    UCHAR_T nxt_way = 0;

    if(NULL == p_val) {
        return 0;
    }

    drv_color_ways = app_get_drv_color_ways();
    #if defined (ENABLE_COLOR_TEMPER_MIX) && (ENABLE_COLOR_TEMPER_MIX)
        if(LIGHT_MIX_TP_4MIX5 == sg_mix_tp){
            drv_color_ways &= ~LIGHT_W_BIT;
        }else if(LIGHT_MIX_TP_3MIX5 == sg_mix_tp || LIGHT_MIX_TP_3MIX4 == sg_mix_tp){
            drv_color_ways &= ~LIGHT_W_BIT;
            drv_color_ways &= ~LIGHT_C_BIT;
        }
    #endif

    if(0 == (drv_color_ways & (LIGHT_R_BIT|LIGHT_G_BIT|LIGHT_B_BIT))) {
        nxt_way = drv_color_ways;      //如果设备没有彩光分量，则没有颜色循环
        tbs_light_get_white_bright_limit(LIGHT_DEV_NAME, p_val, NULL);
        return nxt_way;   
    }

    switch(curr_way) {
        case RESP_TRIG_COLOR_YELLOW:
            nxt_way = RESP_TRIG_COLOR_CYAN;
        break;
        case RESP_TRIG_COLOR_CYAN:
            nxt_way = RESP_TRIG_COLOR_PURPLE;
        break;
        case RESP_TRIG_COLOR_PURPLE:
            nxt_way = RESP_TRIG_COLOR_RGB;
        break;
        case RESP_TRIG_COLOR_RGB:
            nxt_way = RESP_TRIG_COLOR_YELLOW;
        break;
        default:
            nxt_way = RESP_TRIG_COLOR_YELLOW;
        break;
    }
    
    tbs_light_get_color_bright_limit(LIGHT_DEV_NAME, p_val, NULL);

    return nxt_way;
}

STATIC UCHAR_T __get_ir_trig_next_color_way_val(UCHAR_T curr_way)
{
    LIGHT_DRV_COLOR_CH_E drv_color_ways = LIGHT_R_BIT;
    UCHAR_T nxt_way = 0;

    drv_color_ways = app_get_drv_color_ways();
    #if defined (ENABLE_COLOR_TEMPER_MIX) && (ENABLE_COLOR_TEMPER_MIX)
        if(LIGHT_MIX_TP_4MIX5 == sg_mix_tp){
            drv_color_ways &= ~LIGHT_W_BIT;
        }else if(LIGHT_MIX_TP_3MIX5 == sg_mix_tp || LIGHT_MIX_TP_3MIX4 == sg_mix_tp){
            drv_color_ways &= ~LIGHT_W_BIT;
            drv_color_ways &= ~LIGHT_C_BIT;
        }
    #endif
    //单色灯 （C） 	C → off → C
    //双色灯（CW）	C → W → off → C
    //三色灯（RGB）	R → G → B → off → R 
    //四色灯（RGBC）	R → G → B → C → off → R
    //五色灯（RGBCW）	R → G → B → C → W → off → R
    switch(curr_way) {
        case LIGHT_R_BIT:
            nxt_way = LIGHT_G_BIT;
        break;
        case LIGHT_G_BIT:
            nxt_way = LIGHT_B_BIT;
        break;
        case LIGHT_B_BIT:
            if(drv_color_ways & LIGHT_C_BIT){
                nxt_way = LIGHT_C_BIT;
            }else {
                nxt_way = LIGHT_COLOR_OFF;
            }
        break;
        case LIGHT_C_BIT:
            if(drv_color_ways & LIGHT_W_BIT){
                nxt_way = LIGHT_W_BIT;
            }else{
                nxt_way = LIGHT_COLOR_OFF;
            }
        break;
        case LIGHT_W_BIT:
            nxt_way = LIGHT_COLOR_OFF;
        break;
        case LIGHT_COLOR_OFF:
            if(drv_color_ways & LIGHT_R_BIT)
            {
                nxt_way = LIGHT_R_BIT;
            }else if(drv_color_ways & LIGHT_C_BIT){
                nxt_way = LIGHT_C_BIT;
            }
        break;
    }

    return nxt_way;
}

STATIC VOID_T __unauthor_timer_cb(TIMER_ID timer_id, VOID_T *p_timer_arg)
{
    UCHAR_T way  = 0;
    USHORT_T color_val = 0;
    STATIC LIG_UNAUTHOR_T s_unauthor = {.state = TRUE};

    if (TRUE == s_unauthor.state) {
        way = app_get_next_color_way_val(0, NULL, &color_val);
        app_prod_test_set_color(way, color_val);
    } else {
        app_prod_test_set_color(0, 0);
    }

    s_unauthor.count++;
    if ((s_unauthor.count * PROD_TEST_TIME_INTERVAL) >= UNAUTHOR_BLINK_HALF_PERIOD) {
        s_unauthor.count = 0;
        s_unauthor.state = !s_unauthor.state;
    }

    return;
}

STATIC VOID_T __weak_signal_time_cb(TIMER_ID timer_id, VOID_T *p_timer_arg)
{
    STATIC LIG_WEAK_SIGNAL_T s_weak_signal = {.state = WS_IDLE_STATE};

    switch (s_weak_signal.state) {
    case WS_IDLE_STATE:
        s_weak_signal.way = __get_next_color_way_breath_param(LIGHT_B_BIT, WEAK_BREATH_HALF_PERIOD,\
                                                                           &s_weak_signal.breath);
        #if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
        if(s_weak_signal.way & LIGHT_NIGHT_BIT) {
            s_weak_signal.way = __get_next_color_way_breath_param(LIGHT_NIGHT_BIT, WEAK_BREATH_HALF_PERIOD,\
                                                                                   &s_weak_signal.breath);
        }
        #endif
        s_weak_signal.val   = s_weak_signal.breath.min;
        s_weak_signal.state = WS_BREATH_UP;
    break;
    case WS_BREATH_UP:
        app_prod_test_set_color(s_weak_signal.way, s_weak_signal.val); 

        s_weak_signal.val += s_weak_signal.breath.step;
        if (s_weak_signal.val >= s_weak_signal.breath.max) {
            s_weak_signal.val = s_weak_signal.breath.max;
            s_weak_signal.state = WS_BREATH_DOWN;
        }
        break;
    case WS_BREATH_DOWN:
        app_prod_test_set_color(s_weak_signal.way, s_weak_signal.val); 

        s_weak_signal.val -= s_weak_signal.breath.step;
        if (s_weak_signal.val <= s_weak_signal.breath.min) {
            s_weak_signal.val = s_weak_signal.breath.max;
            s_weak_signal.state = WS_BLINK_ON;
        }
        break;
    case WS_BLINK_ON: 
        s_weak_signal.count++;
        app_prod_test_set_color(s_weak_signal.way, s_weak_signal.val); 

        if ((s_weak_signal.count * PROD_TEST_TIME_INTERVAL) >= WEAK_BLINK_HALF_PERIOD) {
            s_weak_signal.count = 0;
            s_weak_signal.val = 0;
            s_weak_signal.state = WS_BLINK_OFF;
        }
        break;
    case WS_BLINK_OFF:
        s_weak_signal.count++;
        app_prod_test_set_color(s_weak_signal.way, s_weak_signal.val); 

        if ((s_weak_signal.count * PROD_TEST_TIME_INTERVAL) >= WEAK_BLINK_HALF_PERIOD) {
            s_weak_signal.count = 0;
            s_weak_signal.blink_cnt++;

            s_weak_signal.state = (s_weak_signal.blink_cnt < WEAK_BLINK_CNT) ? WS_BLINK_ON: WS_BREATH_UP;
            s_weak_signal.val = (s_weak_signal.state == WS_BLINK_ON) ? s_weak_signal.breath.max : s_weak_signal.breath.min;
            s_weak_signal.blink_cnt = s_weak_signal.blink_cnt % WEAK_BLINK_CNT;
        }
        break;
    default:
        break;
    }
}

STATIC VOID_T __cycle_breath_time_cb(TIMER_ID timer_id, VOID_T *p_timer_arg)
{
    STATIC LIG_CYCLE_BREATH_T s_cycle_breath = {.is_init = 0};

    if(TRUE == app_is_response_ext_trigger()){
        return;
    }

    if(0 == s_cycle_breath.is_init) {
        s_cycle_breath.way = __get_next_color_way_breath_param(0, PROD_CYCLE_BREATH_HALF_PERIOD,\
                                                              &s_cycle_breath.breath);
        s_cycle_breath.val = s_cycle_breath.breath.min;  
        s_cycle_breath.is_up = 1;
        s_cycle_breath.is_init = 1;     
    }

    app_prod_test_set_color(s_cycle_breath.way, s_cycle_breath.val);

    if(1 == s_cycle_breath.is_up) {
        s_cycle_breath.val += s_cycle_breath.breath.step;
        if( s_cycle_breath.val >= s_cycle_breath.breath.max) {
            s_cycle_breath.is_up = 0;
            s_cycle_breath.val = s_cycle_breath.breath.max;
        }
    }else {
        s_cycle_breath.val -= s_cycle_breath.breath.step;
        if(s_cycle_breath.val <= s_cycle_breath.breath.min) {
            s_cycle_breath.is_up = 1;

            //get next color way
            s_cycle_breath.way = __get_next_color_way_breath_param(s_cycle_breath.way,\
                                                                   PROD_CYCLE_BREATH_HALF_PERIOD,\
                                                                   &s_cycle_breath.breath);
            s_cycle_breath.val = s_cycle_breath.breath.min;
        }
    }

    return;
}

STATIC VOID_T __finish_respone_trigger_proc(VOID_T)
{
    sg_prod_test.is_resp_trig = FALSE;
    sg_prod_test.resp_way = 0;

    //recover show
    if(PROD_TEST_CLASSIC_END == sg_prod_test.state) {
        app_light_complete_classic_test();
    }
    return;
}

STATIC VOID_T __finish_respone_trigger_time_cb(TIMER_ID timer_id, VOID_T *p_timer_arg)
{
    tal_sw_timer_stop(timer_id);
    __finish_respone_trigger_proc();

    return;
}

/**
 * @brief   获取驱动支持的颜色通道
 *
 * @param   none
 *
 * @return LIGHT_DRV_COLOR_CH_E
 */
LIGHT_DRV_COLOR_CH_E app_get_drv_color_ways(VOID_T)
{
    LIGHT_DRV_COLOR_CH_E ch = 0, color_ch = 0;

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
    TDL_DIMMER_HANDLE dimmer = NULL;

    tdl_dimmer_find(LIGHT_DEV_NAME, &dimmer);
    tdl_dimmer_config(dimmer, DIMMER_CMD_GET_DRV_COLOR_CH, &color_ch);
    ch |= color_ch;
#endif 

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
    PIXEL_HANDLE_T g_pixel_handle = NULL;
    tdl_pixel_dev_find(LIGHT_DEV_NAME, &g_pixel_handle);
    tdl_pixel_dev_config(g_pixel_handle, PIXEL_DEV_CMD_GET_DRV_COLOR_CH, &color_ch);
    ch |= color_ch;
#endif

    return ch;
}

/**
 * @brief        设置显示的颜色
 *
 * @param[in] :   颜色通道
 * @param[in] :   颜色数值
 *
 * @return none
 */
VOID_T app_prod_test_set_color(UCHAR_T color_way, USHORT_T val)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_RGBCW_T rgbcw = {0,0,0,0,0};
    LIGHT_CTRL_HANDLE color_hdl = NULL;
    USHORT_T bright = 0;
    USHORT_T temper = 0;

    if(color_way & LIGHT_R_BIT) {
        rgbcw.red = val;
    }

    if(color_way & LIGHT_G_BIT) {
        rgbcw.green = val;
    }

    if(color_way & LIGHT_B_BIT) {
        rgbcw.blue = val;
    }

    if(color_way & LIGHT_C_BIT) {
        bright = val;
        temper = LIGHT_COLOR_RESOLUTION;
    }

    if(color_way & LIGHT_W_BIT) {
        bright = val;
        temper = 0;
    }

    if((color_way & LIGHT_W_BIT) && (color_way & LIGHT_C_BIT))
    {
        bright = val;
        temper = LIGHT_COLOR_RESOLUTION/2;//两路灯产测结束后，最终两路灯均已最低亮度显示 
    }

#if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
    if(sg_night_test.enable){
        if(color_way & LIGHT_NIGHT_BIT) {
            tkl_gpio_write(sg_night_test.pin, sg_night_test.active_lv);
        }else{
            tkl_gpio_write(sg_night_test.pin, !sg_night_test.active_lv);
        }
    }
#endif

    //不管几路都gamma和功率限制
    COLOR_HSV_T hsv = {0,0,0};
    TUYA_CALL_ERR_LOG(tbs_light_color_converter_find(LIGHT_DEV_NAME, &color_hdl));
    tbs_rgb_to_hsv(rgbcw.red, rgbcw.green, rgbcw.blue, &hsv.hue, &hsv.sat, &hsv.val);
    TUYA_CALL_ERR_LOG(tbs_light_hsv_convert_rgbcw(color_hdl, &hsv, &rgbcw));
    TUYA_CALL_ERR_LOG(tbs_light_bt_convert_rgbcw(color_hdl, bright, temper, &rgbcw));

    #if defined (ENABLE_COLOR_TEMPER_MIX) && (ENABLE_COLOR_TEMPER_MIX)
    if(LIGHT_MIX_TP_4MIX5 == sg_mix_tp){
        rgbcw.warm = rgbcw.cold;
    }
    #endif
    //TAL_PR_NOTICE("rgbcw.red %d, rgbcw.green %d, rgbcw.blue %d,rgbcw.warm %d rgbcw.cold %d",rgbcw.red, rgbcw.green, rgbcw.blue,rgbcw.warm,rgbcw.cold);
    TUYA_CALL_ERR_LOG(__app_light_set_rgbcw(&rgbcw));

    return;
}

/**
 * @brief       获取下一个通道的颜色最值
 *              通道顺序: off->r->g->b->c->w->r... 
 *              如果仅一个通道 则 on -> off
 *
 * @param[in] :  curr_way         当前颜色通道 (0 表示未初始化，下个通道则为起始通道) 
 * @param[out] : p_max            颜色最大值
 * @param[out] : p_min            颜色最小值
 *
 * @return  下一个颜色通道
 */
UCHAR_T app_get_next_color_way_val(UCHAR_T curr_way, OUT USHORT_T *p_max, OUT USHORT_T *p_min)
{
    UCHAR_T nxt_way = 0;

    nxt_way = __get_device_next_color_way(curr_way);
    if(0 == nxt_way) {
        return nxt_way;
    }

    if(p_max) {
        *p_max = LIGHT_COLOR_RESOLUTION;
    }

    if(p_min) {
        *p_min = VAL_BRIGHT_PCT_MIN * LIGHT_COLOR_RESOLUTION;
    }

    return nxt_way;
}

/**
 * @brief           设置成品产测状态
 *
 * @param   none
 *
 * @return LIG_PROD_TEST_STATUS_E   成品产测状态
 */
VOID_T app_light_set_product_test_state(LIG_PROD_TEST_STATUS_E state)
{
    sg_prod_test.state = state;
}

/**
 * @brief      获取成品产测状态
 *
 * @param   none
 *
 * @return LIG_PROD_TEST_STATUS_E   成品产测状态
 */
LIG_PROD_TEST_STATUS_E app_light_get_prod_test_state(VOID_T)
{
    return sg_prod_test.state;
}

/**
 * @brief   前是否处于响应外部触发阶段
 *
 * @param   none
 *
 * @return  TRUE: 正响应外部触发   FALSE: 不处于响应外部触发
 */
BOOL_T app_is_response_ext_trigger(VOID_T)
{
    return sg_prod_test.is_resp_trig;
}

/**
 * @brief           进入产测模式
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_enter_prod_test(VOID_T)
{
    sg_prod_test.state = PROD_TEST_READY;

    TAL_PR_INFO("light enter prod test");

    return;
}

/**
 * @brief           产测时未授权显示 （闪烁）
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_prod_test_unauthorized(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    if(PROD_TEST_UNAUTHOR == sg_prod_test.state) {
        return OPRT_OK;
    }

    if(NULL == sg_unauthorized_timer) {
        TUYA_CALL_ERR_RETURN(tal_sw_timer_create(__unauthor_timer_cb, NULL, &sg_unauthorized_timer));
    }

    TUYA_CALL_ERR_RETURN(tal_sw_timer_start(sg_unauthorized_timer, PROD_TEST_TIME_INTERVAL, TAL_TIMER_CYCLE));

    sg_prod_test.state = PROD_TEST_UNAUTHOR;
    
    TAL_PR_NOTICE("product test unauthenticated");

    return OPRT_OK;    
}

/**
 * @brief            产测时信号弱显示  (呼吸+闪烁)
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_prod_test_weak_signal(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    if(PROD_TEST_WEAK_SIGNAL == sg_prod_test.state) {
        return OPRT_OK;
    }

    if(NULL == sg_weak_signal_timer) {
        TUYA_CALL_ERR_RETURN(tal_sw_timer_create(__weak_signal_time_cb, NULL, &sg_weak_signal_timer));
    }

    TUYA_CALL_ERR_RETURN(tal_sw_timer_start(sg_weak_signal_timer, PROD_TEST_TIME_INTERVAL, TAL_TIMER_CYCLE));

    sg_prod_test.state = PROD_TEST_WEAK_SIGNAL;

    TAL_PR_NOTICE("product test weak signal");

    return OPRT_OK;
}

/**
 * @brief             成品产测 - 灯光无限循环呼吸
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_prod_start_cycle_breath_test(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    if(sg_prod_test.state != PROD_TEST_READY) {
        TAL_PR_ERR("product test is running :%d", sg_prod_test.state);
        return OPRT_COM_ERROR;
    }

    if(NULL == sg_cycle_breath_timer) {
        TUYA_CALL_ERR_RETURN(tal_sw_timer_create(__cycle_breath_time_cb, NULL, &sg_cycle_breath_timer));
    }

    TUYA_CALL_ERR_RETURN(tal_sw_timer_start(sg_cycle_breath_timer, PROD_TEST_TIME_INTERVAL, TAL_TIMER_CYCLE));

    sg_prod_test.state = PROD_TEST_CYCLE_BREATH;

    TAL_PR_NOTICE("product test cycle breath");

    return OPRT_OK;
}

/**
 * @brief         响应外部触发(按键，遥控器)，做出常亮 3S 的动作
 *                如果3S内接收到多次触发，颜色会以一定顺序做循环，并重新计时3s
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_prod_test_response_ext_trigger(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    USHORT_T color_val = 0;

    if(PROD_TEST_UNAUTHOR == sg_prod_test.state || PROD_TEST_WEAK_SIGNAL == sg_prod_test.state) {
        TAL_PR_ERR("unauthor or weak signal no action");
        return OPRT_OK;
    }

    sg_prod_test.is_resp_trig = TRUE; 

    sg_prod_test.resp_way = __get_resp_trig_next_color_way_val(sg_prod_test.resp_way, &color_val);

    color_val = LIGHT_COLOR_RESOLUTION;
    app_prod_test_set_color(sg_prod_test.resp_way, color_val);

    if(NULL == sg_resp_trigger_timer) {
        TUYA_CALL_ERR_RETURN(tal_sw_timer_create(__finish_respone_trigger_time_cb, NULL, &sg_resp_trigger_timer));
    }

    TUYA_CALL_ERR_RETURN(tal_sw_timer_start(sg_resp_trigger_timer, PROD_TEST_RESP_TRIGGER_TIME, TAL_TIMER_ONCE));

    TAL_PR_NOTICE("product test response external trigger");

    return OPRT_OK;
}

STATIC VOID_T __app_ir_prod_test_tm_cb(TIMER_ID timer_id, VOID_T *p_timer_arg)
{
    USHORT_T color_val = 0;
    STATIC UCHAR_T  color_way = 0;
    UCHAR_T  start_way = 0;
    STATIC UCHAR_T  loop_cnt = 0;
    STATIC USHORT_T s_count = 0;
    // LIGHT_DRV_COLOR_CH_E drv_color_ways = LIGHT_R_BIT;


    // drv_color_ways = app_get_drv_color_ways();
    s_count++;

    start_way = __get_ir_trig_next_color_way_val(LIGHT_COLOR_OFF);

    if((s_count * PROD_TEST_TIME_INTERVAL) >= IR_RESP_ONE_WAY_TIME) {//500ms 进入下一个颜色
        s_count = 0;
        if(loop_cnt > IR_RESP_CNT)//循环三次后结束 
        {
            loop_cnt = 0;
            color_way = 0;
            tal_sw_timer_stop(timer_id); // ir prod finished 
            __finish_respone_trigger_proc();
            TAL_PR_NOTICE("product test response ir trigger success");
            return;
        }
        
        color_val = LIGHT_COLOR_RESOLUTION;
        app_prod_test_set_color(color_way, color_val);
        color_way = __get_ir_trig_next_color_way_val(color_way);
        
        TAL_PR_DEBUG("color_way %d",color_way);
        if(color_way == start_way) {
            loop_cnt ++;
        }

    }

    return;
}


/**
 * @brief         响应外部触发(红外遥控器)，按照产测需求进行颜色循环
 *                
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_prod_test_response_ir_trigger(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    if(PROD_TEST_UNAUTHOR == sg_prod_test.state || PROD_TEST_WEAK_SIGNAL == sg_prod_test.state) {
        TAL_PR_ERR("unauthor or weak signal no action");
        return OPRT_OK;
    }

    sg_prod_test.is_resp_trig = TRUE; 

    if(NULL == sg_ir_trigger_timer) {
        TUYA_CALL_ERR_RETURN(tal_sw_timer_create(__app_ir_prod_test_tm_cb, NULL, &sg_ir_trigger_timer));
    }

    TUYA_CALL_ERR_RETURN(tal_sw_timer_start(sg_ir_trigger_timer, PROD_TEST_TIME_INTERVAL, TAL_TIMER_CYCLE));


    return OPRT_OK;
}

/**
 * @brief           当前是否处于产测模式
 *
 * @param  none
 *
 * @return  TRUE: 正处于产测模式  FALSE:非产测模式
 */
BOOL_T app_light_is_prod_test_running(VOID_T)
{
    return (PROD_TEST_IDLE == sg_prod_test.state) ? FALSE: TRUE; 
}


#if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
/**
 * @brief        夜灯测试配置
 *
 * @param[in] :   enable  TRUE: enable  FALSE: disable
 * @param[in] :   pin     GPIO pin
 * @param[in] :   lv      GPIO level
 *
 * @return none
 */
VOID_T app_light_prod_cfg_night_test_param(BOOL_T enable, UCHAR_T pin, BOOL_T lv)
{
    sg_night_test.enable    = enable;
    sg_night_test.pin       = pin;
    sg_night_test.active_lv = lv;

    return;
}

/**
 * @brief        产测设置夜灯使能状态
 *
 * @param[in] :   en     TRUE: enable  FALSE: disable
 *
 * @return none
 */
VOID_T app_light_prod_set_night_enable(BOOL_T en)
{
    sg_night_test.enable = en;
}

/**
 * @brief        产测控制夜灯
 *
 * @param[in] :  state     TRUE: open  FALSE: close
 *
 * @return none
 */
VOID_T app_light_prod_ctrl_night(BOOL_T state)
{
    tkl_gpio_write(sg_night_test.pin, (state ? sg_night_test.active_lv : !sg_night_test.active_lv));
}
#endif


#if defined (ENABLE_COLOR_TEMPER_MIX) && (ENABLE_COLOR_TEMPER_MIX)
/**
 * @brief     产测设置混光类型
 *
 * @param[in] type： 混光类型
 *
 * @return none
 */
VOID_T app_light_prod_set_mix_type(LIGHT_MIX_TYPE_E type)
{
    sg_mix_tp = type;
}


/**
 * @brief     获取产测混光类型
 *
 * @param[in] none
 *
 * @return LIGHT_MIX_TYPE_E
 */
LIGHT_MIX_TYPE_E app_light_prod_get_mix_type(VOID_T)
{
    return sg_mix_tp;
}

#endif

#endif
