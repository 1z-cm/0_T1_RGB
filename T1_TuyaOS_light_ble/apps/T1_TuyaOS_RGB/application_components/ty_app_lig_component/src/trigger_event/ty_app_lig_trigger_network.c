/**
 * @file ty_app_lig_trigger_network.c
 * @author www.tuya.com
 * @version 0.1
 * @date 2022-07-20
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */
#include "tuya_app_config.h"
#include "ty_sys.h"

#include "ty_app_starts_up_intf.h"
#include "ty_app_lig_event.h"
#include "ty_app_lig_module.h"
#include "ty_app_lig_trigger.h"
#include "tuya_wifi_status.h"
#include "tuya_ble_sdk.h"
/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/

/***********************************************************
***********************variable define**********************
***********************************************************/
STATIC BOOL_T sg_is_network_config =  FALSE;
/***********************************************************
***********************function define**********************
***********************************************************/
/**
* @brief gw 状态改变处理回调
*
* @param[in] status tuya sdk gateway status info
* @return 
*/
VOID_T ty_app_gw_status_changed_cb(IN CONST GW_STATUS_E status)
{
    return;
}

/**
* @brief 复位状态处理
*
* @param[in] type tuya sdk gateway reset type
* @return 
*/
VOID_T ty_app_gw_reset_cb(GW_RESET_TYPE_E type)
{
    ty_app_event_post_synchronous(APP_EVT_GROUP_LIGHT, EVT_LIG_RESET_DEV_DATA, NULL, 0x00);

    return;
}

#if defined(ENABLE_LIGHT_MCAST) && (ENABLE_LIGHT_MCAST)
/**
 * @brief      触发组播相应事件
 *
 * @param[in] :   multicast ctrl data
 *
 * @return
 */
VOID_T ty_app_lig_mcast_trigger_cb(APP_LIG_MCAST_CTRL_T* ctrl_data)
{
    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_MCAST_CTRL, ctrl_data, SIZEOF(APP_LIG_MCAST_CTRL_T));
}
#endif

extern void tuya_ble_clear_rmt_ctrl(void);
STATIC VOID __ty_app_lig_ffc_init_proc(INT32_T *ffc_inited, GW_WIFI_NW_STAT_E stat)
{
    OPERATE_RET ret = OPRT_OK;
    STATIC BOOL_T ffc_dpupload = FALSE;

    if(stat == STAT_PROXY_ACTIVED || stat == STAT_LOW_POWER)
    {
        return;
    }
#if defined(ENABLE_LIGHT_FFC_REMOTE) && (ENABLE_LIGHT_FFC_REMOTE)
    if(NULL != tuya_iot_get_dp_prop_value(NULL, LIGHT_FFC_DP)){
        if(OPRT_OK == app_light_ffc_data_init(ty_app_light_ffc_statecb, ty_app_lig_ffc_data_trigger)){
            *ffc_inited = TRUE;
        }
        if(stat == STAT_CLOUD_CONN || stat == STAT_AP_CLOUD_CONN)
        {
            if(!ffc_dpupload)
            {
                app_light_ffc_dpupload();
                ffc_dpupload = true;
            }
        }
        /*在开启遥控器DP下，未配网启动，device_init拿不到DP点判断，先初始化蓝牙遥控器，所以这里需要关掉蓝牙扫描功能*/
        tuya_ble_clear_rmt_ctrl();
        TAL_PR_NOTICE("stop bt scan OK");
        
    }else{
        TAL_PR_NOTICE("ffc dp not exist");
    }
#endif
    return;
}

/**
* @brief 网络状态回调
*
* @param[in] stat tuya sdk definition of wifi-net status
* @return 
*/
VOID ty_app_wf_nw_stat_cb(IN CONST GW_WIFI_NW_STAT_E stat)
{
    STATIC BOOL_T is_wifi_lowpower_flag =  FALSE;        //wifi是否低功耗标志 TRUE:低功耗 FALSE:非低功耗
    STATIC BOOL_T ffc_inited = FALSE;
    TAL_PR_NOTICE("--->net state change to:%d", stat);
    
   switch (stat) {
    case STAT_UNPROVISION:{
        sg_is_network_config = TRUE;
        ty_app_event_post_synchronous(APP_EVT_GROUP_LIGHT, EVT_LIG_RESET_DEV_DATA, NULL, 0x00);
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_EZ_INDICATE, NULL, 0);
    }
    break;
    case STAT_AP_STA_UNCFG:
    case STAT_UNPROVISION_AP_STA_UNCFG:{
        sg_is_network_config = TRUE;
        ty_app_event_post_synchronous(APP_EVT_GROUP_LIGHT, EVT_LIG_RESET_DEV_DATA, NULL, 0x00);
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_AP_INDICATE, NULL, 0);
    }
    break;
    case STAT_STA_DISC:{
        if(TRUE == sg_is_network_config) {
            sg_is_network_config = FALSE;
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_STOP_NET_INDICATE, NULL, 0);
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_RECOVER_MODE_SHOW, NULL, 0);
        }
        if(TRUE == is_wifi_lowpower_flag) {
            tkl_wifi_set_lp_mode(FALSE, 1);
            is_wifi_lowpower_flag = FALSE;
        }
    }
    break;
    case STAT_STA_CONN:
    case STAT_LOW_POWER:{
        #if defined(ENABLE_LIGHT_FFC_REMOTE) && (ENABLE_LIGHT_FFC_REMOTE)
        __ty_app_lig_ffc_init_proc(&ffc_inited ,stat);
        #endif
        if(TRUE == sg_is_network_config) {
            sg_is_network_config = FALSE;
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_STOP_NET_INDICATE, NULL, 0);
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_RECOVER_MODE_SHOW, NULL, 0);
        }
        if(FALSE == ffc_inited && FALSE == is_wifi_lowpower_flag) {
            tkl_wifi_set_lp_mode(TRUE, 1);
            is_wifi_lowpower_flag = TRUE;
        }
    }
    break;
    case STAT_CLOUD_CONN:
    case STAT_AP_CLOUD_CONN:
    case STAT_PROXY_ACTIVED:{
#if defined(ENABLE_LIGHT_FFC_REMOTE) && (ENABLE_LIGHT_FFC_REMOTE)
        __ty_app_lig_ffc_init_proc(&ffc_inited ,stat);
#endif

#if defined(ENABLE_LIGHT_MCAST) && (ENABLE_LIGHT_MCAST)
        app_light_mcast_slave_init(ty_app_lig_mcast_trigger_cb);
#endif
        if(TRUE == sg_is_network_config) {
            sg_is_network_config = FALSE;
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_STOP_NET_INDICATE, NULL, 0);
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_RECOVER_MODE_SHOW, NULL, 0);
        }
        if(FALSE == ffc_inited && FALSE == is_wifi_lowpower_flag) {
            tkl_wifi_set_lp_mode(TRUE, 1);
            is_wifi_lowpower_flag = TRUE;
        }
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_REPORT_DEV_STATE,  NULL, 0);
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SAVE_ACTIVE_STATUS, NULL, 0);
    }
    break;
    default:
        break;
    }
}

#if defined (ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
/**
* @brief matter 配网状态回调
*
* @param[in] event matter definition of pairing status
* @return 
*/
VOID ty_app_matter_event_cb(MATTER_EVT_E event, PVOID_T parg) 
{
    STATIC UCHAR_T first_net_flag = TRUE;              //首次配网标志。 TRUE:第一次配网 FALSE:第二次+的fablic配网
    
    GW_WIFI_NW_STAT_E wifi_state = STAT_LOW_POWER;

    IDENTIFY_CFG_T cfg = {.times = 1, .period = 500};

    get_wf_gw_nw_status(&wifi_state);

    TAL_PR_NOTICE(">matter stat:%d",event);

    switch (event) {
    case MATTER_EVT_COMMISSON_START:
        TAL_PR_NOTICE("start matter config auto blink %d",wifi_state);
        if(STAT_OTHER_UNCFG != wifi_state) {
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_IDENTIFY, &cfg, SIZEOF(cfg));
            first_net_flag = FALSE;
        } else {
            ty_app_event_post_synchronous(APP_EVT_GROUP_LIGHT, EVT_LIG_RESET_DEV_DATA, NULL, 0x00);
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_EZ_INDICATE, NULL, 0);
            first_net_flag = TRUE;
        }
        break;
    case MATTER_EVT_COMMISSON_OK:  /* matter Commissioned */
        TAL_PR_NOTICE("matter config auto blink ok %d", wifi_state);
        if(FALSE == first_net_flag) {
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_IDENTIFY, &cfg, SIZEOF(cfg));
        } else {
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_STOP_NET_INDICATE, NULL, 0);
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_RECOVER_MODE_SHOW, NULL, 0);
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_REPORT_DEV_STATE,  NULL, 0);
            first_net_flag = FALSE;
        }
        break;

    case MATTER_EVT_FABRIC_REMOVED:
        TAL_PR_NOTICE("matter fablic removed");
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_IDENTIFY, &cfg, SIZEOF(cfg));
        break;

    case MATTER_EVT_COMMISSION_STOP: 
    case MATTER_EVT_COMMISSON_FAILED: 
        break;

    default:
        TAL_PR_NOTICE("not match matter event %d",event);
        break;
    }
}
#endif
