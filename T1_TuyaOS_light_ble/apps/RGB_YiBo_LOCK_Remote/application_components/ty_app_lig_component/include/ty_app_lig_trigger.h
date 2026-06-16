/**
 * @file ty_app_lig_trigger.h
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-02-05
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __TY_APP_LIG_TRIGGER_H__
#define __TY_APP_LIG_TRIGGER_H__

#include "tuya_cloud_types.h"
#include "tuya_app_config.h"
#include "ty_app_lig_module.h"
#include "ty_app_lig_trigger_timer.h"
#include "ffc_app.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*********************** macro define ***********************
***********************************************************/


/***********************************************************
********************** typedef define **********************
***********************************************************/


/***********************************************************
******************* function declaration *******************
***********************************************************/
#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON) 
/**
 * @brief       检测到有效按键后，触发相应事件
 *
 * @param[in] :    name     按键名称
 * @param[in] :    mode     按键模式
 * @param[in] :    fun      按键功能
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_button_trigger(IN CHAR_T *name, LIG_BUTTON_MODE_E mode, LIG_BUTTON_FUN_E fun);
#endif

#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
/**
 * @brief       检测到有效按键后，触发相应事件
 *
 * @param[in] :    mode     按键模式
 * @param[in] :    fun      按键功能
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_ir_trigger(LIG_IR_MODE_E mode, LIG_IR_FUN_E fun);
#endif

#if defined (ENABLE_LIGHT_BLE_DATA_HANDLE) && (ENABLE_LIGHT_BLE_DATA_HANDLE)
/**
 * @brief   收到ble数据后, 触发相应事件
 *
 * @param[in] type: ble数据类型
 * @param[in] mac: ble mac地址
 * @param[in] p_data: ble数据
 *
 * @return none
 */
VOID_T ty_app_lig_ble_data_trigger(UCHAR_T type, UCHAR_T *mac, UCHAR_T *p_data, UCHAR_T len);
#endif

/**
 * @brief   收到ffc数据后, 触发相应事件
 *
 * @param[in] type: ffc数据类型
 * @param[in] mac: ble mac地址
 * @param[in] p_data: ble数据
 *
 * @return none
 */
VOID_T ty_app_lig_ffc_data_trigger(UCHAR_T *p_data, UCHAR_T len);

/**
 * @brief: 收到ffc状态后, 触发相应事件
 * @param {IN ffc_cb_state_t state  -> Current remote control network configuration state} 
 * @retval: null
 */
INT_T ty_app_light_ffc_statecb(IN ffc_cb_state_t state);

#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER) 
/**
* @brief matter 属性改变通知回调
*
* @param[in] 
* @return 
*/
VOID ty_app_matter_attr_change_handle(UINT16_T endpoint, UINT32_T cluster_id, UINT32_T attr_id, UINT8_T attr_type, UINT16_T len, UINT8_T *raw_buffer);

/**
* @brief matter 命令回调
*
* @param[in] 
* @return 
*/
OPERATE_RET ty_app_matter_command_handle(UINT16_T endpoint, UINT32_T cluster_id, UINT32_T cmd_id, PVOID_T pTlvReader);


/**
* @brief matter 命令回调
*
* @param[in] 
* @return 
*/
VOID ty_app_matter_event_cb(MATTER_EVT_E event, PVOID_T parg);
#endif


#ifdef __cplusplus
}
#endif

#endif /* __TY_APP_LIG_TRIGGER_H__ */
