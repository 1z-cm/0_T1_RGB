/**
* @file app_light_ble.h
* @author www.tuya.com
* @brief app_light_ble module is used to 
* @version 0.1
* @date 2023-12-09
*
* @copyright Copyright (c) tuya.inc 2024
*
*/

#ifndef __APP_LIGHT_BLE_H__
#define __APP_LIGHT_BLE_H__

#include "tuya_cloud_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*************************micro define***********************
***********************************************************/
#define BLE_REMOTE_NAME   "ble_remote"//ble remote name

#define BLE_DATA_REMOTE_TYPE  0x16//ble remote type

#if ((defined (ENABLE_LIGHT_BLE_REMOTE) && (ENABLE_LIGHT_BLE_REMOTE)) || (defined (ENABLE_LIGHT_BLE_USER_REMOTE) && (ENABLE_LIGHT_BLE_USER_REMOTE)))
typedef UCHAR_T BLE_REMOTE_CMD_T;
#define BLE_REMOTE_BIND_INDICATE_CMD         0x02   //beacon遥控器绑定提示
#define BLE_REMOTE_UNBIND_INDICATE_CMD       0x03   //beacon遥控器解绑提示
#define BLE_REMOTE_SWITCH_CMD                0x04   //开关
#define BLE_REMOTE_FAVORITES_CMD             0x05   //喜好收藏
#define BLE_REMOTE_COUNTDOWN_CMD             0x06   //倒计时
#define BLE_REMOTE_GROUP_CHECK_CMD           0x07   //一键群组查询
#define BLE_REMOTE_LIG_SWITCH_CMD            0x08   //照明开关
#define BLE_REMOTE_LIG_BRIGHT_STEP_CMD       0x09   //照明亮度步进调节
#define BLE_REMOTE_LIG_BRIGHT_STEPLESS_CMD   0x0a   //照明亮度无极调节
#define BLE_REMOTE_LIG_TEMPR_STEP_CMD        0x0b   //照明色温T步进调节
#define BLE_REMOTE_LIG_TEMPR_STEPLESS_CMD    0x0c   //照明色温T无极调节
#define BLE_REMOTE_LIG_SEVEN_COLOR_STEP_CMD  0x0d   //照明彩光七彩调节
#define BLE_REMOTE_LIG_COLOR_H_STEP_CMD      0x0e   //照明彩光H值步进调节
#define BLE_REMOTE_LIG_COLOR_H_STEPLESS_CMD  0x0f   //照明彩光H值无极调节
#define BLE_REMOTE_LIG_COLOR_S_STEP_CMD      0x10   //照明彩光S值步进调节
#define BLE_REMOTE_LIG_COLOR_S_STEPLESS_CMD  0x11   //照明彩光S值无极调节
#define BLE_REMOTE_LIG_COLOR_V_STEP_CMD      0x12   //照明彩光V值步进调节
#define BLE_REMOTE_LIG_COLOR_V_STEPLESS_CMD  0x13   //照明彩光V值无极调节
#define BLE_REMOTE_LIG_COLOR_HSV_CMD         0x14   //照明彩光HSV值调节
#define BLE_REMOTE_LIG_SCENE_CHANGE_CMD      0x15   //照明场景调节
#define BLE_REMOTE_LIG_MODE_CMD              0x16   //模式设置
#define BLE_REMOTE_LIG_NIGHT                 0x17   //照明夜灯
#define BLE_REMOTE_LOCAL_RESET_CMD           0x30   //设备本地重置

#define BLE_REMOTE_LIG_MUSIC_CMD             0x18//音乐模式
#define BLE_REMOTE_LIG_ACTIVE_CMD            0x19//动态模式
#define BLE_REMOTE_SWITCH_ON_CMD             0x20   //开
#define BLE_REMOTE_SWITCH_OFF_CMD             0x21   //关


#define BLE_RGBY_CONTROL_CMD                 0xff   //定制rgby方向调节颜色
#endif
 
/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef VOID_T (*APP_LIG_BLE_FUN_CB)(UCHAR_T type, UCHAR_T *mac, UCHAR_T *data, UCHAR_T len);


/***********************************************************
***********************variable define**********************
***********************************************************/
 
 
/***********************************************************
***********************function define**********************
***********************************************************/

#if defined (ENABLE_LIGHT_BLE_DATA_HANDLE) && (ENABLE_LIGHT_BLE_DATA_HANDLE)
/**
* @brief ble data init
*
* @param[in] cb: callback
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h 
*/
OPERATE_RET app_light_ble_data_init(APP_LIG_BLE_FUN_CB cb);
#endif

/**
* @brief ble remote set enable
*
* @param[in] is_enable: TRUE: enable  FALSE: disable
*
* @return none
*/
VOID_T app_light_set_ble_remote_enable(BOOL_T is_enable);

/**
* @brief ble remote get status
*
* @param[in] none
*
* @return TRUE: enable  FALSE: disable
*/
BOOL_T app_light_get_ble_remote_enable(VOID_T);

/**
* @brief ble set enable
*
* @param[in] is_enable: TRUE: enable  FALSE: disable
*
* @return none
*/
VOID_T app_light_set_ble_enable(BOOL_T is_enable);

/**
* @brief ble function init
*
* @param[in] none
*
* @return none
*/
VOID_T app_light_ble_function_init(VOID_T);


#if (defined (ENABLE_LIGHT_BLE_USER_REMOTE) && (ENABLE_LIGHT_BLE_USER_REMOTE))
typedef enum
{
    REMOTE_CTRL_PRESS_START = 0,
    REMOTE_CTRL_PRESS_CLICK,
    REMOTE_CTRL_PRESS_REPEAT,
    REMOTE_CTRL_PRESS_DOUBLE_CLICK,
    REMOTE_CTRL_PRESS_REPEAT_CLICK,
    REMOTE_CTRL_PRESS_LONG_START,
    REMOTE_CTRL_PRESS_LONG_UP,
    REMOTE_CTRL_PRESS_NONE,
} remote_ctrl_event_t;

typedef void (*remote_ctrl_cb_t)(remote_ctrl_event_t event, uint32_t remote_addr, uint16_t remote_code, uint16_t repeat);
#endif

#ifdef __cplusplus
}
#endif

#endif /* __APP_LIGHT_BLE_H__ */
