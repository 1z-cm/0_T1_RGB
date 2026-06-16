/**
 * @file tbs_color_gamma.h
 * @author www.tuya.com
 * @brief tbs_color_gamma module is used to provide gamma correction service
 * @version 0.1
 * @date 2022-08-23
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#ifndef __TBS_COLOR_GAMMA_H__
#define __TBS_COLOR_GAMMA_H__

#include "tdu_light_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef struct {
    UCHAR_T gmkr;
    UCHAR_T gmkg;
    UCHAR_T gmkb;
} GAMMA_DATA_T;

typedef struct {
    UCHAR_T gmwr;
    UCHAR_T gmwg;
    UCHAR_T gmwb;
} WHITE_BALANCE_CFG_T;

typedef struct {
    GAMMA_DATA_T gamma_data;
    WHITE_BALANCE_CFG_T white_balance_data;
} GAMMA_CFG_T;

typedef enum {
    DEF_COLOR_C = 0,
    DEF_COLOR_W,
    DEF_COLOR_R,
    DEF_COLOR_G,
    DEF_COLOR_B,
    DEF_COLOR_RGB,
    DEF_COLOR_MAX,
} CTRL_DEF_COLOR_E;

/***********************************************************
********************function declaration********************
***********************************************************/
/**
 * @brief configure the gamma table
 *
 * @param[in] gamma_data: configuration data
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_color_gamma_table_config(IN GAMMA_CFG_T *gamma_data);

/**
 * @brief calculate gamma correction results (single channel)
 *
 * @param[in] eColor: correction channel selection (r/g/b)
 * @param[in] data: color data to be corrected
 * @param[out] color_data: correction result
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_color_gamma_data_calc(IN CTRL_DEF_COLOR_E eColor, IN USHORT_T data, OUT USHORT_T *color_data);

/**
 * @brief calculate gamma correction results (three channels)
 *
 * @param[in] p_color: color data to be corrected
 * @param[out] p_result: correction result
 *
 * @return none
 */
VOID_T tbs_color_gamma_rgb_calc(IN LIGHT_RGBCW_T *p_color, OUT LIGHT_RGBCW_T *p_result);

/**
 * @brief store gamma table into flash
 *
 * @param none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_color_gamma_table_store(VOID_T);

/**
 * @brief restore gamma table from flash
 *
 * @param none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_color_gamma_table_restore(VOID_T);

#ifdef __cplusplus
}
#endif

#endif /* __TBS_COLOR_GAMMA_H__ */
