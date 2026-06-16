/**
 * @file ty_app_lig_trigger_timer.h
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-04-17
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __TY_APP_LIG_TRIGGER_TIMER_H__
#define __TY_APP_LIG_TRIGGER_TIMER_H__

#include "tuya_cloud_types.h"
#include "tuya_app_config.h"
#include "ty_app_lig_module.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*********************** macro define ***********************
***********************************************************/


/***********************************************************
********************** typedef define **********************
***********************************************************/


/***********************************************************
******************* function declaration *******************
***********************************************************/
#if defined(ENABLE_LIGHT_TM_COUNT_DOWN) && (ENABLE_LIGHT_TM_COUNT_DOWN) 
/**
 * @brief      循环定时时间到达后触发相应事件
 *
 * @param  none
 *
 * @return none
 */
VOID_T ty_app_lig_count_down_trigger(VOID_T);
#endif

#if defined(ENABLE_LIGHT_TM_RHYTHM) && (ENABLE_LIGHT_TM_RHYTHM) 
/**
 * @brief      生物节律定时时间到达后触发相应事件
 *
 * @param[in] : p_infor          定时相关信息
 * @param[in] : tm_state         定时器状态
 *
 * @return none
 */
VOID_T ty_app_lig_tm_rhythm_trigger(TM_RHYTHM_INFORM_T *p_info, LIG_TM_RHYTHM_STATE_E tm_state);
#endif

#if defined(ENABLE_LIGHT_TM_SLEEP) && (ENABLE_LIGHT_TM_SLEEP)
/**
 * @brief      睡眠定时时间到达后触发相应事件
 *
 * @param[in] : p_infor          定时相关信息
 * @param[in] : tm_state         定时器状态
 *
 * @return 如果第一次触发时当前状态已经为关灯状态则返回FALSE，取消本次定时，延迟至下一次
 */
BOOL_T ty_app_lig_tm_sleep_trigger(TM_SLEEP_INFORM_T *p_info, LIG_TM_SLEEP_STATE_E tm_state);
#endif

#if defined(ENABLE_LIGHT_TM_WAKE) && (ENABLE_LIGHT_TM_WAKE)
/**
 * @brief      唤醒定时时间到达后触发相应事件
 *
 * @param[in] : p_infor          定时相关信息
 * @param[in] : tm_state         定时器状态
 *
 * @return 如果第一次触发时当前状态已经为关灯状态则返回FALSE，取消本次定时，延迟至下一次
 */
BOOL_T ty_app_lig_tm_wake_trigger(TM_WAKE_INFORM_T *p_info, LIG_TM_WAKE_STATE_E tm_state);
#endif

#if defined(ENABLE_LIGHT_TM_CYCLE) && (ENABLE_LIGHT_TM_CYCLE) 
/**
 * @brief      循环定时时间到达后触发相应事件
 *
 * @param[in] : p_infor          定时相关信息
 * @param[in] : tm_state         定时器状态
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_tm_cycle_trigger(TM_CYCLE_INFORM_T *p_infor, LIG_TM_CYCLE_STATE_E tm_state);
#endif

#if defined(ENABLE_LIGHT_TM_RANDOM) && (ENABLE_LIGHT_TM_RANDOM) 
/**
 * @brief      随机定时时间到达后触发相应事件
 *
 * @param[in] : p_infor          定时相关信息
 * @param[in] : tm_state         定时器状态
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_tm_random_trigger(TM_RANDOM_INFORM_T *p_infor, LIG_TM_RANDOM_STATE_E tm_state);
#endif

#ifdef __cplusplus
}
#endif

#endif /* __TY_APP_LIG_TRIGGER_TIMER_H__ */
