
/**
 * @file app_flash_reset_cnt.h
 * @author www.tuya.com
 * @brief app_flash_reset_cnt module is used to declare reset count operate interface
 * @version 0.1
 * @date 2022-05-26
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#ifndef __APP_FLASH_RESET_CNT_H__
#define __APP_FLASH_RESET_CNT_H__

#include "tuya_cloud_types.h"
#include "tuya_app_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*************************micro define***********************
***********************************************************/
#define DEV_POWER_ON_STORAGE_RAW                 0   //裸写 根据地址存储
#define DEV_POWER_ON_STORAGE_UFILE               1   //存在 uf 区

#ifndef DEV_POWER_ON_STORAGE_MODE
#define DEV_POWER_ON_STORAGE_MODE                DEV_POWER_ON_STORAGE_RAW
#endif

/***********************************************************
***********************typedef define***********************
***********************************************************/

/***********************************************************
***********************variable define**********************
***********************************************************/

/***********************************************************
***********************function define**********************
***********************************************************/
#if (DEV_POWER_ON_STORAGE_MODE == DEV_POWER_ON_STORAGE_RAW)
/**
 * @brief      设置存储计数的 flash 地址
 *             默认地址是 DEF_COUNT_RST_PARTINTION_START
 *             该接口的调用必须要在 app_count_rst_times 接口之前
 *
 * @param[in]  addr   flash 地址 由用户保证该区域不会和其他业务数据存储区域重叠
 * 
 * @return none
 */
VOID_T app_flash_reset_cnt_set_addr(UINT_T addr);
#endif

/**
 * @brief   从flash中读取设备的上下电次数
 *
 * @param   none 
 *
 * @return  上下电次数
 */
INT_T app_read_reset_num_in_flash(VOID_T);

/**
 * @brief     将上下电次数写入flash中
 *
 * @param[in] :  cnt    上下电次数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_write_reset_num_in_flash(UINT8_T cnt);

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /*__APP_FLASH_RESET_CNT_H__*/
