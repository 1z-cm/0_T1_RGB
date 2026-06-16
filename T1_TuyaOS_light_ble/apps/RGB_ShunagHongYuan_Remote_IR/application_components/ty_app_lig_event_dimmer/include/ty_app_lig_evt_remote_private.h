/**
 * @file ty_app_lig_evt_remote.h
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-04-03
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __TY_APP_LIG_EVT_REMOTE_H__
#define __TY_APP_LIG_EVT_REMOTE_H__

#include "tuya_cloud_types.h"
#include "ty_app_lig_evt_timer.h"

#ifdef __cplusplus
extern "C" {
#endif

#if (defined(ENABLE_LIGHT_FFC_REMOTE) && ENABLE_LIGHT_FFC_REMOTE == 1) || \
    (defined(ENABLE_LIGHT_BLE_REMOTE) && ENABLE_LIGHT_BLE_REMOTE == 1)

/***********************************************************
*********************** macro define ***********************
***********************************************************/
#define REMOTE_FAVORITE_FILE    "favorite"
#define REMOTE_DATA_LEN     4
/***********************************************************
********************** typedef define **********************
***********************************************************/

typedef enum{
    FFC_REMOTE=0,
    BLE_REMOTE,
}LIGHT_REMOTE_CTRL_TYPE;

/***********************************************************
******************* function declaration *******************
***********************************************************/
/**
 * @brief         擦除uf数据
 *
 * @param[in]     key          存储索引
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_remote_favorite_erase_data(CHAR_T *key);

/**
 * @brief         beacon/ffc遥控器喜爱收藏
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_favorites(UCHAR_T *p_data, UCHAR_T len);

/**
 * @brief         beacon/ffc遥控器亮度步进调节
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_set_bright(UCHAR_T *p_data, UCHAR_T len);

/**
 * @brief         beacon/ffc遥控器色温步进调节
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_set_tempr(UCHAR_T *p_data, UCHAR_T len, LIGHT_REMOTE_CTRL_TYPE remote_type);

/**
 * @brief         beacon/ffc遥控器七彩步进调节
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_set_seven_color(UCHAR_T *p_data, UCHAR_T len);

/**
 * @brief         beacon/ffc遥控器彩光设置
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_set_hsv(UCHAR_T *p_data, UCHAR_T len, LIGHT_REMOTE_CTRL_TYPE remote_type);

/**
 * @brief         beacon/ffc遥控器切换情景
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_change_scene(UCHAR_T *p_data, UCHAR_T len);

//beacon遥控器音乐模式
VOID_T ty_app_remote_lig_music(UCHAR_T *p_data, UCHAR_T len);

//beacon遥控器动态模式
VOID_T ty_app_remote_lig_active(UCHAR_T *p_data, UCHAR_T len);

/**
 * @brief         beacon/ffc遥控器无极调色温
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_set_tempr_stepless(UCHAR_T *p_data, UCHAR_T len, LIGHT_REMOTE_CTRL_TYPE remote_type);

/**
 * @brief         beacon/ffc遥控器夜灯
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_night(UCHAR_T *p_data, UCHAR_T len, LIGHT_REMOTE_CTRL_TYPE remote_type);

/**
 * @brief         beacon/ffc遥控器倒计时
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_remote_countdown(UCHAR_T *p_data, UCHAR_T len);

/**
 * @brief         beacon/ffc遥控器提示
 *
 * @param[in] :   cnt 提示次数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_indicate(UCHAR_T cnt);

/**
 * @brief         ffc遥控器hsv无极调节 
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_set_hsv_stepless(UCHAR_T *p_data, UCHAR_T len);

/**
 * @brief         beacon/ffc遥控器无极调亮度
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_set_bright_stepless(UCHAR_T *p_data, UCHAR_T len);

/**
 * @brief 处理遥控器如果处于高级定时功能则停止收藏
 * 
 * 
 * 
 * @return 操作结果状态：
 *         TRUE  - 可以处理收藏
 *         FALSE - 不处理收藏，退出遥控器
 */
BOOL_T ty_app_remote_lig_stop_favourite(UCHAR_T *p_data);

#endif

#ifdef __cplusplus
}
#endif

#endif /* __TY_APP_LIG_EVT_BLE_REMOTE_H__ */