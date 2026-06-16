/**
 * @file ty_app_lig_oem_hardware.c
 * @author www.tuya.com
 * @brief ty_app_lig_oem_hardware module is used to 
 * @version 0.1
 * @date 2023-02-06
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#include "tuya_app_config.h"
#include "ty_sys.h"

#include "tdu_light_types.h"

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER) 
#include "tdd_dimmer_pwm.h"
#include "tdd_dimmer_sm2135e.h"
#include "tdd_dimmer_sm2135ex.h"
#include "tdd_dimmer_bp1658cj.h"
#include "tdd_dimmer_bp5758d.h"
#include "tdd_dimmer_sm2x35egh.h"
#include "tdd_dimmer_kp1805x.h"

#include "tdl_dimmer_driver.h"
#endif

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS) 
#include "tdd_pixel_ws2812_opt.h"
#include "tdd_pixel_sm16703p_opt.h"
#endif

//mic
#if (defined(ENABLE_LIGHT_PIXELS_LOCAL_MUSIC) && (ENABLE_LIGHT_PIXELS_LOCAL_MUSIC)) || \
    (defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC))
#include "tdd_sound_adc.h"
#endif

//button
#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON) 
#include "tdd_button_gpio.h"
#endif

//ir
#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
#include "tdd_ir_driver.h"
#endif

#if (defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR))
#include "tfm_oem_cfg_handle.h"
#include "tfm_oem_cfg_parse.h"

#include "ty_app_lig_oem_key.h"
#include "ty_app_lig_oem_config.h"
#include "ty_app_lig_hardware.h"
/***********************************************************
*********************** macro define ***********************
***********************************************************/
#ifndef ENABLE_KP1805X_LINE_VOLT_RC_FILTER
#define ENABLE_KP1805X_LINE_VOLT_RC_FILTER      0
#endif

/***********************************************************
********************** typedef define **********************
***********************************************************/


/***********************************************************
********************** variable define *********************
***********************************************************/

/***********************************************************
********************** function define *********************
***********************************************************/

STATIC TUYA_PWM_NUM_E __ty_app_find_pwm_channel_id(UCHAR_T pin)
{
    INT32_T pwm_id = OPRT_NOT_SUPPORTED;

    pwm_id = tkl_io_pin_to_func((UINT32_T)pin, TUYA_IO_TYPE_PWM);
    if(OPRT_NOT_SUPPORTED == pwm_id) {
        #if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
        return PIXEL_PWM_ID_INVALID;
        #else
        return DIMMER_PWM_ID_INVALID;
        #endif       
    }

    return pwm_id;
}

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
STATIC OPERATE_RET __ty_app_oem_reg_pwm_drv(VOID_T)
{
    DIMMER_PWM_CFG_T pwm_cfg;
    UCHAR_T pin = DIMMER_PWM_ID_INVALID, cw_type = 0, white_max_power = 100;
    LIGHT_DEV_TP_E light_mode = LIGHT_DEV_TP_RGB;
    DIMMER_PWM_DRV_TP_E pwm_tp = DIMMER_PWM_DRV_TP_CW;

    memset((UCHAR_T *)&pwm_cfg, 0x00, SIZEOF(DIMMER_PWM_CFG_T));

    pwm_cfg.pwm_freq = DIMMER_PWM_FREQ;
    tfm_oem_cfg_get_value(KEY_PWM_HZ, &pwm_cfg.pwm_freq, SIZEOF(pwm_cfg.pwm_freq));
    pwm_cfg.pwm_cycle = DIMMER_PWM_ACCURACY;
    pwm_cfg.active_level = DIMMER_PWM_ACTIVE_LEVEL;
    tfm_oem_cfg_get_value(KEY_CMOD, &light_mode, sizeof(light_mode));
    if (LIGHT_DEV_TP_RGB == light_mode) {
        tfm_oem_cfg_get_value(KEY_R_LV, &pwm_cfg.active_level, SIZEOF(pwm_cfg.active_level));
    } else {
        tfm_oem_cfg_get_value(KEY_C_LV, &pwm_cfg.active_level, SIZEOF(pwm_cfg.active_level));
    }
    #if defined(DIMMER_PWM_CW_MUTEX)
    pwm_cfg.cw_mutex = DIMMER_PWM_CW_MUTEX;
    #else
    pwm_cfg.cw_mutex = 0;
    #endif

    pin = DIMMER_PWM_ID_INVALID;
    tfm_oem_cfg_get_value(KEY_R_PIN, &pin, SIZEOF(UCHAR_T));
    pwm_cfg.pwm_pin_arr[DIMMER_PWM_CH_IDX_RED] = pin;
    pwm_cfg.pwm_ch_arr[DIMMER_PWM_CH_IDX_RED] = __ty_app_find_pwm_channel_id(pin);

    pin = DIMMER_PWM_ID_INVALID;
    tfm_oem_cfg_get_value(KEY_G_PIN, &pin, SIZEOF(UCHAR_T));
    pwm_cfg.pwm_pin_arr[DIMMER_PWM_CH_IDX_GREEN] = pin;
    pwm_cfg.pwm_ch_arr[DIMMER_PWM_CH_IDX_GREEN] = __ty_app_find_pwm_channel_id(pin);

    pin = DIMMER_PWM_ID_INVALID;
    tfm_oem_cfg_get_value(KEY_B_PIN, &pin, SIZEOF(UCHAR_T));
    pwm_cfg.pwm_pin_arr[DIMMER_PWM_CH_IDX_BLUE] = pin;
    pwm_cfg.pwm_ch_arr[DIMMER_PWM_CH_IDX_BLUE] = __ty_app_find_pwm_channel_id(pin);

    pin = DIMMER_PWM_ID_INVALID;
    tfm_oem_cfg_get_value(KEY_C_PIN, &pin, SIZEOF(UCHAR_T));
    pwm_cfg.pwm_pin_arr[DIMMER_PWM_CH_IDX_COLD] = pin;
    pwm_cfg.pwm_ch_arr[DIMMER_PWM_CH_IDX_COLD] = __ty_app_find_pwm_channel_id(pin);

    pin = DIMMER_PWM_ID_INVALID;
    tfm_oem_cfg_get_value(KEY_W_PIN, &pin, SIZEOF(UCHAR_T));
    pwm_cfg.pwm_pin_arr[DIMMER_PWM_CH_IDX_WARM] = pin;
    pwm_cfg.pwm_ch_arr[DIMMER_PWM_CH_IDX_WARM] = __ty_app_find_pwm_channel_id(pin);

    tfm_oem_cfg_get_value(KEY_CW_TYPE, &cw_type, SIZEOF(cw_type));
    tfm_oem_cfg_get_value(KEY_CW_MAXP, &white_max_power, SIZEOF(white_max_power));
    if (cw_type == 0) {
        pwm_tp = (white_max_power > 100) ? DIMMER_PWM_DRV_TP_CW_NC:DIMMER_PWM_DRV_TP_CW;
    } else {
        pwm_tp = DIMMER_PWM_DRV_TP_CCT;
    }
    
    TAL_PR_DEBUG("pwm_tp:%d", pwm_tp);

    //mix white light
    LIGHT_MIX_TYPE_E mix_tp = LIGHT_MIX_TP_NONE;
    tfm_oem_cfg_get_value(KEY_MIX_WAY, &mix_tp, SIZEOF(mix_tp)); 
    if((LIGHT_MIX_TP_3MIX4 == mix_tp) || (LIGHT_MIX_TP_3MIX5 == mix_tp)) {
        pwm_cfg.pwm_ch_arr[DIMMER_PWM_CH_IDX_COLD] = DIMMER_CH_ID_INVALID;
        pwm_cfg.pwm_ch_arr[DIMMER_PWM_CH_IDX_WARM] = DIMMER_CH_ID_INVALID;
    }else if(LIGHT_MIX_TP_4MIX5 == mix_tp) {
        #if !defined(ENABLE_4_MIX_5_TEMPER_WAY_OUTPUT)
        pwm_cfg.pwm_ch_arr[DIMMER_PWM_CH_IDX_WARM] = DIMMER_CH_ID_INVALID;
        #endif
    }else {
        /*do nothing*/
    }

    return tdd_dimmer_pwm_register(LIGHT_DEV_NAME, &pwm_cfg, pwm_tp);
}

STATIC VOID_T __ty_app_get_oem_i2c_pin(IN TDD_I2C_PIN_T *p_i2c)
{
    if(NULL == p_i2c) {
        return;
    }

    p_i2c->scl = DIMMER_IIC_SCL;
    tfm_oem_cfg_get_value(KEY_IIC_SCL, &p_i2c->scl, SIZEOF(p_i2c->scl));

    p_i2c->sda = DIMMER_IIC_SDA;
    tfm_oem_cfg_get_value(KEY_IIC_SDA, &p_i2c->sda, SIZEOF(p_i2c->sda));

    return;
}

STATIC VOID __ty_app_get_oem_output_ch(OUT DIMMER_CH_CFG_U *p_ch)
{
    LIGHT_MIX_TYPE_E mix_tp = LIGHT_MIX_TP_NONE;

    if(NULL == p_ch) {
        return;
    }
    
    p_ch->r = DIMMER_CH_ID_INVALID;
    tfm_oem_cfg_get_value(KEY_IIC_R, &p_ch->r, SIZEOF(p_ch->r));

    p_ch->g = DIMMER_CH_ID_INVALID;
    tfm_oem_cfg_get_value(KEY_IIC_G, &p_ch->g, SIZEOF(p_ch->g));

    p_ch->b = DIMMER_CH_ID_INVALID;
    tfm_oem_cfg_get_value(KEY_IIC_B, &p_ch->b, SIZEOF(p_ch->b));

    p_ch->c = DIMMER_CH_ID_INVALID;
    tfm_oem_cfg_get_value(KEY_IIC_C, &p_ch->c, SIZEOF(p_ch->c));

    p_ch->w = DIMMER_CH_ID_INVALID;
    tfm_oem_cfg_get_value(KEY_IIC_W, &p_ch->w, SIZEOF(p_ch->w));

    //mix white light
    tfm_oem_cfg_get_value(KEY_MIX_WAY, &mix_tp, SIZEOF(mix_tp)); 
    if((LIGHT_MIX_TP_3MIX4 == mix_tp) || (LIGHT_MIX_TP_3MIX5 == mix_tp)) {
        p_ch->c = DIMMER_CH_ID_INVALID;
        p_ch->w = DIMMER_CH_ID_INVALID;
    }else if(LIGHT_MIX_TP_4MIX5 == mix_tp) {
        #if !defined(ENABLE_4_MIX_5_TEMPER_WAY_OUTPUT)
        p_ch->w = DIMMER_CH_ID_INVALID;
        #endif
    }else {
        /*do nothing*/
    }

    return;
}

STATIC OPERATE_RET __ty_app_oem_reg_sm2135e_drv(TDD_I2C_PIN_T *p_i2c, DIMMER_CH_CFG_U *p_ch)
{
    OPERATE_RET rt = OPRT_OK;
    UCHAR_T curr_ma = 0; 
    SM2135E_CFG_T sm2135e;

    sm2135e.max_curr_code.color = SM2135E_COLOR_CURRENT_MAX;
    rt = tfm_oem_cfg_get_value(KEY_CAMPERE, &curr_ma, SIZEOF(curr_ma));
    if(OPRT_OK == rt) {
        sm2135e.max_curr_code.color = tdd_dimmer_sm2135e_convert_rgb_curr_code(curr_ma);
    } 

    sm2135e.max_curr_code.white = SM2135E_WHITE_CURRENT_MAX;
    rt = tfm_oem_cfg_get_value(KEY_WAMPERE, &curr_ma, SIZEOF(curr_ma));
    if(OPRT_OK == rt) {
        sm2135e.max_curr_code.white = tdd_dimmer_sm2135e_convert_cw_curr_code(curr_ma);
    } 

    return tdd_dimmer_sm2135e_register(LIGHT_DEV_NAME, p_i2c, p_ch, &sm2135e);
}

STATIC OPERATE_RET __ty_app_oem_reg_sm2135eh_drv(TDD_I2C_PIN_T *p_i2c, DIMMER_CH_CFG_U *p_ch)
{
    SM2135EX_CFG_T sm2135eh;

    sm2135eh.max_curr_code.color = SM2135EH_COLOR_CURRENT_MAX;
    tfm_oem_cfg_get_value(KEY_EH_CCUR, &sm2135eh.max_curr_code.color, SIZEOF(sm2135eh.max_curr_code.color));

    sm2135eh.max_curr_code.white = SM2135EH_WHITE_CURRENT_MAX;
    tfm_oem_cfg_get_value(KEY_EH_WCUR, &sm2135eh.max_curr_code.white, SIZEOF(sm2135eh.max_curr_code.white));

    return tdd_dimmer_sm2135eh_register(LIGHT_DEV_NAME, p_i2c, p_ch, &sm2135eh);
}

STATIC OPERATE_RET __ty_app_oem_reg_sm2135ej_drv(TDD_I2C_PIN_T *p_i2c, DIMMER_CH_CFG_U *p_ch)
{
    SM2135EX_CFG_T sm2135ej;

    sm2135ej.max_curr_code.color = SM2135EJ_COLOR_CURRENT_MAX;
    tfm_oem_cfg_get_value(KEY_EJ_CCUR, &sm2135ej.max_curr_code.color, SIZEOF(sm2135ej.max_curr_code.color));
    
    sm2135ej.max_curr_code.white = SM2135EJ_WHITE_CURRENT_MAX;
    tfm_oem_cfg_get_value(KEY_EJ_WCUR, &sm2135ej.max_curr_code.white, SIZEOF(sm2135ej.max_curr_code.white));

    return tdd_dimmer_sm2135ej_register(LIGHT_DEV_NAME, p_i2c, p_ch, &sm2135ej);
}

STATIC OPERATE_RET __ty_app_oem_reg_bp1658cj_drv(TDD_I2C_PIN_T *p_i2c, DIMMER_CH_CFG_U *p_ch)
{
    BP1658CJ_CFG_T bp1658cj;

    bp1658cj.max_curr_code.color = BP1658CJ_COLOR_CURRENT_MAX;
    tfm_oem_cfg_get_value(KEY_CJ_CCUR, &bp1658cj.max_curr_code.color, SIZEOF(bp1658cj.max_curr_code.color));

    bp1658cj.max_curr_code.white = BP1658CJ_WHITE_CURRENT_MAX;
    tfm_oem_cfg_get_value(KEY_CJ_WCUR, &bp1658cj.max_curr_code.white, SIZEOF(bp1658cj.max_curr_code.white));

    return tdd_dimmer_bp1658cj_register(LIGHT_DEV_NAME, p_i2c, p_ch, &bp1658cj);
}

STATIC OPERATE_RET __ty_app_oem_reg_bp5758d_drv(TDD_I2C_PIN_T *p_i2c, DIMMER_CH_CFG_U *p_ch)
{
    OPERATE_RET rt =OPRT_OK;
    BP5758D_CFG_T bp5758d;
    UCHAR_T curr_ma = 0, rgb_curr_code = 0;

    bp5758d.max_curr_code.r = BP5758D_RED_CURRENT_MAX;
    bp5758d.max_curr_code.g = BP5758D_GREEN_CURRENT_MAX;
    bp5758d.max_curr_code.b = BP5758D_BLUE_CURRENT_MAX;
    rt = tfm_oem_cfg_get_value(KEY_D_RGB_CUR, &curr_ma, SIZEOF(curr_ma));
    if(OPRT_OK == rt) {
        rgb_curr_code = tdd_dimmer_bp5758d_convert_curr_code(curr_ma);
        bp5758d.max_curr_code.r = rgb_curr_code;
        bp5758d.max_curr_code.g = rgb_curr_code;
        bp5758d.max_curr_code.b = rgb_curr_code;
    }

    bp5758d.max_curr_code.c = BP5758D_COLD_CURRENT_MAX;
    rt = tfm_oem_cfg_get_value(KEY_D_C_CUR, &curr_ma, SIZEOF(curr_ma));
    if(OPRT_OK == rt) {
        bp5758d.max_curr_code.c = tdd_dimmer_bp5758d_convert_curr_code(curr_ma);
    }

    bp5758d.max_curr_code.w = BP5758D_WARM_CURRENT_MAX;
    rt = tfm_oem_cfg_get_value(KEY_D_W_CUR, &curr_ma, SIZEOF(curr_ma));
    if(OPRT_OK == rt) {
        bp5758d.max_curr_code.w = tdd_dimmer_bp5758d_convert_curr_code(curr_ma);
    }

    return tdd_dimmer_bp5758d_register(LIGHT_DEV_NAME, p_i2c, p_ch, &bp5758d);
}

STATIC OPERATE_RET __ty_app_oem_reg_sm2235egh_drv(TDD_I2C_PIN_T *p_i2c, DIMMER_CH_CFG_U *p_ch)
{
    SM2X35EGH_CFG_T sm2235egh;

    sm2235egh.max_curr_code.color = SM2235EGH_COLOR_CURRENT_MAX;
    tfm_oem_cfg_get_value(KEY_2235_CCUR, &sm2235egh.max_curr_code.color, SIZEOF(sm2235egh.max_curr_code.color));

    sm2235egh.max_curr_code.white = SM2235EGH_WHITE_CURRENT_MAX;
    tfm_oem_cfg_get_value(KEY_2235_WCUR, &sm2235egh.max_curr_code.white, SIZEOF(sm2235egh.max_curr_code.white));

    return tdd_dimmer_sm2235egh_register(LIGHT_DEV_NAME, p_i2c, p_ch, &sm2235egh);
}

STATIC OPERATE_RET __ty_app_oem_reg_sm2335egh_drv(TDD_I2C_PIN_T *p_i2c, DIMMER_CH_CFG_U *p_ch)
{
    SM2X35EGH_CFG_T sm2335egh;

    sm2335egh.max_curr_code.color = SM2335EGH_COLOR_CURRENT_MAX;
    tfm_oem_cfg_get_value(KEY_2335_CCUR, &sm2335egh.max_curr_code.color, SIZEOF(sm2335egh.max_curr_code.color));

    sm2335egh.max_curr_code.white = SM2335EGH_WHITE_CURRENT_MAX;
    tfm_oem_cfg_get_value(KEY_2335_WCUR, &sm2335egh.max_curr_code.white, SIZEOF(sm2335egh.max_curr_code.white));
    
    return tdd_dimmer_sm2335egh_register(LIGHT_DEV_NAME, p_i2c, p_ch, &sm2335egh);
}

STATIC VOID_T __ty_app_oem_get_kp1805x_cfg(KP1805X_LVC_T *p_volt_comp, KP1805X_RGB_DIM_T *p_rgb_dimming)
{
    if(NULL == p_volt_comp || NULL == p_rgb_dimming) {
        return;
    }

    p_volt_comp->enable = 1;
    tfm_oem_cfg_get_value(KEY_KP58_COMPS_LV, &p_volt_comp->enable, SIZEOF(p_volt_comp->enable));
    if(p_volt_comp->enable) {
        p_volt_comp->start_volt = KP1805X_LINE_VOLT_COMPENS_START;
        tfm_oem_cfg_get_value(KEY_KP58_COMPS_START, &p_volt_comp->start_volt , SIZEOF(p_volt_comp->start_volt));

        p_volt_comp->slope = KP1805X_LINE_VOLT_COMPENS_SLOPE;
        tfm_oem_cfg_get_value(KEY_KP58_COMPS_SLOPE, &p_volt_comp->slope, SIZEOF(p_volt_comp->slope));

        p_volt_comp->rc_filter_en = ENABLE_KP1805X_LINE_VOLT_RC_FILTER;
        tfm_oem_cfg_get_value(KEY_KP58_COMPS_RC, &p_volt_comp->rc_filter_en,   SIZEOF(p_volt_comp->rc_filter_en));
    }

    p_rgb_dimming->mode = KP1805X_COLOR_DIMMING_MODE;
    tfm_oem_cfg_get_value(KEY_KP58_CTRL_MODE, &p_rgb_dimming->mode, SIZEOF(p_rgb_dimming->mode));

    if(DIMMING_MODE_PWM == p_rgb_dimming->mode){
        p_rgb_dimming->freq = KP1805X_COLOR_CHOPPING_FREQ;
        tfm_oem_cfg_get_value(KEY_KP58_PWM_FRQ, &p_rgb_dimming->freq, SIZEOF(p_rgb_dimming->freq));
    }  

    return;
}

STATIC OPERATE_RET __ty_app_oem_reg_kp18058espa_drv(TDD_I2C_PIN_T *p_i2c, DIMMER_CH_CFG_U *p_ch)
{
    DIMMER_KP1805X_CFG_T kp18058espa;

    memset((UCHAR_T *)&kp18058espa, 0x00, SIZEOF(DIMMER_KP1805X_CFG_T));

    __ty_app_oem_get_kp1805x_cfg(&kp18058espa.line_volt_comp, &kp18058espa.rgb_dimming);

    kp18058espa.max_curr_code.color = KP18058ESPA_COLOR_CURRENT_MAX;
    tfm_oem_cfg_get_value(KEY_KP58_CCUR, &kp18058espa.max_curr_code.color, SIZEOF(kp18058espa.max_curr_code.color));

    kp18058espa.max_curr_code.white = KP18058ESPA_WHITE_CURRENT_MAX;
    tfm_oem_cfg_get_value(KEY_KP58_WCUR, &kp18058espa.max_curr_code.white, SIZEOF(kp18058espa.max_curr_code.white));

    return tdd_dimmer_kp18059_register(LIGHT_DEV_NAME, p_i2c, p_ch, &kp18058espa);
}

STATIC OPERATE_RET __ty_app_oem_reg_kp18059espa_drv(TDD_I2C_PIN_T *p_i2c, DIMMER_CH_CFG_U *p_ch)
{
    DIMMER_KP1805X_CFG_T kp18059espa;

    memset((UCHAR_T *)&kp18059espa, 0x00, SIZEOF(DIMMER_KP1805X_CFG_T));

    __ty_app_oem_get_kp1805x_cfg(&kp18059espa.line_volt_comp, &kp18059espa.rgb_dimming);

    kp18059espa.max_curr_code.color = KP18059ESPA_COLOR_CURRENT_MAX;
    tfm_oem_cfg_get_value(KEY_KP59_CCUR, &kp18059espa.max_curr_code.color, SIZEOF(kp18059espa.max_curr_code.color));

    kp18059espa.max_curr_code.white = KP18059ESPA_WHITE_CURRENT_MAX;
    tfm_oem_cfg_get_value(KEY_KP59_WCUR, &kp18059espa.max_curr_code.white, SIZEOF(kp18059espa.max_curr_code.white));

    return tdd_dimmer_kp18059_register(LIGHT_DEV_NAME, p_i2c, p_ch, &kp18059espa);
}

/**
 * @brief 全彩驱动注册函数
 *
 * @param[in] VOID
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET __ty_app_lig_oem_dimmer_reg(VOID)
{
    OPERATE_RET rt = OPRT_OK;
    UCHAR_T driver_type = DIMMER_CHIP;
    TDD_I2C_PIN_T i2c_pin;
    DIMMER_CH_CFG_U output_ch;

    memset((UCHAR_T *)&i2c_pin, 0xFF, SIZEOF(TDD_I2C_PIN_T));
    memset((DIMMER_CH_CFG_U *)&output_ch, 0x00, SIZEOF(DIMMER_CH_CFG_U));

    tfm_oem_cfg_get_value(KEY_DMOD, &driver_type, sizeof(driver_type));
    TAL_PR_DEBUG("driver_type = %d",driver_type);

    if(driver_type >= DIMMER_CHIP_IIC_START && driver_type <= DIMMER_CHIP_IIC_END) {
        __ty_app_get_oem_i2c_pin(&i2c_pin);
        __ty_app_get_oem_output_ch(&output_ch);
    }

    switch (driver_type) {
        case DIMMER_CHIP_PWM:
            rt = __ty_app_oem_reg_pwm_drv();
            break;
        case DIMMER_CHIP_SM2135E:
            rt = __ty_app_oem_reg_sm2135e_drv(&i2c_pin, &output_ch);
            break;
        case DIMMER_CHIP_SM2135EH:
            rt = __ty_app_oem_reg_sm2135eh_drv(&i2c_pin, &output_ch);
            break;
        case DIMMER_CHIP_SM2135EJ:
            rt = __ty_app_oem_reg_sm2135ej_drv(&i2c_pin, &output_ch);
            break;
        case DIMMER_CHIP_BP1658CJ:
            rt = __ty_app_oem_reg_bp1658cj_drv(&i2c_pin, &output_ch);
            break;
        case DIMMER_CHIP_BP5758D:
            rt = __ty_app_oem_reg_bp5758d_drv(&i2c_pin, &output_ch);
            break;
        case DIMMER_CHIP_SM2235EGH:
        	rt = __ty_app_oem_reg_sm2235egh_drv(&i2c_pin, &output_ch);
        	break;
        case DIMMER_CHIP_SM2335EGH:
            rt = __ty_app_oem_reg_sm2335egh_drv(&i2c_pin, &output_ch);
            break;
        case DIMMER_CHIP_KP18058ESPA:
            rt = __ty_app_oem_reg_kp18058espa_drv(&i2c_pin, &output_ch);
            break;
        case DIMMER_CHIP_KP18059ESPA:
            rt = __ty_app_oem_reg_kp18059espa_drv(&i2c_pin, &output_ch);
            break;
        default:
            rt = OPRT_COM_ERROR;
            break;
    }

    return rt;
}
#endif

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
/**
 * @brief 灯带芯片驱动注册函数
 *
 * @param[in] VOID
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET __ty_app_lig_oem_pixels_reg(VOID)
{
    OPERATE_RET ret = -1;
    TY_PIXELS_DRIVER_TYPE type = TY_PIXELS_WS2812;
    PIXEL_DRIVER_CONFIG_T pixel_info;
    PIXEL_PWM_CFG_T *pwm_cfg = NULL;

    ret = tfm_oem_cfg_get_value(KEY_SLIDE_DRIVER_MODE, &type, sizeof(type));
    if (OPRT_OK != ret) {
        TAL_PR_ERR("pixels driver type fail");
    }

    pixel_info.port     = PIXELS_CHIP_SPI_NUM;

#if defined(LIGHT_RGB_ORDER_DP) && (LIGHT_RGB_ORDER_DP)
    if(app_pixels_rgb_order_read_data(&pixel_info.line_seq) != OPRT_OK) {
        ret = tfm_oem_cfg_get_value(KEY_COLOR_ORDER, &pixel_info.line_seq, sizeof(pixel_info.line_seq));
        if (OPRT_OK != ret) {
            TAL_PR_ERR("pixels driver order fail");
        }
    }
#else
        ret = tfm_oem_cfg_get_value(KEY_COLOR_ORDER, &pixel_info.line_seq, sizeof(pixel_info.line_seq));
        if (OPRT_OK != ret) {
            TAL_PR_ERR("pixels driver order fail");
        }
#endif
    TAL_PR_NOTICE(">>> pixels driver order %d",pixel_info.line_seq);

#if defined(ENABLE_PIXELS_DIRECT_WHITE_CONTROL) && (ENABLE_PIXELS_DIRECT_WHITE_CONTROL)
    LIGHT_DEV_TP_E dev_tp;
    ret = tfm_oem_cfg_get_value(KEY_CMOD, &dev_tp, sizeof(dev_tp));
    if (OPRT_OK != ret) {
        TAL_PR_ERR("pixels driver color mode fail");
    };
    TAL_PR_NOTICE(">>> device tp %d",dev_tp);
    if (dev_tp >= LIGHT_DEV_TP_RGBC) {
        UCHAR_T pin = 0;
        pwm_cfg = tal_malloc(SIZEOF(PIXEL_PWM_CFG_T));
        memset(pwm_cfg, 0x00, SIZEOF(PIXEL_PWM_CFG_T));

        pwm_cfg->pwm_freq = PIXELS_PWM_FREQ;   
        tfm_oem_cfg_get_value(KEY_PWM_HZ, &pwm_cfg->pwm_freq, SIZEOF(pwm_cfg->pwm_freq));

        pwm_cfg->active_level = PIXELS_PWM_ACTIVE_LEVEL;

        tfm_oem_cfg_get_value(KEY_C_LV, &pwm_cfg->active_level, SIZEOF(pwm_cfg->active_level));

        pin = PIXEL_PWM_ID_INVALID;
        tfm_oem_cfg_get_value(KEY_C_PIN, &pin, SIZEOF(UCHAR_T));
        pwm_cfg->pwm_ch_arr[PIXEL_PWM_CH_IDX_COLD] = __ty_app_find_pwm_channel_id(pin);
        pwm_cfg->pwm_pin_arr[PIXEL_PWM_CH_IDX_COLD] = pin;

        pin = PIXEL_PWM_ID_INVALID;
        tfm_oem_cfg_get_value(KEY_W_PIN, &pin, SIZEOF(UCHAR_T));
        pwm_cfg->pwm_ch_arr[PIXEL_PWM_CH_IDX_WARM] = __ty_app_find_pwm_channel_id(pin);  
        pwm_cfg->pwm_pin_arr[PIXEL_PWM_CH_IDX_WARM] = pin;
    }
#endif
    switch (type) {
    case TY_PIXELS_WS2812:
    case TY_PIXELS_WS2812B:
        ret = tdd_ws2812_opt_driver_register(LIGHT_DEV_NAME, &pixel_info, pwm_cfg);
        break;
    case TY_PIXELS_SM16703P:
    case TY_PIXELS_CC16703:
        ret = tdd_sm16703p_opt_driver_register(LIGHT_DEV_NAME, &pixel_info, pwm_cfg);
        break;
    default:
        TAL_PR_ERR("not support pixels type!");
        ret = OPRT_COM_ERROR;
        break;
    }

    if (NULL != pwm_cfg) {
        tal_free(pwm_cfg);
    }

    return ret;
}
#endif

#if (defined(ENABLE_LIGHT_PIXELS_LOCAL_MUSIC) && (ENABLE_LIGHT_PIXELS_LOCAL_MUSIC)) || \
    (defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC))
/**
* @brief   注册麦克风驱动
*
* @param[in] VOID
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
STATIC OPERATE_RET __ty_app_lig_oem_mic_reg(VOID)
{
    ADC_DRIVER_CONFIG_T adc_info;

    adc_info.adc_max = LIGHT_ADC_MAX;
    adc_info.adc_num = LIGHT_ADC_NUM;
    adc_info.pin = LIGHT_ADC_PIN;
    tfm_oem_cfg_get_value(KEY_MIC_PIN, &adc_info.pin, sizeof(adc_info.pin));
    
    return tdd_sound_adc_register(LIGHT_MIC_NAME, &adc_info);
}
#endif

#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
/**
* @brief   按键硬件注册
*
* @param   none 
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
STATIC OPERATE_RET __ty_app_lig_oem_button_reg(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    BUTTON_GPIO_CFG_T gpio_cfg = {0};
    UINT_T button_idx_max = LIGHT_BUTTON_NUM_MAX;

    BOOL_T is_enable = FALSE;
    tfm_oem_cfg_get_value(KEY_BTN_FUNC, &is_enable, sizeof(is_enable));

    if (FALSE == is_enable) {
        TAL_PR_NOTICE("No button func");
        return OPRT_OK;
    }

    memset((UCHAR_T *)&gpio_cfg, 0x00, sizeof(BUTTON_GPIO_CFG_T));

    tfm_oem_cfg_get_value(KEY_BTN_NUMBER, &button_idx_max, sizeof(UINT_T));

    tfm_oem_cfg_get_value(KEY_K1_PIN, &gpio_cfg.pin, sizeof(gpio_cfg.pin));
    tfm_oem_cfg_get_value(KEY_K1_LV, &gpio_cfg.level, sizeof(gpio_cfg.level));
    TUYA_CALL_ERR_RETURN(tdd_gpio_button_register(LIGHT_BUTTON_1, &gpio_cfg));

    if(button_idx_max > 1) {
        tfm_oem_cfg_get_value(KEY_K2_PIN, &gpio_cfg.pin, sizeof(gpio_cfg.pin));
        tfm_oem_cfg_get_value(KEY_K2_LV, &gpio_cfg.level, sizeof(gpio_cfg.level));
        TUYA_CALL_ERR_RETURN(tdd_gpio_button_register(LIGHT_BUTTON_2, &gpio_cfg));
    }

    if(button_idx_max > 2) {
        tfm_oem_cfg_get_value(KEY_K3_PIN, &gpio_cfg.pin, sizeof(gpio_cfg.pin));
        tfm_oem_cfg_get_value(KEY_K3_LV, &gpio_cfg.level, sizeof(gpio_cfg.level));
        TUYA_CALL_ERR_RETURN(tdd_gpio_button_register(LIGHT_BUTTON_3, &gpio_cfg));
    }

    if(button_idx_max > 3) {
        tfm_oem_cfg_get_value(KEY_K4_PIN, &gpio_cfg.pin, sizeof(gpio_cfg.pin));
        tfm_oem_cfg_get_value(KEY_K4_LV, &gpio_cfg.level, sizeof(gpio_cfg.level));
        TUYA_CALL_ERR_RETURN(tdd_gpio_button_register(LIGHT_BUTTON_4, &gpio_cfg));
    }

    return OPRT_OK;
}
#endif

#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
/**
* @brief   按键硬件注册
*
* @param   none 
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
STATIC OPERATE_RET __ty_app_lig_oem_ir_reg(VOID_T) 
{
    OPERATE_RET rt;
    UINT_T is_enable_func = FALSE;
    IR_DRV_CFG_T cfg = {0};
    tfm_oem_cfg_get_value(KEY_IR_FUNC, &is_enable_func, sizeof(UINT_T));
    if (FALSE == is_enable_func) {
        TAL_PR_NOTICE("none ir func");
        return OPRT_OK;
    }
    cfg.send_pin = IR_INPUT_INVALID;
    cfg.recv_pin = LIGHT_IR_RECV_PIN;
    tfm_oem_cfg_get_value(KEY_IR_PIN, &cfg.recv_pin, sizeof(cfg.recv_pin));

    cfg.recv_timer = TUYA_TIMER_NUM_0;

    TUYA_CALL_ERR_RETURN(tdd_ir_driver_register(LIGHT_DEV_NAME, IR_DRV_DUAL_TIMER, cfg));

    return OPRT_OK;
}
#endif

/**
 * @brief    OEM 硬件注册
 *
 * @param     none 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_lig_oem_hardware_reg(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
    TUYA_CALL_ERR_RETURN(__ty_app_lig_oem_dimmer_reg());
#endif

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
    TUYA_CALL_ERR_RETURN(__ty_app_lig_oem_pixels_reg());
#endif

    //mic
#if (defined(ENABLE_LIGHT_PIXELS_LOCAL_MUSIC) && (ENABLE_LIGHT_PIXELS_LOCAL_MUSIC)) || \
    (defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC))
    if (TRUE == ty_app_lig_oem_is_local_music_enable()) {
        TUYA_CALL_ERR_RETURN(__ty_app_lig_oem_mic_reg());
    }
#endif

    //button
#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON) 
    TUYA_CALL_ERR_RETURN(__ty_app_lig_oem_button_reg());
#endif

#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
    TUYA_CALL_ERR_RETURN(__ty_app_lig_oem_ir_reg());
#endif

    return rt;
}
#endif