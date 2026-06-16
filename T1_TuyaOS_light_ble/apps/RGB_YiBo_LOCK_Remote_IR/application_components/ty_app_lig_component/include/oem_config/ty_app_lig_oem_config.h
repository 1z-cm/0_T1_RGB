/**
 * @file ty_app_lig_oem_config.h
 * @author www.tuya.com
 * @brief ty_app_lig_oem_config module is used to analysis light oem configuration
 * @version 0.1
 * @date 2023-02-06
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __TY_APP_LIG_OEM_CONFIG_H__
#define __TY_APP_LIG_OEM_CONFIG_H__

#include "tuya_cloud_types.h"
#include "tuya_cloud_wifi_defs.h"
#include "ty_app_lig_oem_key.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*********************** macro define ***********************
***********************************************************/


/***********************************************************
********************** typedef define **********************
***********************************************************/
typedef UCHAR_T OEM_RST_MODE_TP_E;
#define OEM_POWER_RST_MODE                0
#define OEM_BUTTON_RST_MODE               1
#define OEM_POWER_BUTTON_RST_MODE         2

typedef UCHAR_T OEM_PARAM_MEMORY_AREA_E;
#define OEM_PARAM_AREA_UF                 0 
#define OEM_PARAM_AREA_KV                 1

typedef UCHAR_T OEM_SWITCH_GRADUAL_TYPE_E;
#define OEM_SWITCH_GRADUAL                0 
#define OEM_SWITCH_IMMEDICATE             1


/***********************************************************
******************* function declaration *******************
***********************************************************/
/**
* @brief    照明 OEM 配置参数初始化
*
* @param    none
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET ty_app_lig_oem_config_init(VOID);

/**
* @brief    读取并解析照明 OEM 配置参数
*
* @param[in]  type   oem 参数存储位置  OEM_PARAM_AREA_UF: 从 UF 区读取并解析
*                                    OEM_PARAM_AREA_KV: 从 KV 区读取解析，并将 KV 中的数据拷贝至 UF
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET ty_app_lig_parse_oem_param(OEM_PARAM_MEMORY_AREA_E type);

/**
 * @brief  将OEM 参数配置到各个模块中
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_lig_oem_param_config(VOID_T);

/**
* @brief    将 OEM 配置参数写入 UF 区
*
* @param[in] :   data     oem 配置参数数据
*                len      数据长度
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET ty_app_lig_oem_uf_write_config(IN CONST BYTE_T *data, IN CONST UINT_T len);

/**
 * @brief   获取 oem 配置中的配网工作方式
 *
 * @param  none
 *
 * @return gateway wifi config method type
 */
GW_WF_CFG_MTHD_SEL ty_app_lig_oem_get_wf_cfg(VOID_T);

/**
 * @brief   获取 oem 配置中的配网时长
 *
 * @param  none
 *
 * @return the time(s) of the gateway wifi config method type
 */
UINT_T ty_app_lig_oem_get_wf_cfg_time(VOID_T);

/**
 * @brief   获取 oem 配置中的灯珠数
 *
 * @param  none
 *
 * @return 灯珠数
 */
UINT_T ty_app_lig_oem_get_led_total_num(VOID_T);

/**
 * @brief   获取 oem 配置中的T20使能状态
 *
 * @param  none
 *
 * @return T20是否使能
 */
BOOL_T ty_app_lig_oem_get_t20_status(VOID_T);

/**
 * @brief   获取 oem 配置中的重置模式
 *
 * @param  none
 *
 * @return 重置模式
 */
OEM_RST_MODE_TP_E ty_app_lig_oem_get_reset_mode(VOID_T);

/**
 * @brief   获取 oem 配置中本地音乐是否使能
 *
 * @param  none
 *
 * @return TRUE->本地音乐使能, FALSE->本地音乐未使能
 */
BOOL_T ty_app_lig_oem_is_local_music_enable(VOID_T);

#if defined(ENABLE_LIGHT_NET_CHANNEL_PRIORITY) && (ENABLE_LIGHT_NET_CHANNEL_PRIORITY)
/**
 * @brief   获取 oem 配置中网络通道优先级
 *
 * @param  none
 *
 * @return 网络通道优先级
 */
LIGHT_NET_CHANNEL_PRIORITY_E ty_app_lig_oem_get_net_channel_priority(VOID_T);
#endif

/**
 * @brief  释放 oem 配置解析列表
 *
 * @param  none
 *
 * @return none
 */
VOID_T ty_app_lig_oem_release(VOID_T);

#ifdef __cplusplus
}
#endif

#endif /* __TY_APP_LIG_OEM_CONFIG_H__ */
