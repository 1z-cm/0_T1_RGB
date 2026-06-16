/**
 * @file ty_app_lig_oem_color.c
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-02-06
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#include "tuya_app_config.h"
#include "ty_sys.h"

#if (defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR))
#include "tdu_light_types.h"

#include "tbs_light_color_converter.h"
#include "tbs_color_gamma.h"
#include "tfm_color_shade.h"

#include "tfm_oem_cfg_handle.h"
#include "tfm_oem_cfg_parse.h"

#include "ty_app_lig_oem_key.h"
#include "ty_app_lig_oem_config.h"
#include "ty_app_lig_color.h"
/***********************************************************
*********************** macro define ***********************
***********************************************************/


/***********************************************************
********************** typedef define **********************
***********************************************************/


/***********************************************************
********************** variable define *********************
***********************************************************/


/***********************************************************
********************** function define *********************
***********************************************************/
STATIC VOID_T __ty_app_convert_oem_mix_info(UCHAR_T row_nums, INOUT LIGHT_MIX_TBL_T *p_tbl)
{
    FLOAT_T fScale = 0;
    USHORT_T max_temper = 0, min_temper = 0;
    UCHAR_T i = 0;

    if(0 == row_nums || NULL == p_tbl) {
        return;
    }

    max_temper = p_tbl[0].temper;
    min_temper = p_tbl[0].temper;

    //find the maximum and minimum
    for(i = 0; i < row_nums; i++) {
        if(p_tbl[i].temper > max_temper) {
            max_temper = p_tbl[i].temper;
        }

        if(p_tbl[i].temper < min_temper) {
            min_temper = p_tbl[i].temper;
        }
    }

    //如果最大值最小值相同，则该表只有一行有效数据，这行有效数据默认为最小值
    if(max_temper == min_temper) {
        p_tbl[0].temper = 0;
        return;
    }

    //转temper换成千分比
    for(i = 0; i < row_nums; i++) {
        fScale = ((p_tbl[i].temper - min_temper)*1.0)/((max_temper - min_temper)*1.0);
        p_tbl[i].temper = fScale * 1000;
    }

    //将千分比转成数值
    for(i = 0; i < row_nums; i++) {
        p_tbl[i].temper = COLOR_PER_MIL(p_tbl[i].temper);
        p_tbl[i].red    = COLOR_PER_MIL(p_tbl[i].red);
        p_tbl[i].green  = COLOR_PER_MIL(p_tbl[i].green);
        p_tbl[i].blue   = COLOR_PER_MIL(p_tbl[i].blue);
        p_tbl[i].white  = COLOR_PER_MIL(p_tbl[i].white);
    }

    return;
}

STATIC VOID_T __ty_app_get_oem_mix_tbl_info(UCHAR_T row_nums, UCHAR_T colum_nums, OUT LIGHT_MIX_TBL_T *p_tbl)
{
    UCHAR_T i = 0, j = 0, row = 0, colum = 0;
    CHAR_T temp_str[10] = {0};
    LONG_T dec_data = 0;

    if(NULL == p_tbl) {
        return;
    }

    for (i = 0; i < row_nums; i++) {
        row = i+1;

        for (j = 0; j < colum_nums; j++) {
            colum = j+1;

            switch (colum) {
            case 1:{
                memset(temp_str, 0x00, SIZEOF(temp_str));
                tfm_oem_cfg_parse_combine_colum_value_get(KEY_TEMP_MIX, row, colum, OEM_CFG_TP_STRING, temp_str, SIZEOF(temp_str));
                //原始数据是 Txx 需要去掉 T
                dec_data = strtol((CHAR_T *)(temp_str+1), NULL, 10);
                if (dec_data <= 0) {
                    TAL_PR_ERR("temper data err:%d", dec_data);
                    return;
                }

                p_tbl[i].temper = dec_data;
            }
            break;
            case 2:
                tfm_oem_cfg_parse_combine_colum_value_get(KEY_TEMP_MIX, row, colum, OEM_CFG_TP_HEX, &p_tbl[i].red, SIZEOF(USHORT_T));
            break;
            case 3:
                tfm_oem_cfg_parse_combine_colum_value_get(KEY_TEMP_MIX, row, colum, OEM_CFG_TP_HEX, &p_tbl[i].green, SIZEOF(USHORT_T));
            break;
            case 4:
                tfm_oem_cfg_parse_combine_colum_value_get(KEY_TEMP_MIX, row, colum, OEM_CFG_TP_HEX, &p_tbl[i].blue, SIZEOF(USHORT_T));
            break;
            case 5:
                tfm_oem_cfg_parse_combine_colum_value_get(KEY_TEMP_MIX, row, colum, OEM_CFG_TP_HEX, &p_tbl[i].white, SIZEOF(USHORT_T));
            break;
            }
        }
    }
}

STATIC USHORT_T __ty_app_create_oem_mix_table(LIGHT_MIX_TBL_T **p_mix_table)
{
    USHORT_T row_nums = 0, colum_nums = 0;
    LIGHT_MIX_TBL_T *p_tbl = NULL;

    if(NULL == p_mix_table) {
        return 0;
    }

    tfm_oem_cfg_parse_combine_info_get(KEY_TEMP_MIX, &row_nums, &colum_nums);
    if(0 == row_nums || 0 == colum_nums) {
        TAL_PR_ERR("get row:%d colum:%d err", row_nums, colum_nums);
        return 0;
    }

    p_tbl = (LIGHT_MIX_TBL_T *)tal_malloc(SIZEOF(LIGHT_MIX_TBL_T)*row_nums);
    if(NULL == p_tbl) {
        return 0;
    }
    memset((UCHAR_T *)p_tbl, 0x00, SIZEOF(LIGHT_MIX_TBL_T)*row_nums);

    __ty_app_get_oem_mix_tbl_info(row_nums, colum_nums, p_tbl);

    //将千分比转成具体数值
    __ty_app_convert_oem_mix_info(row_nums, p_tbl);

    *p_mix_table = p_tbl;

    return row_nums;
}

/**
 * @brief  颜色转换器参数初始化
 *
 * @param[in] VOID_T
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET __ty_app_oem_color_converter_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_COLOR_CFG_T color_cfg;
    LIGHT_WHITE_CFG_T white_cfg;
    LIGHT_CTRL_CFG_T color_convert_cfg;
    UCHAR_T power_limit_en = 0;

    memset((UCHAR_T *)&color_cfg, 0x00, SIZEOF(LIGHT_COLOR_CFG_T));
    memset((UCHAR_T *)&white_cfg, 0x00, SIZEOF(LIGHT_WHITE_CFG_T));
    memset((UCHAR_T *)&color_convert_cfg, 0x00, SIZEOF(LIGHT_CTRL_CFG_T));

    color_convert_cfg.data_max = LIGHT_COLOR_RESOLUTION;
    color_convert_cfg.color = &color_cfg;
    color_convert_cfg.white = &white_cfg;

    //color
    color_cfg.fun_sw.gamma_corr_en = 1;
    #if defined(ENABLE_LIGHT_COLOR_POWER) && (ENABLE_LIGHT_COLOR_POWER)
    color_cfg.power.max_pct = LIGHT_COLOR_POWER_MAX;
    tfm_oem_cfg_get_value(KEY_COLOR_MAXP, &color_cfg.power.max_pct, SIZEOF(color_cfg.power.max_pct));
    #else
    color_cfg.power.max_pct = 200;
    #endif
    color_cfg.bright.max_pct = LIGHT_COLOR_BRIGHT_MAX;
    tfm_oem_cfg_get_value(KEY_COLOR_MAX, &color_cfg.bright.max_pct, SIZEOF(color_cfg.bright.max_pct));
    color_cfg.bright.min_pct = LIGHT_COLOR_BRIGHT_MIN;
    tfm_oem_cfg_get_value(KEY_COLOR_MIN, &color_cfg.bright.min_pct, SIZEOF(color_cfg.bright.min_pct));
    tfm_oem_cfg_get_value(KEY_COLOR_PFUN, &power_limit_en, SIZEOF(power_limit_en));
    color_cfg.fun_sw.power_limit_en = ((power_limit_en) ? 1 : 0);

    //white
    white_cfg.power.max_pct = LIGHT_WHITE_POWER_MAX;
    tfm_oem_cfg_get_value(KEY_CW_MAXP, &white_cfg.power.max_pct, SIZEOF(white_cfg.power.max_pct));
    white_cfg.bright.max_pct = LIGHT_WHITE_BRIGHT_MAX;
    tfm_oem_cfg_get_value(KEY_BRIGHT_MAX, &white_cfg.bright.max_pct, SIZEOF(white_cfg.bright.max_pct));
    white_cfg.bright.min_pct = LIGHT_WHITE_BRIGHT_MIN;
    tfm_oem_cfg_get_value(KEY_BRIGHT_MIN, &white_cfg.bright.min_pct, SIZEOF(white_cfg.bright.min_pct));
    white_cfg.cct_flag = 0;
    tfm_oem_cfg_get_value(KEY_CW_TYPE, &white_cfg.cct_flag, SIZEOF(white_cfg.cct_flag));
#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
    white_cfg.temper_cfg.max_temper = 6500;
    white_cfg.temper_cfg.min_temper = 2700;
    tfm_oem_cfg_get_value(KEY_MAX_COLOR_TEMP, &white_cfg.temper_cfg.max_temper, SIZEOF(white_cfg.temper_cfg.max_temper));
    tfm_oem_cfg_get_value(KEY_MIN_COLOR_TEMP, &white_cfg.temper_cfg.min_temper, SIZEOF(white_cfg.temper_cfg.min_temper));
    //matter由于范围换算原因,会存在精度损失,此处需要将精度损失的值还原
    //例如设置6500K,DP范围是154,面板实际换算时1000000/154=6494,使用此值参与计算，固件与面板范围保持一致
    USHORT_T temper = (USHORT_T)(1000000 / 1.0 / white_cfg.temper_cfg.max_temper + 0.5);
    white_cfg.temper_cfg.max_temper = (USHORT_T)(1000000 / 1.0 / temper + 0.5);
    temper = (USHORT_T)(1000000 / 1.0 / white_cfg.temper_cfg.min_temper + 0.5);
    white_cfg.temper_cfg.min_temper = (USHORT_T)(1000000 / 1.0 / temper + 0.5); 
#endif
    //temper mix
    LIGHT_MIX_TYPE_E mix_tp = LIGHT_MIX_TP_NONE;
    tfm_oem_cfg_get_value(KEY_MIX_WAY, &mix_tp, SIZEOF(mix_tp));
    if(LIGHT_MIX_TP_NONE != mix_tp) {
        white_cfg.mix_info.row_num = __ty_app_create_oem_mix_table(&white_cfg.mix_info.table);
        if(0 == white_cfg.mix_info.row_num) {
            mix_tp = LIGHT_MIX_TP_NONE;
        }
    }
    white_cfg.mix_info.type = mix_tp;

    color_convert_cfg.dev_tp = LIGHT_DEV_TP_RGB;
    tfm_oem_cfg_get_value(KEY_CMOD, &color_convert_cfg.dev_tp, SIZEOF(color_convert_cfg.dev_tp));
    color_convert_cfg.def_color= LIGHT_DEFAULT_COLOR;
    tfm_oem_cfg_get_value(KEY_DEF_COLOR, &color_convert_cfg.def_color, SIZEOF(color_convert_cfg.def_color));
    color_convert_cfg.def_bright= LIGHT_DEFAULT_BRIGHT;
    tfm_oem_cfg_get_value(KEY_DEF_BRIGHT, &color_convert_cfg.def_bright, SIZEOF(color_convert_cfg.def_bright));
    color_convert_cfg.def_temper= 0;
    tfm_oem_cfg_get_value(KEY_DEF_TEMP, &color_convert_cfg.def_temper, SIZEOF(color_convert_cfg.def_temper));

    rt = tbs_light_color_converter_init(LIGHT_DEV_NAME, &color_convert_cfg);

    if(white_cfg.mix_info.table) {
        tal_free(white_cfg.mix_info.table);
    }

    return rt;
}

STATIC OPERATE_RET __ty_app_lig_oem_save_gamma_config(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    #if defined(ENABLE_LIGHT_COLOR_GAMMA) && (ENABLE_LIGHT_COLOR_GAMMA)
    GAMMA_CFG_T cfg = {.gamma_data.gmkb = LIGHT_DEF_GAMMA_VAL_BLUE,
                        .gamma_data.gmkg = LIGHT_DEF_GAMMA_VAL_GREEN,
                        .gamma_data.gmkr = LIGHT_DEF_GAMMA_VAL_RED,
                        .white_balance_data.gmwr = LIGHT_DEF_WHT_BAL_RED,
                        .white_balance_data.gmwg = LIGHT_DEF_WHT_BAL_GREEN,
                        .white_balance_data.gmwb = LIGHT_DEF_WHT_BAL_BLUE};

    rt |= tfm_oem_cfg_get_value(KEY_GMKR, &cfg.gamma_data.gmkr, SIZEOF(cfg.gamma_data.gmkr));
    rt |= tfm_oem_cfg_get_value(KEY_GMKG, &cfg.gamma_data.gmkg, SIZEOF(cfg.gamma_data.gmkg));
    rt |= tfm_oem_cfg_get_value(KEY_GMKB, &cfg.gamma_data.gmkb, SIZEOF(cfg.gamma_data.gmkb));
    rt |= tfm_oem_cfg_get_value(KEY_GMWR, &cfg.white_balance_data.gmwr, SIZEOF(cfg.white_balance_data.gmwr));
    rt |= tfm_oem_cfg_get_value(KEY_GMWG, &cfg.white_balance_data.gmwg, SIZEOF(cfg.white_balance_data.gmwg));
    rt |= tfm_oem_cfg_get_value(KEY_GMWB, &cfg.white_balance_data.gmwb, SIZEOF(cfg.white_balance_data.gmwb));
    if (OPRT_OK != rt) {
        TAL_PR_ERR("oem cfg get value fail");
    }
    #else
        GAMMA_CFG_T cfg = {.gamma_data.gmkb = 60,
                        .gamma_data.gmkg = 60,
                        .gamma_data.gmkr = 80,
                        .white_balance_data.gmwr = 100,
                        .white_balance_data.gmwg = 70,
                        .white_balance_data.gmwb = 75};    
    #endif    

    TUYA_CALL_ERR_LOG(tbs_color_gamma_table_config(&cfg));

    TUYA_CALL_ERR_LOG(tbs_color_gamma_table_store()); 

    return rt;
}

/**
 * @brief  光源颜色参数初始化
 *
 * @param[in] VOID_T
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_lig_oem_color_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    // gamma init
#if (defined(ENABLE_LIGHT_COLOR_GAMMA) && (ENABLE_LIGHT_COLOR_GAMMA))
    rt = tbs_color_gamma_table_restore();
    if (OPRT_OK != rt) {
        TUYA_CALL_ERR_LOG(__ty_app_lig_oem_save_gamma_config());
    }
#endif  

    //color converter init
    TUYA_CALL_ERR_RETURN(__ty_app_oem_color_converter_init());

    /* 颜色渐变服务 */
    TUYA_CALL_ERR_RETURN(tfm_color_shade_service_init(TUYA_TIMER_NUM_2, (LIGHT_SHADE_TIMER_PERIOD * 1000)));

    return OPRT_OK;
}

/**
 * @brief   从 OEM 配置中读取 gamma 参数并保存
 *
 * @param[in] :   data     oem 配置参数数据
 *                len      数据长度
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_lig_oem_save_gamma_from_config(IN CONST BYTE_T *data, IN CONST UINT_T len)
{
    OPERATE_RET rt = OPRT_OK;

    TUYA_CALL_ERR_LOG(tfm_oem_cfg_parse((CHAR_T *)data, len));

    TUYA_CALL_ERR_LOG(__ty_app_lig_oem_save_gamma_config());

    return OPRT_OK;
}

#endif