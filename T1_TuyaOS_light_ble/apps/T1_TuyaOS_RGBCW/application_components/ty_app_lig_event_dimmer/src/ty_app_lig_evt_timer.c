/**
 * @file ty_app_lig_evt_timer.c
 * @author www.tuya.com
 * @brief ty_app_lig_evt_timer module is used to process light timer event
 * @version 0.1
 * @date 2023-01-29
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */
#include "tuya_app_config.h"
#include "ty_sys.h"

#include "ty_app_lig_module.h"
#include "ty_app_lig_event.h"

#include "ty_app_lig_evt_dev_ctrl.h"
#include "ty_app_lig_evt_paint.h"
#include "ty_app_lig_evt_timer.h"
/***********************************************************
************************macro define************************
***********************************************************/
#define NEED_UPLOAD          TRUE        //需要上报
#define NON_UPLOAD           FALSE       //无需上报

#define NEED_SAVE            TRUE        //需要记忆存储
#define NON_SAVE             FALSE       //无需记忆存储
/***********************************************************
***********************typedef define***********************
***********************************************************/


/***********************************************************
********************function declaration********************
***********************************************************/


/***********************************************************
***********************variable define**********************
***********************************************************/
#if defined(ENABLE_LIGHT_TM_CYCLE) && (ENABLE_LIGHT_TM_CYCLE)
STATIC BOOL_T sg_cycle_tm_switch_cache = FALSE;  //循环定时开始前的开关状态缓存
#endif
STATIC LIGHT_PAINT_T sg_pre_tm_paint_cache;
/***********************************************************
***********************function define**********************
***********************************************************/
STATIC VOID_T __ty_app_lig_timer_enter_paint_mode(LIGHT_PAINT_MODE_E mode, BOOL_T is_upload, BOOL_T is_save)
{
#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT)
    ty_app_lig_enter_paint_mode_prepare();
#endif

    if(FALSE == is_save) {
        app_light_set_temporary_mode(mode, is_upload);
    }else {
        app_light_set_mode(mode);
    }

    return;
}

STATIC VOID_T __ty_app_lig_timer_light_onoff(BOOL_T switch_state, BOOL_T is_upload, BOOL_T is_save)
{
    if(app_light_get_switch_state() == switch_state) {
        return;
    }

    if(FALSE == switch_state) {
        //stop show first if light off
        ty_app_lig_stop_dev_show();
        app_light_ctrl_switch_onoff(FALSE, is_upload, is_save);
    }else {
        app_light_ctrl_switch_onoff(TRUE, is_upload, is_save);
        ty_app_lig_recover_mode_show(app_light_get_running_mode(), app_light_get_switch_gradual_on_time());
    }

    return;
}

STATIC VOID_T __ty_app_lig_timer_paint(BOOL_T switch_state, LIGHT_PAINT_T *p_paint, BOOL_T is_paint_upload, BOOL_T is_save)
{
    UINT_T shade_time_ms = APP_PAINT_SHADE_DEF_TIME;
        
    // set switch state
    if(app_light_get_switch_state() != switch_state) {

        if(FALSE == switch_state) {
            //stop show first if light off
            ty_app_lig_stop_dev_show();
        }else {
            //get gradual time if light on
            shade_time_ms = app_light_get_switch_gradual_on_time(); 
        }

        app_light_ctrl_switch_onoff(switch_state, NEED_UPLOAD, is_save);
    }

    //set paint show
    if(p_paint) {
       #if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT)
       TAL_PR_DEBUG("paint b=%d,t=%d", p_paint->bt.bright, p_paint->bt.temper);
       if(TRUE == switch_state) {
            app_dimmer_ctrl_paint_color(p_paint, shade_time_ms, is_paint_upload, is_save);
       }else {
            app_dimmer_set_cache_paint(p_paint, is_paint_upload, is_save);
       } 
       #endif
    }

    return;
}

/**
 * @brief         处理定时事件
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_timer(APP_EVENT_MSG_S *event)
{
    if(NULL == event) {
        return;
    }

    switch(event->event_id) {
#if defined(ENABLE_LIGHT_TM_COUNT_DOWN) && (ENABLE_LIGHT_TM_COUNT_DOWN) 
        case EVT_LIG_COUNTDOWN_START:{
            UINT_T *time_s = (UINT_T *)event->data;

            ty_app_lig_interrupt_timing();

            app_light_start_count_down_timer(*time_s);
        } break;

        case EVT_LIG_COUNTDOWN_STOP:{
            app_light_stop_count_down_timer();
        } break;
#endif

#if defined(ENABLE_LIGHT_TM_RHYTHM) && (ENABLE_LIGHT_TM_RHYTHM) 
        case EVT_LIG_SET_RHYTHM_TM:{
            app_light_set_rhythm_timer((LIG_TM_RHYTHM_CFG_T *)event->data);
        }
        break;           
        case EVT_LIG_RHYTHM_TM_START:{
            TM_RHYTHM_INFORM_T *p_info = (TM_RHYTHM_INFORM_T *)event->data;
            LIGHT_PAINT_T paint;

            paint.mode = LIGHT_PAINT_MODE_WHITE;
            paint.bt.bright = p_info->bright;
            paint.bt.temper = p_info->temper;
            TAL_PR_NOTICE("rhythm start b=%d,t=%d", paint.bt.bright, paint.bt.temper);
            app_light_rhythm_single_run();    //单次运行，需要关闭生物节律开关和保存、上报
            __ty_app_lig_timer_enter_paint_mode(LIGHT_PAINT_MODE_WHITE, NEED_UPLOAD, NEED_SAVE);
            __ty_app_lig_timer_paint(p_info->switch_state, &paint, NEED_UPLOAD, NEED_SAVE);
        }
        break;           
        case EVT_LIG_RHYTHM_IN_TIME:{
            TM_RHYTHM_INFORM_T *p_info = (TM_RHYTHM_INFORM_T *)event->data;
            LIGHT_PAINT_T paint;

            paint.mode = LIGHT_PAINT_MODE_WHITE;
            paint.bt.bright = p_info->bright;
            paint.bt.temper = p_info->temper;
            TAL_PR_NOTICE("rhythm intime b=%d,t=%d", paint.bt.bright, paint.bt.temper);

            if(app_light_get_switch_state() != p_info->switch_state) {
                __ty_app_lig_timer_paint(p_info->switch_state, &paint, NEED_UPLOAD, NEED_SAVE);
            }else {
                __ty_app_lig_timer_paint(p_info->switch_state, &paint, p_info->is_upload, NON_SAVE);
            }
        }
        break;
#endif

#if defined(ENABLE_LIGHT_TM_SLEEP) && (ENABLE_LIGHT_TM_SLEEP)
        case EVT_LIG_SET_SLEEP_TM:{
            app_light_set_sleep_timer((LIG_TM_SLEEP_CFG_T *)event->data);

            ty_app_lig_recover_mode_show(app_light_get_running_mode(), APP_PAINT_SHADE_DEF_TIME);
        } 
        break;
        case EVT_LIG_SLEEP_TM_START:{
            TM_SLEEP_INFORM_T *p_info = (TM_SLEEP_INFORM_T *)event->data;

            TAL_PR_NOTICE("sleep tm start");
            app_dimmer_get_paint_color(&sg_pre_tm_paint_cache);
            __ty_app_lig_timer_enter_paint_mode(p_info->paint.mode, NEED_UPLOAD, NON_SAVE);
            __ty_app_lig_timer_paint(p_info->switch_state, &p_info->paint, NEED_UPLOAD, NON_SAVE);
        } 
        break;
        case EVT_LIG_SLEEP_TM_IN_TIME: {
            TM_SLEEP_INFORM_T *p_info = (TM_SLEEP_INFORM_T *)event->data;

            TAL_PR_NOTICE("sleep tm in time");
            __ty_app_lig_timer_paint(p_info->switch_state, &p_info->paint, NON_UPLOAD, NON_SAVE);
        } 
        break;
        case EVT_LIG_SLEEP_TM_END: {
            TAL_PR_NOTICE("sleep tm end");
            __ty_app_lig_timer_paint(FALSE, &sg_pre_tm_paint_cache, NEED_UPLOAD, NEED_SAVE);
        }
        break;
#endif

#if defined(ENABLE_LIGHT_TM_WAKE) && (ENABLE_LIGHT_TM_WAKE)
        case EVT_LIG_SET_WAKE_TM:{
            app_light_set_wake_timer((LIG_TM_WAKE_CFG_T *)event->data);

            ty_app_lig_recover_mode_show(app_light_get_running_mode(), APP_PAINT_SHADE_DEF_TIME);
        } 
        break;
        case EVT_LIG_WAKE_TM_START:{
            TM_WAKE_INFORM_T *p_info = (TM_WAKE_INFORM_T *)event->data;

            TAL_PR_NOTICE("wake tm start");
            __ty_app_lig_timer_enter_paint_mode(p_info->paint.mode, NEED_UPLOAD, NON_SAVE);
            __ty_app_lig_timer_paint(p_info->switch_state, &p_info->paint, NEED_UPLOAD, NON_SAVE);
        } 
        break;
        case EVT_LIG_WAKE_TM_GRADUAL:{
            TM_WAKE_INFORM_T *p_info = (TM_WAKE_INFORM_T *)event->data;

            TAL_PR_NOTICE("wake tm gradual");
            __ty_app_lig_timer_paint(p_info->switch_state, &p_info->paint, NON_UPLOAD, NON_SAVE);
        } 
        break;
        case EVT_LIG_WAKE_TM_KEEP: {
            TM_WAKE_INFORM_T *p_info = (TM_WAKE_INFORM_T *)event->data;

            TAL_PR_NOTICE("wake tm keep");
            __ty_app_lig_timer_enter_paint_mode(p_info->paint.mode, NEED_UPLOAD, NEED_SAVE);
            __ty_app_lig_timer_paint(p_info->switch_state, &p_info->paint, NEED_UPLOAD, NEED_SAVE);
        } 
        break;
        case EVT_LIG_WAKE_TM_END: {
            TAL_PR_NOTICE("wake tm end");
            __ty_app_lig_timer_paint(FALSE, NULL, NEED_UPLOAD, NEED_SAVE);
        }
        break;
#endif

#if defined(ENABLE_LIGHT_TM_CYCLE) && (ENABLE_LIGHT_TM_CYCLE) 
        case EVT_LIG_SET_CYCLE_TM: {
            app_light_set_cycle_timer((LIG_TM_CYCLE_CFG_T *)event->data);

            ty_app_lig_recover_mode_show(app_light_get_running_mode(), APP_PAINT_SHADE_DEF_TIME);
        }
        break;
        case EVT_LIG_CYCLE_TM_START:{
            TM_CYCLE_INFORM_T *p_info = (TM_CYCLE_INFORM_T *)event->data;

            sg_cycle_tm_switch_cache = app_light_get_switch_state();
            
             if(LIGHT_PAINT_MODE_INVALID == p_info->paint.mode) {
                /*only ctrl light on/off*/
                __ty_app_lig_timer_light_onoff(p_info->switch_state, NEED_UPLOAD, NON_SAVE);
             }else {
                __ty_app_lig_timer_enter_paint_mode(p_info->paint.mode, NEED_UPLOAD, NON_SAVE);
                __ty_app_lig_timer_paint(p_info->switch_state, &p_info->paint, NEED_UPLOAD, NON_SAVE);
             }  
        }
        break;
        case EVT_LIG_CYCLE_TM_IN_TIME:{
            TM_CYCLE_INFORM_T *p_info = (TM_CYCLE_INFORM_T *)event->data;

            if(LIGHT_PAINT_MODE_INVALID == p_info->paint.mode) {
                /*only ctrl light on/off*/
                __ty_app_lig_timer_light_onoff(p_info->switch_state, NEED_UPLOAD, NON_SAVE);
            }else {
                __ty_app_lig_timer_paint(p_info->switch_state, &p_info->paint, NEED_UPLOAD, NON_SAVE);
            }
        }
        break;
        case EVT_LIG_CYCLE_TM_END:{
            //recover switch state 
            __ty_app_lig_timer_light_onoff(sg_cycle_tm_switch_cache, NEED_UPLOAD, NEED_SAVE);
        }
        break;
#endif
#if defined(ENABLE_LIGHT_TM_RANDOM) && (ENABLE_LIGHT_TM_RANDOM) 
        case EVT_LIG_SET_RANDOM_TM: {
            app_light_set_random_timer((LIG_TM_RANDOM_CFG_T *)event->data);

            ty_app_lig_recover_mode_show(app_light_get_running_mode(), APP_PAINT_SHADE_DEF_TIME);
        }
        break;
        case EVT_LIG_RANDOM_TM_START:{
            TM_RANDOM_INFORM_T *p_info = (TM_RANDOM_INFORM_T *)event->data;

            TAL_PR_NOTICE("random tm start");
            if(LIGHT_PAINT_MODE_INVALID == p_info->paint.mode) {
                __ty_app_lig_timer_light_onoff(TRUE, NEED_UPLOAD, NON_SAVE);
            }else {
                __ty_app_lig_timer_enter_paint_mode(p_info->paint.mode, NEED_UPLOAD, NON_SAVE);
                __ty_app_lig_timer_paint(TRUE, &p_info->paint, NEED_UPLOAD, NON_SAVE);
            }
        }
        break;
        case EVT_LIG_RANDOM_TM_END:{
            TAL_PR_NOTICE("random tm end");
            __ty_app_lig_timer_light_onoff(FALSE, NEED_UPLOAD, NEED_SAVE);
        }
        break;
#endif
        default:
            TAL_PR_ERR("not support timer event:0X%X", event->event_id);
        break;
    }

    return;
}

/**
 * @brief  打断所有正在运行的高级定时任务
 *
 * @param  none
 *
 * @return none
 */
VOID_T ty_app_lig_interrupt_timing(VOID_T)
{
    TAL_PR_DEBUG("all adv timer stop");

#if defined(ENABLE_LIGHT_TM_RHYTHM) && (ENABLE_LIGHT_TM_RHYTHM) 
    app_light_stop_today_rhythm_timer();
#endif

#if defined(ENABLE_LIGHT_TM_SLEEP) && (ENABLE_LIGHT_TM_SLEEP)
    app_light_stop_timing_sleep_timer();
#endif

#if defined(ENABLE_LIGHT_TM_WAKE) && (ENABLE_LIGHT_TM_WAKE)
    app_light_stop_timing_wake_timer();
#endif

#if defined(ENABLE_LIGHT_TM_CYCLE) && (ENABLE_LIGHT_TM_CYCLE) 
    if(TRUE == app_light_is_cycle_timer_timing()) {
        //保存当前的开关状态
        TAL_PR_DEBUG("save curr switch state:%d", app_light_get_switch_state());
        app_light_ctrl_switch_onoff(app_light_get_switch_state(), NON_UPLOAD, NEED_SAVE);
    }

    app_light_stop_timing_cycle_timer();
#endif

#if defined(ENABLE_LIGHT_TM_RANDOM) && (ENABLE_LIGHT_TM_RANDOM) 
    app_light_stop_timing_random_timer();
#endif

    return;
}

/**
 * @brief  清空所有定时数据
 *
 * @param  none
 *
 * @return none
 */
VOID_T ty_app_lig_clear_timer_data(VOID_T)
{
#if defined(ENABLE_LIGHT_TM_RHYTHM) && (ENABLE_LIGHT_TM_RHYTHM) 
    app_light_tm_rhythm_reset_data();
#endif

#if defined(ENABLE_LIGHT_TM_SLEEP) && (ENABLE_LIGHT_TM_SLEEP)
    app_light_tm_sleep_reset_data();
#endif

#if defined(ENABLE_LIGHT_TM_WAKE) && (ENABLE_LIGHT_TM_WAKE)
    app_light_tm_wake_reset_data();
#endif

#if defined(ENABLE_LIGHT_TM_CYCLE) && (ENABLE_LIGHT_TM_CYCLE) 
    app_light_tm_cycle_reset_data();
#endif

#if defined(ENABLE_LIGHT_TM_RANDOM) && (ENABLE_LIGHT_TM_RANDOM) 
    app_light_tm_random_reset_data();
#endif

    return;
}

/**
 * @brief  同步定时数据
 *
 * @param  none
 *
 * @return none
 */
VOID_T ty_app_lig_timer_syn(VOID_T)
{
#if defined(ENABLE_LIGHT_TM_COUNT_DOWN) && (ENABLE_LIGHT_TM_COUNT_DOWN) 
    app_light_tm_count_down_syn();
#endif

#if defined(ENABLE_LIGHT_TM_RHYTHM) && (ENABLE_LIGHT_TM_RHYTHM) 
    app_light_tm_rhythm_syn();
#endif

#if defined(ENABLE_LIGHT_TM_SLEEP) && (ENABLE_LIGHT_TM_SLEEP)
    app_light_tm_sleep_syn();
#endif

#if defined(ENABLE_LIGHT_TM_WAKE) && (ENABLE_LIGHT_TM_WAKE)
    app_light_tm_wake_syn();
#endif

#if defined(ENABLE_LIGHT_TM_CYCLE) && (ENABLE_LIGHT_TM_CYCLE) 
    app_light_tm_cycle_syn();
#endif

#if defined(ENABLE_LIGHT_TM_RANDOM) && (ENABLE_LIGHT_TM_RANDOM) 
    app_light_tm_random_syn();
#endif

    return;
}

/**
 * @brief 检查当前是否处于任何定时模式下（包括节奏/睡眠/唤醒/循环/随机定时）
 * 
 * @return BOOL_T 返回TRUE表示当前处于定时状态，FALSE表示所有定时均未开启
 */
BOOL_T ty_app_lig_get_is_timing(VOID_T)
{
    BOOL_T is_timing = FALSE;

#if defined(ENABLE_LIGHT_TM_RHYTHM) && (ENABLE_LIGHT_TM_RHYTHM)
    is_timing = app_light_rhythm_is_in_time();
    TAL_PR_DEBUG("rhythm is in time:%d",is_timing);
    if(is_timing){
        return TRUE;
    }
#endif

#if defined(ENABLE_LIGHT_TM_SLEEP) && (ENABLE_LIGHT_TM_SLEEP)
    is_timing = app_light_tm_sleep_is_timing();
    TAL_PR_DEBUG("tm sleep is timing:%d",is_timing);
    if(is_timing){
        return TRUE;
    }
#endif

#if defined(ENABLE_LIGHT_TM_WAKE) && (ENABLE_LIGHT_TM_WAKE)
    is_timing = app_light_tm_wake_is_timing();
    TAL_PR_DEBUG("tm wake is timing:%d",is_timing);
    if(is_timing){
        return TRUE;
    }
#endif

#if defined(ENABLE_LIGHT_TM_CYCLE) && (ENABLE_LIGHT_TM_CYCLE)
    is_timing = app_light_is_cycle_timer_timing();
    TAL_PR_DEBUG("cycle timer timing:%d",is_timing);
    if(is_timing){
        return TRUE;
    }
#endif

#if defined(ENABLE_LIGHT_TM_RANDOM) && (ENABLE_LIGHT_TM_RANDOM)
    is_timing = app_light_is_random_timer_timing();
    TAL_PR_DEBUG("is random timer timing:%d",is_timing);
    if(is_timing){
        return TRUE;
    }
#endif

    return is_timing;
}