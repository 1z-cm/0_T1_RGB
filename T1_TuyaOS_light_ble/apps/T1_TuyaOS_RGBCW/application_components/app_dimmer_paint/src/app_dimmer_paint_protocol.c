/**
 * @file app_light_white_color_data_handle.c
 * @author www.tuya.com
 * @brief app_light_white_color_data_handle module is used to
 * @version 0.1
 * @date 2022-08-16
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */
#include "ty_sys.h"
#include <stdio.h>
#include "tuya_app_config.h"

#if defined(ENABLE_DIMMER_PAINT) && ((ENABLE_DIMMER_PAINT))
#include "tuya_iot_com_api.h"
#include "tbs_math_tools.h"

#include "app_dimmer_paint_protocol.h"
/***********************************************************
*************************micro define***********************
***********************************************************/
#define USHORT_STR_LEN                      4

#define PAINT_DP_NUM_MAX                    3

#define MIXED_WHITE_COLOR_DP_MAX_LEN          12
#define MIXED_WHITE_COLOR_DP_VERSION          0

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef UCHAR_T  DIMMING_RT_MODE_PROT_E;
#define DIMMING_RT_MODE_PROT_JUMP        0
#define DIMMING_RT_MODE_PROT_SHADE       1

#pragma pack(1)

typedef struct {
    CHAR_T s_hue[USHORT_STR_LEN];
    CHAR_T s_sat[USHORT_STR_LEN];
    CHAR_T s_val[USHORT_STR_LEN];
}PAINT_COLOR_PROT_T;

typedef struct {
    CHAR_T mode;
    CHAR_T s_hue[USHORT_STR_LEN];
    CHAR_T s_sat[USHORT_STR_LEN];
    CHAR_T s_val[USHORT_STR_LEN];
    CHAR_T s_bright[USHORT_STR_LEN];
    CHAR_T s_temper[USHORT_STR_LEN];
}DIMMING_PROT_T;

typedef struct {
    UCHAR_T     version;
    UCHAR_T     flag;
    UCHAR_T     h_h;
    UCHAR_T     h_l;
    UCHAR_T     s_h;
    UCHAR_T     s_l;
    UCHAR_T     v_h;
    UCHAR_T     v_l;
    UCHAR_T     b_h;
    UCHAR_T     b_l;
    UCHAR_T     t_h;
    UCHAR_T     t_l;
}DIMMING_MIXED_PORT_T;//混白彩光dp结构

#pragma pack()
/***********************************************************
***********************variable define**********************
***********************************************************/

/***********************************************************
***********************function define**********************
***********************************************************/
STATIC VOID_T __app_analysis_dimming_paint_prot(IN DIMMING_PROT_T *p_prot, DIMMER_PAINT_CFG_T *p_cfg)
{
    UINT_T tmp_hex = 0;
    DIMMING_RT_MODE_PROT_E mode = DIMMING_RT_MODE_PROT_JUMP;

    mode = tbs_math_ascii_to_hex(p_prot->mode);

    p_cfg->shade_time_ms = (DIMMING_RT_MODE_PROT_JUMP == mode) ? 0 : DIMMING_RT_GRADUAL_TIME_MS;

    tbs_math_str_to_hex(p_prot->s_hue, USHORT_STR_LEN, &tmp_hex);
    p_cfg->paint.hsv.hue = (USHORT_T)tmp_hex;

    tbs_math_str_to_hex(p_prot->s_sat, USHORT_STR_LEN, &tmp_hex);
    p_cfg->paint.hsv.sat = (USHORT_T)tmp_hex;
    
    tbs_math_str_to_hex(p_prot->s_val, USHORT_STR_LEN, &tmp_hex);
    p_cfg->paint.hsv.val = (USHORT_T)tmp_hex;

    tbs_math_str_to_hex(p_prot->s_bright, USHORT_STR_LEN, &tmp_hex);
    p_cfg->paint.bt.bright = (USHORT_T)tmp_hex;
    
    tbs_math_str_to_hex(p_prot->s_temper, USHORT_STR_LEN, &tmp_hex);
    p_cfg->paint.bt.temper = (USHORT_T)tmp_hex;    

    if(p_cfg->paint.hsv.hue || p_cfg->paint.hsv.sat || p_cfg->paint.hsv.val) {
        p_cfg->paint.mode = LIGHT_PAINT_MODE_COLOR;
    }else {
        p_cfg->paint.mode = LIGHT_PAINT_MODE_WHITE;
    }

    return;
}

/**
 * @berief: 解析彩光DP数据
 * 
 * @param[in] :     p_dp_str        string型dp数据
 * @param[out] :    p_hsv           彩光值
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_analysis_paint_color_dp(IN CHAR_T *p_dp_str, OUT COLOR_HSV_T *p_hsv)
{
    PAINT_COLOR_PROT_T *p_prot = NULL;
    UINT_T tmp_hex = 0;

    if (NULL == p_dp_str || NULL == p_hsv) {
        return OPRT_INVALID_PARM;
    }

    if(strlen(p_dp_str) < SIZEOF(PAINT_COLOR_PROT_T)) {
        TAL_PR_ERR("dp len is err");
        return OPRT_INVALID_PARM;
    }

    p_prot = (PAINT_COLOR_PROT_T *)p_dp_str;

    tbs_math_str_to_hex(p_prot->s_hue, USHORT_STR_LEN, &tmp_hex);
    p_hsv->hue = (USHORT_T)tmp_hex;

    tbs_math_str_to_hex(p_prot->s_sat, USHORT_STR_LEN, &tmp_hex);
    p_hsv->sat = (USHORT_T)tmp_hex;
    
    tbs_math_str_to_hex(p_prot->s_val, USHORT_STR_LEN, &tmp_hex);
    p_hsv->val = (USHORT_T)tmp_hex;

    return OPRT_OK;
}

/**
 * @berief:       解析调光调色格式的dp
 * 
 * @param[in] :     p_dp_str        string型dp数据
 * @param[out] :    p_cfg           控制参数
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_analysis_dimming_dp(IN CHAR_T *p_dp_str, DIMMER_PAINT_CFG_T *p_cfg)
{
    DIMMING_PROT_T *p_prot = NULL;

    if (NULL == p_dp_str || NULL == p_cfg) {
        return OPRT_INVALID_PARM;
    }

    if(strlen(p_dp_str) < SIZEOF(DIMMING_PROT_T)) {
        TAL_PR_ERR("dp len is err");
        return OPRT_INVALID_PARM;
    }

    p_prot = (DIMMING_PROT_T *)p_dp_str;

    __app_analysis_dimming_paint_prot(p_prot, p_cfg);

    return OPRT_OK;  
}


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
OPERATE_RET app_dimmer_analysis_mixed_dimming_dp(UCHAR_T *dp_data, UINT_T dp_len, DIMMER_MIXED_CFG_T *p_cfg)
{
    DIMMING_MIXED_PORT_T *p_port = (DIMMING_MIXED_PORT_T *)dp_data;

    if ((NULL == dp_data) || (NULL == p_cfg) || (dp_len == 0) || (dp_len > MIXED_WHITE_COLOR_DP_MAX_LEN)) {
        return OPRT_INVALID_PARM;
    }

    if(MIXED_WHITE_COLOR_DP_VERSION != p_port->version) {
        return OPRT_VERSION_FMT_ERR;
    }

    p_cfg->bit.white_on = tbs_math_get_bit_valid(p_port->flag, 0);
    p_cfg->bit.color_on = tbs_math_get_bit_valid(p_port->flag, 1);
    p_cfg->bit.mixed_func_enable = tbs_math_get_bit_valid(p_port->flag, 2);
    p_cfg->hsvbt.hue = (USHORT_T)(p_port->h_h << 8) & 0xFF00;
    p_cfg->hsvbt.hue |= p_port->h_l;
    p_cfg->hsvbt.sat = (USHORT_T)(p_port->s_h << 8) & 0xFF00;
    p_cfg->hsvbt.sat |= p_port->s_l;
    p_cfg->hsvbt.val = (USHORT_T)(p_port->v_h << 8) & 0xFF00;
    p_cfg->hsvbt.val |= p_port->v_l;
    p_cfg->hsvbt.bright = (USHORT_T)(p_port->b_h << 8) & 0xFF00;
    p_cfg->hsvbt.bright |= p_port->b_l;
    p_cfg->hsvbt.temper = (USHORT_T)(p_port->t_h << 8) & 0xFF00;
    p_cfg->hsvbt.temper |= p_port->t_l;

    return OPRT_OK;
}


/**
 * @brief     上报混白彩光数据
 *
 * @param[in]:  p_cfg         混光控制参数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimming_mixed_upload(DIMMER_MIXED_CFG_T *p_cfg)
{
    OPERATE_RET rt= OPRT_OK;
    DIMMING_MIXED_PORT_T *p_data = NULL;
    DIMMING_MIXED_PORT_T mixed_data;

    if(NULL == p_cfg){
        return OPRT_INVALID_PARM;
    }

    memset(&mixed_data, 0, SIZEOF(DIMMING_MIXED_PORT_T));

    p_data = &mixed_data;

    p_data->version = MIXED_WHITE_COLOR_DP_VERSION;
    p_data->flag |= p_cfg->bit.white_on & 0x01;
    p_data->flag |= (p_cfg->bit.color_on & 0x01) << 1;
    p_data->flag |= (p_cfg->bit.mixed_func_enable & 0x01) << 2;
    p_data->h_h = p_cfg->hsvbt.hue >> 8;
    p_data->h_l = p_cfg->hsvbt.hue & 0xFF;
    p_data->s_h = p_cfg->hsvbt.sat >> 8;
    p_data->s_l = p_cfg->hsvbt.sat & 0xFF;
    p_data->v_h = p_cfg->hsvbt.val >> 8;
    p_data->v_l = p_cfg->hsvbt.val & 0xFF;
    p_data->b_h = p_cfg->hsvbt.bright >> 8;
    p_data->b_l = p_cfg->hsvbt.bright & 0xFF;
    p_data->t_h = p_cfg->hsvbt.temper >> 8;
    p_data->t_l = p_cfg->hsvbt.temper & 0xFF;

    rt = dev_report_dp_raw_async(NULL, DIMMER_MIXED_WHITE_COLOR_DP, (BYTE_T *)&mixed_data, MIXED_WHITE_COLOR_DP_MAX_LEN, 5);

    return rt;
}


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

OPERATE_RET app_dimmer_paint_upload(IN COLOR_HSV_T *p_hsv, USHORT_T bright, USHORT_T temper)
{
    OPERATE_RET op_ret= OPRT_OK;
    TY_OBJ_DP_S *p_dp_buf = NULL, *p_dp = NULL;
    UINT_T len = 0, dp_str_len = 0, upload_dp_num = 0;
    CHAR_T *p_dp_str = NULL;

    len = SIZEOF(TY_OBJ_DP_S)*PAINT_DP_NUM_MAX;
    p_dp_buf = (TY_OBJ_DP_S *)tal_malloc(len);
    if(NULL == p_dp_buf) {
        return OPRT_MALLOC_FAILED;
    }
    memset((UCHAR_T *)p_dp_buf, 0x00, len);

#if defined(ENABLE_DIMMING_PAINT_COLOR_CONTROL) && (ENABLE_DIMMING_PAINT_COLOR_CONTROL)
    if(p_hsv) {
        if(NULL != tuya_iot_get_dp_prop_value(NULL, DIMMER_PAINT_COLOR_DP)){
            dp_str_len = SIZEOF(PAINT_COLOR_PROT_T)+1;
            p_dp_str = (CHAR_T *)tal_malloc(dp_str_len);
            if(NULL == p_dp_str) {
                tal_free(p_dp_buf), p_dp_buf = NULL;
                return OPRT_MALLOC_FAILED;
            }
            memset(p_dp_str, 0x00, dp_str_len);

            p_dp = &p_dp_buf[upload_dp_num];
            p_dp->dpid = DIMMER_PAINT_COLOR_DP;
            p_dp->type = PROP_STR;
            p_dp->value.dp_str = p_dp_str;
            snprintf(p_dp->value.dp_str, dp_str_len, "%04hx%04hx%04hx", p_hsv->hue, p_hsv->sat, p_hsv->val);

            upload_dp_num++;
        }
    }
#endif

#if defined(ENABLE_DIMMING_PAINT_WHITE_CONTROL) && (ENABLE_DIMMING_PAINT_WHITE_CONTROL)
    if(bright != APP_DIMMER_COLOR_VAL_MASK) {
        if(NULL != tuya_iot_get_dp_prop_value(NULL, DIMMER_PAINT_BRIGHT_DP)){
            p_dp = &p_dp_buf[upload_dp_num];

            p_dp->dpid = DIMMER_PAINT_BRIGHT_DP;
            p_dp->type = PROP_VALUE;
            p_dp->value.dp_value = bright;

            upload_dp_num++;
        }
    }


    if(temper != APP_DIMMER_COLOR_VAL_MASK) {
        if(NULL != tuya_iot_get_dp_prop_value(NULL, DIMMER_PAINT_TEMPER_DP)){
            p_dp = &p_dp_buf[upload_dp_num];

            p_dp->dpid = DIMMER_PAINT_TEMPER_DP;
            p_dp->type = PROP_VALUE;
            p_dp->value.dp_value = temper;

            upload_dp_num++;
        }
    }
#endif

    op_ret = dev_report_dp_json_async(NULL, p_dp_buf, upload_dp_num);

    tal_free(p_dp_buf), p_dp_buf = NULL; 
    if(p_dp_str) {
        tal_free(p_dp_str), p_dp_str = NULL;
    }

    return op_ret;
}

#endif