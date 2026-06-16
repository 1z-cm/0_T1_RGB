/**
 * @file ty_app_lig_trigger_ble.c
 * @author www.tuya.com
 * @version 0.1
 * @date 2024-12-10
 *
 * @copyright Copyright (c) tuya.inc 2024
 *
 */
#include "ty_sys.h" 
#include "tuya_app_config.h"
#include "ty_app_lig_event.h"

#include "app_light_ble.h"


#if defined (ENABLE_LIGHT_BLE_DATA_HANDLE) && (ENABLE_LIGHT_BLE_DATA_HANDLE)

/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/
#if (defined (ENABLE_LIGHT_BLE_REMOTE) && (ENABLE_LIGHT_BLE_USER_REMOTE)) || (defined (ENABLE_LIGHT_BLE_USER_REMOTE) && (ENABLE_LIGHT_BLE_USER_REMOTE))
typedef struct{
    BLE_REMOTE_CMD_T cmd;
    UINT_T event_id;
    PVOID_T p_arg;
}BLE_REMOTE_LIST_T;
#endif

/***********************************************************
***********************variable define**********************
***********************************************************/
#define BLE_CMD_TYPELEN 5
/***********************************************************
***********************function define**********************
***********************************************************/
#if (defined (ENABLE_LIGHT_BLE_REMOTE) && (ENABLE_LIGHT_BLE_USER_REMOTE)) || (defined (ENABLE_LIGHT_BLE_USER_REMOTE) && (ENABLE_LIGHT_BLE_USER_REMOTE))
BLE_REMOTE_LIST_T ble_remote_list[] = {
    {BLE_REMOTE_BIND_INDICATE_CMD,          EVT_LIG_BLE_REMOTE_BIND_INDICATE,       NULL},
    {BLE_REMOTE_UNBIND_INDICATE_CMD,        EVT_LIG_BLE_REMOTE_UNBIND_INDICATE,     NULL},
    {BLE_REMOTE_FAVORITES_CMD,              EVT_LIG_BLE_REMOTE_FAVORITES,           NULL},
    {BLE_REMOTE_COUNTDOWN_CMD,              EVT_LIG_BLE_REMOTE_COUNTDOWN,           NULL},
    {BLE_REMOTE_SWITCH_CMD,                 EVT_LIG_SET_SWITCH_TRIG,                NULL},
    {BLE_REMOTE_LIG_BRIGHT_STEP_CMD,        EVT_LIG_BLE_REMOTE_SINGLE_STEP_BRIGHT,  NULL},
    {BLE_REMOTE_LIG_BRIGHT_STEPLESS_CMD,    EVT_LIG_BLE_REMOTE_BRIGHT_STEPLESS,     NULL},
    {BLE_REMOTE_LIG_TEMPR_STEP_CMD,         EVT_LIG_BLE_REMOTE_SINGLE_STEP_TEMPR,   NULL},
    {BLE_REMOTE_LIG_TEMPR_STEPLESS_CMD,     EVT_LIG_BLE_REMOTE_TEMPR_STEPLESS,      NULL},
    {BLE_REMOTE_LIG_SEVEN_COLOR_STEP_CMD,   EVT_LIG_BLE_REMOTE_SEVEN_COLOR_STEP,    NULL},
    {BLE_REMOTE_LIG_COLOR_H_STEPLESS_CMD,   EVT_LIG_BLE_REMOTE_COLOR_H_SPELESS,     NULL},
    {BLE_REMOTE_LIG_COLOR_HSV_CMD,          EVT_LIG_BLE_REMOTE_COLOR_HSV_SET,       NULL},
    {BLE_REMOTE_LIG_SCENE_CHANGE_CMD,       EVT_LIG_BLE_REMOTE_SCENE_CHANGE,        NULL},
    {BLE_REMOTE_LIG_NIGHT,                  EVT_LIG_BLE_REMOTE_NIGHT,               NULL},
    {BLE_REMOTE_LOCAL_RESET_CMD,            EVT_LIG_LOCAL_NET_RESET,                NULL},
    // 添加音乐模式命令映射
    {BLE_REMOTE_LIG_MUSIC_CMD,      EVT_LIG_BLE_REMOTE_MUSIC,           NULL},
    //添加动态模式命令映射
    {BLE_REMOTE_LIG_ACTIVE_CMD,      EVT_LIG_BLE_REMOTE_ACTIVE,           NULL},
     //添加开灯命令映射
    {BLE_REMOTE_SWITCH_ON_CMD,      EVT_LIG_SET_SWITCH_ON,           NULL},
     //添加关灯命令映射
    {BLE_REMOTE_SWITCH_OFF_CMD,      EVT_LIG_SET_SWITCH_OFF,           NULL},
};
#endif


#if (defined (ENABLE_LIGHT_BLE_REMOTE) && (ENABLE_LIGHT_BLE_USER_REMOTE)) || (defined (ENABLE_LIGHT_BLE_USER_REMOTE) && (ENABLE_LIGHT_BLE_USER_REMOTE))
/**
 * @brief   find ble remote cmd and trigger event
 *
 * @param[in] p_data: ble data
 *
 * @return none
 */
VOID_T __ty_app_lig_find_ble_remote_cmd(UCHAR_T *p_data, UCHAR_T len)
{
    UCHAR_T cmd = 0;
    TAL_PR_NOTICE("ble remote trigger cmd=%d", p_data[4]);
    cmd = p_data[4];
    //TAL_PR_NOTICE(">>> STEP 3: Trigger received cmd=%d", cmd); // [添加
    for(UINT_T i = 0; i < CNTSOF(ble_remote_list); i++){
        if(ble_remote_list[i].cmd == cmd){
           // TAL_PR_NOTICE(">>> STEP 3.1: Mapping found! Event ID: %d", ble_remote_list[i].event_id); // [添加]
            //TAL_PR_NOTICE("ble remote cmd:%d", cmd);
            ty_app_event_post(APP_EVT_GROUP_LIGHT, ble_remote_list[i].event_id, p_data + BLE_CMD_TYPELEN, len - BLE_CMD_TYPELEN);
            break;
        }
    }
    return;
}
#endif


/**
 * @brief   收到ble数据后, 触发相应事件
 *
 * @param[in] type: ble数据类型
 * @param[in] mac: ble mac地址
 * @param[in] p_data: ble数据
 *
 * @return none
 */
VOID_T ty_app_lig_ble_data_trigger(UCHAR_T type, UCHAR_T *mac, UCHAR_T *p_data, UCHAR_T len)
{
    if(NULL == p_data || len < BLE_CMD_TYPELEN){
        TAL_PR_NOTICE("ble remote data error len %d", len);
        return;
    }

    switch (type){
        #if (defined (ENABLE_LIGHT_BLE_REMOTE) && (ENABLE_LIGHT_BLE_USER_REMOTE)) || (defined (ENABLE_LIGHT_BLE_USER_REMOTE) && (ENABLE_LIGHT_BLE_USER_REMOTE))
        case BLE_DATA_REMOTE_TYPE:{
            __ty_app_lig_find_ble_remote_cmd(p_data, len);
        }break;
        #endif

        default:{
        }break;
    }

    return;
}

#endif



