/**
 * @file ty_app_lig_trigger_ffc.c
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

#include "app_light_ffc.h"



/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/
#if defined (ENABLE_LIGHT_FFC_REMOTE) && (ENABLE_LIGHT_FFC_REMOTE)
typedef struct{
    FFC_REMOTE_T cmd;
    UINT_T event_id;
    PVOID_T p_arg;
}FFC_REMOTE_LIST_T;
#endif

#define FFC_MAXLEN 8
#define FFC_CMD_TYPELEN 2
/***********************************************************
***********************variable define**********************
***********************************************************/

#if defined (ENABLE_LIGHT_FFC_REMOTE) && (ENABLE_LIGHT_FFC_REMOTE)
FFC_REMOTE_LIST_T ffc_remote_list[] = {
    {FFC_REMOTE_FAVORITES,                    EVT_LIG_FFC_EVT_FAVORITES,              NULL},
    {FFC_REMOTE_SCHEDULED_CLOSE,              EVT_LIG_FFC_EVT_SCHEDULED_CLOSE,        NULL},
    {FFC_REMOTE_BRIGHT_STEP,                  EVT_LIG_FFC_EVT_BRIGHT_STEP,            NULL},
    {FFC_REMOTE_BRIGHT_STEPLESS,              EVT_LIG_FFC_EVT_BRIGHT_STEPLESS,        NULL},
    {FFC_REMOTE_TEMP_STEP,                    EVT_LIG_FFC_EVT_TEMP_STEP,              NULL},
    {FFC_REMOTE_TEMP_STEPLESS,                EVT_LIG_FFC_EVT_TEMP_STEPLESS,          NULL},
    {FFC_REMOTE_COLOR_CHANGE,                 EVT_LIG_FFC_EVT_COLOR_CHANGE,           NULL},
    {FFC_REMOTE_H_STEP,                       EVT_LIG_FFC_EVT_H_STEP,                 NULL},     
    {FFC_REMOTE_H_STEPLESS,                   EVT_LIG_FFC_EVT_COLOR_H_SPELESS,        NULL},
    {FFC_REMOTE_HSV,                          EVT_LIG_FFC_EVT_COLOR_HSV_SET,          NULL},
    {FFC_REMOTE_SWITCH_SCENES,                EVT_LIG_FFC_EVT_SWITCH_SCENES,          NULL},
    {FFC_REMOTE_SPECIAL_MODE,                 EVT_LIG_FFC_EVT_NIGHT,                  NULL},
    {FFC_REMOTE_MESH_ONOFF,                   EVT_LIG_FFC_EVT_SWITCH_ONOFF,           NULL},
    {FFC_REMOTE_MESH_BTIGHT_INCREMENT,        EVT_LIG_FFC_EVT_MESH_BTIGHT_INCREMENT,  NULL},
    {FFC_REMOTE_LOCAL_RESET,                  EVT_LIG_LOCAL_NET_RESET,                NULL},

};


/***********************************************************
***********************function define**********************
***********************************************************/

/**
 * @brief   收到ffc数据后, 触发相应事件
 *
 * @param[in] type: ffc数据类型
 * @param[in] mac: ffc mac地址
 * @param[in] p_data: ffc数据
 *
 * @return none
 */
VOID_T ty_app_lig_ffc_data_trigger(UCHAR_T *p_data, UCHAR_T len)
{
    UCHAR_T tempbuf[FFC_MAXLEN] = {0};
    UCHAR_T mode_byte = 0;
    UCHAR_T func_byte = 0;

    if(NULL == p_data || len > FFC_MAXLEN || len < FFC_CMD_TYPELEN){
        TAL_PR_NOTICE("ffc remote data error len %d", len);
        return;
    }

    if(app_ffc_lig_enable_state_get() == FALSE){
        TAL_PR_DEBUG("ffc lig is disable");
        return OPRT_OK;
    }
    
    memcpy(tempbuf, p_data, len);

    TAL_PR_DEBUG("ffc remote data len %d", len);
    for(int i=0;i<len;i++)
    {
        TAL_PR_DEBUG_RAW("0x%02x ",p_data[i]);
    }
    

    mode_byte = tempbuf[0];  // 高 8 位
    func_byte = tempbuf[1];  // 低 8 位
    
    TAL_PR_DEBUG("ffc remote mode cmd:0x%02x", mode_byte);

    if(mode_byte != FFC_REMOTE_MODE_LIGHT && mode_byte!= FFC_REMOTE_MODE_NORMAL)
    {
        TAL_PR_NOTICE("ffc remote func cmd:0x%02x error", func_byte);
        return;
    }

    for(UINT_T i = 0; i < CNTSOF(ffc_remote_list); i++){
        if(ffc_remote_list[i].cmd == func_byte){
            TAL_PR_NOTICE("ffc remote cmd:0x%02x event_id:%08x", func_byte, ffc_remote_list[i].event_id);
            ty_app_event_post(APP_EVT_GROUP_LIGHT, ffc_remote_list[i].event_id, p_data + FFC_CMD_TYPELEN, len - FFC_CMD_TYPELEN);
            break;
        }
    }

    return;
}

/**
 * @brief: The light flashes three times when the remote control is equipped with a network.
 * @param {IN ffc_cb_state_t state  -> Current remote control network configuration state} 
 * @retval: null
 */
INT_T ty_app_light_ffc_statecb(IN ffc_cb_state_t state)
{
    OPERATE_RET op_ret = -1;
    STATIC BOOL_T init_flag = FALSE;

    TAL_PR_NOTICE("****FFC REMOTE STATE %d",state);
    
    if(FFC_CONTROL_STATE == state)//未启用ffc遥控器，但是之前配对过，重启后底下连上了，这种也禁用低功耗模式 
    {
        tkl_wifi_set_lp_mode(FALSE,0);
        tal_cpu_sleep_mode_set(FALSE, TUYA_CPU_SLEEP);
    }

    if(app_ffc_lig_enable_state_get() == FALSE){
        TAL_PR_DEBUG("ffc lig is disable");
        return OPRT_OK;
    }

    if (FFC_BINDING_SUCCESS_STATE == state) {
        TAL_PR_NOTICE("****FFC REMOTE BIND SUCC****");
        if(FALSE == init_flag) {
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_FFC_BIND_INDICATE, NULL, 0);    
            init_flag = TRUE;
        }
    }
    
    return OPRT_OK;
}
#endif

//#endif



