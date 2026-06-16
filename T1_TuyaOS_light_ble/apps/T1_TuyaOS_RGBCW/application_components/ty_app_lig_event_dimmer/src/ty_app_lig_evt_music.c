/**
 * @file ty_app_lig_evt_music.c
 * @author www.tuya.com
 * @brief ty_app_lig_evt_music module is used to process light music event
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
#include "app_dimmer_music.h"
/***********************************************************
************************macro define************************
***********************************************************/
#define REAL_MUSIC_CD_TIME 3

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
#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
STATIC BOOL_T __is_real_music_can_run(VOID_T)
{
    STATIC UCHAR_T s_real_music_cd = REAL_MUSIC_CD_TIME;

    if (TRUE == app_dimmer_music_is_running() && \
        REAL_MUSIC_TYPE == app_dimmer_get_music_type()) {
        return TRUE;
    }

    if (s_real_music_cd > 0) {
        s_real_music_cd--;
        return FALSE;
    }

    s_real_music_cd = REAL_MUSIC_CD_TIME;

    return TRUE;
}

/**
 * @brief       处理本地音乐预处理
 * 
 * @param[in]   none
 * 
 * @return none
 */
VOID_T ty_app_lig_enter_local_music_prepare(VOID_T)
{
#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
    if (TRUE == app_dimmer_music_is_running() && \
        LOCAL_MUSIC_TYPE == app_dimmer_get_music_type()) {
        return;
    }

    app_light_set_mode(LIGHT_MODE_MUSIC);

#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE) 
    app_dimmer_exit_scene();
#endif

#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT)
    app_dimmer_exit_paint();
#endif

#if defined(ENABLE_DIMMER_REAL_MUSIC) && (ENABLE_DIMMER_REAL_MUSIC)
    app_dimmer_exit_music();
#endif

#endif
}

/**
 * @brief       处理音乐律动预处理
 * 
 * @param[in]   none
 * 
 * @return none
 */
STATIC VOID_T __ty_app_lig_enter_real_music_prepare(VOID_T)
{
#if defined(ENABLE_DIMMER_REAL_MUSIC) && (ENABLE_DIMMER_REAL_MUSIC)
    if (TRUE == app_dimmer_music_is_running() && \
        REAL_MUSIC_TYPE == app_dimmer_get_music_type()) {
        return;
    }

    app_light_set_mode(LIGHT_MODE_MUSIC);

#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE) 
    app_dimmer_exit_scene();
#endif

#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT)
    app_dimmer_exit_paint();
#endif

#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
    app_dimmer_exit_music();
#endif

#endif
}

/**
 * @brief         处理音乐律动事件
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_music(APP_EVENT_MSG_S *event)
{
    if(NULL == event) {
        return;
    }

    if(FALSE == app_light_get_switch_state()) {
        TAL_PR_NOTICE("lig is off");
        return;
    }

    //打断定时
    ty_app_lig_interrupt_timing();

    //退出按键准备
    #if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
    app_dimmer_exit_button_ctrl_prepare();
    #endif

    switch(event->event_id) {
#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
        case EVT_LIG_LOCAL_MUSIC_START:{
            ty_app_lig_enter_local_music_prepare();
            app_dimmer_enter_music(LOCAL_MUSIC_TYPE, (DIMMER_LOCAL_MUSIC_CTRL_T *)event->data, NULL);
        }
        break;
        
        case EVT_LIG_LOCAL_MUSIC_STOP:{
            app_dimmer_exit_music();
            app_dimmer_set_local_music_state(FALSE);
        }
        break;
#endif

#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
        case EVT_LIG_CHANGE_LOCAL_MUSIC:
        case EVT_LIG_CHANGE_LOCAL_MUSIC_ON:
        case EVT_LIG_CHANGE_LOCAL_MUSIC_ON_OFF:{
            LIGHT_MODE_E old_mode = app_light_get_running_mode();
            
            if(FALSE == app_light_get_switch_state()) {
                if((EVT_LIG_CHANGE_LOCAL_MUSIC_ON == event->event_id) || (EVT_LIG_CHANGE_LOCAL_MUSIC_ON_OFF == event->event_id)) {
#if defined(ENABLE_LIGHT_TM_COUNT_DOWN) && (ENABLE_LIGHT_TM_COUNT_DOWN) 
                    app_light_stop_count_down_timer();
#endif
                    app_light_set_switch_state(TRUE); 
                } else {
                    TAL_PR_ERR("lig is off, not support");
                    return; 
                }
            } else {
                if(EVT_LIG_CHANGE_LOCAL_MUSIC_ON_OFF == event->event_id) {
                    if(TRUE == app_dimmer_local_music_check_cycle_finished()) {
                        app_light_set_switch_state(FALSE);
                        return;
                    }
                }
            }
            
            ty_app_lig_enter_local_music_prepare();

            if((LIGHT_MODE_MUSIC != old_mode) || (TRUE != app_dimmer_is_local_music_open())) {
                app_dimmer_enter_selected_music_mode(LOCAL_MUSIC_TYPE, DIMMER_LOCAL_MUSIC_MODE_ROCK);
            } else {
                if (FALSE == app_dimmer_local_music_is_running()) {
                    app_dimmer_recover_local_music();
                } else {
                    app_dimmer_change_music_mode(LOCAL_MUSIC_TYPE, TRUE);
                }
            }
        }
        break;
#endif

#if defined(ENABLE_DIMMER_REAL_MUSIC) && (ENABLE_DIMMER_REAL_MUSIC)
        case EVT_LIG_REAL_MUSIC_START:{
            if (FALSE == __is_real_music_can_run()) {
                break;
            }

            __ty_app_lig_enter_real_music_prepare();

            //退出按键准备
            #if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
            app_dimmer_exit_button_ctrl_prepare();
            #endif

            app_dimmer_enter_music(REAL_MUSIC_TYPE, NULL, (DIMMER_REAL_MUSIC_CTRL_T *)event->data);
        }
        break;
#endif
        default:
            TAL_PR_ERR("not support music event:0X%X", event->event_id);
        break;
    }

    return;
}
#else 
/**
 * @brief         处理音乐律动事件
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_music(APP_EVENT_MSG_S *event)
{
    TAL_PR_ERR("light music event not support!");

    return;
}

#endif

