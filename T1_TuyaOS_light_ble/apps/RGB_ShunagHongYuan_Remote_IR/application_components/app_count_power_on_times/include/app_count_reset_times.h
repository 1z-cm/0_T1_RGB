/**
 * @file app_count_reset_times.h
 * @author www.tuya.com
 * @brief app_count_reset_times module is used to count the number of the device reset
 * @version 0.1
 * @date 2022-12-22
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#ifndef __APP_COUNT_RESET_TIMES_H__
#define __APP_COUNT_RESET_TIMES_H__

#include "tuya_cloud_types.h"
#include "app_flash_reset_cnt.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
************************macro define************************
***********************************************************/
#define DEF_COUNT_RST_TIMES_TIMEOUT              5000      /* 默认上电计数清除时间 单位 MS */

/***********************************************************
************************typedef define************************
***********************************************************/

/***********************************************************
********************function declaration********************
***********************************************************/
/**
 * @brief      设置连续硬件重启次数阈值
 *
 * @param[in]  threshold_num  连续重启次数阈值
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_set_rst_threshold_num(UINT8_T threshold_num);

/**
 * @brief      设置连续重启追加次数
 *
 * @param[in]  addition_num  连续重启追加次数, 只有在设备激活后才能生效
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_set_rst_addition_num_after_active(UINT8_T addition_num);

/**
 * @brief       增加设备连续上电的次数
 *
 * @param     none
 * 
 * @return    是否超出阈值  TRUE:超出阈值  FALSE:没有超出阈值
 */
BOOL_T app_count_power_on_reset_times(VOID_T);

/**
 * @brief      清空上下电的累计计数
 *
 * @param none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_count_rst_clear_times(VOID_T);

/**
 * @brief       停止计数超时定时器
 *
 * @param none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_count_rst_stop_timeout_timer(VOID_T);

/**
 * @brief       设置计算连续上电次数的超时时间，
 *              超时时间到达后，会计数会自动清零，超时时间默认是 DEF_COUNT_RST_TIMES_TIMEOUT
 *              该接口的调用必须要在 app_count_rst_times 接口之前
 *
 * @param[in]  times_ms       超时时间
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_count_rst_set_timeout(UINT_T times_ms);

#ifdef __cplusplus
}
#endif

#endif /* __APP_COUNT_RESET_TIMES_H__ */
