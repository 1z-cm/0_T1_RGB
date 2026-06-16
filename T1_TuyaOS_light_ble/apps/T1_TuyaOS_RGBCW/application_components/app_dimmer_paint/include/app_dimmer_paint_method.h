/**
 * @file app_dimmer_paint_method.h
 * @author www.tuya.com
 * @brief app_dimmer_paint_method module is used to 管理在灯带的各种值计算
 * @version 0.1
 * @date 2023-02-01
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __APP_DIMMER_PAINT_METHOD_H__
#define __APP_DIMMER_PAINT_METHOD_H__

#include "tuya_cloud_types.h"
#include "tdu_light_types.h"
#include "tuya_app_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
************************macro define************************
***********************************************************/
#define BRIGHT_STEPLESS_STEP_VAL(time)  ((time) > 5000)?(3):(5)
#define TEMPER_STEPLESS_STEP_VAL(time)  ((time) > 5000)?(1):(4)

#define STEPLESS_TIME_MIN             1000u // 1s
#define DEF_STEP_STAY_TIME            20u
#define DEF_STEP_VAL                  LIG_PERCENT_TO_INT(LIGHT_BRIGHT_STEP, LIGHT_COLOR_RESOLUTION)
#define DEF_STEPLESS_STAY_TIME        0u
#define DEF_STEPLESS_TIME             LIG_RATE_TO_TIME(LIGHT_STEPLESS_COLOR_RATE, STEPLESS_TIME_MIN)
#define DEF_HUE_STEPLESS_STEP_VAL     1u

#if DEF_STEPLESS_TIME > 5000
#define DEF_BRIGHT_STEPLESS_STEP_VAL  5u
#else
#define DEF_BRIGHT_STEPLESS_STEP_VAL  10u
#endif 

#define PAINT_CONTINUE_TIMER_MIN      5u //定时间隔时间最小值5ms

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef UCHAR_T PAINT_METHOD_TP_E;
#define SINGLE_STEP_BRIGHT              0x00 //单次步进设置亮度
#define SINGLE_STEP_TEMPER              0x01 //单次步进设置色温
#define SINGLE_STEP_HUE                 0x02 //单次步进设置颜色
#define SINGLE_STEP_SAT                 0x03 //单次步进设置饱和度
#define SINGLE_STEP_COLOR               0x04 //单次步进设置七彩

#define CONTINUE_STEP_BRIGHT            0x10 //连续步进设置亮度
#define CONTINUE_STEP_TEMPER            0x11 //连续步进设置色温
#define CONTINUE_STEP_HUE               0x12 //连续步进设置颜色
#define CONTINUE_STEP_SAT               0x13 //连续步进设置饱和度

#define CONTINUE_STEPLESS_BRIGHT        0x20 //连续无极调整亮度
#define CONTINUE_STEPLESS_TEMPER        0x21 //连续无极调整色温
#define CONTINUE_STEPLESS_HUE           0x22 //连续无极调整颜色
#define CONTINUE_STEPLESS_SAT           0x23 //连续无极调整饱和度

#define CONTINUE_STEP_COLOR             0x30 //连续步进设置七彩
#define CONTINUE_STEP_WARM_COLOR7       0x31 //连续步进设置1暖/3暖/5暖+七色
#define CONTINUE_STEP_TWENTY_HUE        0x32 //连续步进设置二十色

#define PAINT_METHOD_NUM_MAX            0x3E //最大值
#define PAINT_METHOD_TP_INVALID         0xFF //空闲

typedef UCHAR_T LIG_PAINT_STEP_DIR_E;
#define PAINT_STEP_DIR_ADD       0x00
#define PAINT_STEP_DIR_SUB       0x01
#define PAINT_STEP_DIR_MAX       0x02

typedef UCHAR_T LIG_PAINT_STEP_CYCLE_E;
#define PAINT_STEP_NO_CYCLE_ONE_WAY    0x00 //单向不循环
#define PAINT_STEP_CYCLE_ONE_WAY       0x01 //单向循环
#define PAINT_STEP_NO_CYCLE_TWO_WAY    0x02 //双向不循环
#define PAINT_STEP_CYCLE_TWO_WAY       0x03 //双向循环

typedef UCHAR_T LIG_STEP_SEVEN_COLOR_ORDER_E;
#define LIG_ORDER_RED            0x00
#define LIG_ORDER_ORANGE         0x01
#define LIG_ORDER_YELLOW         0x02
#define LIG_ORDER_GREEN          0x03
#define LIG_ORDER_CYAN           0x04
#define LIG_ORDER_BLUE           0x05
#define LIG_ORDER_PURPLE         0x06
#define LIG_ORDER_MAX            0x07

typedef UCHAR_T LIG_STEP_SIXTEEN_COLOR_ORDER_E;
#define LIG_SIXTEEN_ORDER_RED                    0x00
#define LIG_SIXTEEN_ORDER_ORANGE                 0x01
#define LIG_SIXTEEN_ORDER_YELLOW                 0x02
#define LIG_SIXTEEN_ORDER_YELLOW_GREEN           0x03
#define LIG_SIXTEEN_ORDER_GREEN                  0x04
#define LIG_SIXTEEN_ORDER_CYAN_GREEN             0x05
#define LIG_SIXTEEN_ORDER_CYAN                   0x06
#define LIG_SIXTEEN_ORDER_CYAN_BLUE              0x07
#define LIG_SIXTEEN_ORDER_BLUE                   0x08
#define LIG_SIXTEEN_ORDER_MAGENTA                0x09
#define LIG_SIXTEEN_ORDER_PURPLE                 0x0A
#define LIG_SIXTEEN_ORDER_PURPLE_RED             0x0B
#define LIG_SIXTEEN_ORDER_PINK_WHITE             0x0C
#define LIG_SIXTEEN_ORDER_GREEN_WHITE            0x0D
#define LIG_SIXTEEN_ORDER_RGB_WHITE_COLD         0x0E
#define LIG_SIXTEEN_ORDER_RGB_WARM_COLD          0x0F
#define LIG_SIXTEEN_ORDER_MAX                    0x10

typedef UCHAR_T LIG_STEP_ONOFF_E;
#define LIG_SWITCH_ON                           0x00
#define LIG_SWITCH_OFF                          0x01
#define LIG_SWITCH_TOGGLE                       0x02

typedef UCHAR_T LIG_STEP_COLOR_ORDER_E;
#define LIG_COLOR_ORDER_RED                     0x00
#define LIG_COLOR_ORDER_GREEN                   0x01
#define LIG_COLOR_ORDER_BLUE                    0x02
#define LIG_COLOR_ORDER_WHITE                   0x03
#define LIG_COLOR_ORDER_ROSY                    0x04
#define LIG_COLOR_ORDER_LAWNGREEN               0x05
#define LIG_COLOR_ORDER_SAPPHIRE                0x06
#define LIG_COLOR_ORDER_ORANGE                  0x07
#define LIG_COLOR_ORDER_ULTRAMARINE             0x08
#define LIG_COLOR_ORDER_PURPLEGREY              0x09
#define LIG_COLOR_ORDER_LIGHTYELLOW             0x0A
#define LIG_COLOR_ORDER_SKYBLUE                 0x0B
#define LIG_COLOR_ORDER_GARNET                  0x0C
#define LIG_COLOR_ORDER_YELLOW                  0x0D
#define LIG_COLOR_ORDER_CYAN                    0x0E
#define LIG_COLOR_ORDER_PURPLE                  0x0F
#define LIG_COLOR_ORDER_CREAM                   0x10
#define LIG_COLOR_ORDER_PINK                    0x11
#define LIG_COLOR_ORDER_GREENWHITE              0x12
#define LIG_COLOR_ORDER_BLUEWHITE               0x13
#define LIG_COLOR_ORDER_ORANGERED               0x14
#define LIG_COLOR_ORDER_ORANGEYELLOW            0x15
#define LIG_COLOR_ORDER_YELLOWGREEN             0x16
#define LIG_COLOR_ORDER_CYANGREEN               0x17
#define LIG_COLOR_ORDER_BLUECYAN                0x18
#define LIG_COLOR_ORDER_BLUEPURPLE              0x19
#define LIG_COLOR_ORDER_REDPURPLE               0x1A
#define LIG_COLOR_ORDER_MAX                     0x1C

typedef UCHAR_T LIG_STEP_TWENTY_COLOR_ORDER_E;
#define LIG_TWENTY_ORDER_RED                    0x00
#define LIG_TWENTY_ORDER_GREEN                  0x01
#define LIG_TWENTY_ORDER_BLUE                   0x02
#define LIG_TWENTY_ORDER_WHITE                  0x03
#define LIG_TWENTY_ORDER_ROSY                   0x04
#define LIG_TWENTY_ORDER_LAWNGREEN              0x05
#define LIG_TWENTY_ORDER_SAPPHIRE               0x06
#define LIG_TWENTY_ORDER_ORANGE                 0x07
#define LIG_TWENTY_ORDER_ULTRAMARINE            0x08
#define LIG_TWENTY_ORDER_PURPLEGREY             0x09
#define LIG_TWENTY_ORDER_LIGHTYELLOW            0x0A
#define LIG_TWENTY_ORDER_SKYBLUE                0x0B
#define LIG_TWENTY_ORDER_GARNET                 0x0C
#define LIG_TWENTY_ORDER_YELLOW                 0x0D
#define LIG_TWENTY_ORDER_CYAN                   0x0E
#define LIG_TWENTY_ORDER_PURPLE                 0x0F
#define LIG_TWENTY_ORDER_CREAM                  0x10
#define LIG_TWENTY_ORDER_PINK                   0x11
#define LIG_TWENTY_ORDER_GREENWHITE             0x12
#define LIG_TWENTY_ORDER_BLUEWHITE              0x13
#define LIG_TWENTY_ORDER_MAX                    0x14


#define LIGHT_TWENTY_COLOR_HUE_RED          0
#define LIGHT_TWENTY_COLOR_SAT_RED          0x3e8
#define LIGHT_TWENTY_COLOR_HUE_GREEN        0x78
#define LIGHT_TWENTY_COLOR_SAT_GREEN        0x3e8
#define LIGHT_TWENTY_COLOR_HUE_BLUE         0xf0
#define LIGHT_TWENTY_COLOR_SAT_BLUE         0x3e8
#define LIGHT_TWENTY_COLOR_HUE_WHITE        0
#define LIGHT_TWENTY_COLOR_SAT_WHITE        0
#define LIGHT_TWENTY_COLOR_HUE_ROSY         0x152
#define LIGHT_TWENTY_COLOR_SAT_ROSY         0x373
#define LIGHT_TWENTY_COLOR_HUE_LAWNGREEN    0x50
#define LIGHT_TWENTY_COLOR_SAT_LAWNGREEN    0x2ee
#define LIGHT_TWENTY_COLOR_HUE_SAPPHIRE     0xdf
#define LIGHT_TWENTY_COLOR_SAT_SAPPHIRE     0x3e8
#define LIGHT_TWENTY_COLOR_HUE_ORANGE       0x1e
#define LIGHT_TWENTY_COLOR_SAT_ORANGE       0x3e8
#define LIGHT_TWENTY_COLOR_HUE_ULTRAMARINE  0x9e
#define LIGHT_TWENTY_COLOR_SAT_ULTRAMARINE  0x1d6
#define LIGHT_TWENTY_COLOR_HUE_PURPLEGREY   0xf8
#define LIGHT_TWENTY_COLOR_SAT_PURPLEGREY   0x235
#define LIGHT_TWENTY_COLOR_HUE_LIGHTYELLOW  0x38
#define LIGHT_TWENTY_COLOR_SAT_LIGHTYELLOW  0x1f6
#define LIGHT_TWENTY_COLOR_HUE_SKYBLUE      0xb6
#define LIGHT_TWENTY_COLOR_SAT_SKYBLUE      0x290
#define LIGHT_TWENTY_COLOR_HUE_GARNET       0x118
#define LIGHT_TWENTY_COLOR_SAT_GARNET       0x2f3
#define LIGHT_TWENTY_COLOR_HUE_YELLOW       0x3c
#define LIGHT_TWENTY_COLOR_SAT_YELLOW       0x3e8
#define LIGHT_TWENTY_COLOR_HUE_CYAN         0xb4
#define LIGHT_TWENTY_COLOR_SAT_CYAN         0x3e8
#define LIGHT_TWENTY_COLOR_HUE_PURPLE       0x12c
#define LIGHT_TWENTY_COLOR_SAT_PURPLE       0x3e8
#define LIGHT_TWENTY_COLOR_HUE_CREAM        0
#define LIGHT_TWENTY_COLOR_SAT_CREAM        0x320
#define LIGHT_TWENTY_COLOR_HUE_PINK         0x154
#define LIGHT_TWENTY_COLOR_SAT_PINK         0x2ee
#define LIGHT_TWENTY_COLOR_HUE_GREENWHITE   0x92
#define LIGHT_TWENTY_COLOR_SAT_GREENWHITE   0x366
#define LIGHT_TWENTY_COLOR_HUE_BLUEWHITE    0x78
#define LIGHT_TWENTY_COLOR_SAT_BLUEWHITE    0x1f4


typedef UCHAR_T LIG_STEP_WARM_COLOR_ORDER_E;
#define LIG_WARM_COLOR_ORDER_0_PRECENT          0x00
#define LIG_WARM_COLOR_ORDER_25_PRECENT         0x01
#define LIG_WARM_COLOR_ORDER_50_PRECENT         0x02
#define LIG_WARM_COLOR_ORDER_75_PRECENT         0x03
#define LIG_WARM_COLOR_ORDER_100_PRECENT        0x04
#define LIG_WARM_COLOR_ORDER_RED                0x05
#define LIG_WARM_COLOR_ORDER_YELLOW             0x06
#define LIG_WARM_COLOR_ORDER_GREEN              0x07
#define LIG_WARM_COLOR_ORDER_CYAN               0x08
#define LIG_WARM_COLOR_ORDER_BLUE               0x09
#define LIG_WARM_COLOR_ORDER_PURPLE             0x0A
#define LIG_WARM_COLOR_ORDER_WHITE              0x0B
#define LIG_WARM_COLOR_BRIGHT_100_PRECENT       0x0C
#define LIG_WARM_COLOR_ORDER_MAX                0x0D

#define LIG_WARM_COLOR_0_PRECENT                0
#define LIG_WARM_COLOR_25_PRECENT               250
#define LIG_WARM_COLOR_50_PRECENT               500
#define LIG_WARM_COLOR_75_PRECENT               750
#define LIG_WARM_COLOR_100_PRECENT              1000
#define LIG_WARM_COLOR_RED_HUE                  0
#define LIG_WARM_COLOR_RED_SAT                  1000
#define LIG_WARM_COLOR_YELLOW_HUE               60
#define LIG_WARM_COLOR_YELLOW_SAT               1000
#define LIG_WARM_COLOR_GREEN_HUE                120
#define LIG_WARM_COLOR_GREEN_SAT                1000
#define LIG_WARM_COLOR_CYAN_HUE                 180
#define LIG_WARM_COLOR_CYAN_SAT                 1000
#define LIG_WARM_COLOR_BLUE_HUE                 240
#define LIG_WARM_COLOR_BLUE_SAT                 1000
#define LIG_WARM_COLOR_PURPLE_HUE               300
#define LIG_WARM_COLOR_PURPLE_SAT               1000
#define LIG_WARM_COLOR_WHITE_HUE                0
#define LIG_WARM_COLOR_WHITE_SAT                0


typedef UCHAR_T PAINT_RGB_MIX_TP_E;
#define LIG_RGB_MIX_COLD  0x00
#define LIG_RGB_MIX_WARM  0x01

typedef struct {
    LIG_PAINT_STEP_CYCLE_E  cycle_type;
    LIG_PAINT_STEP_DIR_E    dir;
    USHORT_T                step_val;               // 步进值
    USHORT_T                stepless_time;          //ms 长按无极调节时间(0~100%总时间)
    USHORT_T                continue_change_time;   //ms 长按分段调光切换时间（停留时间）
    USHORT_T                stay_time;              //ms 长按循环调光峰值停留时间
    UCHAR_T                 is_bright_follow;       //亮度是否使用当前值
} PAINT_METHOD_CFG_T;

typedef struct{
    PAINT_METHOD_CFG_T  single_step_bright;
    PAINT_METHOD_CFG_T  continue_step_bright;
    PAINT_METHOD_CFG_T  stepless_bright;
    PAINT_METHOD_CFG_T  single_step_tempr;
    PAINT_METHOD_CFG_T  continue_step_tempr;
    PAINT_METHOD_CFG_T  stepless_tempr;
    PAINT_METHOD_CFG_T  single_step_hue;
    PAINT_METHOD_CFG_T  continue_step_hue;
    PAINT_METHOD_CFG_T  stepless_hue;
    PAINT_METHOD_CFG_T  single_step_sat;
    PAINT_METHOD_CFG_T  continue_step_sat;
    PAINT_METHOD_CFG_T  stepless_sat;
    PAINT_METHOD_CFG_T  single_step_color;
    PAINT_METHOD_CFG_T  continue_step_color;
}APP_PAINT_METHOD_T;//调光调色方法结构体

typedef VOID_T (*APP_PAIT_INDICATE_CB)(VOID_T);

typedef OPERATE_RET (*PAINT_MODE_UPLOAD)(LIGHT_MODE_E mode);
typedef OPERATE_RET (*PAINT_STEPLESS_END)(PAINT_METHOD_TP_E type);


typedef UCHAR_T APP_PAINT_INDICATE_TYPE_E;
#define APP_PAINT_INDICATE_TYPE_BREATH 0
#define APP_PAINT_INDICATE_TYPE_BLINK  1

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
typedef struct{
    UCHAR_T sw;                     //开关状态
    LIGHT_PAINT_T paint;            //提示颜色 
    USHORT_T min_bright;            //呼吸亮度最小值,默认 0 
    UCHAR_T cnt;                    //提示次数
    USHORT_T time_ms;               //单次提示周期ms
    APP_PAINT_INDICATE_TYPE_E type; //提示类型 0:breath 1:blink
    APP_PAIT_INDICATE_CB cb;        //提示回调
}APP_PAINT_INDICATE_T;
#endif


/***********************************************************
********************function declaration********************
***********************************************************/
/**
 * @brief   调光调色方法创建
 *
 * @param[in] p_name:         方法名称
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_paint_method_create(CHAR_T *p_name);

/**
 * @brief   注册调光调色方法参数
 *
 * @param[in] p_name:         方法名称
 * @param[in] type:           方法类别
 * @param[in] p_method_cfg:   方法参数
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_paint_method_register(CHAR_T *p_name, PAINT_METHOD_TP_E type, PAINT_METHOD_CFG_T *p_method_cfg);


/**
 * @brief   获取调光调色方法参数
 *
 * @param[in] p_name:         方法名称
 * @param[in] type:           方法类别
 * @param[in] p_method_cfg:   方法参数
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_paint_method_get_cfg(CHAR_T *p_name, PAINT_METHOD_TP_E type, PAINT_METHOD_CFG_T *p_method_cfg);

/**
 * @brief   设置亮度是否跟随
 *
 * @param[in] is_bright_follow: 是否跟随亮度
 * 
 * @return
 */
VOID_T app_paint_method_set_bright_follow(BOOL_T is_bright_follow);

/**
 * @brief            设置亮度记忆
 *
 * @param[in] :   follow           TRUE:   使用之前设置的亮度值
 *                                 FALSE:  使用亮度最大值，定值
 *
 * @param[in] p_name:         方法名称
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_paint_method_create(CHAR_T *p_name);

/**
 * @brief   注册调光调色方法参数
 *
 * @param[in] p_name:         方法名称
 * @param[in] type:           方法类别
 * @param[in] p_method_cfg:   方法参数
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_paint_method_register(CHAR_T *p_name, PAINT_METHOD_TP_E type, PAINT_METHOD_CFG_T *p_method_cfg);

/**
 * @brief       设置色温/彩光颜色数量
 * 
 * @param[in]   warm_num: 色温/彩光数量
 * 
 * @return none
 */
VOID app_paint_set_warm_color_method(UCHAR_T warm_num);

/**
 * @brief       获取色温/彩光颜色当前序号
 * 
 * @param[in]   none
 * 
 * @return 白彩切换颜色序号
 */
UCHAR_T app_paint_get_warm_color_order(VOID);

/**
 * @brief       复位色温/彩光颜色序号
 * 
 * @param[in]   none
 * 
 * @return none
 */
VOID app_paint_set_warm_color_cnt_reset(VOID);

/**
 * @brief       清除七彩循环当前颜色序号
 * 
 * @param[in]   none
 * 
 * @return none
 */
VOID app_paint_set_seven_color_order_reset(VOID);

/**
 * @brief       二十彩循环序号复位
 * 
 * @param[in]   none
 * 
 * @return none
 */
VOID app_paint_set_twenty_color_hue_sat_order_reset(VOID);

/**
 * @brief       注册模式上传回调
 * 
 * @param[in]   mode_upload_cb: 模式上传回调
 * 
 * @return none
 */
VOID_T app_dimmer_paint_method_mode_upload_resgister(PAINT_MODE_UPLOAD mode_upload_cb);

/**
 * @brief       注册无极调节到达极值处理 
 * 
 * @param[in]   stepless_end_cb: 到达极值处理回调
 * 
 * @return none
 */
VOID_T app_dimmer_paint_method_stepless_end_resgister(PAINT_STEPLESS_END stepless_end_cb);

/**
 * @brief         颜色设置方式管理初始化模式
 *
 * @param[in] : none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_paint_method_init(VOID_T);

/**
 * @brief          设置rgb混光数据（混白光和混暖光）
 *
 * @param[in] :   tp         设置混光类型
 * @param[in] :   p_color    颜色数据，只取Hue sat
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_set_paint_method_rgb_mix_color(PAINT_RGB_MIX_TP_E tp, LIGHT_HSV_T *p_color);


/**
 * @brief          单次16色步进调整 - 油漆桶
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_single_step_set_sixteen_hue(BOOL_T dir);


/**
 * @brief   设置HSV颜色
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_single_set_sixteen_hsv(LIG_STEP_SIXTEEN_COLOR_ORDER_E color_idx);

/**
 * @brief   设置HSV颜色
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_single_set_color_hsv(LIG_STEP_COLOR_ORDER_E color_idx);

/**
 * @brief          单次色温步进调整
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_single_step_set_temper(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir);


/**
 * @brief          单次色温步进调整(不循环)
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_single_step_set_temper_no_cycle(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir);

/**
 * @brief          单次亮度步进调整
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_single_step_set_bright(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir);


/**
 * @brief          单次亮度步进调整(不循环)
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_single_step_set_bright_no_cycle(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir);


/**
 * @brief          单次色度步进调整
 *
 * @param[in] : p_name: handle名称
 * @param[in] : dir: 调节方向
 *
 * @return none
 */
VOID_T app_paint_single_step_set_hue(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir);

/**
 * @brief          单次饱和度步进调整
 *
 * @param[in] : p_name: handle名称
 * @param[in] : dir: 调节方向
 *
 * @return none
 */
VOID_T app_paint_single_step_set_sat(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir);

/**
 * @brief          单次颜色步进调整（7彩）
 *
 * @param[in] : p_name: handle名称
 * @param[in] : dir: 调节方向
 *
 * @return none
 */
VOID_T app_paint_single_step_set_seven_color(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir);

/**
 * @brief          单次色温+颜色步进调整（7彩）
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_single_step_set_warm3_color7(CHAR_T *p_name);

/**
 * @brief          单次色温+颜色步进调整（7彩）
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_single_step_set_warm5_color7(CHAR_T *p_name);

/**
 * @brief          单次颜色步进调整（20彩）
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_single_step_set_twenty_color_hue_sat(CHAR_T *p_name);

/**
 * @brief          持续色温+颜色步进调整（7彩）
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_continue_step_set_warm_color7(CHAR_T *p_name);

/**
 * @brief          持续颜色步进调整（20彩）
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_continue_step_set_twenty_color_hue_sat(CHAR_T *p_name);

/**
 * @brief          持续色温步进调整
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_continue_step_set_temper(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir);

/**
 * @brief          持续亮度步进调整
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_continue_step_set_bright(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir);

/**
 * @brief          持续hue步进调整
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_continue_step_set_hue(CHAR_T *p_name);

/**
 * @brief          持续七彩步进调整
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_continue_step_set_seven_color(CHAR_T *p_name);

/**
 * @brief          持续色温无极调整
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_continue_stepless_set_temper(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir);

/**
 * @brief          持续亮度无极调整
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_continue_stepless_set_bright(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir);

/**
 * @brief       持续颜色无极调整
 *
 * @param[in]   p_name: handle名称
 * @param[in]   dir: 调节方向
 *
 * @return none
 */
VOID_T app_paint_continue_stepless_set_hue(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir);

/**
 * @brief       持续饱和度无极调整
 *
 * @param[in]   p_name: handle名称
 * @param[in]   dir: 调节方向
 *
 * @return none
 */
VOID_T app_paint_continue_stepless_set_sat(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir);

/**
 * @brief          获取当前调光调色方法
 *
 * @param[in] : none
 *
 * @return 调光调色方法
 */
PAINT_METHOD_TP_E app_paint_get_method_type(VOID_T);

/**
 * @brief          停止持续调整
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_stop_continue_set(VOID_T);

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
/**
 * @brief          调光调色提示
 *
 * @param[in] : indicate_param 提示参数   
 * 
 * @return none
 */
VOID_T app_pait_indicate_start(APP_PAINT_INDICATE_T indicate_param);
#endif

/**
 * @brief          退出调光调色提示
 *
 * @param[in] : indicate_param 提示参数   
 * 
 * @return none
 */
VOID_T app_pait_indicate_exit(VOID_T);

#ifdef __cplusplus
}
#endif

#endif /* __APP_PIXELS_SMEAR_PAINT_METHOD_H__ */
