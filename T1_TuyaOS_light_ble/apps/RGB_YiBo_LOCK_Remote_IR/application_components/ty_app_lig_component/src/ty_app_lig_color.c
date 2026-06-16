/**
 * @file ty_app_lig_color.c
 * @author www.tuya.com
 * @brief ty_app_lig_color module is used to color param init
 * @version 0.1
 * @date 2023-01-11
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#include "tuya_app_config.h"
#include "ty_sys.h"

#include "tdu_light_types.h"

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER) 
#include "tdl_dimmer_manage.h"
#endif

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS) 
#include "tdl_pixel_dev_manage.h"
#endif

#include "tbs_light_color_converter.h"
#include "tbs_color_gamma.h"

#include "tfm_color_shade.h"

#include "ty_app_lig_color.h"
/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/

/***********************************************************
***********************variable define**********************
***********************************************************/
#if (defined(ENABLE_COLOR_TEMPER_MIX) && (ENABLE_COLOR_TEMPER_MIX))
STATIC CONST LIGHT_MIX_TBL_T cMIX_TEMPER_TABLE[] = {
    {.temper = COLOR_PER_MIL(0),   .red = COLOR_PER_MIL(0), .green = COLOR_PER_MIL(0), .blue = COLOR_PER_MIL(0), .white = COLOR_PER_MIL(1000)},
    {.temper = COLOR_PER_MIL(78),  .red = COLOR_PER_MIL(0), .green = COLOR_PER_MIL(160), .blue = COLOR_PER_MIL(100), .white = COLOR_PER_MIL(820)},
    {.temper = COLOR_PER_MIL(210), .red = COLOR_PER_MIL(0), .green = COLOR_PER_MIL(500), .blue = COLOR_PER_MIL(170), .white = COLOR_PER_MIL(680)},
    {.temper = COLOR_PER_MIL(342), .red = COLOR_PER_MIL(0), .green = COLOR_PER_MIL(730), .blue = COLOR_PER_MIL(230), .white = COLOR_PER_MIL(550)},
    {.temper = COLOR_PER_MIL(473), .red = COLOR_PER_MIL(0), .green = COLOR_PER_MIL(860), .blue = COLOR_PER_MIL(280), .white = COLOR_PER_MIL(500)},
    {.temper = COLOR_PER_MIL(605), .red = COLOR_PER_MIL(0), .green = COLOR_PER_MIL(900), .blue = COLOR_PER_MIL(310), .white = COLOR_PER_MIL(450)},
    {.temper = COLOR_PER_MIL(789), .red = COLOR_PER_MIL(0), .green = COLOR_PER_MIL(960), .blue = COLOR_PER_MIL(330), .white = COLOR_PER_MIL(390)},
    {.temper = COLOR_PER_MIL(868), .red = COLOR_PER_MIL(0), .green = COLOR_PER_MIL(980), .blue = COLOR_PER_MIL(340), .white = COLOR_PER_MIL(360)},
    {.temper = COLOR_PER_MIL(1000), .red = COLOR_PER_MIL(0), .green = COLOR_PER_MIL(1000), .blue = COLOR_PER_MIL(350), .white = COLOR_PER_MIL(330)},
};
#endif

/***********************************************************
***********************function define**********************
***********************************************************/
STATIC LIGHT_DEV_TP_E __ty_app_get_light_dev_tp(VOID_T)
{
    LIGHT_DEV_TP_E dev_tp = 0;

#if defined(ENABLE_LIGHT_RED_BIT) && (ENABLE_LIGHT_RED_BIT)  
    dev_tp = dev_tp | LIGHT_R_BIT;
#endif

#if defined(ENABLE_LIGHT_GREEN_BIT) && (ENABLE_LIGHT_GREEN_BIT)  
    dev_tp = dev_tp | LIGHT_G_BIT;
#endif

#if defined(ENABLE_LIGHT_BLUE_BIT) && (ENABLE_LIGHT_BLUE_BIT)  
    dev_tp = dev_tp | LIGHT_B_BIT;
#endif

#if defined(ENABLE_LIGHT_COLD_BIT) && (ENABLE_LIGHT_COLD_BIT)  
    dev_tp = dev_tp | LIGHT_C_BIT;
#endif

#if defined(ENABLE_LIGHT_WARM_BIT) && (ENABLE_LIGHT_WARM_BIT)  
    dev_tp = dev_tp | LIGHT_W_BIT;
#endif

    return dev_tp;
}

#if ((defined(ENABLE_LIGHT_COLD_BIT) && (ENABLE_LIGHT_COLD_BIT)) || \
     (defined(ENABLE_LIGHT_WARM_BIT) && (ENABLE_LIGHT_WARM_BIT)))
STATIC BOOL_T __ty_app_is_white_cct_tp(VOID_T)
{
    BOOL_T is_cct = FALSE;

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER) 
    TDL_DIMMER_HANDLE dimmer = NULL;
    DIMMER_DRIVER_TYPE_E type = 0;

    tdl_dimmer_find(LIGHT_DEV_NAME, &dimmer);
    tdl_dimmer_config(dimmer, DIMMER_CMD_GET_DRV_TYPE, &type);
    if(DIMMER_DRIVER_PWM_CCT == type) {
        is_cct = TRUE;
    }
#endif    

    return is_cct;
}
#endif

#if (defined(ENABLE_LIGHT_COLOR_GAMMA) && (ENABLE_LIGHT_COLOR_GAMMA))
/**
 * @brief  gamma 参数初始化
 *
 * @param[in] VOID_T
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET __ty_app_gamma_init(VOID_T)
{
    GAMMA_CFG_T cfg;

    memset((UCHAR_T *)&cfg, 0x00, SIZEOF(GAMMA_CFG_T));
    cfg.gamma_data.gmkr = LIGHT_DEF_GAMMA_VAL_RED;
    cfg.gamma_data.gmkg = LIGHT_DEF_GAMMA_VAL_GREEN;
    cfg.gamma_data.gmkb = LIGHT_DEF_GAMMA_VAL_BLUE;
    cfg.white_balance_data.gmwr = LIGHT_DEF_WHT_BAL_RED;
    cfg.white_balance_data.gmwg = LIGHT_DEF_WHT_BAL_GREEN,
    cfg.white_balance_data.gmwb = LIGHT_DEF_WHT_BAL_BLUE;

    return tbs_color_gamma_table_config(&cfg);  
}
#endif

/**
 * @brief  颜色转换器参数初始化
 *
 * @param[in] VOID_T
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET __ty_app_color_converter_init(VOID_T)
{
    LIGHT_CTRL_CFG_T color_convert_cfg;

    memset((UCHAR_T *)&color_convert_cfg, 0x00, SIZEOF(LIGHT_CTRL_CFG_T));

    color_convert_cfg.dev_tp     = __ty_app_get_light_dev_tp();
    color_convert_cfg.data_max   = LIGHT_COLOR_RESOLUTION;
    color_convert_cfg.def_color  = LIGHT_DEFAULT_COLOR;
    color_convert_cfg.def_bright = LIGHT_DEFAULT_BRIGHT;
    color_convert_cfg.def_temper = LIGHT_DEFAULT_TEMPER;

    //color
#if ((defined(ENABLE_LIGHT_RED_BIT)   && (ENABLE_LIGHT_RED_BIT)) || \
     (defined(ENABLE_LIGHT_GREEN_BIT) && (ENABLE_LIGHT_GREEN_BIT)) || \
     (defined(ENABLE_LIGHT_BLUE_BIT)  && (ENABLE_LIGHT_BLUE_BIT)))

    LIGHT_COLOR_CFG_T color_cfg;

    memset((UCHAR_T *)&color_cfg, 0x00, SIZEOF(LIGHT_COLOR_CFG_T));
    color_convert_cfg.color = &color_cfg;

#if (defined(ENABLE_LIGHT_COLOR_GAMMA) && (ENABLE_LIGHT_COLOR_GAMMA))
    color_cfg.fun_sw.gamma_corr_en = 1;
#else
    color_cfg.fun_sw.gamma_corr_en = 0;
#endif

#if (defined(ENABLE_LIGHT_COLOR_POWER) && (ENABLE_LIGHT_COLOR_POWER))
    color_cfg.fun_sw.power_limit_en = 1;
    color_cfg.power.max_pct  = LIGHT_COLOR_POWER_MAX;
#endif
    color_cfg.bright.max_pct = LIGHT_COLOR_BRIGHT_MAX;
    color_cfg.bright.min_pct = LIGHT_COLOR_BRIGHT_MIN;
#endif

    //white 
#if ((defined(ENABLE_LIGHT_COLD_BIT) && (ENABLE_LIGHT_COLD_BIT)) || \
     (defined(ENABLE_LIGHT_WARM_BIT) && (ENABLE_LIGHT_WARM_BIT)))
    LIGHT_WHITE_CFG_T white_cfg;

    memset((UCHAR_T *)&white_cfg, 0x00, SIZEOF(LIGHT_WHITE_CFG_T));
    color_convert_cfg.white = &white_cfg;

    white_cfg.power.max_pct  = LIGHT_WHITE_POWER_MAX;
    white_cfg.bright.max_pct = LIGHT_WHITE_BRIGHT_MAX;
    white_cfg.bright.min_pct = LIGHT_WHITE_BRIGHT_MIN;

    white_cfg.cct_flag = __ty_app_is_white_cct_tp();

#if (defined(ENABLE_COLOR_TEMPER_MIX) && (ENABLE_COLOR_TEMPER_MIX))
    white_cfg.mix_info.type    = LIGHT_MIX_TP_4MIX5;
    white_cfg.mix_info.row_num = CNTSOF(cMIX_TEMPER_TABLE);
    white_cfg.mix_info.table   = (LIGHT_MIX_TBL_T *)cMIX_TEMPER_TABLE;
#endif
#endif

    return tbs_light_color_converter_init(LIGHT_DEV_NAME, &color_convert_cfg);
}

/**
 * @brief  光源颜色参数初始化
 *
 * @param[in] VOID_T
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_light_color_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    // gamma init
#if (defined(ENABLE_LIGHT_COLOR_GAMMA) && (ENABLE_LIGHT_COLOR_GAMMA))
#if (defined(ENABLE_SAVE_GAMMA_PAR) && (ENABLE_SAVE_GAMMA_PAR)) 
    rt = tbs_color_gamma_table_restore();
    if(OPRT_OK != rt) {
        TUYA_CALL_ERR_RETURN(__ty_app_gamma_init());
        TUYA_CALL_ERR_LOG(tbs_color_gamma_table_store());
    }
#else
    TUYA_CALL_ERR_RETURN(__ty_app_gamma_init());
#endif
#endif

    //color converter init
    TUYA_CALL_ERR_RETURN(__ty_app_color_converter_init());

    /* 颜色渐变服务 */
    TUYA_CALL_ERR_RETURN(tfm_color_shade_service_init(TUYA_TIMER_NUM_2, (LIGHT_SHADE_TIMER_PERIOD * 1000)));

    return OPRT_OK;
}