/**
 * @file ty_app_lig_hardware.h
 * @author www.tuya.com
 * @brief ty_app_lig_hardware module is used to register hardware 
 * @version 0.1
 * @date 2023-02-05
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __TY_APP_LIG_HARDWARE_H__
#define __TY_APP_LIG_HARDWARE_H__

#include "tuya_cloud_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*********************** macro define ***********************
***********************************************************/


/***********************************************************
********************** typedef define **********************
***********************************************************/
typedef UCHAR_T TY_PIXELS_DRIVER_TYPE;
#define TY_PIXELS_WS2812            0
#define TY_PIXELS_WS2812B           1
#define TY_PIXELS_SM16703P          2
#define TY_PIXELS_WS2814            3
#define TY_PIXELS_SM16704PK         4
#define TY_PIXELS_SM16714P          5
#define TY_PIXELS_CC16703           6
#define TY_PIXELS_YX1903B           7
#define TY_PIXELS_SK6812            8

/***********************************************************
******************* function declaration *******************
***********************************************************/
#if (defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR))
/**
 * @brief    OEM 硬件注册
 *
 * @param     none 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_lig_oem_hardware_reg(VOID_T);
#else 
/**
 * @brief    硬件注册
 *
 * @param     none 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_lig_hardware_reg(VOID_T);
#endif

#ifdef __cplusplus
}
#endif

#endif /* __TY_APP_LIG_HARDWARE_H__ */
