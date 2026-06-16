/**
 * @file ty_app_lig_event.h
 * @author www.tuya.com
 * @brief ty_app_lig_event module is used to process light application event
 * @version 0.1
 * @date 2023-01-29
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __TY_APP_LIG_EVENT_H__
#define __TY_APP_LIG_EVENT_H__

#include "tuya_cloud_types.h"
#include "tuya_app_config.h"
#include "ty_app_lig_event_code.h"
#include "ty_event_loop.h"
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
 * @brief        事件回调函数
 *
 * @param[in] :  event         事件信息
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */

VOID_T ty_app_event_callback(APP_EVENT_MSG_S *event);

/**
 * @brief        设备基础控制事件处理
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_dev_ctrl(APP_EVENT_MSG_S *event);

/**
 * @brief        网络事件处理
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_network(APP_EVENT_MSG_S *event);

/**
 * @brief         处理调光事件（调亮度/色温）
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_white(APP_EVENT_MSG_S *event);

/**
 * @brief         处理调色/彩光事件
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_color(APP_EVENT_MSG_S *event);

/**
 * @brief         处理场景事件
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_scene(APP_EVENT_MSG_S *event);

/**
 * @brief         处理音乐律动事件
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_music(APP_EVENT_MSG_S *event);

/**
 * @brief        成品产测事件处理
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_prod_test(APP_EVENT_MSG_S *event);

/**
 * @brief         处理定时事件
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_timer(APP_EVENT_MSG_S *event);

/**
 * @brief         处理涂抹事件
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_pixels(APP_EVENT_MSG_S *event);

/**
 * @brief         处理红外事件
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_ir(APP_EVENT_MSG_S *event);

/**
 * @brief         ble remote event process
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_ble_remote(APP_EVENT_MSG_S *event);

/** @brief         处理按键事件
 * 
 * @param[in] :   event
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_button(APP_EVENT_MSG_S *event);

/**
 * @brief        局域网组播事件处理
 *
 * @param[in] :   event
 *
 * @return
 */
VOID_T ty_app_lig_event_mcast(APP_EVENT_MSG_S *event);

/**
 * @brief        ffc remote event process
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */

VOID_T ty_app_lig_event_ffc_remote(APP_EVENT_MSG_S *event);

#if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
BOOL_T ty_app_get_last_all_switch_state(VOID_T);
BOOL_T ty_app_get_cur_all_switch_state(VOID_T);
#endif

#ifdef __cplusplus
}
#endif

#endif /* __TY_APP_LIG_EVENT_H__ */
