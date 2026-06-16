/**
 * @file app_count_reset_times.c
 * @author www.tuya.com
 * @brief app_count_reset_times module is used to count the number of the device reset
 * @version 0.1
 * @date 2022-12-22
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#include "ty_sys.h"
#include "tuya_app_config.h"

#if defined(ENABLE_DEV_RESET_POWER_ON) && (ENABLE_DEV_RESET_POWER_ON)

#include "tuya_devos_utils.h"
#include "app_flash_reset_cnt.h"
#include "app_count_reset_times.h"
/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/


/***********************************************************
***********************variable define**********************
***********************************************************/
STATIC UINT8_T  sg_rst_num_threshold = DEV_POWER_ON_NUM;
STATIC UINT8_T  sg_rst_addition_num_after_active = DEV_POWER_ON_ADDITION_NUM;
STATIC TIMER_ID sg_timeout_timer = NULL;
STATIC UINT_T   sg_timeout_time_ms = DEF_COUNT_RST_TIMES_TIMEOUT;
STATIC BOOL_T   sg_is_already_count_rst_times = FALSE;

/***********************************************************
***********************function define**********************
***********************************************************/
STATIC VOID_T __app_count_rst_timeout_cb(TIMER_ID timer_id, VOID_T *arg)
{
    app_write_reset_num_in_flash(0);

    TAL_PR_DEBUG("clear reset times");

    return;
}

/**
 * @brief  是否是上电复位
 *
 * @param[in]:null
 * @return BOOL_T->true,电源复位，false，其它复位
 */
STATIC BOOL_T __is_power_on_reboot(VOID)
{
    TUYA_RESET_REASON_E rst_info = tal_system_get_reset_reason(NULL);

    TAL_PR_NOTICE("reset info -> reason is %d", rst_info);
    if (TUYA_RESET_REASON_POWERON == rst_info) {
        return TRUE;
    }

    return FALSE;
}

/**
 * @brief      设置连续重启次数阈值
 *
 * @param[in]  threshold_num  连续重启次数阈值
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_set_rst_threshold_num(UINT8_T threshold_num)
{
    if (threshold_num <= 1) {
        TAL_PR_ERR("threshold_num <= 1, invalid!");
        return OPRT_INVALID_PARM;
    }

    sg_rst_num_threshold = threshold_num; 

    return OPRT_OK;
}


/**
 * @brief      设置连续重启追加次数
 *
 * @param[in]  addition_num  连续重启追加次数, 只有在设备激活后才能生效
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_set_rst_addition_num_after_active(UINT8_T addition_num)
{
    sg_rst_addition_num_after_active = addition_num;
    TAL_PR_DEBUG("rst_add_num=%d",sg_rst_addition_num_after_active);
    return OPRT_OK;
}


/**
 * @brief     增加设备连续上电的次数
 *
 * @param     none
 * 
 * @return    是否超出阈值  TRUE:超出阈值  FALSE:没有超出阈值
 */
BOOL_T app_count_power_on_reset_times(VOID_T)
{
    BOOL_T is_exceed = FALSE;
    UINT8_T cur_rst_cnt = 0;
    UINT8_T rst_num_threshold = sg_rst_num_threshold;
    OPERATE_RET rt = OPRT_OK;

    if (TRUE != __is_power_on_reboot()) {
        return FALSE;
    }

    /* 增加灯重置次数的计数值 */
    cur_rst_cnt = app_read_reset_num_in_flash();

    cur_rst_cnt += 1;

    TAL_PR_NOTICE("current rst count: %d", cur_rst_cnt); 

    TUYA_CALL_ERR_LOG(tal_sw_timer_create(__app_count_rst_timeout_cb, NULL, &sg_timeout_timer));

    sg_is_already_count_rst_times =  TRUE;

    rst_num_threshold += sg_rst_addition_num_after_active;

    TAL_PR_NOTICE("rst threshold:%d", rst_num_threshold);
    /*comapre count tiems*/
    if (cur_rst_cnt >= rst_num_threshold) {
        is_exceed = TRUE;
    }else {
        is_exceed = FALSE;
        TUYA_CALL_ERR_LOG(tal_sw_timer_start(sg_timeout_timer, sg_timeout_time_ms, TAL_TIMER_ONCE));
    }
     
    app_write_reset_num_in_flash(cur_rst_cnt);

    return is_exceed;
}

/**
 * @brief      清空上下电的累计计数
 *           （清空计数的同时也会停止计数超时定时器）
 *
 * @param none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_count_rst_clear_times(VOID_T)
{     
    TAL_PR_NOTICE("clear rst count"); 

    return app_write_reset_num_in_flash(0);
}

/**
 * @brief       停止计数超时定时器
 *
 * @param none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_count_rst_stop_timeout_timer(VOID_T)
{
    if(FALSE == sg_is_already_count_rst_times) {
        return OPRT_OK;
    }

    if(TRUE == tal_sw_timer_is_running(sg_timeout_timer)) {
        return tal_sw_timer_stop(sg_timeout_timer);
    }

    return OPRT_OK;
}

/**
 * @brief       设置计算连续上电次数的超时时间，
 *              超时时间到达后，会计数会自动清零，超时时间默认是 DEF_COUNT_RST_TIMES_TIMEOUT
 *              该接口的调用必须要在 app_count_rst_times 接口之前
 *
 * @param[in]  times_ms       超时时间
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_count_rst_set_timeout(UINT_T times_ms)
{
    if(TRUE == sg_is_already_count_rst_times) {
        TAL_PR_ERR("please set befor count reset times");
        return OPRT_COM_ERROR;
    }

    if(times_ms <= 500) {
        TAL_PR_ERR("time_ms less 500");
        return OPRT_INVALID_PARM;
    }

    sg_timeout_time_ms = times_ms;

    return OPRT_OK;
}
#endif