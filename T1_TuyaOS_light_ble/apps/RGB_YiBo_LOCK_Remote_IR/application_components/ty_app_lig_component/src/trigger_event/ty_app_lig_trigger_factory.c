/**
 * @file ty_app_lig_trigger_factory.c
 * @author www.tuya.com
 * @version 0.1
 * @date 2022-07-20
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#include "ty_sys.h"
#include "tuya_app_config.h"

#if (defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR))
#include "ty_app_lig_oem_config.h"
#include "ty_app_lig_color.h"
#endif

#include "tbl_light_storage.h"

#include "ty_app_starts_up_intf.h"
#include "ty_app_lig_event.h"
#include "ty_app_lig_module.h"
/***********************************************************
************************macro define************************
***********************************************************/
#define PRODUCT_TEST_WIFI_1                 "tuya_mdev_test1"
#define PRODUCT_TEST_WIFI_2                 "tuya_mdev_test2"

#define PROD_TEST_WEAK_SIGNAL               -60
/***********************************************************
***********************typedef define***********************
***********************************************************/

/***********************************************************
***********************variable define**********************
***********************************************************/
#if defined(ENABLE_PRODUCT_TEST_SCAN_WIFI) && (ENABLE_PRODUCT_TEST_SCAN_WIFI)
CONST CHAR_T *cWIFI_SCAN_SSID_LIST[] = {
    PRODUCT_TEST_WIFI_1, 
    PRODUCT_TEST_WIFI_2, 
};
#endif
/***********************************************************
***********************function define**********************
***********************************************************/
#if defined(ENABLE_MF_TEST_STATUS) && (ENABLE_MF_TEST_STATUS) 
/**
 * @brief   模组产测状态通知回调
 *
 * @param[in] : status   产测各阶段的状态
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_mf_test_status_cb(TY_APP_MF_STATUS_E status)
{
    OPERATE_RET rt = OPRT_OK;

    switch (status) {
        case MF_STATUS_ENTER: {
#if defined(ENABLE_DEV_RESET_POWER_ON) && (ENABLE_DEV_RESET_POWER_ON)  
            TUYA_CALL_ERR_LOG(app_count_rst_clear_times());
            TUYA_CALL_ERR_LOG(app_count_rst_stop_timeout_timer());
#endif

#if defined(ENABLE_LIGHT_PRODUCT_TEST) && (ENABLE_LIGHT_PRODUCT_TEST) 
            app_light_prod_reset_classic_test();
#endif
            tbl_light_stop_write_timer();

            ty_app_event_post_synchronous(APP_EVT_GROUP_LIGHT, EVT_LIG_RESET_DEV_DATA, NULL, 0x00);
        } 
        break;
        case MF_STATUS_WR_CFG_FINISH: 
        break;
        case MF_STATUS_GPIOTEST_START:
        break;
        default: 
        break;
    }

    return rt;
}
#endif

#if defined(ENABLE_GET_MF_TEST_USER_PARAM) && (ENABLE_GET_MF_TEST_USER_PARAM)
/**
 * @brief      模组产测时上位机下发的 oem 配置参数通知
 *
 * @param[in] :   data     oem 配置参数数据
 *                len      数据长度
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */ 
OPERATE_RET ty_app_mf_test_user_param_cb(IN CONST BYTE_T *data, IN CONST UINT_T len)
{
    OPERATE_RET rt = OPRT_OK;

    TAL_PR_NOTICE("%s", data);

#if (defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR))
    //将 oem 配置存入 uf 区
    TUYA_CALL_ERR_RETURN(ty_app_lig_oem_uf_write_config(data, len));
    
    TUYA_CALL_ERR_RETURN(ty_app_lig_oem_save_gamma_from_config(data, len));
#endif

    return rt;
}
#endif

prodtest_ssid_info_t *__ty_app_find_target_ssid(CHAR_T *target_ssid, prodtest_ssid_info_t *wifi_arr, UINT8_T arr_cnt)
{
    UINT8_T i = 0 ;

    if(NULL == target_ssid || NULL == wifi_arr || 0 == arr_cnt) {
        return NULL;
    }

    for(i = 0;  i<arr_cnt; i++) {
        if(0 == strcmp(wifi_arr[i].ssid, target_ssid)) {
            return &wifi_arr[i];
        }
    }

    return NULL;
}

#if defined(ENABLE_PRODUCT_TEST_SCAN_WIFI) && (ENABLE_PRODUCT_TEST_SCAN_WIFI)
OPERATE_RET __app_scan_wifi_test_info_cb(INT_T flag, prodtest_ssid_info_t *ssid_info, UINT8_T info_count)
{  
#if defined(ENABLE_LIGHT_PRODUCT_TEST) && (ENABLE_LIGHT_PRODUCT_TEST) 
    prodtest_ssid_info_t *p_ssid_info = NULL;
    UINT32_T  event_id = 0;
    
    //find target ssid 
    if(FALSE == app_light_is_prod_classic_test_finish()) {
        p_ssid_info = __ty_app_find_target_ssid(PRODUCT_TEST_WIFI_1, ssid_info, info_count);
        event_id    = EVT_LIG_PROD_TEST_1;
    }else {
        p_ssid_info = __ty_app_find_target_ssid(PRODUCT_TEST_WIFI_2, ssid_info, info_count);
        event_id    = EVT_LIG_PROD_TEST_2;
    }

    //cant find target ssid 
    if(NULL == p_ssid_info) {
        return OPRT_COM_ERROR;
    }

    //post event 
    if(p_ssid_info->rssi < PROD_TEST_WEAK_SIGNAL) { //check signal
        TAL_PR_NOTICE("rssi:%d", p_ssid_info->rssi);
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_PROD_WEAK_SIGNAL, NULL, 0);
    }else if(0 == flag) {  //check authorization
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_PROD_UNAUTHOR, NULL, 0);       
    }else {
        #if defined(ENABLE_LIGHT_REPEAT_CLASSIC_TEST) && (ENABLE_LIGHT_REPEAT_CLASSIC_TEST) 
            if(TRUE == app_light_is_repeat_prod_classic_test()) {
                event_id = EVT_LIG_PROD_TEST_1;
            }
        #endif

        ty_app_event_post(APP_EVT_GROUP_LIGHT, event_id, NULL, 0); 
    }
#endif

    return OPRT_OK;
}

/**
 * @brief      获取成品产测时指定扫描的 Wi-Fi 配置信息
 *
 * @param[out] :    wifi_info    需要扫描的 Wi-Fi 配置信息
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_get_product_test_scan_wifi(OUT TY_WIFI_TEST_SCAN_INFO_T *wifi_info)
{
    if(NULL == wifi_info) {
        return OPRT_INVALID_PARM;
    }

#if defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR)
    wifi_info->wf_cfg_mthd = ty_app_lig_oem_get_wf_cfg();
#else
    wifi_info->wf_cfg_mthd = TY_WIFI_CFG_MTHD;
#endif

    wifi_info->ssid_count   = CNTSOF(cWIFI_SCAN_SSID_LIST);
    wifi_info->ssid_list    = cWIFI_SCAN_SSID_LIST;
    wifi_info->scan_info_cb = __app_scan_wifi_test_info_cb;

    return OPRT_OK;
}

#endif
