/**
 * @file app_light_tm_count_down.h
 * @author www.tuya.com
 * @brief app_light_countdown module is used to process light countdown timer
 * @version 0.1
 * @date 2023-02-08
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */
#ifndef __APP_LIGHT_TM_COUNT_DOWN__
#define __APP_LIGHT_TM_COUNT_DOWN__

#include "tuya_cloud_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*********************** macro define ***********************
***********************************************************/


/***********************************************************
********************** typedef define **********************
***********************************************************/
typedef VOID_T (*TM_COUNT_DOWN_INFORM_CB)(VOID_T);

/***********************************************************
******************* function declaration *******************
***********************************************************/
/**
 * @brief         倒计时初始化
 *
 * @param[in] :   over_cb 倒计时结束时处理回调
 * @param[in] :   report_interval 倒计时上报周期,单位s
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_count_down_init(TM_COUNT_DOWN_INFORM_CB over_cb, UINT_T report_interval_s);

/**
 * @brief         启动倒计时
 *
 * @param[in] :   倒计时时间,单位:秒
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_start_count_down_timer(UINT_T time_s);

/**
 * @brief         启动倒计时
 *
 * @param[in] :   倒计时时间,单位:秒
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_stop_count_down_timer(VOID_T);

/**
 * @brief        同步倒计时
 *
 * @param[in] :   NONE
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_count_down_syn(VOID_T);

#ifdef __cplusplus
}
#endif

#endif /* __APP_LIGHT_TM_COUNT_DOWN__ */