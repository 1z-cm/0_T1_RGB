/**
 * @file app_light_net_active.h
 * @author www.tuya.com
 * @version 0.1
 * @date 2024-08-02
 *
 * @copyright Copyright (c) tuya.inc 2024
 *
 */

#ifndef __APP_LIGHT_NET_ACTIVE_H__
#define __APP_LIGHT_NET_ACTIVE_H__

#include "tuya_cloud_types.h"
#include "tdu_light_types.h"

#include "tbl_light_storage.h"
#ifndef LIG_KEY_ACTIVE
#define LIG_KEY_ACTIVE      "active_mode"//设备激活状态
#endif


#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/

/***********************************************************
********************function declaration********************
***********************************************************/
/**
 * @brief      应用端获取设备激活状态
 *
 * @param[in]  none
 *
 * @return True：is active  False: is not active
 */
BOOL_T app_read_dev_active_status(VOID_T);

/**
 * @brief      应用端保存设备激活状态
 *
 * @param[in]  active_status
 *
 * @return none
 */
VOID_T app_save_dev_active_status(BOOL_T active_status);

/**
 * @brief      应用端清除设备激活状态
 *
 * @param[in]  none
 *
 * @return none
 */
VOID_T app_clear_dev_active_status(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __APP_LIGHT_NET_ACTIVE_H__ */
