/**
 * @file ty_app_lig_evt_scene.c
 * @author www.tuya.com
 * @brief ty_app_lig_evt_scene module is used to process light scene event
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
#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE) 

VOID_T __ty_app_lig_enter_scene_prepare(VOID_T)
{
    if(TRUE  == app_dimmer_scene_is_running()) {
        return;
    }

    app_light_set_mode(LIGHT_MODE_SCENE);

#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT)
    app_dimmer_exit_paint();
#endif

#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
    app_dimmer_exit_music();
#endif

    return;
}

/**
 * @brief         处理场景事件
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_scene(APP_EVENT_MSG_S *event)
{
    if(NULL == event) {
        return;
    }

    //打断定时
    ty_app_lig_interrupt_timing();

    //退出按键准备
    #if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
    app_dimmer_exit_button_ctrl_prepare();
    #endif

    switch(event->event_id) {
        case EVT_LIG_SCENE_START: {
            if(event->size > SIZEOF(APP_DIMMER_SCENE_CFG_T)) {
                TAL_PR_ERR("SCENE_START size > max");
                return;
            }

            if(TRUE == app_light_get_switch_state()) {
                __ty_app_lig_enter_scene_prepare();
                #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
                app_dimmer_enter_scene((APP_DIMMER_SCENE_CFG_T *)event->data); 
                #endif
            }else {
                #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
                app_dimmer_cfg_scene_data((APP_DIMMER_SCENE_CFG_T *)event->data);
                #endif
            }
        }
        break;

        case EVT_LIG_SCENE_STOP:
            app_dimmer_exit_scene();
        break;

#if defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
        case EVT_LIG_CANDLE_SCENE_START: {
            if(event->size > SIZEOF(APP_DIMMER_CANDLE_SCENE_CTRL_T)) {
                TAL_PR_ERR("size(%d) > max(%d)", event->size, SIZEOF(APP_DIMMER_CANDLE_SCENE_CTRL_T));
                return;
            }

            if(TRUE == app_light_get_switch_state()) {
                __ty_app_lig_enter_scene_prepare();
                app_dimmer_enter_candle_scene((APP_DIMMER_CANDLE_SCENE_CTRL_T *)event->data);
            }else {
                app_dimmer_cfg_candle_scene_data((APP_DIMMER_CANDLE_SCENE_CTRL_T *)event->data);
            }
        }
        break;
#endif

        case EVT_LIG_CHANGE_LOCAL_SCENE:        //短按 双击 按键功能4
        case EVT_LIG_CHANGE_LOCAL_SCENE_ON:{
            if(FALSE == app_light_get_switch_state()) {
                if((EVT_LIG_CHANGE_LOCAL_SCENE_ON == event->event_id)) {
#if defined(ENABLE_LIGHT_TM_COUNT_DOWN) && (ENABLE_LIGHT_TM_COUNT_DOWN) 
                    app_light_stop_count_down_timer();
#endif
                    app_light_set_switch_state(TRUE); 
                } else {
                    TAL_PR_ERR("lig is off, not support");
                    return; 
                }
            }

            __ty_app_lig_enter_scene_prepare();
            
            if (FALSE == app_dimmer_scene_is_running()) { \
                TY_DIMMER_LOCAL_SCENE_CTRL_T scene_ctrl = {.scene_idx = 0,
                                                            .cmd = DIMMER_LOCAL_SCENE_DIR_DEF};
                #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
                app_dimmer_enter_def_local_scene(&scene_ctrl);
                #endif
            } else {
                #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
                app_dimmer_change_default_scene(TRUE);
                #endif
            }
        }
        break;

        default:
            TAL_PR_ERR("not support scene event:0X%X", event->event_id);
        break;

    }

    return;
}
#else
/**
 * @brief         处理场景事件
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_scene(APP_EVENT_MSG_S *event)
{
    TAL_PR_ERR("light scene event not support!");

    return;
}
#endif