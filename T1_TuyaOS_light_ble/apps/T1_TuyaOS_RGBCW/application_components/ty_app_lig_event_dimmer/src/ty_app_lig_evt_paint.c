/**
 * @file ty_app_lig_evt_paint.c
 * @author www.tuya.com
 * @brief ty_app_lig_evt_colour module is used to process dimmable, infrared induction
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

#include "ty_app_lig_evt_timer.h"
#include "ty_app_lig_evt_paint.h"
/***********************************************************
************************macro define************************
***********************************************************/


/***********************************************************
***********************typedef define***********************
***********************************************************/


/***********************************************************
********************function declaration********************
***********************************************************/


/***********************************************************
***********************variable define**********************
***********************************************************/


/***********************************************************
***********************function define**********************
***********************************************************/
#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT) 

/**
 * @brief  进入调光调色模式前期处理
 *
 *
 * @return none
 */
VOID_T ty_app_lig_enter_paint_mode_prepare(VOID_T)
{
    if(TRUE == app_dimmer_paint_is_running()) {
        TAL_PR_DEBUG("now is painting");
        return;
    }

#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
    app_dimmer_exit_scene();
#endif

#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
    app_dimmer_exit_music();
#endif

    return;
}

/**
 * @brief         处理调光事件（调亮度/色温）
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_white(APP_EVENT_MSG_S *event)
{
    LIGHT_PAINT_T paint_white = {0};

    if(NULL == event) {
        return;
    }

    ty_app_lig_enter_paint_mode_prepare();

    //退出按键准备
    #if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
    app_dimmer_exit_button_ctrl_prepare();
    #endif

    if(event->event_id != EVT_LIG_WHITE_RT_CTRL) {
        if(LIGHT_MODE_WHITE != app_light_get_memory_mode()) {
            app_light_set_mode(LIGHT_MODE_WHITE);
        }
    }

    paint_white.mode = LIGHT_PAINT_MODE_WHITE;

    switch(event->event_id) {
        case EVT_LIG_SET_BRIGHT:{
            USHORT_T *p_bright = ((USHORT_T *)event->data);

            //打断所有定时
            ty_app_lig_interrupt_timing(); 

            if(TRUE == app_light_get_switch_state()) {
                #if defined(ENABLE_DIMMING_PAINT_WHITE_CONTROL) && (ENABLE_DIMMING_PAINT_WHITE_CONTROL)
                app_dimmer_paint_white(*p_bright, APP_DIMMER_COLOR_VAL_MASK);
                #endif
            }else {
                paint_white.bt.bright = *p_bright;
                paint_white.bt.temper = APP_DIMMER_COLOR_VAL_MASK;
                app_dimmer_set_cache_paint(&paint_white, TRUE, TRUE);
            }
        }
        break;
        case EVT_LIG_SET_TEMPER:{
            USHORT_T *p_temper = ((USHORT_T *)event->data);

            //打断所有定时
            ty_app_lig_interrupt_timing(); 

            //退出按键准备
            #if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
            app_dimmer_exit_button_ctrl_prepare();
            #endif

            if(TRUE == app_light_get_switch_state()) {
                #if defined(ENABLE_DIMMING_PAINT_WHITE_CONTROL) && (ENABLE_DIMMING_PAINT_WHITE_CONTROL)
                app_dimmer_paint_white(APP_DIMMER_COLOR_VAL_MASK, *p_temper);
                #endif
            }else {
                paint_white.bt.bright = APP_DIMMER_COLOR_VAL_MASK;
                paint_white.bt.temper = *p_temper;
                app_dimmer_set_cache_paint(&paint_white, TRUE, TRUE);
            }
        }
        break;
        case EVT_LIG_WHITE_RT_CTRL:{
            DIMMER_PAINT_CFG_T *p_cfg = ((DIMMER_PAINT_CFG_T *)event->data);

            if(FALSE == app_light_get_switch_state()) {
                TAL_PR_NOTICE("lig is off");
                break;
            }

            //暂停今天的生物节律
            #if defined(ENABLE_LIGHT_TM_RHYTHM) && (ENABLE_LIGHT_TM_RHYTHM)
            TAL_PR_DEBUG("stop today rhythm");
            app_light_stop_today_rhythm_timer();
            #endif

            #if defined(ENABLE_DIMMING_PAINT_WHITE_CONTROL) && (ENABLE_DIMMING_PAINT_WHITE_CONTROL)
            app_dimmer_realtime_paint_white(&p_cfg->paint.bt, p_cfg->shade_time_ms);
            #endif
        }
        break;
        case EVT_LIG_WHITE_GAMMA_DEBUG:{
            DIMMER_PAINT_CFG_T *p_cfg = ((DIMMER_PAINT_CFG_T *)event->data);
            
            if(FALSE == app_light_get_switch_state()) {
                TAL_PR_NOTICE("lig is off");
                break;
            }

            //打断所有定时
            ty_app_lig_interrupt_timing(); 
            #if defined(ENABLE_DIMMING_PAINT_WHITE_CONTROL) && (ENABLE_DIMMING_PAINT_WHITE_CONTROL)
            app_dimmer_gamma_debug_white(&p_cfg->paint.bt, p_cfg->shade_time_ms);
            #endif
        }
        break;
        default:
            TAL_PR_ERR("not support paint white event:0X%X", event->event_id);
        return;
    }

    return;
}

/**
 * @brief         处理调色/彩光事件
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_color(APP_EVENT_MSG_S *event)
{
    LIGHT_PAINT_T paint_color = {0};

    if(NULL == event) {
        return;
    }

    ty_app_lig_enter_paint_mode_prepare();

    //退出按键准备
    #if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
    app_dimmer_exit_button_ctrl_prepare();
    #endif

    if(event->event_id != EVT_LIG_COLOR_RT_CTRL) {
        if(LIGHT_MODE_COLOR != app_light_get_memory_mode()) {
            app_light_set_mode(LIGHT_MODE_COLOR);
        }
    }

    paint_color.mode = LIGHT_PAINT_MODE_COLOR;

    switch(event->event_id) {
        case EVT_LIG_SET_HSV:{
            COLOR_HSV_T *p_hsv = (COLOR_HSV_T *)event->data;

            //打断所有定时
            ty_app_lig_interrupt_timing();

            if(TRUE == app_light_get_switch_state()) {
                #if defined(ENABLE_DIMMING_PAINT_COLOR_CONTROL) && (ENABLE_DIMMING_PAINT_COLOR_CONTROL)
                app_dimmer_paint_color(p_hsv);
                #endif
            }else {
                memcpy(&paint_color.hsv, p_hsv, SIZEOF(COLOR_HSV_T));
                app_dimmer_set_cache_paint(&paint_color, TRUE, TRUE);
            }
        }
        break;

        case EVT_LIG_SET_HUE_SAT:{
            // LIG_SMEAR_CFG_T *p_smear_cfg = (LIG_SMEAR_CFG_T *)event->data;
            // app_pixels_enter_smear(p_smear_cfg);
        }
        break;

        case EVT_LIG_COLOR_RT_CTRL:{
            DIMMER_PAINT_CFG_T *p_cfg = ((DIMMER_PAINT_CFG_T *)event->data);

            if(FALSE == app_light_get_switch_state()) {
                TAL_PR_NOTICE("lig is off");
                break;
            }

            //暂停今天的生物节律
            #if defined(ENABLE_LIGHT_TM_RHYTHM) && (ENABLE_LIGHT_TM_RHYTHM)
            TAL_PR_DEBUG("stop today rhythm");
            app_light_stop_today_rhythm_timer();
            #endif
            #if defined(ENABLE_DIMMING_PAINT_COLOR_CONTROL) && (ENABLE_DIMMING_PAINT_COLOR_CONTROL)
            app_dimmer_realtime_paint_color(&p_cfg->paint.hsv, p_cfg->shade_time_ms);
            #endif
        }
        break;

        case EVT_LIG_COLOR_GAMMA_DEBUG:{
            DIMMER_PAINT_CFG_T *p_cfg = ((DIMMER_PAINT_CFG_T *)event->data);

            if(FALSE == app_light_get_switch_state()) {
                TAL_PR_NOTICE("lig is off");
                break;
            }

            //打断所有定时
            ty_app_lig_interrupt_timing(); 
            #if defined(ENABLE_DIMMING_PAINT_COLOR_CONTROL) && (ENABLE_DIMMING_PAINT_COLOR_CONTROL)
            app_dimmer_gamma_debug_color(&p_cfg->paint.hsv, p_cfg->shade_time_ms);
            #endif
        }
        break;

        default:
            TAL_PR_ERR("not support paint color event:0X%X", event->event_id);
        return;
    }

    return;
}

#else 

/**
 * @brief  进入调光调色模式
 *
 * @param  mode: 白光/彩光
 *
 * @return none
 */
VOID_T ty_app_lig_start_paint_mode(LIGHT_PAINT_MODE_E mode)
{
    return;
}

/**
 * @brief         处理调光事件（调亮度/色温）
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_white(APP_EVENT_MSG_S *event)
{
    TAL_PR_ERR("light white paint event not support!");

    return;   
}


/**
 * @brief         处理调色/彩光事件
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_color(APP_EVENT_MSG_S *event)
{
    TAL_PR_ERR("light color paint event not support!");

    return;
}

#endif