/**
 * @file app_light_switch.h
 * @author www.tuya.com
 * @brief app_light_switch module is used to control device switch on/off
 * @version 0.1
 * @date 2022-06-28
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#ifndef __APP_LIGHT_SWITCH_H__
#define __APP_LIGHT_SWITCH_H__

#include "tuya_cloud_types.h"
#include "tuya_app_config.h"
#include "tdu_light_types.h"


#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
#include "tbl_light_storage.h"
#ifndef LIG_KEY_SWITCH
#define LIG_KEY_SWITCH                    "switch"//开关
#endif
#endif

#if defined(LIGHT_CFG_GRADUAL_SWITCH_TIME_DP) && (LIGHT_CFG_GRADUAL_SWITCH_TIME_DP)
#include "tbl_light_storage.h"
#ifndef LIG_KEY_SWITCH_GRADUAL
#define LIG_KEY_SWITCH_GRADUAL            "sw_gradual"//开关渐变
#endif
#endif


#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef struct {
    UCHAR_T version;
    UINT_T  on_time_ms;
    UINT_T  off_time_ms;
}SWITCH_GRADUAL_TIME_CFG_T;

/***********************************************************
********************function declaration********************
***********************************************************/
#if defined(ENABLE_LIGHT_CTRL_PIN) && (ENABLE_LIGHT_CTRL_PIN)
/**
 * @brief 控制管脚功能配置
 *
 * @param[in]  enable       是否使能控制脚功能
 * @param[in]  ctrl_pin     控制引脚
 * @param[in]  pin_lv       引脚有效电平
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_control_pin_cfg(BOOL_T enable, UCHAR_T pin, BOOL_T lvl);

/**
 * @brief 获取控制管脚功能配置参数
 *
 * @param[out]  p_cfg   :获取到配置参数
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_get_control_pin_cfg(OUT LIGHT_SWITCH_PIN_CFG_T *p_cfg);

#endif

/**
 * @brief      配置开关默认渐变时间
 *
 * @param[in]  time_ms    渐变时间
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_switch_default_gradual_time(UINT_T time_ms);

/**
 * @brief     设备总控开关初始化
 *     
 * @param     none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_switch_init(VOID_T);

/**
 * @brief     获取设备总控记忆的状态
 *     
 * @param     none
 * 
 * @return TRUE:on FALSE:off
 */
BOOL_T app_light_get_memory_switch_state(VOID_T);

/**
 * @brief     获取设备总控初始化的状态
 *     
 * @param     none
 * 
 * @return TRUE:on FALSE:off
 */
BOOL_T app_light_get_init_switch_state(VOID_T);

/**
 * @brief          设置开关
 *
 * @param[in]     state   开关状态
 * 
 * @return none
 */
VOID_T app_light_set_switch_state(BOOL_T state);

/*
 * @brief  获取开关状态
 *
 * @param  none
 *
 * @return  TRUE:on FALSE:off
 */
BOOL_T app_light_get_switch_state(VOID_T);

VOID_T app_light_set_lp_flag(BOOL_T lp_state);

/**
 * @brief 同步当前开关状态
 *
 * @param none
 * 
 * @return none
 */
VOID_T app_light_switch_state_syn(VOID_T);

/**
 * @brief 清除开关数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_light_reset_switch_state(VOID_T);

/**
 * @brief        控制设备开关
 *
 * @param[in]  state            开关状态
 * @param[in]  is_upload       是否需要上报
 * @param[in]  is_save         是否需要保存
 * 
 * @return none
 */
VOID_T app_light_ctrl_switch_onoff(BOOL_T state, BOOL_T is_upload, BOOL_T is_save);

/**
 * @brief   获取关渐变时间
 *
 * @param[in]   none
 *
 * @return shade_time_ms
 */
UINT_T app_light_get_switch_gradual_off_time(VOID_T);

/**
 * @brief   获取开关渐变时间
 *
 * @param[in]   none
 *
 * @return time_ms
 */
UINT_T app_light_get_switch_gradual_on_time(VOID_T);

#if defined(LIGHT_CFG_GRADUAL_SWITCH_TIME_DP) && (LIGHT_CFG_GRADUAL_SWITCH_TIME_DP)

/**
 * @brief   设置开关渐变时间
 *
 * @param[in]   p_cfg    开关渐变的时间
 *
 * @return none
 */
VOID app_light_set_switch_gradual_time(SWITCH_GRADUAL_TIME_CFG_T *p_cfg);

/**
 * @brief       解析渐变开关dp数据
 *
 * @param[in]   p_dp      dp 数据
 * @param[in]   dp_len    dp 数据长度
 * @param[out]  p_cfg     开关渐变时间
 * 
 * @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
OPERATE_RET app_light_switch_gradual_time_dp_anlysis(IN UCHAR_T *p_dp, USHORT_T dp_len, OUT SWITCH_GRADUAL_TIME_CFG_T *p_cfg);

#endif


#ifdef __cplusplus
}
#endif

#endif /* __APP_LIGHT_SWITCH_H__ */
