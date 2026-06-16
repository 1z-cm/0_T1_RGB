/**
 * @file app_light_button.h
 * @author www.tuya.com
 * @brief app_light_button module is used to app button init
 * @version 0.1
 * @date 2023-02-04
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */
#ifndef __APP_LIGHT_BUTTON_H__
#define __APP_LIGHT_BUTTON_H__

#include "tuya_cloud_types.h"

#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)

#include "tdl_button_manage.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*********************** macro define ***********************
***********************************************************/


/***********************************************************
********************** typedef define **********************
***********************************************************/
typedef UINT_T LIG_BUTTON_MODE_E;
#define LIG_BUTTON_SHORT                        0x01
#define LIG_BUTTON_DOUBLE_CLICK                 0x02
#define LIG_BUTTON_LONG                         0x04
#define LIG_BUTTON_RELEASE                      0x08

typedef UCHAR_T LIG_BUTTON_FUN_E;

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
#define BUTTON_FUN_EMPTY                        0

#define BUTTON_SWITCH_ON_OFF                    1
#define BUTTON_SWITCH_ON                        2
#define BUTTON_SWITCH_OFF                       3

#define BUTTON_CHANGE_SCENE                     4
#define BUTTON_CHANGE_SCENE_ON                  5
#define BUTTON_CHANGE_LOCAL_MUSIC               6
#define BUTTON_CHANGE_LOCAL_MUSIC_ON            7

#define BUTTON_STEP_SET_BRIGHT                  8
#define BUTTON_STEP_SET_HUE                     9
#define BUTTON_STEPLESS_SET_BRIGHT              10
#define BUTTON_STEPLESS_SET_HUE                 11

#define BUTTON_STEP_SET_TEMPER                  12
#define BUTTON_STEPLESS_SET_TEMPER              13

#define BUTTON_LOCAL_RESET                      14
#define BUTTON_STOP_CONTINUE_PAINT              15

#else

#define BUTTON_FUN_EMPTY                            0       
#define BUTTON_SCENE_ON                             1       //开灯+循环切换场景
#define BUTTON_BRIGHT_DIMMING                       2       //分段调节亮度
#define BUTTON_SWITCH_ON_OFF                        3       //开/关
#define BUTTON_SWITCH_ON                            4       //开
#define BUTTON_SWITCH_OFF                           5       //关
#define BUTTON_COLOR_CYCLE                          6       //循环切换7彩
#define BUTTON_WARM3_COLOR_CYCLE                    7       //循环切换3挡色温+7彩
#define BUTTON_WARM5_COLOR_CYCLE                    8       //循环切换5挡色温+7彩
#define BUTTON_WARM_DIMMING                         9       //分段调节色温
#define BUTTON_SCENE_SWITCH                         10      //开灯+切换场景+关灯
#define BUTTON_MUSIC_SWITCH                         11      //切换音乐模式+开关
#define BUTTON_MUSIC_ONLY                           12      //切换音乐模式
#define BUTTON_TWENTY_COLOR_CYCLE                   13      //循环切换20彩    
//#define BUTTON_DYNAMIC_MUSIC_UP                     14      //动态场景速度增加/本地音乐灵敏度增加
#define BUTTON_DYNAMIC_MUSIC_DOWN                   15      //动态场景速度减小/本地音乐灵敏度减小
#define BUTTON_STATIC_DYNAMIC_MUSIC_UP              16      //静态颜色时亮度增加/动态场景速度增加/本地音乐灵敏度增加
#define BUTTON_STATIC_DYNAMIC_MUSIC_DOWN            17      //静态颜色时亮度减小/动态场景速度减小/本地音乐灵敏度减小
#define BUTTON_STATIC_nat            14 

#define BUTTON_STEPLESS_SET_DIMMING_BRIGHT          1       //无极调节亮度
#define BUTTON_STEPLESS_SET_BLOCK_BRIGHT            2       //分段调节亮度
#define BUTTON_AUTO_SIX_COLOR_CYCLE                 6       //循环切换7彩
#define BUTTON_AUTO_WARM3_COLOR_CYCLE               7       //循环切换3挡色温+7彩
#define BUTTON_AUTO_WARM5_COLOR_CYCLE               8       //循环切换5挡色温+7彩
#define BUTTON_STEPLESS_SET_DIMMING_TEMPER          9       //无极调节色温
#define BUTTON_STEPLESS_SET_BLOCK_TEMPER            10      //分段调节色温
#define BUTTON_STEPLESS_TWENTY_COLOR_CYCLE          11      //循环切换20彩    

#define BUTTON_STOP_LONG_PRESS                      20

#define BUTTON_LOCAL_RESET                          30

typedef UCHAR_T OEM_RST_MODE_TP_E;
#define OEM_POWER_RST_MODE                0
#define OEM_BUTTON_RST_MODE               1
#define OEM_POWER_BUTTON_RST_MODE         2

#endif

typedef VOID_T (*APP_LIG_BUTTON_FUN_CB)(IN CHAR_T *name, LIG_BUTTON_MODE_E mode, LIG_BUTTON_FUN_E fun);

typedef struct {
    LIG_BUTTON_FUN_E  short_press;
    LIG_BUTTON_FUN_E  double_click;
    LIG_BUTTON_FUN_E  long_press;
}BUTTON_FUN_CFG_T;

/***********************************************************
********************** function define *********************
***********************************************************/
/**
 * @brief          设置按键长按开始有效时间
 *
 * @param[in] :   idx      button index (0<idx<LIGHT_BUTTON_NUM_MAX)
 * @param[in] :   time_ms   长按开始有效时间 (ms)
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_button_long_start_time(UINT_T idx, UINT_T time_ms);

/**
 * @brief          按键功能配置
 *
 * @param[in] :   idx     button index (0<idx<LIGHT_BUTTON_NUM_MAX)
 * @param[in] :   p_fun   button function id
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_button_fun_cfg(UINT_T idx, BUTTON_FUN_CFG_T *p_fun);

/**
* @brief        按键功能初始化 
*
* @param[in]    trigger_cb    按键功能回调
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET app_light_button_init(APP_LIG_BUTTON_FUN_CB fun_cb);

/**
 * @brief         设置按键数量
 *
 * @param[in] :   num   按键个数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T app_set_button_num(UINT_T num);

/**
 * @brief       获取按键索引
 *
 * @param[in] :    name     按键名称
 *
 * @return 按键索引
 */
UCHAR_T app_light_get_button_index(CHAR_T *name);

/**
 * @brief       获取按键调光方向
 *
 * @param[in] :    index     按键编号
 *
 * @return 按键调光方向
 */
UCHAR_T app_light_get_button_single_dimming_dir(UCHAR_T index);

/**
 * @brief            获取按键长按调光方向
 *
 * @param[in] :     index           按键编号
 *
 * @return 长按按键调光方向
 */
UCHAR_T app_light_get_button_long_dimming_dir(UCHAR_T index);

/**
 * @brief            设置短按/双击每个按键长按调光方向
 *
 * @param[in] :   dir              TRUE:   短按/双击默认降低亮度/色温
 *                                 FALSE:  短按/双击默认增加亮度/色温
 *
 * @return none
 */
VOID_T app_light_button_set_single_dimming_dir_follow(UCHAR_T *dir);

/**
 * @brief            设置长按每个按键长按调光方向
 *
 * @param[in] :   dir              TRUE:   长按默认降低亮度/色温
 *                                 FALSE:  长按默认增加亮度/色温
 *
 * @return none
 */
VOID_T app_light_button_set_long_dimming_dir_follow(UCHAR_T *dir);

/**
 * @brief           退出按键控制准备
 * 
 * @return none
 */
VOID_T app_dimmer_exit_button_ctrl_prepare(VOID_T);

#ifdef __cplusplus
}
#endif

#endif

#endif /* __APP_LIGHT_BUTTON_H__ */

