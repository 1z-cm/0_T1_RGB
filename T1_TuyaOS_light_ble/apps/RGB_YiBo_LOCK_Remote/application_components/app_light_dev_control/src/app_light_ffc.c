/**
* @file app_light_ble.c
* @author www.tuya.com
* @brief app_light_ble module is used to 
* @version 0.1
* @date 2024-12-09
*
* @copyright Copyright (c) tuya.inc 2024
*
*/
#include "tal_log.h"
#include "tuya_app_config.h"
#include "ty_sys.h" 

#include "app_light_ffc.h"
#include "tuya_wifi_status.h"
#include "ty_app_lig_event_code.h"
#include "tbl_light_storage.h"

#if defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR)
#include "tfm_oem_cfg_parse.h"
#include "ty_app_lig_oem_config.h"
#endif
/***********************************************************
*************************micro define***********************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/

/***********************************************************
***********************variable define**********************
***********************************************************/

#if defined(ENABLE_LIGHT_FFC_REMOTE) && (ENABLE_LIGHT_FFC_REMOTE)
STATIC BOOL_T sg_ffc_init_finish = FALSE; //是否初始化完成
STATIC TIMER_ID sg_ffcstatus_timer;

APP_LIG_FFC_FUN_CB g_app_lig_ffc_date_cb = NULL;
APP_LIG_FFC_STATUS_CB g_app_lig_ffc_status_cb = NULL;

STATIC BOOL_T sg_ffc_remote_enable = FALSE;
/***********************************************************
***********************function define**********************
***********************************************************/



STATIC VOID __app_light_ffc_register(VOID)
{
    STATIC BOOL_T ffc_status = FALSE;

    if (FALSE == ffc_status) {
        ffc_init(FFC_SLAVER, g_app_lig_ffc_status_cb, g_app_lig_ffc_date_cb);
        if(TRUE == sg_ffc_remote_enable) {
            ffc_bind(LIGHT_FFC_BIND_TIMEOUT);
        }
        ffc_status = TRUE;
    }
#if 1
        if(TRUE == sg_ffc_remote_enable) {
            //从配置中读取到为使能状态
            tkl_wifi_set_lp_mode(FALSE,0);
            tal_cpu_sleep_mode_set(FALSE, TUYA_CPU_SLEEP);
        }else {
            tkl_wifi_set_lp_mode(TRUE,0);
            tal_cpu_sleep_mode_set(TRUE, TUYA_CPU_SLEEP);
        }
#endif  
}

/* ffc开关数据上报 */
VOID app_light_ffc_dpupload(VOID)
{
    OPERATE_RET ret = -1;
    TY_OBJ_DP_S dp_obj_data;

#if defined(LIGHT_FFC_DP) && (LIGHT_FFC_DP) 

    if(sg_ffc_init_finish != TRUE){
        TAL_PR_ERR("ffc not init");
        return;
    }

    memset(&dp_obj_data, 0, SIZEOF(TY_OBJ_DP_S));
    dp_obj_data.dpid = LIGHT_FFC_DP;
    dp_obj_data.type = PROP_BOOL;
    dp_obj_data.value.dp_bool = sg_ffc_remote_enable;

    ret = dev_report_dp_json_async(NULL, &dp_obj_data, 1);
    if(ret != OPRT_OK) {
        TAL_PR_ERR("ffc switch report err");
    }

#endif 

}

/**
 * @brief      应用端保存ffc使能状态
 *
 * @param[in]  active_status
 *
 * @return none
 */
STATIC VOID_T app_save_ffc_enable_status(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    rt = tbl_light_write_data(LIG_KEY_FFC_ENABLE_STATE, (UCHAR_T *)&sg_ffc_remote_enable, SIZEOF(BOOL_T));
    if (OPRT_OK != rt) {
        TAL_PR_ERR("ffc enable status save err: %d!", rt);
    }

    return;
}

/**
* @brief 初始化FFC（快速功能控制）数据
* 
* 该函数用于初始化FFC功能，注册回调函数并启动定时器周期获取状态。
* 如果已经初始化过，会返回错误日志。

* @param[in] cb: FFC数据回调函数指针
*
* @return OPRT_OK 成功,其他错误码请参考  tuya_error_code.h 
*/

OPERATE_RET app_light_ffc_data_init(APP_LIG_FFC_STATUS_CB status_cb, APP_LIG_FFC_FUN_CB date_cb)
{
    OPERATE_RET ret = OPRT_OK;
    BOOL_T need_upload = FALSE;

    if(date_cb == NULL || status_cb == NULL){
        return OPRT_INVALID_PARM;
    }


    if(tbl_light_read_data(LIG_KEY_FFC_ENABLE_STATE, (UCHAR_T *)&sg_ffc_remote_enable, SIZEOF(BOOL_T)) <= 0) 
    {//首次未读取到 
        app_save_ffc_enable_status();
        need_upload = TRUE;
        TAL_PR_NOTICE("oem ffc remote enable %d",sg_ffc_remote_enable);
    }

    if(sg_ffc_init_finish == FALSE){

        g_app_lig_ffc_date_cb = date_cb;
        g_app_lig_ffc_status_cb = status_cb;
        
        __app_light_ffc_register();
        sg_ffc_init_finish = TRUE;

        if(need_upload){
            app_light_ffc_dpupload();//初始化完成后，上报一次开关状态 
        }
    }else{
        TAL_PR_ERR("ffc have init");
    }
    

    return ret;
}

/**
 * @brief      应用端清除ffc使能状态
 *
 * @param[in]  active_status
 *
 * @return none
 */
VOID_T app_clear_ffc_enable_status(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    
    rt = tbl_light_erase_data(LIG_KEY_FFC_ENABLE_STATE);
    if (OPRT_OK != rt) {
        TAL_PR_ERR("ffc erase status save err: %d!", rt);
    }

    return;
}


VOID app_ffc_enable_proc(IN BOOL_T ffc_enable)
{
    sg_ffc_remote_enable = ffc_enable;

    app_light_ffc_dpupload();

    app_save_ffc_enable_status();

    if(sg_ffc_remote_enable == TRUE)
    {    
        tkl_wifi_set_lp_mode(FALSE,0);
        tal_cpu_sleep_mode_set(FALSE, TUYA_CPU_SLEEP);
        TAL_PR_NOTICE("ty_wifi_powersave_disable");
    } else {
        tkl_wifi_set_lp_mode(TRUE,0);
        tal_cpu_sleep_mode_set(TRUE, TUYA_CPU_SLEEP);
        TAL_PR_NOTICE("ty_wifi_powersave_enable");
    }
}

BOOL_T app_ffc_lig_enable_state_get(VOID)
{
    return sg_ffc_remote_enable;
}

/**
* @brief ble set enable
*
* @param[in] is_enable: TRUE: enable  FALSE: disable
*
* @return none
*/
VOID_T app_ffc_lig_enable_state_set(BOOL_T is_enable)
{
    sg_ffc_remote_enable = is_enable;
}
#endif