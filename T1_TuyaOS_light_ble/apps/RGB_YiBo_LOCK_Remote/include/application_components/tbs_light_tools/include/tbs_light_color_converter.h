/**
 * @file tbs_light_color_converter.h
 * @author www.tuya.com
 * @brief tbs_light_control module is used to provide lighting
 *        control services, mainly preprocessing the data sent
 *        to the driver, including power limit and light mixing
 * @version 0.1
 * @date 2022-08-22
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#ifndef __TBS_LIGHT_CONTROL_H__
#define __TBS_LIGHT_CONTROL_H__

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
/**
 * @brief light control handle
 */
typedef VOID_T *LIGHT_CTRL_HANDLE;
/**
 * @brief bright(%) configuration
 */
typedef struct {
    USHORT_T max_temper;
    USHORT_T min_temper;
} LIGHT_TEMPER_CFG_T;

/**
 * @brief bright(%) configuration
 */
typedef struct {
    UCHAR_T max_pct;                    // maximum percentage
    UCHAR_T min_pct;                    // minimum percentage
} LIGHT_BRIGHT_CFG_T;

/**
 * @brief power(%) configuration
 */
typedef struct {
    USHORT_T max_pct;                   // maximum percentage
} LIGHT_POWER_CFG_T;

/**
 * @brief light mixing table
 */
typedef struct {
    USHORT_T temper;                    // color temperature value
    USHORT_T red;                       // red value
    USHORT_T green;                     // green value
    USHORT_T blue;                      // blue value
    USHORT_T white;                     // cold white value or warm white value
} LIGHT_MIX_TBL_T;

/**
 * @brief light mixing configuration
 */
typedef struct {
    LIGHT_MIX_TYPE_E type;              // mixing type
    UCHAR_T          row_num;           // the number of rows in the mixing table
    LIGHT_MIX_TBL_T *table;             // mixing table, size = sizeof(LIGHT_MIX_TBL_T)*row_num, points to NULL when not in use
} LIGHT_MIX_CFG_T;

/**
 * @brief white light configuration
 */
typedef struct {
    LIGHT_POWER_CFG_T   power;          // power configuration
    LIGHT_BRIGHT_CFG_T  bright;         // brightness configuration
    BOOL_T              cct_flag;       // cct flag, true means CCT type, false means CW type
    LIGHT_MIX_CFG_T     mix_info;       // mixing information
    LIGHT_TEMPER_CFG_T  temper_cfg;     // temperature configuration
} LIGHT_WHITE_CFG_T;

/**
 * @brief function switch for color light
 */
typedef struct {
    UCHAR_T gamma_corr_en   : 1;        // gamma correction, true means enable, false means disable
    UCHAR_T power_limit_en  : 1;        // power limit, true means enable, false means disable
} COLOR_CTRL_FUN_SW_T;

/**
 * @brief color light configuration
 */
typedef struct {
    LIGHT_POWER_CFG_T   power;          // power configuration
    LIGHT_BRIGHT_CFG_T  bright;         // brightness configuration
    COLOR_CTRL_FUN_SW_T fun_sw;         // function switch
} LIGHT_COLOR_CFG_T;

/**
 * @brief light control configuration
 */
typedef struct {
    LIGHT_DEV_TP_E      dev_tp;         // light device type
    LIGHT_COLOR_CFG_T  *color;          // color light control configuration, points to NULL when not in use
    LIGHT_WHITE_CFG_T  *white;          // white light control configuration, points to NULL when not in use
    USHORT_T            data_max;       // the maximum value of control data (bright/temper/hsv) that application can set
    UCHAR_T             def_bright;     // the percent value of brightness
    UCHAR_T             def_temper;     // the percent value of temperature 
    LIGHT_COLOR_E       def_color;
} LIGHT_CTRL_CFG_T;

/***********************************************************
********************function declaration********************
***********************************************************/
/**
 * @brief light color converter module initialization
 *
 * @param[in] name: device name
 * @param[in] p_cfg: light control configuration
 *
 * @return OPRT_OK on success. Others on error, please refer to "tuya_error_code.h"
 */
OPERATE_RET tbs_light_color_converter_init(IN CHAR_T *name, IN LIGHT_CTRL_CFG_T *p_cfg);

/**
 * @brief find light color converter handle
 *
 * @param[in] name: device name
 * @param[out] handle: light color converter handle
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_light_color_converter_find(IN CHAR_T *name, OUT LIGHT_CTRL_HANDLE *handle);

/**
 * @brief calculate output value of rgb channels
 *
 * @param[in] handle: light control handle
 * @param[in] p_hsv: the hue-saturation-value value of color light
 * @param[out] result: the calculation result of rgbcw
 *
 * @return OPRT_OK on success. Others on error, please refer to "tuya_error_code.h"
 */
OPERATE_RET tbs_light_hsv_convert_rgbcw(IN LIGHT_CTRL_HANDLE handle, IN COLOR_HSV_T *p_hsv, LIGHT_RGBCW_T *result);

/**
 * @brief calculate output value of cw channels
 *
 * @param[in] handle: light control handle
 * @param[in] bright: the brightness value of white light
 * @param[in] temper: the color temperature value of white light
 * @param[out] result: the calculation result of rgbcw
 *
 * @return OPRT_OK on success. Others on error, please refer to "tuya_error_code.h"
 */
OPERATE_RET tbs_light_bt_convert_rgbcw(IN LIGHT_CTRL_HANDLE handle, IN USHORT_T bright, IN USHORT_T temper,
                                       OUT LIGHT_RGBCW_T *result);

/**
 * @brief calculate output value of rgbcw channels
 *
 * @param[in] handle: light control handle
 * @param[in] hsvbt: the hue-saturation-value-bright-temper value of color light
 * @param[out] result: the calculation result of rgbcw
 *
 * @return OPRT_OK on success. Others on error, please refer to "tuya_error_code.h"
 */
OPERATE_RET tbs_light_hsvbt_convert_rgbcw(IN LIGHT_CTRL_HANDLE handle, IN LIGHT_HSVBT_T *hsvbt, OUT LIGHT_RGBCW_T *result);

/**
 * @brief  calculate the default hsvbt depends on default bright and point color enum
 *
 * @param[in] : handle: light control handle
 * @param[in] : color:  the enum of color type
 * @param[out]  p_hsvbt: the hue-saturation-value-bright-temper value of color light
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_light_color_enum_convert_hsvbt(LIGHT_CTRL_HANDLE handle, LIGHT_COLOR_E color, LIGHT_HSVBT_T *p_hsvbt);

/**
 * @brief  calculate the default hsv depends on default bright and point color enum
 *
 * @param[in] : handle: light control handle
 * @param[in] : color:  the enum of color type
 * @param[out]  p_hsv: the hue-saturation-value value of color light
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_light_color_enum_convert_hsv(LIGHT_CTRL_HANDLE handle, LIGHT_COLOR_E color, COLOR_HSV_T *p_hsv);

/**
 * @brief   calculate the default hsvbt depends on default bright and default color enum
 *
 * @param[in] : handle: light control handle
 * @param[out]  p_hsvbt: the hue-saturation-value-bright-temper value of color light
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_light_default_color_convert_hsvbt(LIGHT_CTRL_HANDLE handle, OUT LIGHT_HSVBT_T *p_hsvbt);

/**
 * @brief   calculate the default hsv depends on default bright and default color enum
 *
 * @param[in] : handle: light control handle
 * @param[out]  p_hsv: the hue-saturation-value value of color light
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_light_convert_get_default_hsv(LIGHT_CTRL_HANDLE handle, OUT COLOR_HSV_T *p_hsv);

/**
 * @brief   get the default brightness value and temperature value
 *
 * @param[in] : handle: light control handle
 * @param[out] p_bright: the brightness value of white light
 * @param[out] p_temper: the color temperature value of white light
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_light_convert_get_default_bt(LIGHT_CTRL_HANDLE handle, OUT USHORT_T *p_bright, OUT USHORT_T *p_temper);

/**
 * @brief   get the limit cfg value of color brightness
 *
 * @param[in] : name: the name of device
 * @param[out]  p_max: the max value of white brightness
 * @param[out]  p_min: the min value of white brightness
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_light_get_color_bright_limit(CHAR_T *name, USHORT_T *p_max, USHORT_T *p_min);

/**
 * @brief   get the limit cfg value of white brightness
 *
 * @param[in] : name: the name of device
 * @param[out]  p_max: the max value of white brightness
 * @param[out]  p_min: the min value of white brightness
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_light_get_white_bright_limit(CHAR_T *name, USHORT_T *p_max, USHORT_T *p_min);

/**
 * @brief   get the limit cfg value of white temperature 
 *
 * @param[in] : name: the name of device
 * @param[out]  p_max: the max value of white temperature 
 * @param[out]  p_min: the min value of white temperature 
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_light_get_white_temper_limit(CHAR_T *name, USHORT_T *p_max, USHORT_T *p_min);

/**
 * @brief   get the limit cfg value of white temperature 
 *
 * @param[in] : name: the name of device
 * @param[out]  p_max: the max value of white temperature 
 * @param[out]  p_min: the min value of white temperature 
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_light_brightness_convert_matter_level(LIGHT_CTRL_HANDLE handle, IN USHORT_T brightness, OUT UCHAR_T *p_level);

/**
 * @brief   matter bright convert to custom brght vlaue type
 *
 * @param[in] : name: the name of device
 * @param[out]  level: the max value of white temperature 
 * @param[out]  p_bright: the min value of white temperature 
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_light_matter_level_convert_brightness(LIGHT_CTRL_HANDLE handle, IN UCHAR_T level, OUT USHORT_T *p_bright);

/**
 * @brief   matter hue saturation convert to custom vlaue type 
 *
 * @param[in] : handle: light control handle
 * @param[out]  p_hs: matter value type
 * @param[out]  p_hsv: custom value type 
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_light_matter_convert_hs(LIGHT_CTRL_HANDLE handle, IN LIGHT_CHAR_HS_T *p_hs, OUT LIGHT_HSV_T *p_hsv);

/**
 * @brief   hsv value convert to matter value type
 *
 * @param[in] : handle: light control handle
 * @param[in]   p_hsv: hsv
 * @param[out]  p_hs: matter hs value 
 * @param[out]  p_level: matter level value
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_light_hsv_convert_matter(LIGHT_CTRL_HANDLE handle, IN LIGHT_HSV_T *p_hsv, OUT LIGHT_CHAR_HS_T *p_hs, OUT UCHAR_T *p_level);


/**
 * @brief   calvin value convert to  temperature
 *
 * @param[in] : handle: light control handle
 * @param[out]  calvin: calvin temperature 
 * @param[out]  p_temp: temperature 
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_light_matter_calvin_convert_temp(LIGHT_CTRL_HANDLE handle, IN USHORT_T calvin, OUT USHORT_T *p_temp);


/**
 * @brief   temperature value convert to calvin 
 *
 * @param[in] : handle: light control handle
 * @param[out]  p_temp: temperature 
 * @param[out]  p_calvin: calvin temperature 
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_light_temp_convert_calvin(LIGHT_CTRL_HANDLE handle, IN USHORT_T *p_temp, OUT USHORT_T *p_calvin);

/**
 * @brief   get the light mix type
 *
 * @param[in] : name: the name of device
 * @param[in]  p_tp: mix type of light device
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_light_set_mix_tp(IN CHAR_T *name, IN LIGHT_MIX_TYPE_E p_tp);

/**
 * @brief   get the light mix type
 *
 * @param[in] : name: the name of device
 * @param[out]  p_tp: mix type of light device
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_light_get_mix_tp(IN CHAR_T *name, OUT LIGHT_MIX_TYPE_E *p_tp);

/**
 * @brief   get the light device type
 *
 * @param[in] : name: the name of device
 * @param[out]  p_tp: the type of light device
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_light_get_dev_tp(IN CHAR_T *name, OUT LIGHT_DEV_TP_E *p_tp);


#ifdef __cplusplus
}
#endif

#endif /* __TBS_LIGHT_COLOR_CONVERTER_H__ */
