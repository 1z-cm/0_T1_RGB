/**
 * @file ty_app_lig_evt_network.c
 * @author www.tuya.com
 * @brief ty_app_lig_evt_network module is used to process network event
 * @version 0.1
 * @date 2023-02-03
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */
#include "tuya_app_config.h"
#include "ty_sys.h"
#include "ty_meta_report.h"

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
#include "tbl_light_storage.h"
#endif

#if defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR)
#include "ty_app_lig_oem_config.h"
#endif

#include "ty_app_lig_module.h"
#include "ty_app_lig_event.h"

#include "ty_app_lig_evt_timer.h"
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
#if defined(ENABLE_LIGHT_NET_INDICATE) && (ENABLE_LIGHT_NET_INDICATE)
STATIC VOID_T __ty_app_lig_start_net_indicate_prepare(VOID_T)
{
    if(TRUE  == app_light_net_indicate_is_running()) {
        return;
    }

    //开关状态需要置为开
    app_light_set_switch_state(TRUE);

#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT) 
    app_dimmer_exit_paint();
#endif

#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE) 
    app_dimmer_exit_scene();
#endif

    return;
}
#endif


STATIC VOID_T __ty_app_lig_app_clear(VOID)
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
    app_clear_ffc_enable_status();;
#endif

#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
    #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
    app_dimmer_scene_speed_data_erase();
    #endif
#endif

    return;
}


/**
 * @brief    light reset
 *
 * @param[in] VOID
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET __ty_app_lig_local_reset(VOID)
{
    OPERATE_RET ret = OPRT_OK;
    GW_WF_CFG_MTHD_SEL wf_cfg = TY_WIFI_CFG_MTHD;

    __ty_app_lig_app_clear();

#if defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR)
    wf_cfg = ty_app_lig_oem_get_wf_cfg();
#endif 

    TAL_PR_NOTICE("dev local reset");
    
    ty_meta_reset();
    
    ret = tuya_iot_wf_gw_fast_unactive(wf_cfg, TY_WIFI_START_MODE);

    return ret;
}


#if defined(ENABLE_LIGHT_NET_ACTIVE_RECORD) && (ENABLE_LIGHT_NET_ACTIVE_RECORD)    
STATIC VOID_T __ty_app_lig_app_save_active_status(VOID)
{
    BOOL_T read_status = FALSE;

    read_status = app_read_dev_active_status();

    if(read_status != TRUE){
        app_save_dev_active_status(TRUE);
    }
}
#endif

/**
 * @brief        网络事件处理
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_network(APP_EVENT_MSG_S *event)
{
    if(NULL == event) {
        return;
    }

    switch(event->event_id) {
        case EVT_LIG_LOCAL_NET_RESET:
            __ty_app_lig_local_reset();
        break;
#if defined(ENABLE_LIGHT_NET_INDICATE) && (ENABLE_LIGHT_NET_INDICATE)
        case EVT_LIG_EZ_INDICATE:
            __ty_app_lig_start_net_indicate_prepare();
            app_light_net_indicate_start(INDICATE_FREQ_FAST);
        break;
        case EVT_LIG_AP_INDICATE:
            __ty_app_lig_start_net_indicate_prepare();
            app_light_net_indicate_start(app_light_get_net_indicate_freq());
        break;
        case EVT_LIG_STOP_NET_INDICATE:{
            app_light_net_indicate_stop();
        }
        break;
#endif
#if defined(ENABLE_LIGHT_NET_ACTIVE_RECORD) && (ENABLE_LIGHT_NET_ACTIVE_RECORD)    
        case EVT_LIG_SAVE_ACTIVE_STATUS:{
            __ty_app_lig_app_save_active_status();
        }
        break;
#endif
        default:
            TAL_PR_ERR("not support network event:0X%X", event->event_id);
        break;
    }

    return;
}