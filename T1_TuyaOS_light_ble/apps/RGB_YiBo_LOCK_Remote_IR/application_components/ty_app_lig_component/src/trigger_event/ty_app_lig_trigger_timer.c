/**
 * @file ty_app_lig_trigger_timer.c
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-04-17
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#include "tuya_app_config.h"
#include "ty_sys.h"

#include "ty_app_lig_event.h"
#include "ty_app_lig_module.h"
#include "ty_app_lig_trigger_timer.h"

/***********************************************************
*********************** macro define ***********************
***********************************************************/


/***********************************************************
********************** typedef define **********************
***********************************************************/


/***********************************************************
********************** variable define *********************
***********************************************************/


/***********************************************************
********************** function define *********************
***********************************************************/
#if defined(ENABLE_LIGHT_TM_COUNT_DOWN) && (ENABLE_LIGHT_TM_COUNT_DOWN) 
/**
 * @brief      循环定时时间到达后触发相应事件
 *
 * @param  none
 *
 * @return none
 */
VOID_T ty_app_lig_count_down_trigger(VOID_T)
{
    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_SWITCH_TRIG, NULL, 0);
}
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
VOID_T ty_app_lig_tm_rhythm_trigger(TM_RHYTHM_INFORM_T *p_info, LIG_TM_RHYTHM_STATE_E tm_state)
{
    if(TM_RHYTHM_STATE_START == tm_state) {
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_RHYTHM_TM_START, p_info, SIZEOF(TM_RHYTHM_INFORM_T));  
    }else {
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_RHYTHM_IN_TIME, p_info, SIZEOF(TM_RHYTHM_INFORM_T)); 
    }
}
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
BOOL_T ty_app_lig_tm_sleep_trigger(TM_SLEEP_INFORM_T *p_info, LIG_TM_SLEEP_STATE_E tm_state)
{
    if(LIG_TM_SLEEP_STATE_START == tm_state) {
        if(FALSE == app_light_get_switch_state()) {
            TAL_PR_NOTICE("now is off, sleep timer delay");
            return FALSE;
        }
    }

    if(LIG_TM_SLEEP_STATE_START == tm_state) {
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SLEEP_TM_START, (VOID *)p_info, SIZEOF(TM_SLEEP_INFORM_T));

    }else if(LIG_TM_SLEEP_STATE_RUNNING == tm_state) {
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SLEEP_TM_IN_TIME, (VOID *)p_info, SIZEOF(TM_SLEEP_INFORM_T));

    }else if(LIG_TM_SLEEP_STATE_END == tm_state) {
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SLEEP_TM_END, NULL, 0);

    }else {
        ;
    } 

    return TRUE;
}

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
BOOL_T ty_app_lig_tm_wake_trigger(TM_WAKE_INFORM_T *p_info, LIG_TM_WAKE_STATE_E tm_state)
{
    if(LIG_TM_WAKE_STATE_START == tm_state) {
        if(TRUE == app_light_get_switch_state()) {
            TAL_PR_NOTICE("now is on, wake timer delay");
            return FALSE;
        }
    }    
    
    if(LIG_TM_WAKE_STATE_START == tm_state) {
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_WAKE_TM_START, (VOID *)p_info, SIZEOF(TM_WAKE_INFORM_T));

    }else if(LIG_TM_WAKE_STATE_GRADUAL == tm_state) {
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_WAKE_TM_GRADUAL, (VOID *)p_info, SIZEOF(TM_WAKE_INFORM_T));

    }else if(LIG_TM_WAKE_STATE_KEEP == tm_state) {
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_WAKE_TM_KEEP, (VOID *)p_info, SIZEOF(TM_WAKE_INFORM_T));

    }else if(LIG_TM_WAKE_STATE_RECOVER == tm_state) {
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_WAKE_TM_END, NULL, 0);
    }    

    return TRUE;
}
#endif

#if defined(ENABLE_LIGHT_TM_CYCLE) && (ENABLE_LIGHT_TM_CYCLE) 
/**
 * @brief      循环定时时间到达后触发相应事件
 *
 * @param[in] : p_infor          定时相关信息
 * @param[in] : tm_state         定时器状态
 *
 * @return none
 */
VOID_T ty_app_lig_tm_cycle_trigger(TM_CYCLE_INFORM_T *p_infor, LIG_TM_CYCLE_STATE_E tm_state)
{
    if(NULL == p_infor && tm_state != LIG_TM_CYCLE_STATE_END) {
        return;
    }

    if(LIG_TM_CYCLE_STATE_START == tm_state) {
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_CYCLE_TM_START, (VOID *)p_infor, SIZEOF(TM_CYCLE_INFORM_T));

    }else if(LIG_TM_CYCLE_STATE_RUNNING == tm_state) {
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_CYCLE_TM_IN_TIME, (VOID *)p_infor, SIZEOF(TM_CYCLE_INFORM_T));

    }else if(LIG_TM_CYCLE_STATE_END == tm_state) {
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_CYCLE_TM_END, NULL, 0);

    }else {
        ;
    }

    return;
}
#endif

#if defined(ENABLE_LIGHT_TM_RANDOM) && (ENABLE_LIGHT_TM_RANDOM) 
/**
 * @brief      随机定时时间到达后触发相应事件
 *
 * @param[in] : p_infor          定时相关信息
 * @param[in] : tm_state         定时器状态
 *
 * @return none
 */
VOID_T ty_app_lig_tm_random_trigger(TM_RANDOM_INFORM_T *p_infor, LIG_TM_RANDOM_STATE_E tm_state)
{
    if(LIG_TM_RANDOM_STATE_START == tm_state) {
        if(NULL == p_infor) {
            return;
        }

        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_RANDOM_TM_START, (VOID *)p_infor, SIZEOF(TM_RANDOM_INFORM_T));

    }else if(LIG_TM_RANDOM_STATE_END == tm_state) {
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_RANDOM_TM_END, NULL, 0);
        
    }else {
        ;
    }

    return;
}
#endif