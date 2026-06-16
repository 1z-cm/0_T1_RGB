/**
 * @file ty_app_lig_evt_ble_remote.c
 * @author www.tuya.com
 * @version 0.1
 * @date 2024-12-11
 *
 * @copyright Copyright (c) tuya.inc 2024
 *
 */
#include "tuya_uf_db.h"
#include "tuya_app_config.h"
#include "ty_sys.h"

#include "ty_app_lig_module.h"
#include "ty_app_lig_event.h"

#include "app_dimmer_paint_method.h"

#if defined(ENABLE_LIGHT_BLE_REMOTE) && (ENABLE_LIGHT_BLE_REMOTE)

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

/**
 * @brief        ble remote event process
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_ble_remote(APP_EVENT_MSG_S *event)
{
    //TAL_PR_NOTICE(">>> STEP 4: Event handler reached. ID: %d", event->event_id); // [添加]
    if(NULL == event) {
        return;
    }

    //配网提示中,不允许执行遥控器命令
    #if defined(ENABLE_LIGHT_NET_INDICATE) && (ENABLE_LIGHT_NET_INDICATE)
    if(app_light_net_indicate_is_running() == TRUE){
        TAL_PR_ERR("net indicate is running");
        return;
    }
    #endif

    //关灯下只允许绑定提示命令执行
    if(app_light_get_switch_state() == FALSE){
        //TAL_PR_NOTICE(">>> STEP 4.1: BLOCKED! Light is OFF"); // [添加]
        if(event->event_id != EVT_LIG_BLE_REMOTE_BIND_INDICATE ){
            TAL_PR_ERR("light is off");
            return;
        }
    }

    if(event->event_id == EVT_LIG_BLE_REMOTE_FAVORITES){
        if(ty_app_remote_lig_stop_favourite((UCHAR_T *)event->data) == FALSE)
        {
            return;
        }else{
            ty_app_lig_interrupt_timing();
        }
    }else{
        ty_app_lig_interrupt_timing();
    }

    //退出提示
    app_pait_indicate_exit();

    //退出按键准备
    #if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
    app_dimmer_exit_button_ctrl_prepare();
    #endif

    switch(event->event_id){
        case EVT_LIG_BLE_REMOTE_BIND_INDICATE:{
            //beacon遥控器绑定提示
            ty_app_remote_lig_indicate(3);
        }break;

        case EVT_LIG_BLE_REMOTE_UNBIND_INDICATE:{          
            ty_app_remote_lig_indicate(3);
            //beacon遥控器解绑提示
        }break;

        case EVT_LIG_BLE_REMOTE_COUNTDOWN:{
            //倒计时
            ty_app_lig_remote_countdown((UCHAR_T *)event->data, event->size);
        }break;

        case EVT_LIG_BLE_REMOTE_SINGLE_STEP_BRIGHT:{
            //亮度步进调节
            ty_app_remote_lig_set_bright((UCHAR_T *)event->data, event->size);
        }break;

        case EVT_LIG_BLE_REMOTE_SINGLE_STEP_TEMPR:{
            //色温步进调节
            ty_app_remote_lig_set_tempr((UCHAR_T *)event->data, event->size, BLE_REMOTE);
        }break;

        case EVT_LIG_BLE_REMOTE_SEVEN_COLOR_STEP:{
            //七彩步进调节
            ty_app_remote_lig_set_seven_color((UCHAR_T *)event->data, event->size);
        }break;

        case EVT_LIG_BLE_REMOTE_COLOR_H_SPELESS:{
            //彩光无极调节
            ty_app_remote_lig_set_seven_color((UCHAR_T *)event->data, event->size);
        }break;

        case EVT_LIG_BLE_REMOTE_COLOR_HSV_SET:{
            //HSV控制
            ty_app_remote_lig_set_hsv((UCHAR_T *)event->data, event->size, BLE_REMOTE);
        }break;

        case EVT_LIG_BLE_REMOTE_SCENE_CHANGE:{
            //情景切换
            ty_app_remote_lig_change_scene((UCHAR_T *)event->data, event->size);
        }break;

        case EVT_LIG_BLE_REMOTE_FAVORITES:{
            //喜好收藏
            ty_app_remote_lig_favorites((UCHAR_T *)event->data, event->size);
        }break;

        case EVT_LIG_BLE_REMOTE_BRIGHT_STEPLESS:{
            //亮度无极调节
            ty_app_remote_lig_set_bright_stepless((UCHAR_T *)event->data, event->size);
        }break;

        case EVT_LIG_BLE_REMOTE_TEMPR_STEPLESS:{
            //色温无极调节
            ty_app_remote_lig_set_tempr_stepless((UCHAR_T *)event->data, event->size, BLE_REMOTE);
        }break;

        case EVT_LIG_BLE_REMOTE_NIGHT:{
            //夜灯
            ty_app_remote_lig_night((UCHAR_T *)event->data, event->size, BLE_REMOTE);
        }break;

        case EVT_LIG_BLE_REMOTE_MUSIC:{
            //音乐模式
            ty_app_remote_lig_music((UCHAR_T *)event->data, event->size);
        }break;

        case EVT_LIG_BLE_REMOTE_ACTIVE:{
            //动态模式
            ty_app_remote_lig_active((UCHAR_T *)event->data, event->size);
        }break;

        // 【新增】：拦截事件并执行冷暖切换
        case EVT_LIG_BLE_REMOTE_TEMPR_TOGGLE:{
            // extern VOID_T ty_app_remote_lig_tempr_toggle(UCHAR_T *p_data, UCHAR_T len);
            ty_app_remote_lig_tempr_toggle((UCHAR_T *)event->data, event->size);
        }break;

        default:{
        }break;
    }
}

#endif
