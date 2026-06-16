/**
 * @file app_light_night.h
 * @author www.tuya.com
 * @brief app_light_night module is used to control device night led switch on/off
 * @version 0.1
 * @date 2025-03-26
 *
 * @copyright Copyright (c) tuya.inc 2025
 *
 */

#ifndef __APP_LIGHT_NIGHT_H__
#define __APP_LIGHT_NIGHT_H__

#include "tuya_cloud_types.h"
#include "tuya_app_config.h"

#ifdef __cplusplus
extern "C" {
#endif

#if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)

/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef UCHAR_T LAST_SWITCH_STATE_BIT_E;
#define LAST_SWITCH_BIT  0
#define LAST_NIGHT_BIT   7
#define LAST_SWITCH_MAX  8

/***********************************************************
********************function declaration********************
***********************************************************/
#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
/**
 * @brief      设置最后关灯前的开关状态
 *
 * @param[in]  none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_last_switch(LAST_SWITCH_STATE_BIT_E bit);


/**
 * @brief      读取最后关灯前的开关状态
 *
 * @param[in]  none
 * 
 * @return LAST_SWITCH_STATE_BIT_E
 */
LAST_SWITCH_STATE_BIT_E app_light_get_memory_last_switch(VOID_T);

#endif

/**
 * @brief 夜灯功能配置
 *
 * @param[in]  enable  是否使能夜灯
 * @param[in]  pin     夜灯引脚
 * @param[in]  lv      引脚有效电平
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_night_pin_cfg(BOOL_T enable, UCHAR_T pin, BOOL_T lv);


/**
 * @brief 夜灯初始化
 * 
 * @param[in]  none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_night_init(VOID_T);


/**
 * @brief       设置夜灯
 *
 * @param[in]   state TRUE:open  FALSE:close
 * 
 * @return
 */
VOID_T app_light_set_night_state(BOOL_T state);


/**
 * @brief       设置夜灯缓存
 *
 * @param[in]   status TRUE:open  FALSE:close
 * 
 * @return
 */
VOID_T app_light_set_cache_night_state(BOOL_T state);


/**
 * @brief       控制夜灯
 *
 * @param[in]   none
 * 
 * @return
 */
VOID_T app_light_ctrl_night_state(VOID_T);


/**
 * @brief  获取夜灯状态
 *
 * @param   none
 *
 * @return  TRUE:on FALSE:off
 */
BOOL_T app_light_get_night_state(VOID_T);


/**
 * @brief     获取夜灯记忆的状态
 *     
 * @param     none
 * 
 * @return    TRUE:on  FALSE:off
 */
BOOL_T app_light_get_memory_night_state(VOID_T);


/**
 * @brief  获取夜灯是否使能
 *
 * @param   none
 *
 * @return  TRUE:enable  FALSE:disable
 */
BOOL_T app_light_get_night_enable(VOID_T);


/**
 * @brief  同步夜灯状态
 *
 * @param   none
 *
 * @return
 */
VOID_T app_light_night_syn(VOID_T);


/**
 * @brief  重置夜灯数据
 *
 * @param   none
 *
 * @return
 */
VOID_T app_light_night_reset_state(VOID_T);

#endif


#ifdef __cplusplus
}
#endif

#endif /* __APP_LIGHT_NIGHT_H__ */
