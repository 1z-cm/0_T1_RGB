/**
 * @file app_dimmer_paint_protocol.h
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-03-22
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __APP_DIMMER_PAINT_PROTOCOL_H__
#define __APP_DIMMER_PAINT_PROTOCOL_H__

#include "app_dimmer_paint.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*********************** macro define ***********************
***********************************************************/
#define DIMMING_RT_GRADUAL_TIME_MS          300u 

/***********************************************************
********************** typedef define **********************
***********************************************************/
typedef struct {
    UINT_T                shade_time_ms;
    LIGHT_PAINT_T         paint;
}DIMMER_PAINT_CFG_T;

/***********************************************************
******************* function declaration *******************
***********************************************************/
/**
 * @berief: 解析彩光DP数据
 * 
 * @param[in] :     p_dp_str        string型dp数据
 * @param[out] :    p_hsv           彩光值
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_analysis_paint_color_dp(IN CHAR_T *p_dp_str, OUT COLOR_HSV_T *p_hsv);

/**
 * @berief:       解析调光调色格式的dp
 * 
 * @param[in] :     p_dp_str        string型dp数据
 * @param[out] :    p_cfg           控制参数
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_analysis_dimming_dp(IN CHAR_T *p_dp_str, DIMMER_PAINT_CFG_T *p_cfg);

#if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR)
/**
 * @berief:       解析混白彩光格式的dp
 * 
 * @param[in] :     dp_data        raw型dp数据
 * @param[in] :     dp_len         dp数据长度
 * @param[out] :    p_cfg          解析后的控制参数
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_analysis_mixed_dimming_dp(UCHAR_T *dp_data, UINT_T dp_len, DIMMER_MIXED_CFG_T *p_cfg);

/**
 * @brief     上报混白彩光数据
 *
 * @param[in]:  p_cfg         混光控制参数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimming_mixed_upload(DIMMER_MIXED_CFG_T *p_cfg);

#endif

/**
 * @brief     上报调光调色数据
 *
 * @param[in]:  p_hsv         当前彩光值
 * @param[in] : bright        亮度
 * @param[in] : temperature   色温
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */

OPERATE_RET app_dimmer_paint_upload(IN COLOR_HSV_T *p_hsv, USHORT_T bright, USHORT_T temper);


#ifdef __cplusplus
}
#endif

#endif /* __APP_DIMMER_PAINT_PROTOCOL_H__ */
