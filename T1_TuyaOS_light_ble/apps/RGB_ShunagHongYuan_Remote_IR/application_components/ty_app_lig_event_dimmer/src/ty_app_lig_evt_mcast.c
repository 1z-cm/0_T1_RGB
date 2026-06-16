/**
 * @file ty_app_lig_evt_mcast.c
 * @author www.tuya.com
 * @brief multicast module is used to process LAN linkage
 * @version 0.1
 * @date 2025-3-6
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */
#include "tuya_app_config.h"
#include "tuya_cloud_types.h"
#include "ty_sys.h"

#include "ty_app_lig_module.h"
#include "ty_app_lig_event.h"
#include "ty_app_lig_evt_dev_ctrl.h"

#if defined(ENABLE_LIGHT_MCAST) && (ENABLE_LIGHT_MCAST)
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

/**
* @brief 
*
* @param[in]
* @return
*/
STATIC BOOL_T __ty_app_lig_mcast_slave_pre_handle(VOID)
{
#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
    //局域网功能的预处理，需求为自动开启
    if(FALSE == app_light_get_switch_state()) {
        // 打开灯
        #if defined(ENABLE_LIGHT_TM_COUNT_DOWN) && (ENABLE_LIGHT_TM_COUNT_DOWN)
        //开关控制,停止倒计时任务
        app_light_stop_count_down_timer();
        #endif

        //先打开总开关
        app_light_set_switch_state(TRUE);
    }

    ty_app_lig_stop_dev_show();

#endif

    return TRUE;
}

/**
 * @brief __light_mcast_ctrl
 *
 * @param none
 *
 * @return none
 */
STATIC VOID __ty_app_lig_mcast_handle(COLOR_HSV_T *src_color)
{
    #if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)

    COLOR_HSV_T hsv = {0,0,0};

    if(NULL == src_color) {
        return ;
    }

    //暂停今天的生物节律
    #if defined(ENABLE_LIGHT_TM_RHYTHM) && (ENABLE_LIGHT_TM_RHYTHM)
    TAL_PR_DEBUG("stop today rhythm");
    if(TRUE == app_light_rhythm_is_in_time()) {
        app_light_stop_today_rhythm_timer();
    }
    #endif

    memcpy(&hsv, src_color, SIZEOF(hsv));
    // bk_printf("hsv:%d %d %d\r\n", hsv.hue, hsv.sat, hsv.val);
    #if defined(ENABLE_DIMMING_PAINT_COLOR_CONTROL) && (ENABLE_DIMMING_PAINT_COLOR_CONTROL)
    app_dimmer_realtime_paint_color(&hsv, 100u);
    #endif
    #endif

    return;
}

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
OPERATE_RET __ty_app_lig_mcast_ctrl(APP_LIG_MCAST_CTRL_T* ctrl_data)
{
    if(FALSE == __ty_app_lig_mcast_slave_pre_handle()){
        return OPRT_OK;
    }

    __ty_app_lig_mcast_handle((COLOR_HSV_T *)&ctrl_data->color_hsv);

    return OPRT_OK;
}
#endif

/**
 * @brief        局域网组播事件处理
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_mcast(APP_EVENT_MSG_S *event)
{
    if(event == NULL) {
        return;
    }

    switch(event->event_id) {
        case EVT_LIG_MCAST_CTRL: {
            if(FALSE == app_light_get_switch_state()) {
                #if defined(ENABLE_LIGHT_TM_COUNT_DOWN) && (ENABLE_LIGHT_TM_COUNT_DOWN)
                //开关控制前,停止倒计时任务
                app_light_stop_count_down_timer();
                #endif

                // 打开灯
                app_light_set_switch_state(TRUE);
            }

            __ty_app_lig_mcast_ctrl((APP_LIG_MCAST_CTRL_T *)event->data);
            break;
        }

        default:
            break;
    }
}

#endif