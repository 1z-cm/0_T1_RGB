/**
 * @file ty_app_lig_event.c
 * @author www.tuya.com
 * @brief ty_app_lig_event module is used to process light application event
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
/***********************************************************
************************macro define************************
***********************************************************/


/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef UCHAR_T  LIG_EVENT_CLUSTER_E;
#define LIG_EVT_DEV_CTRL                0x00
#define LIG_EVT_NETWORK                 0x01
#define LIG_EVT_WHITE                   0x02 //白光事件 调亮度调色温
#define LIG_EVT_COLOR                   0x03 //彩光事件 调亮度调色温
#define LIG_EVT_SCENE                   0x04 
#define LIG_EVT_MUSIC                   0x05
#define LIG_EVT_PROD_TEST               0x06
#define LIG_EVT_TIMER                   0x07 //定时事件 倒计时/随机循环
#define LIG_EVT_PIXELS                  0x08 
#define LIG_EVT_IR                      0x09
#define LIG_EVT_BUTTON                  0x0B
#define LIG_EVT_BLE_REMOTE              0x0C
#define LIG_EVT_FFC                     0x0D
#define LIG_EVT_MCAST                   0x0E
#define LIG_EVT_INVALID                 0xFF

/***********************************************************
***********************variable define**********************
***********************************************************/


/***********************************************************
***********************function define**********************
***********************************************************/
STATIC LIG_EVENT_CLUSTER_E __ty_app_get_lig_event_cluster(UINT32_T event_id)  
{
    if(event_id >= LIG_DEV_CTRL_EVT_START && event_id <= LIG_DEV_CTRL_EVT_END) {
        return LIG_EVT_DEV_CTRL;
    }else if(event_id >= LIG_NETWORK_START && event_id <= LIG_NETWORK_END) {
        return LIG_EVT_NETWORK;
    }else if(event_id >= LIG_WHITE_EVT_START && event_id <= LIG_WHITE_EVT_END) {
        return LIG_EVT_WHITE;
    }else if(event_id >= LIG_COLOR_EVT_START && event_id <= LIG_COLOR_EVT_END) {
        return LIG_EVT_COLOR;
    }else if(event_id >= LIG_SCENE_EVT_START && event_id <= LIG_SCENE_EVT_END) {
        return LIG_EVT_SCENE;
    }else if(event_id >= LIG_MUSIC_EVT_START && event_id <= LIG_MUSIC_EVT_END) {
        return LIG_EVT_MUSIC;
    }else if(event_id >= LIG_PROD_TEST_EVT_START && event_id <= LIG_PROD_TEST_EVT_END) {
        return LIG_EVT_PROD_TEST;
    }else if(event_id >= LIG_TIMER_EVT_START && event_id <= LIG_TIMER_EVT_END) {
        return LIG_EVT_TIMER;
    }else if(event_id >= LIG_PIXELS_EVT_START && event_id <= LIG_PIXELS_EVT_END) {
        return LIG_EVT_PIXELS;
    }else if(event_id >= LIG_IR_EVT_START && event_id <= LIG_IR_EVT_END) {
        return LIG_EVT_IR;
    }else if(event_id >= LIG_BUTTON_EVT_START && event_id <= LIG_BUTTON_EVT_END) {
        return LIG_EVT_BUTTON;
    }else if(event_id >= LIG_BLE_REMOTE_EVT_START && event_id <= LIG_BLE_REMOTE_EVT_END){
        return LIG_EVT_BLE_REMOTE;
    }else if(event_id >= LIG_FFC_EVT_START && event_id <= LIG_FFC_EVT_END) {
        return LIG_EVT_FFC;
    }else if(event_id >= LIG_MCAST_EVT_START && event_id <= LIG_MCAST_EVT_END) {
        return LIG_EVT_MCAST;
    }else{
        return LIG_EVT_INVALID;
    }

    return LIG_EVT_INVALID;
}

/**
 * @brief        事件回调函数
 *
 * @param[in] :  event         事件信息
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_event_callback(APP_EVENT_MSG_S *event)
{
    LIG_EVENT_CLUSTER_E evt_cluster = LIG_EVT_INVALID;

    if(NULL == event) {
        return;
    }

    evt_cluster = __ty_app_get_lig_event_cluster(event->event_id);
    if(LIG_EVT_INVALID == evt_cluster) {
        TAL_PR_ERR("can not find define event cluster id:%d", event);
        return;
    }

    TAL_PR_DEBUG("event id :0X%X cluster:%d ->>>>", event->event_id, evt_cluster);

    switch(evt_cluster) {
        case LIG_EVT_DEV_CTRL:
            ty_app_lig_event_dev_ctrl(event);
        break;
        case LIG_EVT_NETWORK:
            ty_app_lig_event_network(event);
        break;
        case LIG_EVT_WHITE:
            ty_app_lig_event_white(event);
        break;
        case LIG_EVT_COLOR:
            ty_app_lig_event_color(event);
        break;  
        case LIG_EVT_SCENE:
            ty_app_lig_event_scene(event);
        break;
        case LIG_EVT_MUSIC:
            ty_app_lig_event_music(event);
        break;    
        case LIG_EVT_PROD_TEST:
            ty_app_lig_event_prod_test(event);
        break;
    #if defined(ENABLE_LIGHT_TIMER) && (ENABLE_LIGHT_TIMER) 
        case LIG_EVT_TIMER:
            ty_app_lig_event_timer(event);
        break; 
    #endif
    #if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS) 
        case LIG_EVT_PIXELS:
            ty_app_lig_event_pixels(event);
        break;  
    #endif
    #if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR) 
        case LIG_EVT_IR:
            ty_app_lig_event_ir(event);
        break;
    #endif
    #if defined(ENABLE_LIGHT_BLE_REMOTE) && (ENABLE_LIGHT_BLE_REMOTE)
        case LIG_EVT_BLE_REMOTE:
            ty_app_lig_event_ble_remote(event);
        break;
    #endif
    #if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
        case LIG_EVT_BUTTON:
        #if defined(ENABLE_DIMMER_PAINT) && ((ENABLE_DIMMER_PAINT))
            ty_app_lig_event_button(event);
        #endif
        break;
    #endif
    #if defined(ENABLE_LIGHT_FFC_REMOTE) && (ENABLE_LIGHT_FFC_REMOTE)
        case LIG_EVT_FFC:
            ty_app_lig_event_ffc_remote(event);
        break;
    #endif
    #if defined(ENABLE_LIGHT_MCAST) && (ENABLE_LIGHT_MCAST)
        case LIG_EVT_MCAST:
            ty_app_lig_event_mcast(event);
        break;
    #endif
        default: 
        break; 
    }

    return;
}