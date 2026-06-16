/**
 * @file ty_app_lig_evt_timer.h
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-04-03
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __TY_APP_LIG_EVT_TIMER_H__
#define __TY_APP_LIG_EVT_TIMER_H__

#include "tuya_cloud_types.h"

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
/**
 * @brief  打断所有正在运行的定时任务
 *
 * @param  none
 *
 * @return none
 */
VOID_T ty_app_lig_interrupt_timing(VOID_T);

/**
 * @brief  清空所有定时数据
 *
 * @param  none
 *
 * @return none
 */
VOID_T ty_app_lig_clear_timer_data(VOID_T);

/**
 * @brief  同步定时数据
 *
 * @param  none
 *
 * @return none
 */
VOID_T ty_app_lig_timer_syn(VOID_T);

/**
 * @brief 检查当前是否处于任何定时模式下（包括节奏/睡眠/唤醒/循环/随机定时）
 * 
 * @return BOOL_T 返回TRUE表示当前处于定时状态，FALSE表示所有定时均未开启
 */
BOOL_T ty_app_lig_get_is_timing(VOID_T);

#ifdef __cplusplus
}
#endif

#endif /* __TY_APP_LIG_EVT_TIMER_H__ */
