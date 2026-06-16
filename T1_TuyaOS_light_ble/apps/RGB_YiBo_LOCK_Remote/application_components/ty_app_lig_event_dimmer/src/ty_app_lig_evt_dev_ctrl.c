/**
 * @file ty_app_lig_evt_dev_ctrl.c
 * @author www.tuya.com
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
#include "ty_app_lig_evt_dev_ctrl.h"
#include "ty_app_lig_evt_remote_private.h"
/***********************************************************
************************macro define************************
***********************************************************/


/***********************************************************
***********************typedef define***********************
***********************************************************/

/***********************************************************
***********************variable define**********************
***********************************************************/


/***********************************************************
***********************function define**********************
***********************************************************/

STATIC VOID_T __ty_app_lig_app_reset(VOID)
{
    app_light_reset_switch_state();

    app_light_reset_mode();

    app_light_reset_startup_show();

#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT) 
    app_dimmer_paint_reset_data();
#endif

#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE) 
    app_dimmer_scene_reset_data();
#endif

#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
    app_dimmer_music_reset_data();
#endif

#if defined(ENABLE_LIGHT_TIMER) && (ENABLE_LIGHT_TIMER) 
    ty_app_lig_clear_timer_data();
#endif

#if defined(ENABLE_DEV_RESET_POWER_ON) && (ENABLE_DEV_RESET_POWER_ON)
    #if defined(ENABLE_LIGHT_NET_ACTIVE_RECORD) && (ENABLE_LIGHT_NET_ACTIVE_RECORD)
    app_clear_dev_active_status();
    #endif
#endif

#if defined(ENABLE_LIGHT_BLE_REMOTE) && (ENABLE_LIGHT_BLE_REMOTE)
    ty_remote_favorite_erase_data(REMOTE_FAVORITE_FILE);
#endif

#if defined(ENABLE_LIGHT_FFC_REMOTE) && (ENABLE_LIGHT_FFC_REMOTE)
    ty_remote_favorite_erase_data(REMOTE_FAVORITE_FILE);
    app_clear_ffc_enable_status();
#endif

#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
    #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
    app_dimmer_scene_speed_data_erase();
    #endif
#endif


    return;
}

//总开关控制
VOID_T ty_app_lig_ctrl_switch(BOOL_T state)
{
    if(app_light_get_switch_state() == state) {
        TAL_PR_NOTICE("switch is same=%d", state);
        return;
    }

    //打断高级定时任务
    ty_app_lig_interrupt_timing();

    //退出按键准备
    #if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
    app_dimmer_exit_button_ctrl_prepare();
    #endif

#if defined(ENABLE_LIGHT_TM_COUNT_DOWN) && (ENABLE_LIGHT_TM_COUNT_DOWN)
    //开关控制,停止倒计时任务
    app_light_stop_count_down_timer();
#endif

    if(TRUE == state) {
        //先打开总开关
        app_light_set_switch_state(state);

        ty_app_lig_recover_mode_show(app_light_get_memory_mode(), app_light_get_switch_gradual_on_time());

    } else {
        ty_app_lig_stop_dev_show();
    
        //最后关闭总开关
        app_light_set_switch_state(state);
    }

    return;
}

//同步设备状态
STATIC VOID_T __ty_app_lig_syn_dev_state(VOID_T)
{
    app_light_switch_state_syn();

    app_light_mode_syn();

#if defined(ENABLE_LIGHT_POR_DND) && (ENABLE_LIGHT_POR_DND) 
    app_light_por_dnd_syn();
#endif

#if defined(ENABLE_LIGHT_DYNAMICALLY_CFG_STARTUP_SHOW) && (ENABLE_LIGHT_DYNAMICALLY_CFG_STARTUP_SHOW)
    app_light_dynamically_cfg_startup_show_syn();
#endif

#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT) 
    app_dimmer_paint_syn();
#endif

#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE) 
#if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
    app_dimmer_scene_syn();
#endif
#if defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
    app_dimmer_candle_scene_syn();
#endif
#endif

#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
    app_dimmer_music_syn();
#endif

#if defined(ENABLE_LIGHT_TIMER) && (ENABLE_LIGHT_TIMER) 
    ty_app_lig_timer_syn();
#endif

    return;
}

//启动开关状态
STATIC VOID_T __ty_app_lig_dev_startup_status_show(VOID_T)
{
    BOOL_T startup_switch_state = FALSE;
    LIGHT_MODE_E startup_mode = LIGHT_MODE_WHITE;
    UINT_T on_shade_ms = 0;
    UINT_T startup_shade_ms = 400;
    LIG_STARTUP_SHOW_T startup_show = {0};

    startup_switch_state = app_light_get_startsup_switch_state(app_light_get_memory_switch_state());

    app_light_get_startup_show(&startup_show);

    TAL_PR_DEBUG("startup switch:%d tp:%d", startup_switch_state, startup_show.tp);

    switch(startup_show.tp) {
        #if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
        case LIG_STARTUP_SHOW_MEMORY:
            startup_mode = app_light_get_memory_mode();

            #if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT)
            app_dimmer_paint_recover_memory_data();
            #endif 

            #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE) 
            app_dimmer_scene_recover_memory_data();
            #endif

            #if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC) 
            app_dimmer_music_recover_memory_data();
            #endif 
        break;
        #endif
        case LIG_STARTUP_SHOW_USER:
            startup_mode = startup_show.show.mode;

            #if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT)
            app_dimmer_set_cache_paint(&startup_show.show, FALSE, FALSE);
            #endif 

            #if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
            #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE) 
            app_dimmer_scene_recover_memory_data();
            #endif

            #if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC) 
            app_dimmer_music_recover_memory_data();
            #endif 
            #endif
        break;
        default:
            /* LIG_STARTUP_SHOW_DEFAULT and other type*/
            startup_mode = app_light_get_default_mode();

            #if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT)
            app_dimmer_paint_recover_default_data();
            #endif 

            #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE) 
            app_dimmer_scene_recover_default_data();
            #endif

            #if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC) 
            app_dimmer_music_recover_default_data();
            #endif  
        break;
    }

    app_light_set_switch_state(startup_switch_state);
    
    //start show
    on_shade_ms = app_light_get_switch_gradual_on_time();
    startup_shade_ms = (on_shade_ms > 400) ? 400 : on_shade_ms;
    ty_app_lig_recover_mode_show(startup_mode, startup_shade_ms);

    return;
}

/**
 * @brief        选择模式恢复显示
 *
 * @param   mode                 工作模式
 * @param   paint_shade_tm_ms    调光调色渐变时间 
 *                               APP_PAINT_SHADE_DEF_TIME 使用默认的调光调色渐变时间
 *
 * @return none
 */
VOID_T ty_app_lig_recover_mode_show(LIGHT_MODE_E mode, UINT_T shade_time_ms)
{
    app_light_set_mode(mode);

    if(FALSE == app_light_get_switch_state()) {
        TAL_PR_NOTICE("lig is off");
        return;
    }

    switch(mode) {
#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT) 
        case LIGHT_MODE_WHITE:
            app_dimmer_recover_paint(LIGHT_PAINT_MODE_WHITE, shade_time_ms);
        break;
        case LIGHT_MODE_COLOR:
            app_dimmer_recover_paint(LIGHT_PAINT_MODE_COLOR, shade_time_ms);
        break;
#endif

#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE) 
        case LIGHT_MODE_SCENE:
            app_dimmer_recover_scene();
        break;
#endif

        case LIGHT_MODE_MUSIC:{
#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC) 
            app_dimmer_recover_music();
#endif
        }
        break;
        default:
            TAL_PR_ERR("mode:%d not support", mode);
        break;
    }

    return;
}

/**
 * @brief        停止模式显示
 *
 * @param   none
 *
 * @return none
 */
VOID_T ty_app_lig_stop_dev_show(VOID_T)
{
#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT) 
    app_dimmer_exit_paint();
#endif

#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE) 
    app_dimmer_exit_scene();
#endif

#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC) 
    app_dimmer_exit_music();
#endif

    return;
}

/**
 * @brief        设备基础控制事件处理
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_dev_ctrl(APP_EVENT_MSG_S *event)
{
    if(NULL == event) {
        return;
    }

    switch(event->event_id) {
        case EVT_LIG_DEV_STARTUP_SHOW: {
            __ty_app_lig_dev_startup_status_show();
        }
        break;
        
        case EVT_LIG_SET_SWITCH_ON:
            ty_app_lig_ctrl_switch(TRUE);
        break;
        case EVT_LIG_SET_SWITCH_OFF:
            ty_app_lig_ctrl_switch(FALSE);
        break; 
        case EVT_LIG_SET_SWITCH_TRIG:{
            ty_app_lig_ctrl_switch(!app_light_get_switch_state());
        }
        break;
        case EVT_LIG_RECOVER_MODE_SHOW:{
            ty_app_lig_recover_mode_show(app_light_get_memory_mode(), APP_PAINT_SHADE_DEF_TIME);
        }
        break;
        case EVT_LIG_SET_MODE:{
            LIGHT_MODE_E mode = (LIGHT_MODE_E)event->data[0];

            //打断定时
            ty_app_lig_interrupt_timing();

            //退出按键准备
            #if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
            app_dimmer_exit_button_ctrl_prepare();
            #endif

            //mode change or scene mode
            if(mode != app_light_get_running_mode() || mode == LIGHT_MODE_SCENE) {
                ty_app_lig_stop_dev_show();
                ty_app_lig_recover_mode_show(mode, APP_PAINT_SHADE_DEF_TIME);
            }else {
                app_light_set_mode(mode);
            }
        }
        break;
        case EVT_LIG_REPORT_DEV_STATE:{
            __ty_app_lig_syn_dev_state();
        }
        break;
        case EVT_LIG_RESET_DEV_DATA:{
            __ty_app_lig_app_reset();
        }
        break;  
#if defined(ENABLE_LIGHT_POR_DND) && (ENABLE_LIGHT_POR_DND) 
        case EVT_LIG_ENABLE_POR_DND:{
            app_light_set_por_dnd(TRUE);
        }
        break;
        case EVT_LIG_DISABLE_POR_DND:{
            app_light_set_por_dnd(FALSE);
        }
        break;
#endif

#if defined(ENABLE_LIGHT_DYNAMICALLY_CFG_STARTUP_SHOW) && (ENABLE_LIGHT_DYNAMICALLY_CFG_STARTUP_SHOW)
        case EVT_LIG_CFG_STARTUP_SHOW:{
            LIG_STARTUP_SHOW_T *p_show = (LIG_STARTUP_SHOW_T *)event->data;

            app_light_dynamically_cfg_startup_show(p_show);
            ty_app_lig_recover_mode_show(app_light_get_running_mode(), APP_PAINT_SHADE_DEF_TIME);
        }
        break;
#endif

#if defined(LIGHT_CFG_GRADUAL_SWITCH_TIME_DP) && (LIGHT_CFG_GRADUAL_SWITCH_TIME_DP)
        case EVT_LIG_CFG_SWITCH_GRADUAL_TIME:{
            SWITCH_GRADUAL_TIME_CFG_T *p_cfg = (SWITCH_GRADUAL_TIME_CFG_T *)event->data;

            app_light_set_switch_gradual_time(p_cfg);
        }
        break;
#endif
        case EVT_LIG_WHITE_COLOR_RT_CTRL:{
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

            app_dimmer_realtime_paint(&p_cfg->paint.hsv, &p_cfg->paint.bt, p_cfg->shade_time_ms);
        }
        break;

        default:
            TAL_PR_ERR("dev ctrl event:0X%X not support", event->event_id);
        break;
    }

    return;
}
