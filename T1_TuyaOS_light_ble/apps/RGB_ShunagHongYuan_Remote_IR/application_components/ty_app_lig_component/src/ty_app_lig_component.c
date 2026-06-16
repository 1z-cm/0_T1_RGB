/**
 * @file ty_app_lig_component.c
 * @author www.tuya.com
 * @brief ty_app_component module is used to light application entrance
 * @version 0.1
 * @date 2022-05-31
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#include "tuya_app_config.h"
#include "ty_sys.h"
#include "tuya_bt.h"

#include "tdu_light_types.h"

#ifndef ENABLE_TY_MATTER
#include "ty_meta_report.h"
#endif

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER) 
#include "tdl_dimmer_manage.h"
#endif

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS) 
#include "tdl_pixel_dev_manage.h"
#endif

#if defined(ENABLE_NVS_STORAGE) && (ENABLE_NVS_STORAGE)
#include "tbs_nvs.h"
#endif

#include "tbl_light_storage.h"

#if defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR)
#include "tfm_oem_cfg_parse.h"
#include "ty_app_lig_oem_config.h"
#endif

#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER == 1) 
#include "tal_matter_identify.h"
#include "tbl_light_matter_storage.h"
#include "app_light_matter.h"
#endif

#include "ty_app_starts_up_intf.h"
#include "ty_app_lig_hardware.h"
#include "ty_app_lig_color.h"
#include "ty_app_lig_module.h"
#include "ty_app_lig_event.h"
#include "ty_app_lig_trigger.h"
#include "app_dimmer_music.h"
#include "app_light_ir_remote_user.h"
#if defined(ENABLE_UART_AI)&&(ENABLE_UART_AI == 1)
#include "app_uart_ai.h"
#endif
/***********************************************************
************************macro define************************
***********************************************************/

#define COUNTDOWN_REPORT_INTERVAL_S       60u
/***********************************************************
***********************typedef define***********************
***********************************************************/

/***********************************************************
***********************variable define**********************
***********************************************************/
#if defined(ENABLE_FIRMWARE_DEBUG) && (ENABLE_FIRMWARE_DEBUG) 
STATIC TIMER_ID sg_show_heap_timer_id = NULL;
#endif

/***********************************************************
***********************function define**********************
***********************************************************/
/**
 * @brief Show Heapsize
 *
 * @return
 */
VOID __show_heap_size(TIMER_ID timerID, VOID_T *pTimerArg)
{
    TAL_PR_DEBUG("heapsize :%d byte", tal_system_get_free_heap_size());
}

/**
 * @brief when ota start,disable lan
 *
 * @return
 */
STATIC OPERATE_RET __ty_app_lig_ota_process_cb(VOID_T * arg)
{

#if defined(ENABLE_TUYA_LAN) && (ENABLE_TUYA_LAN==1)
    STATIC BOOL_T s_is_disable_lan = FALSE;

    if(FALSE == s_is_disable_lan) {
        s_is_disable_lan = TRUE;
        TAL_PR_NOTICE("ota start, disable lan");
        tuya_svc_lan_disable();
    }
#endif

    return OPRT_OK;
}

/**
 * @brief when ota finish
 *
 * @return
 */
STATIC OPERATE_RET __ty_app_lig_ota_finish_cb(VOID_T * arg)
{
    OPERATE_RET rt = OPRT_OK;
#if defined(ENABLE_DIMMER_OTA_KEEP) && (ENABLE_DIMMER_OTA_KEEP) || \
    defined(ENABLE_PIXELS_OTA_KEEP) && (ENABLE_PIXELS_OTA_KEEP)
    BOOL_T switch_state = app_light_get_switch_state();
    TUYA_CALL_ERR_LOG(app_dimmer_ota_keep_save_infor(switch_state));
#endif

    return rt;
}

#if defined(ENABLE_TY_INFORM_OTA_REQ) && (ENABLE_TY_INFORM_OTA_REQ)
/**
 * @brief   有 MCU OTA 和设备本身 OTA 请求时，通知应用的处理回调函数，
 *
 * @param[in] :    fw       ota 请求信息
 *
 * @return OPRT_OK 表示接受本次 OTA 请求, 非 OPRT_OK 表示拒绝本次请求
 */
int ty_app_upgrade_pre_cb(IN CONST FW_UG_S *fw)
{
#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
     __ty_app_lig_ota_finish_cb(NULL);
#endif
    return TRUE;
}
#endif

/**
 * @brief  light reset when the times of power_on over limit
 *
 * @param  none 
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_lig_power_on_reset(VOID *data)
{
    OPERATE_RET rt = OPRT_OK;
    #if defined(ENABLE_DEV_RESET_POWER_ON) && (ENABLE_DEV_RESET_POWER_ON)
    app_count_rst_clear_times();
    #endif
    rt = ty_app_event_post_synchronous(APP_EVT_GROUP_LIGHT, EVT_LIG_LOCAL_NET_RESET, NULL, 0);

    return rt;
}


#if defined(ENABLE_LIGHT_NET_CHANNEL_PRIORITY) && (ENABLE_LIGHT_NET_CHANNEL_PRIORITY)
/**
 * @brief  light set network channel priority
 *
 * @param  ch_priority: network channel priority
 * 
 * @return none
 */
STATIC VOID_T __ty_app_lig_net_channel_priority_set(LIGHT_NET_CHANNEL_PRIORITY_E ch_priority)
{
    UINT8_T chan_para[3] = {TY_DP_REPT_CHAN_LAN, TY_DP_REPT_CHAN_MQTT, TY_DP_REPT_CHAN_BLE};

    switch (ch_priority){
        case LAN_MQTT_BLE:{//brief: wifi priority
            TAL_PR_DEBUG("lan>mq>ble");
            chan_para[0] = TY_DP_REPT_CHAN_LAN;
            chan_para[1] = TY_DP_REPT_CHAN_MQTT;
            chan_para[2] = TY_DP_REPT_CHAN_BLE;
        }break;
        case BLE_LAN_MQTT:{//brief: ble priority
            TAL_PR_DEBUG("ble>lan>mq");
            chan_para[0] = TY_DP_REPT_CHAN_BLE;
            chan_para[1] = TY_DP_REPT_CHAN_LAN;
            chan_para[2] = TY_DP_REPT_CHAN_MQTT;
        }break;
        case MQTT_LAN_BLE:{
            TAL_PR_DEBUG("mq>lan>ble");
            chan_para[0] = TY_DP_REPT_CHAN_MQTT;
            chan_para[1] = TY_DP_REPT_CHAN_LAN;
            chan_para[2] = TY_DP_REPT_CHAN_BLE;
        }break;
        case LAN_BLE_MQTT:{
            TAL_PR_DEBUG("lan>ble>mq");
            chan_para[0] = TY_DP_REPT_CHAN_LAN;
            chan_para[1] = TY_DP_REPT_CHAN_BLE;
            chan_para[2] = TY_DP_REPT_CHAN_MQTT;
        }break;
        case BLE_MQTT_LAN:{
            TAL_PR_DEBUG("ble>mq>lan");
            chan_para[0] = TY_DP_REPT_CHAN_BLE;
            chan_para[1] = TY_DP_REPT_CHAN_MQTT;
            chan_para[2] = TY_DP_REPT_CHAN_LAN;
        }break;
        case MQTT_BLE_LAN:{
            TAL_PR_DEBUG("mq>ble>lan");
            chan_para[0] = TY_DP_REPT_CHAN_MQTT;
            chan_para[1] = TY_DP_REPT_CHAN_BLE;
            chan_para[2] = TY_DP_REPT_CHAN_LAN;
        }break;
        default:{
            TAL_PR_DEBUG("def lan>mq>ble");
            chan_para[0] = TY_DP_REPT_CHAN_LAN;
            chan_para[1] = TY_DP_REPT_CHAN_MQTT;
            chan_para[2] = TY_DP_REPT_CHAN_BLE; 
        }break;
    }
#if defined(ENABLE_COMMUNICATE_PRIORITY) && (ENABLE_COMMUNICATE_PRIORITY)
    ty_set_dp_rept_chan(chan_para, CNTSOF(chan_para), FALSE);
#endif
}
#endif


#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)

/**
* @brief identify 结束回调
*
* @param[in] VOID_T
* @return 
*/
STATIC VOID_T __ty_app_lig_identify_finish_cb(VOID_T) 
{
    //恢复开始前的状态
    ty_app_event_post_synchronous(APP_EVT_GROUP_LIGHT, EVT_LIG_RECOVER_MODE_SHOW, NULL, 0);
}

/**
* @brief 开始identify
*
* @param[in] endpoint
* @param[in] currentEffectIdentifier
* @return 
*/
STATIC VOID __ty_app_matter_identify_start_cb(USHORT_T endpoint, UCHAR_T currentEffectIdentifier)
{
    TAL_PR_NOTICE("matter identify start");

    IDENTIFY_CFG_T cfg = {.times = LIGHT_CONN_NET_REMIND_MAX_TIME, .period = 500};
    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_IDENTIFY, &cfg, SIZEOF(cfg));
}

/**
* @brief 停止identify
*
* @param[in] endpoint
* @param[in] currentEffectIdentifier
* @return 
*/
STATIC VOID __ty_app_identify_stop_cb(USHORT_T endpoint, UCHAR_T currentEffectIdentifier)
{
    ty_app_event_post_synchronous(APP_EVT_GROUP_LIGHT, EVT_LIG_STOP_IDENTIFY, NULL, 0);
}

/**
* @brief identify 回调
*
* @param[in] endpoint
* @param[in] currentEffectIdentifier
* @return 
*/
STATIC VOID __ty_app_identify_effect_cb(USHORT_T endpoint, UCHAR_T currentEffectIdentifier)
{
    TAL_PR_DEBUG("app_identify_effect_cb");
    IDENTIFY_CFG_T cfg = {.times = LIGHT_CONN_NET_REMIND_MAX_TIME, .period = 500};

    switch(currentEffectIdentifier) {
        case 0x00:
            cfg.times = 2;
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_IDENTIFY, &cfg, SIZEOF(cfg));
            break;
        case 0x01:
        case 0x02:
        case 0x0b:
            cfg.times = 15;
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_IDENTIFY, &cfg, SIZEOF(cfg));
            break;
        case 0xfe:
        case 0xff:
            ty_app_event_post_synchronous(APP_EVT_GROUP_LIGHT, EVT_LIG_STOP_NET_INDICATE, NULL, 0);
            break;
        default:break;
    }
}
#endif

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER) 
/**
 * @brief 打开全彩设备驱动
 *
 * @param[in] none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_lig_open_dimmer_device(VOID)
{
    OPERATE_RET rt = OPRT_OK;
    TDL_DIMMER_HANDLE dimmer_handle = NULL;
    USHORT_T app_data_max = LIGHT_COLOR_RESOLUTION;

    TUYA_CALL_ERR_RETURN(tdl_dimmer_find(LIGHT_DEV_NAME, &dimmer_handle));

    TUYA_CALL_ERR_RETURN(tdl_dimmer_open(dimmer_handle, app_data_max));

    return OPRT_OK;
}

OPERATE_RET ty_app_lig_dimmer_fun_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    /* open device  */
    ty_app_lig_open_dimmer_device();

    /* dimmer paint */
#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT) 
    TUYA_CALL_ERR_RETURN(app_dimmer_paint_init());
#endif

    /* scene */
#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE) 
    TUYA_CALL_ERR_RETURN(app_dimmer_scene_init());
#endif

    /* music */
#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC) 
    TUYA_CALL_ERR_RETURN(app_dimmer_music_init());
#endif

    return OPRT_OK;
}
#endif

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS) 
/**
 * @brief          打开幻彩设备驱动
 *
 * @param[in] :   leds_num         幻彩灯珠数量
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_lig_open_pixels_device(UINT_T leds_num)
{
    OPERATE_RET rt = OPRT_OK;
    PIXEL_DEV_CONFIG_T cfg = {0};
    PIXEL_HANDLE_T pixel_handle = NULL;

    TUYA_CALL_ERR_RETURN(tdl_pixel_dev_find(LIGHT_DEV_NAME, &pixel_handle));

    cfg.pixel_num = leds_num;
    cfg.pixel_resolution = LIGHT_COLOR_RESOLUTION;
    TUYA_CALL_ERR_RETURN(tdl_pixel_dev_open(pixel_handle, &cfg));  

    return OPRT_OK;
}

OPERATE_RET ty_app_lig_pixels_fun_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    UINT_T led_num = PIXEL_TOTAL_NUM;

    /* clipping */
#if defined(ENABLE_LIGHT_CLIP) && (ENABLE_LIGHT_CLIP)
    TUYA_CALL_ERR_RETURN(app_pixels_clip_init());
#endif

    /* open device  */
#if defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR)
    led_num = ty_app_lig_oem_get_led_total_num();
#endif
#if defined(ENABLE_LIGHT_CLIP) && (ENABLE_LIGHT_CLIP)
    led_num = app_pixels_clip_get_curr_num();
#endif
    TUYA_CALL_ERR_RETURN(ty_app_lig_open_pixels_device(led_num));

    /* smear */
#if defined(ENABLE_LIGHT_SMEAR) && (ENABLE_LIGHT_SMEAR) 
    TUYA_CALL_ERR_RETURN(app_pixels_smear_init());
#endif

    /* scene */
#if defined(ENABLE_LIGHT_PIXELS_SCENE) && (ENABLE_LIGHT_PIXELS_SCENE) 
    TUYA_CALL_ERR_RETURN(app_pixels_scene_init());
#endif

/* music */
#if defined(ENABLE_LIGHT_PIXELS_LOCAL_MUSIC) && (ENABLE_LIGHT_PIXELS_LOCAL_MUSIC) 
#if defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR)
    if (TRUE == ty_app_lig_oem_is_local_music_enable()) {
        TUYA_CALL_ERR_RETURN(app_pixels_local_music_init());
    }
#else
    TUYA_CALL_ERR_RETURN(app_pixels_local_music_init());
#endif
#endif

#if defined(ENABLE_LIGHT_PIXELS_APP_MUSIC) && (ENABLE_LIGHT_PIXELS_APP_MUSIC) 
    TUYA_CALL_ERR_RETURN(app_pixels_real_music_init());
#endif

    return OPRT_OK;
}

#endif


#if defined(ENABLE_LIGHT_TIMER) && (ENABLE_LIGHT_TIMER) 
OPERATE_RET ty_app_lig_timer_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    /* countdown */
#if defined(ENABLE_LIGHT_TM_COUNT_DOWN) && (ENABLE_LIGHT_TM_COUNT_DOWN) 
    TUYA_CALL_ERR_RETURN(app_light_tm_count_down_init(ty_app_lig_count_down_trigger, COUNTDOWN_REPORT_INTERVAL_S));
#endif

    /* rhythm timer */
#if defined(ENABLE_LIGHT_TM_RHYTHM) && (ENABLE_LIGHT_TM_RHYTHM) 
    TUYA_CALL_ERR_RETURN(app_light_tm_rhythm_init(ty_app_lig_tm_rhythm_trigger));
#endif

     /* sleep timer */
#if defined(ENABLE_LIGHT_TM_SLEEP) && (ENABLE_LIGHT_TM_SLEEP)
    TUYA_CALL_ERR_RETURN(app_light_tm_sleep_init(ty_app_lig_tm_sleep_trigger));
#endif

     /* wake timer */
#if defined(ENABLE_LIGHT_TM_WAKE) && (ENABLE_LIGHT_TM_WAKE)
    TUYA_CALL_ERR_RETURN(app_light_tm_wake_init(ty_app_lig_tm_wake_trigger));
#endif

     /* cycle timer */
#if defined(ENABLE_LIGHT_TM_CYCLE) && (ENABLE_LIGHT_TM_CYCLE) 
    TUYA_CALL_ERR_RETURN(app_light_tm_cycle_init(ty_app_lig_tm_cycle_trigger));
#endif

     /* random timer */
#if defined(ENABLE_LIGHT_TM_RANDOM) && (ENABLE_LIGHT_TM_RANDOM) 
    TUYA_CALL_ERR_RETURN(app_light_tm_random_init(ty_app_lig_tm_random_trigger));
#endif

    return rt;
}
#endif


/**
 * @brief   照明服务启动入口
 *
 * @param  data 事件数据
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_light_basic_service_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK; 

    /* hardware register */
#if defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR)
    TUYA_CALL_ERR_RETURN(ty_app_lig_oem_hardware_reg());
#else
    TUYA_CALL_ERR_RETURN(ty_app_lig_hardware_reg());
#endif

    /* color service init */ 
#if defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR)
    TUYA_CALL_ERR_RETURN(ty_app_lig_oem_color_init());
#else
    TUYA_CALL_ERR_RETURN(ty_app_light_color_init());
#endif

    /* power t20 */
#if defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR)
    BOOL_T t20_status = FALSE;
    t20_status = ty_app_lig_oem_get_t20_status();
    tal_cpu_set_lp_mode(FALSE);    //设置总开关标志、进入cpu低功耗
    app_light_set_lp_flag(t20_status);    // 临时增加：设置应用低功耗(保存到应用上)
    tkl_wifi_set_lp_mode(FALSE, 1);     //不管是否配置T20, 都要退出wifi低功耗
#else
#if defined(ENABLE_LIGHT_POWER_T20) && (ENABLE_LIGHT_POWER_T20)
    tal_cpu_set_lp_mode(TRUE);
    tkl_wifi_set_lp_mode(FALSE, 1);     //不管是否配置T20, 都要退出wifi低功耗
#endif
#endif

    /* ble */
    app_light_ble_function_init();

    /* switch */
    TUYA_CALL_ERR_RETURN(app_light_switch_init());

    /* night */
#if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
    TUYA_CALL_ERR_RETURN(app_light_night_init());
#endif

    /* light mode */ 
    TUYA_CALL_ERR_RETURN(app_light_mode_init());

    /* dimmer function */
#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER) 
    TUYA_CALL_ERR_RETURN(ty_app_lig_dimmer_fun_init());
#endif

    /* pixels function */
#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS) 
    TUYA_CALL_ERR_RETURN(ty_app_lig_pixels_fun_init());
#endif

#if defined (ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
    app_light_matter_ext_storage_init();
#endif

    /* device start-up status */
    TUYA_CALL_ERR_RETURN(app_light_startsup_status_init());

    /* device startup status show */
    TAL_PR_NOTICE("startup");
    ty_app_event_post_synchronous(APP_EVT_GROUP_LIGHT, EVT_LIG_DEV_STARTUP_SHOW, NULL, 0);

    /* button */
#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
    UINT_T stack_size = 1024;
    tdl_button_set_task_stack_size(stack_size);
    TUYA_CALL_ERR_RETURN(app_light_button_init(ty_app_lig_button_trigger));
#endif

// #if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR) 
//     app_light_ir_init(ty_app_lig_ir_trigger);
// #endif
TUYA_CALL_ERR_RETURN(app_light_ir_remote_user_init());

    TAL_PR_NOTICE("light basic service init OK");

    return OPRT_OK;
}

#if defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR)
/**
 * @brief   照明备选启动入口 (OEM 固件)
 *          如果 uf 中读不到数据，则会在系统 KV 初始化完成后从该备选入口启动
 *          备选启动入口中会从 kv 区读取并解析oem参数
 *
 * @param  data 事件数据
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_light_oem_alternative_start(VOID *data)
{
    OPERATE_RET rt = OPRT_OK;

    TUYA_CALL_ERR_RETURN(ty_app_lig_parse_oem_param(OEM_PARAM_AREA_KV));

    ty_app_lig_oem_param_config();

    TUYA_CALL_ERR_RETURN(ty_app_light_basic_service_init());

    /* 上下电重置 */
#if defined(ENABLE_DEV_RESET_POWER_ON) && (ENABLE_DEV_RESET_POWER_ON)
    OEM_RST_MODE_TP_E reset_mode = ty_app_lig_oem_get_reset_mode();
    if (OEM_POWER_RST_MODE == reset_mode || OEM_POWER_BUTTON_RST_MODE == reset_mode) {
        if(TRUE == app_count_power_on_reset_times()) {
            ty_app_lig_power_on_reset(NULL);
        }
    }
#endif

    ty_app_lig_oem_release();

    return OPRT_OK;
}

/**
 * @brief   照明启动入口 (OEM 固件)
 *
 * @param  data 事件数据
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h,
 */
OPERATE_RET ty_app_light_oem_start(VOID *data)
{
    OPERATE_RET rt = OPRT_OK;

    tal_sw_timer_init(); //3.6.0 及以上框架中软件定时器初始化顺序提前了，适配该版本框架时可删除。

    /* light storage*/
#if defined(ENABLE_NVS_STORAGE) && (ENABLE_NVS_STORAGE)
    TUYA_CALL_ERR_RETURN(tbs_nvs_init(NVS_STORAGE_START_ADDRESS, NVS_STORAGE_END_ADDRESS));
#endif
#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
    TUYA_CALL_ERR_RETURN(tbl_dimmer_storage_init(LIGHT_STORAGE_DELAY));
#endif
#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS) 
    TUYA_CALL_ERR_RETURN(tbl_pixels_storage_init(LIGHT_STORAGE_DELAY));
#endif

    /*register application event*/
    TUYA_CALL_ERR_RETURN(ty_app_event_register(APP_EVT_GROUP_LIGHT, ty_app_event_callback));

    TUYA_CALL_ERR_RETURN(ty_app_lig_oem_config_init());

    rt = ty_app_lig_parse_oem_param(OEM_PARAM_AREA_UF);
    if(OPRT_OK != rt) {
        ty_subscribe_event(EVENT_SDK_DB_INIT_OK, "oem_alternative_start", ty_app_light_oem_alternative_start, SUBSCRIBE_TYPE_NORMAL);
        return rt;
    }

    ty_app_lig_oem_param_config();

#if defined(ENABLE_LIGHT_NET_CHANNEL_PRIORITY) && (ENABLE_LIGHT_NET_CHANNEL_PRIORITY)
    LIGHT_NET_CHANNEL_PRIORITY_E ch_priority = LIGHT_NET_CHANNEL_PRIORITY;
    ch_priority = ty_app_lig_oem_get_net_channel_priority();
    __ty_app_lig_net_channel_priority_set(ch_priority);
#endif

    TUYA_CALL_ERR_RETURN(ty_app_light_basic_service_init());

    /* 上下电重置 */
#if defined(ENABLE_DEV_RESET_POWER_ON) && (ENABLE_DEV_RESET_POWER_ON)
    OEM_RST_MODE_TP_E reset_mode = ty_app_lig_oem_get_reset_mode();
    if (OEM_POWER_RST_MODE == reset_mode || OEM_POWER_BUTTON_RST_MODE == reset_mode) {
        if(TRUE == app_count_power_on_reset_times()) {
            ty_subscribe_event(EVENT_SDK_DB_INIT_OK, "reset", ty_app_lig_power_on_reset, SUBSCRIBE_TYPE_NORMAL);
        }
    }
#endif

    ty_app_lig_oem_release();

    return OPRT_OK;
}

#else
/**
 * @brief   照明功能参数配置
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET __ty_app_lig_param_config(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    #if defined(ENABLE_LIGHT_BLE_REMOTE) && (ENABLE_LIGHT_BLE_REMOTE) || (defined(ENABLE_LIGHT_FFC_REMOTE) && (ENABLE_LIGHT_FFC_REMOTE))
    TUYA_CALL_ERR_GOTO(app_dimmer_paint_method_init(), EXIT);
    TUYA_CALL_ERR_GOTO(app_paint_method_create(BLE_REMOTE_NAME), EXIT);
    #endif

EXIT:
    return rt;
}

/**
 * @brief   照明启动入口
 *
 * @param  data 事件数据
 *————
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_light_start(VOID *data)
{
    OPERATE_RET rt = OPRT_OK;  

    tal_sw_timer_init(); //3.6.0 及以上框架中软件定时器初始化顺序提前了，适配该版本框架时可删除。

    /* light storage*/
#if defined(ENABLE_NVS_STORAGE) && (ENABLE_NVS_STORAGE)
    TUYA_CALL_ERR_RETURN(tbs_nvs_init(NVS_STORAGE_START_ADDRESS, NVS_STORAGE_END_ADDRESS));
#endif

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
    TUYA_CALL_ERR_RETURN(tbl_dimmer_storage_init(LIGHT_STORAGE_DELAY));
#endif

    /*register application event*/
    TUYA_CALL_ERR_RETURN(ty_app_event_register(APP_EVT_GROUP_LIGHT, ty_app_event_callback));

    /* 照明功能参数配置 */
    TUYA_CALL_ERR_RETURN(__ty_app_lig_param_config());


    TUYA_CALL_ERR_RETURN(ty_app_light_basic_service_init());

#if defined(ENABLE_LIGHT_NET_CHANNEL_PRIORITY) && (ENABLE_LIGHT_NET_CHANNEL_PRIORITY)
    __ty_app_lig_net_channel_priority_set(LIGHT_NET_CHANNEL_PRIORITY);
#endif

    /* 上下电重置 */
#if defined(ENABLE_DEV_RESET_POWER_ON) && (ENABLE_DEV_RESET_POWER_ON)
    #if defined(ENABLE_LIGHT_NET_ACTIVE_RECORD) && (ENABLE_LIGHT_NET_ACTIVE_RECORD)  
    BOOL_T is_active = FALSE;
    is_active = app_read_dev_active_status();
    if(is_active == TRUE){
        app_set_rst_addition_num_after_active(DEV_POWER_ON_ADDITION_NUM);
    }else{
        app_set_rst_addition_num_after_active(0);
    }
    #endif
    if(TRUE == app_count_power_on_reset_times()) {
        ty_subscribe_event(EVENT_SDK_DB_INIT_OK, "reset", ty_app_lig_power_on_reset, SUBSCRIBE_TYPE_NORMAL);
    }
#endif

    return OPRT_OK;
}

#endif


/**
 * @brief SDK 初始化前的预初始化 注册快速启动等 SDK 事件
 *
 * @param none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_pre_sdk_init(VOID_T)
{

#if defined(ENABLE_FIRMWARE_DEBUG) && (ENABLE_FIRMWARE_DEBUG)    
    /*关闭产测超时检测标志，仅供研发调试使用*/
    ty_sys_ignore_close_factory_test();
#endif

    /* 注册照明启动事件 */
#if defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR)
    ty_subscribe_event(EVENT_SDK_EARLY_INIT_OK, "oem_start", ty_app_light_oem_start ,SUBSCRIBE_TYPE_EMERGENCY);
#else
    ty_subscribe_event(EVENT_SDK_EARLY_INIT_OK, "start", ty_app_light_start, SUBSCRIBE_TYPE_NORMAL);
#endif

    /* 订阅OTA事件,开始OTA时禁用局域网释放内存,防止OTA时内存不足导致OTA失败 */
    ty_subscribe_event(EVENT_OTA_PROCESS_NOTIFY, "firmware_ota", __ty_app_lig_ota_process_cb, SUBSCRIBE_TYPE_EMERGENCY);

    ty_subscribe_event(EVENT_OTA_FINISHED_NOTIFY, "ota.finished", __ty_app_lig_ota_finish_cb, SUBSCRIBE_TYPE_NORMAL);

    return OPRT_OK;
}

#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
/**
* @brief matter 初始化
*
* @param[in] VOID
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET ty_app_matter_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    _log_seq_reset(NULL);
    
    //注册identify回调
    tal_matter_init_identify(MATTER_ENDPOINT, MATTER_ZCL_IDENTIFY_TYPE_VISIBLE_LIGHT, __ty_app_matter_identify_start_cb, __ty_app_identify_stop_cb, __ty_app_identify_effect_cb);
    
    //Matter底层注册属性回调
    tal_matter_attribute_change_handler_register(ty_app_matter_attr_change_handle);

    //注册命令接收回调函数
    tal_matter_cluster_command_handler_register(ty_app_matter_command_handle);

    //注册matter事件回调
    tal_matter_event_notification_register(ty_app_matter_event_cb, NULL);

    //Matter底层存储写入和读取回调注册
    tal_matter_ext_attribute_handler_register(tbl_light_matter_attr_write, tbl_light_matter_attr_read);
    
    TUYA_CALL_ERR_RETURN(app_matter_init());
    return OPRT_OK;
}
#endif

/**
 * @brief 产品业务功能组件初始化
 *
 * @param none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_component_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

#if defined(ENABLE_LIGHT_PRODUCT_TEST) && (ENABLE_LIGHT_PRODUCT_TEST) 
    if(TRUE == app_light_is_prod_test_running()) {
        return OPRT_OK;
    }
#endif

    /* net indicate */
#if defined(ENABLE_LIGHT_NET_INDICATE) && (ENABLE_LIGHT_NET_INDICATE) 
    TUYA_CALL_ERR_RETURN(app_light_net_indicate_init());
#endif

#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
    app_light_identify_finish_cb(__ty_app_lig_identify_finish_cb);
#endif

    /* light timer */
#if defined(ENABLE_LIGHT_TIMER) && (ENABLE_LIGHT_TIMER) 
    TUYA_CALL_ERR_RETURN(ty_app_lig_timer_init());
#endif

    /* light keep when ota */
#if defined(ENABLE_DIMMER_OTA_KEEP) && (ENABLE_DIMMER_OTA_KEEP) || \
    defined(ENABLE_PIXELS_OTA_KEEP) && (ENABLE_PIXELS_OTA_KEEP)
#if defined(ENABLE_LIGHT_CTRL_PIN) && (ENABLE_LIGHT_CTRL_PIN)
    LIGHT_SWITCH_PIN_CFG_T pin_cfg;

    memset((UCHAR_T *)&pin_cfg, 0x00, SIZEOF(LIGHT_SWITCH_PIN_CFG_T));
    app_light_get_control_pin_cfg(&pin_cfg);
    TUYA_CALL_ERR_RETURN(app_dimmer_ota_keep_init(&pin_cfg));
#else
    TUYA_CALL_ERR_RETURN(app_dimmer_ota_keep_init(NULL));
#endif
#endif

#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER == 1)
    TUYA_CALL_ERR_RETURN(ty_app_matter_init());
#endif

#if defined(ENABLE_FIRMWARE_DEBUG) && (ENABLE_FIRMWARE_DEBUG)
    /* show heap size for debug */
    TUYA_CALL_ERR_RETURN(tal_sw_timer_create(__show_heap_size, NULL, &sg_show_heap_timer_id));
    tal_sw_timer_start(sg_show_heap_timer_id, 3000, TAL_TIMER_CYCLE);
#endif

#if defined(ENABLE_LIGHT_BLE_DATA_HANDLE) && (ENABLE_LIGHT_BLE_DATA_HANDLE)
    BOOL_T is_ble_remote = TRUE;
#if ((defined (ENABLE_LIGHT_BLE_REMOTE) && (ENABLE_LIGHT_BLE_REMOTE)) || (defined (ENABLE_LIGHT_BLE_USER_REMOTE) && (ENABLE_LIGHT_BLE_USER_REMOTE)))
    is_ble_remote = app_light_get_ble_remote_enable();
#else
    is_ble_remote = FALSE;
#endif
    if (is_ble_remote == TRUE){
        app_light_ble_data_init(ty_app_lig_ble_data_trigger);
    }
#endif

#if defined(ENABLE_LIGHT_BUZZER) && (ENABLE_LIGHT_BUZZER)
    app_light_buzzer_init();
#endif

#if defined(ENABLE_UART_AI)&&(ENABLE_UART_AI == 1)
    extern OPERATE_RET tuya_uart_ai_init(IN tuya_uart_ai_cfg_t *cfg);
    
    // UART AI配置参数
    tuya_uart_ai_cfg_t uart_ai_cfg = {
        .spkr_flow_pin = 6,           // 串口流控IO引脚，默认6
        .gx8006_power_pin = 24,       // 语音芯片供电控制引脚，默认24
        .gx8006_boot_pin = 8,         // 语音芯片BOOT引脚，默认8
        .enable_deep_sleep_mode = FALSE, // 深度睡眠模式，默认关闭
        .uart_ai_volume_dp = 101,     // 串口AI音量DP，默认101
        .enable_led_show = FALSE,     // LED显示功能，默认关闭
        .led_show_name = "led_show",  // LED显示名称
        .led_show_pin = 7,            // LED显示引脚，默认7
        .led_show_pin_level = 0       // LED显示引脚电平，默认低电平点亮
    };
    
    tuya_uart_ai_init(&uart_ai_cfg);
#endif

    return rt;
}

/**
 * @brief    获取 SOC 产品配置参数
 *
 * @param[in] : prod    产品配置
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_get_soc_product_cfg(OUT TY_WIFI_SOC_PROD_CFG_S *prod)
{
    if(NULL == prod) {
        return OPRT_COM_ERROR;
    }

    prod->start_mode   = TY_WIFI_START_MODE;
    prod->firmware_key = TY_FIRMWARE_KEY;

#if defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR)
    prod->wf_cfg        = ty_app_lig_oem_get_wf_cfg();
    prod->wf_cfg_tm_s   = ty_app_lig_oem_get_wf_cfg_time();
#else  
    prod->wf_cfg        = TY_WIFI_CFG_MTHD;
    prod->wf_cfg_tm_s   = TY_NET_CFG_TIME;
#endif

#if defined(ENABLE_TY_FIRMWARE_OEM) && (ENABLE_TY_FIRMWARE_OEM)
    prod->product_id    = TY_FIRMWARE_KEY;
#else
    prod->product_id    = TY_PRODUCT_ID;
#endif


    return OPRT_OK;
}


#if defined(ENABLE_PRODUCT_TEST_MF) && (ENABLE_PRODUCT_TEST_MF)
/**/**
 * @brief 
 * 
 */
 *
 * @param[in] :   cmd         成品产测命令字
 *                data        指令数据
 *                len         数据长度
 * @param[out] :  ret_data    产测结果返回
 *                ret_len     返回数据的长度
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_product_test_mf_cb(USHORT_T cmd, UCHAR_T *data, UINT_T len, OUT UCHAR_T **ret_data, OUT USHORT_T *ret_len)
{
    return OPRT_OK;
}
#endif
