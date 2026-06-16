/**
 * @file app_light_mode.h
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-01-28
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __APP_LIGHT_MODE_H__
#define __APP_LIGHT_MODE_H__

#include "tuya_cloud_types.h"
#include "tuya_app_config.h"
#include "tdu_light_types.h"
#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
#include "tbl_light_matter.h"
#endif

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
#include "tbl_light_storage.h"
#ifndef LIG_KEY_MODE
#define LIG_KEY_MODE           "mode"//模式
#endif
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
 * @brief       照明模式初始化
 *
 * @param[in]   VOID
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_mode_init(VOID_T);

/**
 * @brief          设置模式
 *
 * @param[in] : mode          设置的模式
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_mode(LIGHT_MODE_E mode);

/**
 * @brief          设置模式(强制上报)
 *
 * @param[in] : mode          设置的模式
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_mode_force(LIGHT_MODE_E mode);

/**
 * @brief          设置模式 (临时的，不会记忆该状态) 
 *                 主要用于设置某些定时中的模式
 *
 * @param[in] : mode          设置的模式
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_temporary_mode(LIGHT_MODE_E mode, BOOL_T is_need_upload);

/** 
 * @brief          获取记忆的模式
 *
 * @param[in] :    none
 *
 * @return         记忆的模式
 */
LIGHT_MODE_E app_light_get_memory_mode(VOID_T);

/** 
 * @brief          获取当前正在跑的模式
 *
 * @param[in] :    none
 *
 * @return         当前模式
 */
LIGHT_MODE_E app_light_get_running_mode(VOID_T);

/** 
 * @brief          获取默认模式
 *
 * @param[in] :    none
 *
 * @return         默认模式
 */
LIGHT_MODE_E app_light_get_default_mode(VOID_T);

/**
 * @brief       上报模式数据
 *
 * @param[in]   mode    模式
 * @param[in]   is_force 是否强制上报
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_upload_mode(LIGHT_MODE_E mode, BOOL_T is_force);


#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
/**
 * @brief       matter 更新颜色模式
 *
 * @param[in]   mode    模式
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_matter_update_mode(MATTER_ENHANCDE_COLOR_MODE_E mode);


/**
 * @brief       获取matter颜色模式
 *
 * @param[in]   VOID_T
 * 
 * @return MATTER_ENHANCDE_COLOR_MODE_E
 */
MATTER_ENHANCDE_COLOR_MODE_E app_light_matter_get_mode(VOID_T);

#endif

/**
 * @brief     同步当前模式数据
 *
 * @param  none
 * 
 * @return none
 */
VOID_T app_light_mode_syn(VOID);

/**
 * @brief 清除模式数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_light_reset_mode(VOID_T);

#ifdef __cplusplus
}
#endif

#endif /* __APP_LIGHT_MODE_H__ */
