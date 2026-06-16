/**
 * @file tbs_color_calc.h
 * @author www.tuya.com
 * @brief tbs_color_calc module is used to calculate color
 * @version 0.1
 * @date 2022-08-23
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#ifndef __TBS_COLOR_CALC_H__
#define __TBS_COLOR_CALC_H__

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

/***********************************************************
********************function declaration********************
***********************************************************/
/**
 * @brief convert hsv to rgb
 *
 * @param[in] h: hue, range 0~360
 * @param[in] s: saturation, range 0~1000
 * @param[in] v: value, range 0~1000
 * @param[out] r: red, range 0~1000
 * @param[out] g: green, range 0~1000
 * @param[out] b: blue, range 0~1000
 *
 * @return none
 */
VOID_T tbs_hsv_to_rgb(IN USHORT_T h, IN USHORT_T s, IN USHORT_T v,
                      OUT USHORT_T *r, OUT USHORT_T *g, OUT USHORT_T *b);

/**
 * @brief convert rgb to hsv
 *
 * @param[in] r: red, range 0~1000
 * @param[in] g: green, range 0~1000
 * @param[in] b: blue, range 0~1000
 * @param[out] h: hue, range 0~360
 * @param[out] s: saturation, range 0~1000
 * @param[out] v: value, range 0~1000
 *
 * @return none
 */
VOID_T tbs_rgb_to_hsv(IN USHORT_T r, IN USHORT_T g, IN USHORT_T b,
                      OUT USHORT_T *h, OUT USHORT_T *s, OUT USHORT_T *v);

/**
 * @brief convert to brightness value within brightness limits
 *
 * @param[in] value: brightness
 * @param[in] limit_min: minimum brightness
 * @param[in] limit_max: maximum brightness
 *
 * @return converted brightness value
 */
USHORT_T tbs_calc_bright_limit(IN USHORT_T value, IN USHORT_T limit_min, IN USHORT_T limit_max);

/**
 * @brief convert the hsvbt depends on bright, temper and default color enum
 *
 * @param[in]   bright:        brightness
 * @param[in]   temper:        temperature
 * @param[in]   color_val_max: the max value of color
 * @param[in]   color:         the enum of color type
 * @param[out]  p_hsvbt:       the hue-saturation-value-bright-temper value of color light
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_color_enum_to_hsvbt(USHORT_T bright, USHORT_T temper, USHORT_T color_val_max,\
                                    LIGHT_COLOR_E color, OUT LIGHT_HSVBT_T *p_hsvbt);

/**
 * @brief convert the hsv depends on bright, temper and default color enum
 *
 * @param[in]   bright:        brightness
 * @param[in]   color_val_max: the max value of color
 * @param[in]   color:         the enum of color type
 * @param[out]  p_hsv:         the hue-saturation-value value of color light
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_color_enum_to_hsv(USHORT_T bright, USHORT_T color_val_max,\
                                  LIGHT_COLOR_E color, OUT COLOR_HSV_T *p_hsv);

/**
 * @brief convert xy to rgb
 *
 * @param[in] x: range 
 * @param[in] y: range 
 * @param[in] bright: range 0~1000
 * @param[out] r: red, range 0~1000
 * @param[out] g: green, range 0~1000
 * @param[out] b: blue, range 0~1000
 *
 * @return none
 */
VOID_T tbs_xy_to_rgb(IN USHORT_T x, IN USHORT_T y, IN USHORT_T bright,
                      OUT USHORT_T *r, OUT USHORT_T *g, OUT USHORT_T *b);

/**
 * @brief convert xy to hsv
 *
 * @param[in] x: range 
 * @param[in] y: range 
 * @param[in] bright: range 0~1000
 * @param[out] r: p_hsv
 *
 * @return none
 */
OPERATE_RET tbs_xy_to_hsv(IN USHORT_T x, IN USHORT_T y, IN USHORT_T bright, OUT LIGHT_HSV_T *p_hsv);

/**
 * @brief calculate transition color
 *
 * @param[in] pre: color before transition
 * @param[in] nxt: color after transition
 * @param[in] count: transition length (number of lamp beads / total number of transition steps)
 * @param[in] idx: index (target position)
 * @param[out] target_color: calculated color
 *
 * @return none
 */
VOID_T tbs_calc_color_transition(IN LIGHT_RGBCW_T *pre, IN LIGHT_RGBCW_T *nxt, IN USHORT_T count,
                                 IN USHORT_T idx, OUT LIGHT_RGBCW_T *target_color);



#ifdef __cplusplus
}
#endif

#endif /* __TBS_COLOR_CALC_H__ */
