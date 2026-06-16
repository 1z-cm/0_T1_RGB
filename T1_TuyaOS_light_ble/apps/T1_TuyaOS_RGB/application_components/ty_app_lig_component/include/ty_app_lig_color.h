/**
 * @file ty_app_lig_color.h
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-02-06
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __TY_APP_LIG_COLOR_H__
#define __TY_APP_LIG_COLOR_H__

#include "tuya_app_config.h"
#include "tuya_cloud_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*********************** macro define ***********************
***********************************************************/
#define COLOR_PER_MIL(per)  (((per)*LIGHT_COLOR_RESOLUTION)/1000)

/***********************************************************
********************** typedef define **********************
***********************************************************/


/***********************************************************
******************* function declaration *******************
***********************************************************/
#if (defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR))
/**
 * @brief     OEM 光源颜色参数初始化
 *
 * @param[in] VOID_T
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_lig_oem_color_init(VOID_T);

/**
 * @brief   从 OEM 配置中读取 gamma 参数并保存
 *
 * @param[in] :   data     oem 配置参数数据
 *                len      数据长度
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_lig_oem_save_gamma_from_config(IN CONST BYTE_T *data, IN CONST UINT_T len);
#else

/**
 * @brief  光源颜色参数初始化
 *
 * @param[in] VOID_T
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_light_color_init(VOID_T);
#endif

#ifdef __cplusplus
}
#endif

#endif /* __TY_APP_LIG_COLOR_H__ */
