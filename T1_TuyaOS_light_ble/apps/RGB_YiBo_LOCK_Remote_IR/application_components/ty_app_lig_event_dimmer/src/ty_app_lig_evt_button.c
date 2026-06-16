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
#include "tuya_cloud_types.h"
#include "ty_sys.h"

#include "ty_app_lig_event_code.h"

#include "ty_app_lig_module.h"
#include "ty_app_lig_event.h"

#include "app_dimmer_music.h"

#include "ty_app_lig_evt_paint.h"
#include "ty_app_lig_evt_dev_ctrl.h"
#include "ty_app_lig_evt_timer.h"

#include "ty_app_lig_remote_private.h"

#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)

/***********************************************************
************************macro define************************
***********************************************************/
// #define DIMMER_CLIP_MIN_NUMS    10

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef enum {
    LIGHT_C = 1,
    LIGHT_CW,
    LIGHT_RGB,
    LIGHT_RGBC,
    LIGHT_RGBCW,
    LIGHT_MAX,
}CTRL_LIGHT_WAY_E;

/***********************************************************
********************function declaration********************
***********************************************************/


/***********************************************************
***********************variable define**********************
***********************************************************/

/***********************************************************
***********************function define**********************
***********************************************************/

STATIC VOID_T __ty_app_lig_enter_paint_prepare(LIGHT_MODE_E mode)
{
    app_light_set_mode(mode);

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

STATIC VOID_T __ty_app_lig_enter_scene_prepare(VOID_T)
{
    #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
    if(TRUE  == app_dimmer_scene_is_running()) {
        return;
    }
    #endif

    app_light_set_mode(LIGHT_MODE_SCENE);

#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT)
    app_dimmer_exit_paint();
#endif

#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
    #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
    app_dimmer_exit_scene();
    #endif
#endif

#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
    app_dimmer_exit_music();
#endif

    return;
}

/**
 * @brief  进入按键调光调色模式前期处理
 *
 *
 * @return none
 */
VOID_T ty_app_lig_enter_button_paint_prepare(LIGHT_MODE_E mode)
{
    __ty_app_lig_enter_paint_prepare(mode);

    //打断高级定时任务
    ty_app_lig_interrupt_timing();

    if(FALSE == app_light_get_switch_state()) {
#if defined(ENABLE_LIGHT_TM_COUNT_DOWN) && (ENABLE_LIGHT_TM_COUNT_DOWN)
        //开关控制,停止倒计时任务
        app_light_stop_count_down_timer();
#endif
        //先打开总开关
        app_light_set_switch_state(TRUE);
    }

    return;
}

STATIC CTRL_LIGHT_WAY_E app_light_channel_num_get(VOID)
{
    OPERATE_RET ret = -1;
    CTRL_LIGHT_WAY_E dev_num = 0;
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGBCW;

    ret = tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(OPRT_OK != ret) {
        TAL_PR_ERR("get dev tp err");
        return OPRT_INVALID_PARM;
    }

    if(LIGHT_DEV_TP_C == tp) {
        dev_num = LIGHT_C;
    } else if(LIGHT_DEV_TP_CW == tp) {
        dev_num = LIGHT_CW;
    } else if(LIGHT_DEV_TP_RGB == tp) {
        dev_num = LIGHT_RGB;
    } else if((LIGHT_DEV_TP_RGBC == tp) || (LIGHT_DEV_TP_RGBW == tp)) {
        dev_num = LIGHT_RGBC;
    } else if(LIGHT_DEV_TP_RGBCW == tp) {
        dev_num = LIGHT_RGBCW;
    } else {
        dev_num = LIGHT_RGBCW;
    }

    return (CTRL_LIGHT_WAY_E)dev_num;
}


/**
 * @brief         处理红外事件
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_button(APP_EVENT_MSG_S *event)
{
    STATIC UINT32_T last_event_id = 0;
    STATIC UCHAR_T is_scene_already_switch_off = FALSE;                 //是否已关闭标志
    STATIC UCHAR_T is_music_already_switch_off = FALSE;                 //是否已关闭标志
    STATIC UCHAR_T single_bright_first_run_flag = FALSE;                //首次运行标志
    STATIC UCHAR_T single_temper_first_run_flag = FALSE;                //首次运行标志
    STATIC UCHAR_T continue_step_bright_first_run_flag = FALSE;         //首次运行标志
    STATIC UCHAR_T continue_step_temper_first_run_flag = FALSE;         //首次运行标志
    STATIC UCHAR_T continue_stepless_bright_first_run_flag = FALSE;     //首次运行标志
    STATIC UCHAR_T continue_stepless_temper_first_run_flag = FALSE;     //首次运行标志

    LIG_PAINT_STEP_DIR_E op_dir = PAINT_STEP_DIR_ADD;
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    LIGHT_MODE_E cur_mode = LIGHT_MODE_WHITE, set_mode = LIGHT_MODE_INVALID;
    UCHAR_T warm_num = 0;
    PAINT_METHOD_CFG_T paint_cfg = {0};
    LIGHT_PAINT_T p_color = {0};

    // ucBtnNo
    UCHAR_T cur_button_idx = *((UCHAR_T *)event->data);
    STATIC UCHAR_T last_button_idx = 0;

    if(NULL == event) {
        return;
    }

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);

    //读取真正的模式
    cur_mode = app_light_get_running_mode();

    // 按键功能触发的时候才会进来
    if((last_button_idx != cur_button_idx) || (last_event_id != event->event_id)) {
        if(EVT_LIG_BUTTON_LONG_BUTTON_RELEASE != event->event_id) {
            app_dimmer_exit_button_ctrl_prepare();
        }
    }

    app_paint_stop_continue_set();

    switch(event->event_id) {
        case EVT_LIG_BUTTON_SCENE_ON:
        case EVT_LIG_BUTTON_SCENE_SWITCH:{
            if(FALSE == app_light_get_switch_state()) {
                if((EVT_LIG_BUTTON_SCENE_ON == event->event_id) || (EVT_LIG_BUTTON_SCENE_SWITCH == event->event_id)) {
                    ty_app_lig_ctrl_switch(TRUE);
                    break;
                } else {
                    TAL_PR_ERR("lig is off, not support");
                    return;
                }
            } else {
                if(EVT_LIG_BUTTON_SCENE_SWITCH == event->event_id) {
                    #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
                    if(TRUE == app_dimmer_scene_check_cycle_finished()) {
                        if(FALSE == is_scene_already_switch_off) {
                            ty_app_lig_ctrl_switch(FALSE);
                            is_scene_already_switch_off = TRUE;
                            break;
                        } else {
                            is_scene_already_switch_off = FALSE;
                        }
                    }
                    #else
                    return;
                    #endif
                }
            }

            __ty_app_lig_enter_scene_prepare();
            #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
            if (FALSE == app_dimmer_scene_is_running()) { 
                #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
                TY_DIMMER_LOCAL_SCENE_CTRL_T scene_ctrl = {.scene_idx = 0,
                                                            .cmd = DIMMER_LOCAL_SCENE_DIR_DEF};
                app_dimmer_enter_def_local_scene(&scene_ctrl);
                #endif
            } else {
                #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
                app_dimmer_change_default_scene(TRUE);
                #endif
            }
            #endif
        }
        break;

        case EVT_LIG_BUTTON_BRIGHT_DIMMING:
            app_dimmer_get_paint_color(&p_color);

            //判断模式是否是场景模式或者音乐模式
            if((LIGHT_MODE_WHITE != cur_mode) && (LIGHT_MODE_COLOR != cur_mode)) {
                if((tp & LIGHT_C_BIT) || (tp & LIGHT_W_BIT)) {
                    p_color.mode = LIGHT_PAINT_MODE_WHITE;
                } else {
                    p_color.mode = LIGHT_PAINT_MODE_COLOR;
                }
                app_dimmer_set_cache_paint(&p_color, FALSE, FALSE);
            }

            ty_app_lig_enter_button_paint_prepare(p_color.mode);

            op_dir = app_light_get_button_single_dimming_dir(cur_button_idx);
            if(single_bright_first_run_flag == FALSE) {
                single_bright_first_run_flag = TRUE;
            } else {
                if((last_button_idx == cur_button_idx) && (last_event_id == event->event_id) && \
                    (SINGLE_STEP_BRIGHT == app_paint_get_method_type())) {
                    op_dir = PAINT_STEP_DIR_MAX;
                }
            }
            app_paint_single_step_set_bright(LIGHT_BUTTON_NAME, op_dir);
        break;

        case EVT_LIG_BUTTON_COLOR_CYCLE:
            ty_app_lig_enter_button_paint_prepare(LIGHT_MODE_COLOR);
            app_paint_single_step_set_seven_color(LIGHT_BUTTON_NAME, PAINT_STEP_DIR_ADD);
        break;

        case EVT_LIG_BUTTON_WARM3_COLOR_CYCLE:
            if(LIGHT_RGBC == app_light_channel_num_get()) {
                warm_num = 1;
            } else {
                warm_num = 3;
            }

            app_paint_set_warm_color_method(warm_num);

            if(app_paint_get_warm_color_order() < warm_num) {
                set_mode = LIGHT_MODE_WHITE;
            } else {
                set_mode = LIGHT_MODE_COLOR;
            }

            ty_app_lig_enter_button_paint_prepare(set_mode);
            app_paint_single_step_set_warm3_color7(LIGHT_BUTTON_NAME);
        break;

        case EVT_LIG_BUTTON_WARM5_COLOR_CYCLE:
            if(LIGHT_RGBC == app_light_channel_num_get()) {
                warm_num = 1;
            } else {
                warm_num = 5;
            }

            app_paint_set_warm_color_method(warm_num);

            if(app_paint_get_warm_color_order() < warm_num) {
                set_mode = LIGHT_MODE_WHITE;
            } else {
                set_mode = LIGHT_MODE_COLOR;
            }

            ty_app_lig_enter_button_paint_prepare(set_mode);
            app_paint_single_step_set_warm5_color7(LIGHT_BUTTON_NAME);
        break;

        case EVT_LIG_BUTTON_WARM_DIMMING:
            ty_app_lig_enter_button_paint_prepare(LIGHT_MODE_WHITE);

            op_dir = app_light_get_button_single_dimming_dir(cur_button_idx);
            if(single_temper_first_run_flag == FALSE) {
                single_temper_first_run_flag = TRUE;
            } else {
                if((last_button_idx == cur_button_idx) && (last_event_id == event->event_id) && \
                    (SINGLE_STEP_TEMPER == app_paint_get_method_type())) {
                    op_dir = PAINT_STEP_DIR_MAX;
                }
            }
            app_paint_single_step_set_temper(LIGHT_BUTTON_NAME, op_dir);
        break;

        case EVT_LIG_BUTTON_MUSIC_ONLY:
        case EVT_LIG_BUTTON_MUSIC_SWITCH:{
            LIGHT_MODE_E old_mode = app_light_get_running_mode();

            if(FALSE == app_light_get_switch_state()) {
                if((EVT_LIG_BUTTON_MUSIC_ONLY == event->event_id) || (EVT_LIG_BUTTON_MUSIC_SWITCH == event->event_id)) {
                    ty_app_lig_ctrl_switch(TRUE);
                    break;
                } else {
                    TAL_PR_ERR("lig is off, not support");
                    return;
                }
            } else {
                if(EVT_LIG_BUTTON_MUSIC_SWITCH == event->event_id) {
                    #if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
                    if(TRUE == app_dimmer_local_music_check_cycle_finished()) {
                        if(FALSE == is_music_already_switch_off) {
                            ty_app_lig_ctrl_switch(FALSE);
                            is_music_already_switch_off = TRUE;
                            break;
                        } else {
                            is_music_already_switch_off = FALSE;
                        }
                    }
                    #endif
                }
            }
            #if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
            ty_app_lig_enter_local_music_prepare();
            if ((LIGHT_MODE_MUSIC != old_mode) || (TRUE != app_dimmer_is_local_music_open())) {
                app_dimmer_enter_selected_music_mode(LOCAL_MUSIC_TYPE, DIMMER_LOCAL_MUSIC_MODE_ROCK);
            } else {
                app_dimmer_change_music_mode(LOCAL_MUSIC_TYPE, TRUE);
            }
            #endif
        }
        break;

        case EVT_LIG_BUTTON_TWENTY_COLOR_CYCLE:
            ty_app_lig_enter_button_paint_prepare(LIGHT_MODE_COLOR);
            app_paint_single_step_set_twenty_color_hue_sat(LIGHT_BUTTON_NAME);
        break;

        case EVT_LIG_BUTTON_DYNAMIC_MUSIC_UP:
            app_dimmer_remote_dynamic_music_speed_ctrl(TRUE);
        break;

        case EVT_LIG_BUTTON_DYNAMIC_MUSIC_DOWN:
            app_dimmer_remote_dynamic_music_speed_ctrl(FALSE);
        break;

        case EVT_LIG_BUTTON_STATIC_DYNAMIC_MUSIC_UP:
            app_dimmer_remote_paint_val_dynamic_music_speed_ctrl(TRUE);
        break;

        case EVT_LIG_BUTTON_STATIC_DYNAMIC_MUSIC_DOWN:
            app_dimmer_remote_paint_val_dynamic_music_speed_ctrl(FALSE);
        break;

        case EVT_LIG_BUTTON_LONG_BRIGHT_DIMMING_STEPLESS:
            op_dir = app_light_get_button_long_dimming_dir(cur_button_idx);

            //模式判断
            switch (cur_mode){
                case LIGHT_MODE_WHITE:
                    set_mode = LIGHT_MODE_WHITE;
                    break;
                case LIGHT_MODE_COLOR:
                    set_mode = LIGHT_MODE_COLOR;
                    break;
                case LIGHT_MODE_SCENE:
                case LIGHT_MODE_MUSIC:
                    if((tp & LIGHT_C_BIT) || (tp & LIGHT_W_BIT)) {
                        set_mode = LIGHT_MODE_WHITE;
                    } else if((tp & LIGHT_R_BIT)||(tp & LIGHT_G_BIT)||(tp & LIGHT_B_BIT)) {
                        set_mode = LIGHT_MODE_COLOR;
                    } else {
                        break;
                    }
                    break;
                default:
                    break;
            }

            app_dimmer_get_paint_color(&p_color);
            p_color.mode = set_mode;
            app_dimmer_set_cache_paint(&p_color, FALSE, FALSE);

            //方向判断
            app_paint_method_get_cfg(LIGHT_BUTTON_NAME, CONTINUE_STEPLESS_BRIGHT, &paint_cfg);
            if(paint_cfg.cycle_type == PAINT_STEP_NO_CYCLE_TWO_WAY) {
                if(continue_stepless_bright_first_run_flag == FALSE) {
                    continue_stepless_bright_first_run_flag = TRUE;
                } else {
                    switch(set_mode) {
                        case LIGHT_PAINT_MODE_WHITE:
                        if(p_color.bt.bright <= LIG_PERCENT_TO_INT(50, LIGHT_COLOR_RESOLUTION)) {
                            op_dir = PAINT_STEP_DIR_ADD;
                        } else {
                            op_dir = PAINT_STEP_DIR_SUB;
                        }
                        break;

                        case LIGHT_PAINT_MODE_COLOR:
                        if(p_color.hsv.val <= LIG_PERCENT_TO_INT(50, LIGHT_COLOR_RESOLUTION)) {
                            op_dir = PAINT_STEP_DIR_ADD;
                        } else {
                            op_dir = PAINT_STEP_DIR_SUB;
                        }
                        break;

                        default:
                        break;
                    }
                }
            }

            ty_app_lig_enter_button_paint_prepare(set_mode);
            app_paint_continue_stepless_set_bright(LIGHT_BUTTON_NAME, op_dir);
        break;

        case EVT_LIG_BUTTON_LONG_BRIGHT_DIMMING:
            op_dir = app_light_get_button_long_dimming_dir(cur_button_idx);

            //模式判断
            switch (cur_mode){
                case LIGHT_MODE_WHITE:
                    set_mode = LIGHT_MODE_WHITE;
                    break;
                case LIGHT_MODE_COLOR:
                    set_mode = LIGHT_MODE_COLOR;
                    break;
                case LIGHT_MODE_SCENE:
                case LIGHT_MODE_MUSIC:
                    if((tp & LIGHT_C_BIT) || (tp & LIGHT_W_BIT)) {
                        set_mode = LIGHT_MODE_WHITE;
                    } else if((tp & LIGHT_R_BIT)||(tp & LIGHT_G_BIT)||(tp & LIGHT_B_BIT)) {
                        set_mode = LIGHT_MODE_COLOR;
                    } else {
                        break;
                    }
                    break;
                default:
                    break;
            }

            app_dimmer_get_paint_color(&p_color);
            p_color.mode = set_mode;
            app_dimmer_set_cache_paint(&p_color, FALSE, FALSE);

            //方向判断
            app_paint_method_get_cfg(LIGHT_BUTTON_NAME, CONTINUE_STEP_BRIGHT, &paint_cfg);
            if(paint_cfg.cycle_type == PAINT_STEP_NO_CYCLE_TWO_WAY) {
                if(continue_step_bright_first_run_flag == FALSE) {
                    continue_step_bright_first_run_flag = TRUE;
                } else {
                    switch(set_mode) {
                        case LIGHT_PAINT_MODE_WHITE:
                        if(p_color.bt.bright <= LIG_PERCENT_TO_INT(50, LIGHT_COLOR_RESOLUTION)) {
                            op_dir = PAINT_STEP_DIR_ADD;
                        } else {
                            op_dir = PAINT_STEP_DIR_SUB;
                        }
                        break;

                        case LIGHT_PAINT_MODE_COLOR:
                        if(p_color.hsv.val <= LIG_PERCENT_TO_INT(50, LIGHT_COLOR_RESOLUTION)) {
                            op_dir = PAINT_STEP_DIR_ADD;
                        } else {
                            op_dir = PAINT_STEP_DIR_SUB;
                        }
                        break;

                        default:
                        break;
                    }
                }
            }

            ty_app_lig_enter_button_paint_prepare(set_mode);
            app_paint_continue_step_set_bright(LIGHT_BUTTON_NAME, op_dir);
        break;

        case EVT_LIG_BUTTON_LONG_COLOR_CYCLE:
            ty_app_lig_enter_button_paint_prepare(LIGHT_MODE_COLOR);
            app_paint_continue_step_set_seven_color(LIGHT_BUTTON_NAME);
        break;

        case EVT_LIG_BUTTON_LONG_WARM3_COLOR_CYCLE:
            if(LIGHT_RGBC == app_light_channel_num_get()) {
                warm_num = 1;
            } else {
                warm_num = 3;
            }

            app_paint_set_warm_color_method(warm_num);

            if(app_paint_get_warm_color_order() < warm_num) {
                set_mode = LIGHT_MODE_WHITE;
            } else {
                set_mode = LIGHT_MODE_COLOR;
            }

            ty_app_lig_enter_button_paint_prepare(set_mode);
            app_paint_continue_step_set_warm_color7(LIGHT_BUTTON_NAME);
        break;

        case EVT_LIG_BUTTON_LONG_WARM5_COLOR_CYCLE:
            if(LIGHT_RGBC == app_light_channel_num_get()) {
                warm_num = 1;
            } else {
                warm_num = 5;
            }

            app_paint_set_warm_color_method(warm_num);

            if(app_paint_get_warm_color_order() < warm_num) {
                set_mode = LIGHT_MODE_WHITE;
            } else {
                set_mode = LIGHT_MODE_COLOR;
            }

            ty_app_lig_enter_button_paint_prepare(set_mode);
            app_paint_continue_step_set_warm_color7(LIGHT_BUTTON_NAME);
        break;

        case EVT_LIG_BUTTON_LONG_WARM_DIMMING_STEPLESS:
            op_dir = app_light_get_button_long_dimming_dir(cur_button_idx);

            app_dimmer_get_paint_color(&p_color);
            p_color.mode = LIGHT_PAINT_MODE_WHITE;
            app_dimmer_set_cache_paint(&p_color, FALSE, FALSE);

            //方向判断
            app_paint_method_get_cfg(LIGHT_BUTTON_NAME, CONTINUE_STEPLESS_TEMPER, &paint_cfg);
            if(paint_cfg.cycle_type == PAINT_STEP_NO_CYCLE_TWO_WAY) {
                if(continue_stepless_temper_first_run_flag == FALSE) {
                    continue_stepless_temper_first_run_flag = TRUE;
                } else {
                    if(p_color.bt.temper <= LIG_PERCENT_TO_INT(50, LIGHT_COLOR_RESOLUTION)) {
                        op_dir = PAINT_STEP_DIR_ADD;
                    } else {
                        op_dir = PAINT_STEP_DIR_SUB;
                    }
                }
            }

            ty_app_lig_enter_button_paint_prepare(LIGHT_MODE_WHITE);
            app_paint_continue_stepless_set_temper(LIGHT_BUTTON_NAME, op_dir);
        break;

        case EVT_LIG_BUTTON_LONG_WARM_DIMMING:
            op_dir = app_light_get_button_long_dimming_dir(cur_button_idx);

            app_dimmer_get_paint_color(&p_color);
            p_color.mode = LIGHT_PAINT_MODE_WHITE;
            app_dimmer_set_cache_paint(&p_color, FALSE, FALSE);

            //方向判断
            app_paint_method_get_cfg(LIGHT_BUTTON_NAME, CONTINUE_STEP_TEMPER, &paint_cfg);
            if(paint_cfg.cycle_type == PAINT_STEP_NO_CYCLE_TWO_WAY) {
                if(continue_step_temper_first_run_flag == FALSE) {
                    continue_step_temper_first_run_flag = TRUE;
                } else {
                    if(p_color.bt.temper <= LIG_PERCENT_TO_INT(50, LIGHT_COLOR_RESOLUTION)) {
                        op_dir = PAINT_STEP_DIR_ADD;
                    } else {
                        op_dir = PAINT_STEP_DIR_SUB;
                    }
                }
            }

            ty_app_lig_enter_button_paint_prepare(LIGHT_MODE_WHITE);
            app_paint_continue_step_set_temper(LIGHT_BUTTON_NAME, op_dir);
        break;

        case EVT_LIG_BUTTON_LONG_TWENTY_COLOR_CYCLE:
            ty_app_lig_enter_button_paint_prepare(LIGHT_MODE_COLOR);
            app_paint_continue_step_set_twenty_color_hue_sat(LIGHT_BUTTON_NAME);
        break;

        case EVT_LIG_BUTTON_LONG_BUTTON_RELEASE:
            app_paint_stop_continue_set();
        break;

        default:
            TAL_PR_ERR("not support button event:0X%X", event->event_id);
        break;
    }

    if((last_button_idx != cur_button_idx) || (last_event_id != event->event_id)) {
        if(EVT_LIG_BUTTON_LONG_BUTTON_RELEASE != event->event_id) {
            last_button_idx = cur_button_idx;
            last_event_id = event->event_id;
        }
    }

    return;
}
#else

/**
 * @brief         处理红外事件
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_button(APP_EVENT_MSG_S *event)
{
    TAL_PR_ERR("light ir event not support!");

    return;
}

#endif
