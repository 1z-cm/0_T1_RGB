/**
 * @file ty_app_lig_hardware.c
 * @author www.tuya.com 
 * @brief ty_app_lig_hardware module is used to register hardware 
 * @version 0.1
 * @date 2023-01-11
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#include "ty_sys.h"
#include "tuya_app_config.h"

#include "ty_app_lig_hardware.h"

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER) 
#include "tdl_dimmer_driver.h"

#if (DIMMER_CHIP == DIMMER_CHIP_PWM)
#include "tdd_dimmer_pwm.h"
#elif (DIMMER_CHIP == DIMMER_CHIP_SM2135E)
#include "tdd_dimmer_sm2135e.h"
#elif (DIMMER_CHIP == DIMMER_CHIP_SM2135EH || (DIMMER_CHIP == DIMMER_CHIP_SM2135EJ))
#include "tdd_dimmer_sm2135ex.h"
#elif (DIMMER_CHIP == DIMMER_CHIP_BP1658CJ)
#include "tdd_dimmer_bp1658cj.h"
#elif (DIMMER_CHIP == DIMMER_CHIP_BP5758D)
#include "tdd_dimmer_bp5758d.h"
#elif (DIMMER_CHIP == DIMMER_CHIP_SM2235EGH || (DIMMER_CHIP == DIMMER_CHIP_SM2335EGH))
#include "tdd_dimmer_sm2x35egh.h"
#elif (DIMMER_CHIP == DIMMER_CHIP_KP18058ESPA || (DIMMER_CHIP == DIMMER_CHIP_KP18059ESPA))
#include "tdd_dimmer_kp1805x.h"
#endif

#endif

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS) 

#if ((PIXELS_CHIP == TY_PIXELS_WS2812) || (PIXELS_CHIP == TY_PIXELS_WS2812B))
#include "tdd_pixel_ws2812.h"
#include "tdd_pixel_ws2812_opt.h"
#elif ((PIXELS_CHIP == TY_PIXELS_SM16703P) || (PIXELS_CHIP == TY_PIXELS_CC16703))
#include "tdd_pixel_sm16703p.h"
#include "tdd_pixel_sm16703p_opt.h"
#elif (PIXELS_CHIP == TY_PIXELS_WS2814)
#include "tdd_pixel_ws2814.h"
#elif (PIXELS_CHIP == TY_PIXELS_SM16704PK)
#include "tdd_pixel_sm16704pk.h"
#elif (PIXELS_CHIP == TY_PIXELS_SM16714P)
#include "tdd_pixel_sm16714p.h"
#elif (PIXELS_CHIP == TY_PIXELS_YX1903B)
#include "tdd_pixel_yx1903b.h"
#elif (PIXELS_CHIP == TY_PIXELS_SK6812)
#include "tdd_pixel_sk6812.h"
#endif

#endif

//mic
#if (defined(ENABLE_LIGHT_PIXELS_LOCAL_MUSIC) && (ENABLE_LIGHT_PIXELS_LOCAL_MUSIC)) || \
    (defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC))
#include "tdd_sound_adc.h"
#endif

//button
#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON) 
#include "tdd_button_gpio.h"
#include "app_light_button.h"
#endif

/***********************************************************
************************macro define************************
***********************************************************/
#define BUTTON_NAME(seq)              LIGHT_BUTTON_##seq
#define BUTTON_GPIO_PIN(seq)          LIGHT_BUTTON_##seq##_PIN
#define BUTTON_GPIO_LEVEL(seq)        LIGHT_BUTTON_##seq##_LEVEL

#define BUTTON_GPIO_CFG_INIT(gpio_cfg, seq)               \
    do {                                                  \
        gpio_cfg.pin   = BUTTON_GPIO_PIN(seq);            \
        gpio_cfg.level = BUTTON_GPIO_LEVEL(seq);          \
        gpio_cfg.mode  = LIGHT_BUTTON_WORK_MODE;          \
    } while (0)

/***********************************************************
***********************typedef define***********************
***********************************************************/


/***********************************************************
********************function declaration********************
***********************************************************/


/***********************************************************
***********************variable define**********************
***********************************************************/


/***********************************************************
***********************function define**********************
***********************************************************/
#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER) 
#if (DIMMER_CHIP == DIMMER_CHIP_PWM)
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
#endif

#if((DIMMER_CHIP >= DIMMER_CHIP_IIC_START) && (DIMMER_CHIP <= DIMMER_CHIP_IIC_END))
STATIC OPERATE_RET __ty_app_lig_dimmer_iic_reg(TDD_I2C_PIN_T *p_i2c, DIMMER_CH_CFG_U * p_ch_cfg)
{ 
    OPERATE_RET rt = OPRT_OK;

#if (DIMMER_CHIP == DIMMER_CHIP_SM2135E)
    SM2135E_CFG_T sm2135e;

    sm2135e.max_curr_code.color = SM2135E_COLOR_CURRENT_MAX;
    sm2135e.max_curr_code.white = SM2135E_WHITE_CURRENT_MAX;

    rt = tdd_dimmer_sm2135e_register(LIGHT_DEV_NAME, p_i2c, p_ch_cfg, &sm2135e);

#elif (DIMMER_CHIP == DIMMER_CHIP_SM2135EH)
    SM2135EX_CFG_T sm2135eh;

    sm2135eh.max_curr_code.color = SM2135EH_COLOR_CURRENT_MAX;
    sm2135eh.max_curr_code.white = SM2135EH_WHITE_CURRENT_MAX;

    rt = tdd_dimmer_sm2135ex_register(LIGHT_DEV_NAME, p_i2c, p_ch_cfg, &sm2135eh);

#elif (DIMMER_CHIP == DIMMER_CHIP_SM2135EJ)
    SM2135EX_CFG_T sm2135ej;

    sm2135ej.max_curr_code.color = SM2135EJ_COLOR_CURRENT_MAX;
    sm2135ej.max_curr_code.white = SM2135EJ_WHITE_CURRENT_MAX;

    rt = tdd_dimmer_sm2135ex_register(LIGHT_DEV_NAME, p_i2c, p_ch_cfg, &sm2135ej);

#elif (DIMMER_CHIP == DIMMER_CHIP_BP1658CJ)
    BP1658CJ_CFG_T bp1658cj;

    bp1658cj.max_curr_code.color = BP1658CJ_COLOR_CURRENT_MAX;
    bp1658cj.max_curr_code.white = BP1658CJ_WHITE_CURRENT_MAX;

    rt = tdd_dimmer_bp1658cj_register(LIGHT_DEV_NAME, p_i2c, p_ch_cfg, &bp1658cj);

#elif (DIMMER_CHIP == DIMMER_CHIP_BP5758D)
    BP5758D_CFG_T bp5758d;

    bp5758d.max_curr_code.r = BP5758D_RED_CURRENT_MAX;
    bp5758d.max_curr_code.g = BP5758D_GREEN_CURRENT_MAX;
    bp5758d.max_curr_code.b = BP5758D_BLUE_CURRENT_MAX;
    bp5758d.max_curr_code.c = BP5758D_COLD_CURRENT_MAX;
    bp5758d.max_curr_code.w = BP5758D_WARM_CURRENT_MAX;

    rt = tdd_dimmer_bp5758d_register(LIGHT_DEV_NAME, p_i2c, p_ch_cfg, &bp5758d);

#elif (DIMMER_CHIP == DIMMER_CHIP_SM2235EGH)
    SM2X35EGH_CFG_T sm2235egh;

    sm2235egh.max_curr_code.color = SM2235EGH_COLOR_CURRENT_MAX;
    sm2235egh.max_curr_code.white = SM2235EGH_WHITE_CURRENT_MAX;

    rt = tdd_dimmer_sm2x35egh_register(LIGHT_DEV_NAME, p_i2c, p_ch_cfg, &sm2235egh);

#elif (DIMMER_CHIP == DIMMER_CHIP_SM2335EGH)
    SM2X35EGH_CFG_T sm2335egh;

    sm2335egh.max_curr_code.color = SM2335EGH_COLOR_CURRENT_MAX;
    sm2335egh.max_curr_code.white = SM2335EGH_WHITE_CURRENT_MAX;

    rt = tdd_dimmer_sm2x35egh_register(LIGHT_DEV_NAME, p_i2c, p_ch_cfg, &sm2335egh);

#elif (DIMMER_CHIP == DIMMER_CHIP_KP18058ESPA || (DIMMER_CHIP == DIMMER_CHIP_KP18059ESPA))
    DIMMER_KP1805X_CFG_T kp1805x;

    memset((UCHAR_T *)&kp1805x, 0x00, SIZEOF(DIMMER_KP1805X_CFG_T));

#if defined(ENABLE_KP1805X_LINE_VOLT_COMPENS) && (ENABLE_KP1805X_LINE_VOLT_COMPENS)
    kp1805x.line_volt_comp.enable = 1;
    kp1805x.line_volt_comp.start_volt   = KP1805X_LINE_VOLT_COMPENS_START;
    kp1805x.line_volt_comp.slope        = KP1805X_LINE_VOLT_COMPENS_SLOPE;
    #if defined(ENABLE_KP1805X_LINE_VOLT_RC_FILTER) && (ENABLE_KP1805X_LINE_VOLT_RC_FILTER)
    kp1805x.line_volt_comp.rc_filter_en = 1;
    #endif
#endif

    kp1805x.rgb_dimming.mode = KP1805X_COLOR_DIMMING_MODE;
    kp1805x.rgb_dimming.freq = KP1805X_COLOR_CHOPPING_FREQ;

#if (DIMMER_CHIP == DIMMER_CHIP_KP18058ESPA)
    kp1805x.max_curr_code.color = KP18058ESPA_COLOR_CURRENT_MAX;
    kp1805x.max_curr_code.white = KP18058ESPA_WHITE_CURRENT_MAX;

    rt = tdd_dimmer_kp18058_register(LIGHT_DEV_NAME, p_i2c, p_ch_cfg, &kp1805x);
#else
    kp1805x.max_curr_code.color = KP18059ESPA_COLOR_CURRENT_MAX;
    kp1805x.max_curr_code.white = KP18059ESPA_WHITE_CURRENT_MAX;

    rt = tdd_dimmer_kp18059_register(LIGHT_DEV_NAME, p_i2c, p_ch_cfg, &kp1805x);
#endif
#endif
    return rt;
}

#endif

/**
 * @brief 调光器驱动注册函数
 *
 * @param[in] VOID
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET __ty_app_lig_dimmer_reg(VOID)
{
    OPERATE_RET rt = OPRT_OK;

#if (DIMMER_CHIP == DIMMER_CHIP_PWM)
    DIMMER_PWM_CFG_T pwm_cfg;

    memset((UCHAR_T *)&pwm_cfg, 0x00, SIZEOF(DIMMER_PWM_CFG_T));

    pwm_cfg.active_level = DIMMER_PWM_ACTIVE_LEVEL;
    pwm_cfg.pwm_freq     = DIMMER_PWM_FREQ;
    pwm_cfg.pwm_cycle    = DIMMER_PWM_ACCURACY;
    #if defined(DIMMER_PWM_CW_MUTEX)
    pwm_cfg.cw_mutex     = DIMMER_PWM_CW_MUTEX;
    #else
    pwm_cfg.cw_mutex     = 0;
    #endif

    pwm_cfg.pwm_pin_arr[DIMMER_PWM_CH_IDX_RED]   = DIMMER_RED_PWM_PIN;
    pwm_cfg.pwm_pin_arr[DIMMER_PWM_CH_IDX_GREEN] = DIMMER_GREEN_PWM_PIN;
    pwm_cfg.pwm_pin_arr[DIMMER_PWM_CH_IDX_BLUE]  = DIMMER_BLUE_PWM_PIN;
    pwm_cfg.pwm_pin_arr[DIMMER_PWM_CH_IDX_COLD]  = DIMMER_COLD_PWM_PIN;
    pwm_cfg.pwm_pin_arr[DIMMER_PWM_CH_IDX_WARM]  = DIMMER_WARM_PWM_PIN;

    pwm_cfg.pwm_ch_arr[DIMMER_PWM_CH_IDX_RED]   = __ty_app_find_pwm_channel_id(DIMMER_RED_PWM_PIN);
    pwm_cfg.pwm_ch_arr[DIMMER_PWM_CH_IDX_GREEN] = __ty_app_find_pwm_channel_id(DIMMER_GREEN_PWM_PIN);
    pwm_cfg.pwm_ch_arr[DIMMER_PWM_CH_IDX_BLUE]  = __ty_app_find_pwm_channel_id(DIMMER_BLUE_PWM_PIN);
    pwm_cfg.pwm_ch_arr[DIMMER_PWM_CH_IDX_COLD]  = __ty_app_find_pwm_channel_id(DIMMER_COLD_PWM_PIN);
    pwm_cfg.pwm_ch_arr[DIMMER_PWM_CH_IDX_WARM]  = __ty_app_find_pwm_channel_id(DIMMER_WARM_PWM_PIN);

    rt = tdd_dimmer_pwm_register(LIGHT_DEV_NAME, &pwm_cfg, DIMMER_PWM_TYPE);

#elif((DIMMER_CHIP >= DIMMER_CHIP_IIC_START) && (DIMMER_CHIP <= DIMMER_CHIP_IIC_END))
    TDD_I2C_PIN_T   i2c_pin_cfg;
    DIMMER_CH_CFG_U ch_cfg;

    memset((UCHAR_T *)&i2c_pin_cfg, 0x00, SIZEOF(TDD_I2C_PIN_T));
    memset((UCHAR_T *)&ch_cfg, 0x00, SIZEOF(DIMMER_CH_CFG_U));

    i2c_pin_cfg.scl = DIMMER_IIC_SCL;
    i2c_pin_cfg.sda = DIMMER_IIC_SDA;

    ch_cfg.r = DIMMER_RED_OUTPUT_CH_ID;
    ch_cfg.g = DIMMER_GREEN_OUTPUT_CH_ID;
    ch_cfg.b = DIMMER_BLUE_OUTPUT_CH_ID;
    ch_cfg.c = DIMMER_COLD_OUTPUT_CH_ID;
    ch_cfg.w = DIMMER_WARM_OUTPUT_CH_ID;

    rt = __ty_app_lig_dimmer_iic_reg(&i2c_pin_cfg, &ch_cfg);
#endif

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
STATIC OPERATE_RET __ty_app_lig_pixels_reg(VOID)
{
    OPERATE_RET ret = OPRT_OK;
    PIXEL_DRIVER_CONFIG_T pixel_info;

    pixel_info.line_seq = PIXELS_RGB_LINE_SEQUENCE;
    pixel_info.port     = PIXELS_CHIP_SPI_NUM;

#if defined(ENABLE_PIXELS_WHITE_PWM) && (ENABLE_PIXELS_WHITE_PWM)
    PIXEL_PWM_CFG_T pwm_cfg;

    pwm_cfg.pwm_freq     = PIXELS_PWM_FREQ;
    pwm_cfg.active_level = PIXELS_PWM_ACTIVE_LEVEL;
    pwm_cfg.pwm_ch_arr[PIXEL_PWM_CH_IDX_COLD] = PIXELS_COLD_PWM_CH_ID;
    pwm_cfg.pwm_ch_arr[PIXEL_PWM_CH_IDX_WARM] = PIXELS_WARM_PWM_CH_ID;
#endif

#if ((PIXELS_CHIP == TY_PIXELS_WS2812) || (PIXELS_CHIP == TY_PIXELS_WS2812B))
#if defined(ENABLE_PIXELS_WHITE_PWM) && (ENABLE_PIXELS_WHITE_PWM)
    ret = tdd_ws2812_opt_driver_register(LIGHT_DEV_NAME, &pixel_info, &pwm_cfg);
#else
    ret = tdd_ws2812_driver_register(LIGHT_DEV_NAME, &pixel_info);
#endif
#elif ((PIXELS_CHIP == TY_PIXELS_SM16703P) || (PIXELS_CHIP == TY_PIXELS_CC16703))
#if defined(ENABLE_PIXELS_WHITE_PWM) && (ENABLE_PIXELS_WHITE_PWM)
    ret = tdd_sm16703p_opt_driver_register(LIGHT_DEV_NAME, &pixel_info, &pwm_cfg);
#else
    ret = tdd_sm16703p_driver_register(LIGHT_DEV_NAME, &pixel_info);
#endif
#elif (PIXELS_CHIP == TY_PIXELS_WS2814)
    ret = tdd_ws2814_driver_register(LIGHT_DEV_NAME, &pixel_info);

#elif (PIXELS_CHIP == TY_PIXELS_SM16704PK)
    ret = tdd_sm16704pk_driver_register(LIGHT_DEV_NAME, &pixel_info);

#elif (PIXELS_CHIP == TY_PIXELS_SM16714P)
    ret = tdd_sm16714p_driver_register(LIGHT_DEV_NAME, &pixel_info);

#elif (PIXELS_CHIP == TY_PIXELS_YX1903B)
    ret = tdd_yx1903b_driver_register(LIGHT_DEV_NAME, &pixel_info);

#elif (PIXELS_CHIP == TY_PIXELS_SK6812)
    ret = tdd_sk6812_driver_register(LIGHT_DEV_NAME, &pixel_info);

#endif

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
STATIC OPERATE_RET __ty_app_lig_mic_reg(VOID)
{
    ADC_DRIVER_CONFIG_T adc_info;
    OPERATE_RET op_ret = OPRT_OK;

    adc_info.adc_max = LIGHT_ADC_MAX;
    adc_info.pin     = LIGHT_ADC_PIN;
    adc_info.adc_num = LIGHT_ADC_NUM;
    op_ret = tdd_sound_adc_register(LIGHT_MIC_NAME, &adc_info);

    return op_ret;
}
#endif

#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON) 
/**
* @brief 按键硬件注册   (硬件参数来自配置宏)
*
* @param[in] VOID_T 
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET __ty_app_lig_button_reg(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    BUTTON_GPIO_CFG_T gpio_cfg;

    memset((UCHAR_T *)&gpio_cfg, 0x00, sizeof(BUTTON_GPIO_CFG_T));

//button 1 
#if (defined(ENABLE_LIGHT_BUTTON_1) && (ENABLE_LIGHT_BUTTON_1)) 
    BUTTON_GPIO_CFG_INIT(gpio_cfg, 1);
    TUYA_CALL_ERR_RETURN(tdd_gpio_button_register(LIGHT_BUTTON_1, &gpio_cfg));
#endif

//button 2 
#if (defined(ENABLE_LIGHT_BUTTON_2) && (ENABLE_LIGHT_BUTTON_2)) 
    BUTTON_GPIO_CFG_INIT(gpio_cfg, 2);
    TUYA_CALL_ERR_RETURN(tdd_gpio_button_register(LIGHT_BUTTON_2, &gpio_cfg));
#endif

//button 3
#if (defined(ENABLE_LIGHT_BUTTON_3) && (ENABLE_LIGHT_BUTTON_3)) 
    BUTTON_GPIO_CFG_INIT(gpio_cfg, 3);
    TUYA_CALL_ERR_RETURN(tdd_gpio_button_register(LIGHT_BUTTON_3, &gpio_cfg));
#endif

//button 4
#if (defined(ENABLE_LIGHT_BUTTON_4) && (ENABLE_LIGHT_BUTTON_4)) 
    BUTTON_GPIO_CFG_INIT(gpio_cfg, 4);
    TUYA_CALL_ERR_RETURN(tdd_gpio_button_register(LIGHT_BUTTON_4, &gpio_cfg));
#endif

    return OPRT_OK;
}
#endif

/**
 * @brief    硬件注册
 *
 * @param     none 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_lig_hardware_reg(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER) 
    TUYA_CALL_ERR_RETURN(__ty_app_lig_dimmer_reg());
#endif

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS) 
    TUYA_CALL_ERR_RETURN(__ty_app_lig_pixels_reg());
#endif

    //mic
#if (defined(ENABLE_LIGHT_PIXELS_LOCAL_MUSIC) && (ENABLE_LIGHT_PIXELS_LOCAL_MUSIC)) || \
    (defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC))
    TUYA_CALL_ERR_RETURN(__ty_app_lig_mic_reg());
#endif

    //button
#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON) 
    TUYA_CALL_ERR_RETURN(__ty_app_lig_button_reg());
#endif

    return OPRT_OK;
}