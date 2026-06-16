/**
 * @file app_light_tm_sleep_protocol.c
 * @version 0.1
 * @date 2022-09-27
 */
#include "ty_sys.h"
#include "tuya_app_config.h"

#if defined(ENABLE_LIGHT_TM_SLEEP) && (ENABLE_LIGHT_TM_SLEEP)
#include "tdu_light_types.h"

#include "app_light_tm_sleep.h"

/***********************************************************
************************macro define************************
***********************************************************/
#define LIG_SLEEP_DP_PROT_VERSION_0               0x00
#define PROT_ONE_STEP_MINUTE                      5u

/***********************************************************
***********************typedef define***********************
***********************************************************/
#pragma pack(1)
typedef struct {
    UCHAR_T               dec_hue_h;
    UCHAR_T               dec_hue_l;
    UCHAR_T               per_sat;
    UCHAR_T               per_val;
    UCHAR_T               per_bright;
    UCHAR_T               per_temper;
}HSVBT_PROT_T;

typedef struct {
    UCHAR_T               enable;
    UCHAR_T               week;
    UCHAR_T               step_time;
    UCHAR_T               start_hour;
    UCHAR_T               start_min;
    HSVBT_PROT_T          color;
}SLEEP_POINT_PROT_V0_T;

typedef struct {
    UCHAR_T               version;
    UCHAR_T               point_cnt;
    SLEEP_POINT_PROT_V0_T point_arr[0];
}TM_SLEEP_PROT_V0_T;

#pragma pack()
/***********************************************************
***********************variable define**********************
***********************************************************/


/***********************************************************
***********************function define**********************
***********************************************************/
STATIC VOID_T __app_dp_analysis_paint_prot_hsvbt(IN HSVBT_PROT_T *p_hsvbt_prot, OUT LIGHT_PAINT_T *p_paint)
{
    p_paint->hsv.hue   = p_hsvbt_prot->dec_hue_h*100 + p_hsvbt_prot->dec_hue_l;
    p_paint->hsv.sat   = LIG_PERCENT_TO_INT(p_hsvbt_prot->per_sat, LIGHT_COLOR_RESOLUTION);
    p_paint->hsv.val   = LIG_PERCENT_TO_INT(p_hsvbt_prot->per_val, LIGHT_COLOR_RESOLUTION);
    p_paint->bt.bright = LIG_PERCENT_TO_INT(p_hsvbt_prot->per_bright, LIGHT_COLOR_RESOLUTION);
    p_paint->bt.temper = LIG_PERCENT_TO_INT(p_hsvbt_prot->per_temper, LIGHT_COLOR_RESOLUTION);

    if(p_paint->hsv.val) {
        p_paint->mode = LIGHT_PAINT_MODE_COLOR;
    }else {
        p_paint->mode = LIGHT_PAINT_MODE_WHITE;
    }

    return;
}

STATIC VOID_T __app_dp_compose_paint_prot_hsvbt(IN LIGHT_PAINT_T *p_paint, OUT HSVBT_PROT_T *p_hsvbt_prot)
{
    p_hsvbt_prot->dec_hue_h  = p_paint->hsv.hue/100;
    p_hsvbt_prot->dec_hue_l  = p_paint->hsv.hue%100;
    p_hsvbt_prot->per_sat    = p_paint->hsv.sat*100/LIGHT_COLOR_RESOLUTION;
    p_hsvbt_prot->per_val    = p_paint->hsv.val*100/LIGHT_COLOR_RESOLUTION;
    p_hsvbt_prot->per_bright = p_paint->bt.bright*100/LIGHT_COLOR_RESOLUTION;
    p_hsvbt_prot->per_temper = p_paint->bt.temper*100/LIGHT_COLOR_RESOLUTION;

    return;
}

STATIC OPERATE_RET __app_sleep_dp_analysis_v0(TM_SLEEP_PROT_V0_T *p_prot, IN UINT_T prot_len, OUT LIG_TM_SLEEP_CFG_T *p_sleep_cfg)
{
    UCHAR_T i = 0;

    TY_APP_PARAM_CHECK(p_prot != NULL && p_sleep_cfg != NULL);
    TY_APP_PARAM_CHECK(p_prot->point_cnt <= LIG_TM_SLEEP_POINT_NUM_MAX);

    if(prot_len < (SIZEOF(TM_SLEEP_PROT_V0_T) + SIZEOF(SLEEP_POINT_PROT_V0_T) * p_prot->point_cnt)) {
        return OPRT_INVALID_PARM;
    }

    p_sleep_cfg->point_cnt = p_prot->point_cnt;

    for (i = 0; i < p_prot->point_cnt; i++) {
        p_sleep_cfg->point_arr[i].cfg_bit.en = p_prot->point_arr[i].enable;

        p_sleep_cfg->point_arr[i].week         = p_prot->point_arr[i].week; 
        p_sleep_cfg->point_arr[i].start_time   = p_prot->point_arr[i].start_hour*60 + p_prot->point_arr[i].start_min;
        p_sleep_cfg->point_arr[i].gradual_time = p_prot->point_arr[i].step_time * PROT_ONE_STEP_MINUTE;

        __app_dp_analysis_paint_prot_hsvbt(&p_prot->point_arr[i].color, &p_sleep_cfg->point_arr[i].paint);
    }

    return OPRT_OK;
}

/**
 * @brief        入睡数据解析S
 *
 * @param[in] : p_dp            data point DP 数据
 * @param[in] : dp_len          DP 数据长度
 * @param[out] : p_cycle_cfg    入睡定时的配置参数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_sleep_dp_analysis(IN UCHAR_T *p_dp, IN UINT_T dp_len, OUT LIG_TM_SLEEP_CFG_T **p_sleep_cfg)
{
    OPERATE_RET rt = OPRT_OK;
    LIG_TM_SLEEP_CFG_T *p_cfg = NULL;

    TY_APP_PARAM_CHECK(p_dp != NULL && p_sleep_cfg != NULL);

    p_cfg = (LIG_TM_SLEEP_CFG_T *)tal_malloc(SIZEOF(LIG_TM_SLEEP_CFG_T));
    if(NULL == p_cfg) {
        return OPRT_MALLOC_FAILED;
    }
    memset((UCHAR_T *)p_cfg, 0x00, SIZEOF(LIG_TM_SLEEP_CFG_T));

    rt = __app_sleep_dp_analysis_v0((TM_SLEEP_PROT_V0_T *)p_dp, dp_len, p_cfg);
    if(rt != OPRT_OK) {
        tal_free(p_cfg), p_cfg = NULL;
        return rt;
    }

    *p_sleep_cfg = p_cfg;

    return OPRT_OK;
}

/**
 * @brief        入睡数据反解析为dp数据
 *
 * @param[in] : p_cfg            入睡定时的配置参数
 * @param[out] : p_dp            data point DP 数据
 * @param[out] : p_dp_len        DP 数据长度
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_sleep_dp_compose(IN LIG_TM_SLEEP_CFG_T *p_cfg, OUT UCHAR_T **p_dp, OUT UINT_T *p_dp_len)
{
    USHORT_T i = 0, prot_len = 0;
    TM_SLEEP_PROT_V0_T *p_prot = NULL;

    TY_APP_PARAM_CHECK(p_dp != NULL && p_cfg != NULL && p_dp_len != NULL);   

    prot_len = SIZEOF(TM_SLEEP_PROT_V0_T) + SIZEOF(SLEEP_POINT_PROT_V0_T)*p_cfg->point_cnt;

    p_prot = (TM_SLEEP_PROT_V0_T *)tal_malloc(prot_len);
    if(NULL == p_prot) {
        return OPRT_MALLOC_FAILED;
    }
    memset((UCHAR_T *)p_prot, 0x00, prot_len);

    p_prot->version = LIG_SLEEP_DP_PROT_VERSION_0;
    p_prot->point_cnt = p_cfg->point_cnt;

    for(i = 0; i<p_cfg->point_cnt; i++) {
        p_prot->point_arr[i].enable     = p_cfg->point_arr[i].cfg_bit.en;
        p_prot->point_arr[i].week       = p_cfg->point_arr[i].week;
        p_prot->point_arr[i].start_hour = p_cfg->point_arr[i].start_time/60;
        p_prot->point_arr[i].start_min  = p_cfg->point_arr[i].start_time%60;
        p_prot->point_arr[i].step_time  = p_cfg->point_arr[i].gradual_time/PROT_ONE_STEP_MINUTE;

        __app_dp_compose_paint_prot_hsvbt(&p_cfg->point_arr[i].paint, &p_prot->point_arr[i].color);
    } 

    *p_dp = (UCHAR_T *)p_prot;
    *p_dp_len = prot_len;

    return OPRT_OK;
}

#endif