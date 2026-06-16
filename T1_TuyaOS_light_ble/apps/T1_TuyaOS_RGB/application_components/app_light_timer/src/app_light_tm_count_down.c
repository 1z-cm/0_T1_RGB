/**
 * @file app_light_count_down.c
 * @author www.tuya.com
 * @brief app_light_count_down module is used to process light count down timer
 * @version 0.1
 * @date 2023-02-08
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */
#include "tuya_app_config.h"
#include "ty_sys.h"

#if defined(ENABLE_LIGHT_TM_COUNT_DOWN) && (ENABLE_LIGHT_TM_COUNT_DOWN) 
#include "tdu_light_types.h"

#include "tbl_countdown_timer.h"

#include "app_light_tm_count_down.h"
#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
#include "tbl_light_matter.h"
#endif
/***********************************************************
************************macro define************************
***********************************************************/
#define LIGHT_COUNTDOWN_CH_IDX       (0)
#define LIGHT_COUNTDOWN_CH_NUM       (1)
/***********************************************************
***********************typedef define***********************
***********************************************************/


/***********************************************************
********************function declaration********************
***********************************************************/


/***********************************************************
***********************variable define**********************
***********************************************************/
STATIC TM_COUNT_DOWN_INFORM_CB sg_countdown_over_cb = NULL;
STATIC TBL_CD_TM_HANDLE sg_countdown_hdl = NULL;
STATIC UCHAR_T sg_is_running = FALSE;
/***********************************************************
***********************function define**********************
***********************************************************/
STATIC OPERATE_RET __app_light_tm_upload_count_down(UINT_T sec)
{
    OPERATE_RET rt = OPRT_OK;
    TY_OBJ_DP_S dp_obj_data = {0};

    dp_obj_data.dpid           = LIGHT_TM_COUNT_DOWN_DP;
    dp_obj_data.type           = PROP_VALUE;
    dp_obj_data.value.dp_value = sec;

    TUYA_CALL_ERR_RETURN(dev_report_dp_json_async(NULL, &dp_obj_data, 1));
#if defined (ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
    TBL_MATTER_ATTR_S attr_arry[1] = {0};
    attr_arry[0].cluster_id = ZCL_LIGHT_CUSTOM_CLUSTER_ID;
    attr_arry[0].attr_id = LIGHT_TM_COUNT_DOWN_DP;
    attr_arry[0].p_data = &sec;
    attr_arry[0].data_size = SIZEOF(sec);
    tbl_light_matter_report_attr(MATTER_ENDPOINT, attr_arry, 1);
#endif

    return OPRT_OK;
}

VOID_T __app_light_countdown_cb(TBL_CD_TM_HANDLE cd_hdl, IN UINT32_T remain_s, VOID_T *args)
{
    /* callback */
    if (0 == remain_s) {
        sg_is_running = FALSE;

        if (NULL != sg_countdown_over_cb) {
            sg_countdown_over_cb();
        }
    }

    /* report */
    __app_light_tm_upload_count_down(remain_s);

    return;
}

/**
 * @brief         倒计时初始化
 *
 * @param[in] :   over_cb 倒计时结束时处理回调
 * @param[in] :   report_interval_s 倒计时上报周期,单位s
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_count_down_init(TM_COUNT_DOWN_INFORM_CB over_cb, UINT_T report_interval_s)
{
    OPERATE_RET rt = OPRT_OK;

    TY_APP_PARAM_CHECK(NULL != over_cb);
    TY_APP_PARAM_CHECK(0 != report_interval_s);

    sg_countdown_over_cb = over_cb;
    
    TUYA_CALL_ERR_RETURN(tbl_countdown_time_create(__app_light_countdown_cb, NULL, &sg_countdown_hdl));

    TAL_PR_INFO("count down timer init ok!");

    return OPRT_OK;
}

/**
 * @brief         启动倒计时
 *
 * @param[in] :   倒计时时间,单位:秒
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_start_count_down_timer(UINT_T time_s)
{
    OPERATE_RET rt = OPRT_OK;
    
    TUYA_CALL_ERR_RETURN(tbl_countdown_time_start(sg_countdown_hdl, TBL_CD_DEFAULT_CYCLE_TIME_S, time_s));

    /* report */
    __app_light_tm_upload_count_down(time_s);

    sg_is_running = TRUE;
    
    return OPRT_OK;
}

/**
 * @brief         启动倒计时
 *
 * @param[in] :   倒计时时间,单位:秒
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_stop_count_down_timer(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    if (FALSE == sg_is_running) {
        return OPRT_OK;
    }
    
    TUYA_CALL_ERR_RETURN(tbl_countdown_time_stop(sg_countdown_hdl));

    /* report */
    __app_light_tm_upload_count_down(0);

    sg_is_running = FALSE;

    return OPRT_OK;
}

/**
 * @brief        同步倒计时
 *
 * @param[in] :   NONE
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_count_down_syn(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    TY_OBJ_DP_S dp_obj_data = {0};

    dp_obj_data.dpid           = LIGHT_TM_COUNT_DOWN_DP;
    dp_obj_data.type           = PROP_VALUE;
    dp_obj_data.value.dp_value = tbl_countdown_time_get_remain_sec(sg_countdown_hdl);

    TUYA_CALL_ERR_RETURN(dev_report_dp_json_async(NULL, &dp_obj_data, 1));

    return OPRT_OK;
}

#endif
