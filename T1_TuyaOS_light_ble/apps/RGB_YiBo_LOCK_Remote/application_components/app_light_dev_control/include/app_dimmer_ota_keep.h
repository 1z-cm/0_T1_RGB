/**
 * @file app_dimmer_ota_keep.h
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-04-20
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef _APP_DIMMER_OTA_KEEP_H_
#define _APP_DIMMER_OTA_KEEP_H_

#include "tuya_cloud_types.h"

#ifdef __cplusplus
extern "C" {
#endif
/***********************************************************
************************macro define************************
***********************************************************/
#define DIMMER_OTA_KEEP_SAVE_ADDR       0x1EA000
#define DIMMER_OTA_KEEP_SAVE_SIZE       4096

#define OTA_KEEP_PIN_INVALID            0xFF

/***********************************************************
************************typedef define************************
***********************************************************/

/***********************************************************
********************function declaration********************
***********************************************************/
/**
 * @brief    固件升级时全彩灯光保持功能初始化
 *
 * @param[in] : p_switch_pin : 总控引脚配置
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_ota_keep_init(LIGHT_SWITCH_PIN_CFG_T *p_switch_pin);

/**
 * @brief    全彩灯光保持功能所需的数据写入
 *
 * @param[in] : switch_state : 总控开关
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_ota_keep_save_infor(BOOL_T switch_state);

#ifdef __cplusplus
}
#endif

#endif /*_APP_DIMMER_OTA_KEEP_H_*/