/**
 * @file app_light_tm_rhythm.c
 * @version 0.1
 * @date 2022-09-29
 */

#include "ty_sys.h"
#include "tuya_app_config.h"

#if defined(ENABLE_LIGHT_TM_RHYTHM) && (ENABLE_LIGHT_TM_RHYTHM) 
#include "tdu_light_types.h"

#include "tbs_light_color_converter.h"

#include "tbl_light_rhythm.h"
#include "tbl_light_storage.h"

#include "app_light_tm_rhythm.h"
/***********************************************************
************************macro define************************
***********************************************************/
#define LIG_RHYTHM_DP_PROT_VERSION                0x00

/***********************************************************
***********************typedef define***********************
***********************************************************/
#pragma pack(1)
typedef struct {
    UCHAR_T         valid;
    UCHAR_T         hour;
    UCHAR_T         minute;
    UCHAR_T         dec_hue_h;
    UCHAR_T         dec_hue_l;
    UCHAR_T         per_sat;
    UCHAR_T         per_val;
    UCHAR_T         per_bright;
    UCHAR_T         per_temper;
}RHYTHM_POINT_PROT_T;

typedef struct {
    UCHAR_T             version;
    UCHAR_T             enable;
    UCHAR_T             mode;
    UCHAR_T             week;
    UCHAR_T             point_cnt;
    RHYTHM_POINT_PROT_T point_arr[0];
}TM_RHYTHM_PROT_T;

typedef struct {
    TM_RHYTHM_PROT_T dp_prot;
}TM_RHYTHM_SAVE_T;

#pragma pack()

typedef struct {
    BOOL_T                 is_timming;
    TBL_RHYTHM_HANDLE      rhythm_hdl;
    LIG_TM_RHYTHM_CFG_T    cfg;
    TM_RHYTHM_INFORM_CB    inform_cb;
}TM_RHYTHM_INFO_T;

/***********************************************************
***********************variable define**********************
***********************************************************/
STATIC TM_RHYTHM_INFO_T sg_rhythm_info;

/***********************************************************
***********************function define**********************
***********************************************************/
STATIC UCHAR_T __app_rhythm_dp_compose(LIG_TM_RHYTHM_CFG_T *p_cfg, IN UCHAR_T **p_dp)
{
    UCHAR_T i = 0, len = 0;
    TM_RHYTHM_PROT_T  *p_prot = NULL;
    LIG_RHYTHM_POINT_CFG_T *p_point = NULL;

    if(NULL == p_cfg || NULL == p_dp) {
        return 0;
    }

    len = SIZEOF(TM_RHYTHM_PROT_T) + SIZEOF(RHYTHM_POINT_PROT_T)*p_cfg->point_cnt;
    p_prot = (TM_RHYTHM_PROT_T *)tal_malloc(len);
    if (NULL == p_prot) {
        return 0;
    }
    memset((UCHAR_T *)p_prot, 0, len);

    p_prot->version   = LIG_RHYTHM_DP_PROT_VERSION;
    p_prot->enable    = p_cfg->enable;
    p_prot->mode      = p_cfg->shade_time_min;
    p_prot->week      = p_cfg->wday.week;
    p_prot->point_cnt = p_cfg->point_cnt;

    for (i = 0; i < p_cfg->point_cnt; i++) {
        p_point = &p_cfg->point_arr[i];

        p_prot->point_arr[i].valid  = p_point->valid;
        p_prot->point_arr[i].hour   = p_point->time_min/60;
        p_prot->point_arr[i].minute = p_point->time_min%60;

        p_prot->point_arr[i].dec_hue_h = p_point->hsvbt.hue / 100;
        p_prot->point_arr[i].dec_hue_l = p_point->hsvbt.hue % 100;

        p_prot->point_arr[i].per_sat    = 100 * p_point->hsvbt.sat / LIGHT_COLOR_RESOLUTION;
        p_prot->point_arr[i].per_val    = 100 * p_point->hsvbt.val / LIGHT_COLOR_RESOLUTION;
        p_prot->point_arr[i].per_bright = 100 * p_point->hsvbt.bright / LIGHT_COLOR_RESOLUTION;
        p_prot->point_arr[i].per_temper = 100 * p_point->hsvbt.temper / LIGHT_COLOR_RESOLUTION;
    }

    *p_dp = (UCHAR_T *)p_prot;

    return len;
}

STATIC VOID_T __app_rhythm_upload_dp(LIG_TM_RHYTHM_CFG_T *p_cfg)
{
    OPERATE_RET rt = OPRT_OK;
    UCHAR_T *p_dp = NULL;
    UCHAR_T dp_len = 0;

    dp_len = __app_rhythm_dp_compose(p_cfg, &p_dp);
    if(0 == dp_len) {
        return;
    }

    TUYA_CALL_ERR_LOG(dev_report_dp_raw_async(NULL, LIGHT_TM_RHYTHM_DP, (UCHAR_T *)p_dp, dp_len, 5));

    tal_free(p_dp), p_dp = NULL;

    return;
}

STATIC OPERATE_RET __app_rhythm_timer_config(LIG_TM_RHYTHM_CFG_T *p_cfg)
{
    OPERATE_RET rt = OPRT_OK;
    TBL_RHYTHM_CFG_T tbl_rhythm_cfg;
    TBL_RHYTHM_POINT_T tbl_point_cfg;

    TY_APP_PARAM_CHECK(p_cfg != NULL);
    TY_APP_PARAM_CHECK(p_cfg->point_cnt <= LIG_TM_RHYTHM_POINT_NUM_MAX);

    memset(&tbl_rhythm_cfg, 0x00, SIZEOF(TBL_RHYTHM_CFG_T));
    memset(&tbl_point_cfg,  0x00, SIZEOF(TBL_RHYTHM_POINT_T));

    sg_rhythm_info.is_timming = FALSE;
    memset(&sg_rhythm_info.cfg, 0x00, SIZEOF(LIG_TM_RHYTHM_CFG_T));

    TUYA_CALL_ERR_LOG(tbl_light_rhythm_stop(sg_rhythm_info.rhythm_hdl)); 

    tbl_rhythm_cfg.shade_time_min = p_cfg->shade_time_min;
    tbl_rhythm_cfg.wday           = p_cfg->wday;
    tbl_rhythm_cfg.only_once      = p_cfg->only_once;       //单次执行标志
    tbl_rhythm_cfg.point_cnt      = p_cfg->point_cnt;
    TUYA_CALL_ERR_LOG(tbl_light_rhythm_cfg(sg_rhythm_info.rhythm_hdl, &tbl_rhythm_cfg));

    for(UINT_T i = 0; i < p_cfg->point_cnt; i++) {
        tbl_point_cfg.valid    = p_cfg->point_arr[i].valid;
        tbl_point_cfg.time_min = p_cfg->point_arr[i].time_min;
        tbl_point_cfg.bright   = p_cfg->point_arr[i].hsvbt.bright;
        tbl_point_cfg.temper   = p_cfg->point_arr[i].hsvbt.temper;

        TUYA_CALL_ERR_LOG(tbl_light_rhythm_cfg_point_time(sg_rhythm_info.rhythm_hdl, i, &tbl_point_cfg));
    }

    if(p_cfg->enable) {
        TUYA_CALL_ERR_LOG(tbl_light_rhythm_start(sg_rhythm_info.rhythm_hdl));  
    }

    memcpy((UCHAR_T *)&sg_rhythm_info.cfg, (UCHAR_T *)p_cfg, SIZEOF(LIG_TM_RHYTHM_CFG_T));

    return OPRT_OK;
}

STATIC VOID __app_light_tm_rhythm_save_cb(CHAR_T *p_key, VOID_T *args)
{
    OPERATE_RET rt = OPRT_OK;
    UCHAR_T *p_dp = NULL;
    UINT_T dp_len = 0;

    dp_len = __app_rhythm_dp_compose(&sg_rhythm_info.cfg, &p_dp);
    if(0 == dp_len) {
        TAL_PR_ERR("dp compose failed");
        return;
    }

    TUYA_CALL_ERR_LOG(tbl_light_write_data(LIG_KEY_TM_RHYTHM, (UCHAR_T *)p_dp, dp_len));

    tal_free(p_dp), p_dp = NULL;

    return;
}

STATIC OPERATE_RET __app_light_tm_rhythm_memory_init(TM_RHYTHM_INFO_T *p_info)
{
    OPERATE_RET rt = OPRT_OK;
    UCHAR_T *p_dp = NULL;
    UINT_T len = 0, read_len = 0;
    LIG_TM_RHYTHM_CFG_T *p_cfg = NULL;

    TUYA_CALL_ERR_RETURN(tbl_light_create_write_timer(LIG_KEY_TM_RHYTHM, __app_light_tm_rhythm_save_cb, NULL));

    len = SIZEOF(TM_RHYTHM_PROT_T) + SIZEOF(RHYTHM_POINT_PROT_T)*LIG_TM_RHYTHM_POINT_NUM_MAX;
    p_dp = (UCHAR_T *)tal_malloc(len);
    if(NULL == p_dp) {
        return OPRT_MALLOC_FAILED;
    }
    memset((UCHAR_T *)p_dp, 0x00, len);

    read_len = tbl_light_read_data(LIG_KEY_TM_RHYTHM, (UCHAR_T *)p_dp, len);
    if(0 == read_len) {
        tal_free(p_dp), p_dp = NULL;
        return OPRT_OK;
    }

    rt = app_light_tm_rhythm_dp_analysis(p_dp, read_len, &p_cfg);
    tal_free(p_dp), p_dp = NULL;
    if(rt != OPRT_OK) {
        return rt;
    }

    TUYA_CALL_ERR_LOG(__app_rhythm_timer_config(p_cfg));
    tal_free(p_cfg), p_cfg = NULL;

    return OPRT_OK;
}

STATIC VOID_T __app_rhythm_in_time_cb(USHORT_T curr_bright, USHORT_T curr_temper, BOOL_T is_upload)
{
    LIG_TM_RHYTHM_STATE_E time_state = 0;
    TM_RHYTHM_INFORM_T inform;

    memset((UCHAR_T *)&inform, 0x00, SIZEOF(TM_RHYTHM_INFORM_T));

    time_state = (TRUE == sg_rhythm_info.is_timming) ? TM_RHYTHM_STATE_RUNNING : TM_RHYTHM_STATE_START;

    if(sg_rhythm_info.inform_cb) {
        if(curr_bright < RHYTHM_BRIGHT_MIN_VAL) {
            inform.switch_state = FALSE;
            inform.bright       = RHYTHM_BRIGHT_MIN_VAL;
        }else {
            inform.switch_state = TRUE;
            inform.bright       = curr_bright;
        }
        inform.temper = curr_temper;
        inform.is_upload = is_upload;

        if(inform.bright > RHYTHM_BRIGHT_MAX_VAL) {
            TAL_PR_ERR("bright value err %d", inform.bright);
            inform.bright = RHYTHM_BRIGHT_MAX_VAL;
        }

        if(inform.temper > RHYTHM_TEMPER_MAX_VAL) {
            TAL_PR_ERR("temper value err %d", inform.temper);
            inform.temper = RHYTHM_TEMPER_MAX_VAL;
        }

        TAL_PR_DEBUG("rhythm in time time_state:%d switch:%d bright:%d temper:%d", time_state,\
                                                                                   inform.switch_state,\
                                                                                   inform.bright, \
                                                                                   inform.temper);

        sg_rhythm_info.inform_cb(&inform, time_state);
    }

    sg_rhythm_info.is_timming = TRUE;

    return;
}

/**
 * @brief           照明生物节律定时初始化
 *
 * @param[in] :  inform_cb    时间到达时的回调通知
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_rhythm_init(TM_RHYTHM_INFORM_CB inform_cb)
{
    OPERATE_RET rt = OPRT_OK;

    TY_APP_PARAM_CHECK(inform_cb != NULL);

    TUYA_CALL_ERR_RETURN(tbl_light_rhythm_creat(LIG_TM_RHYTHM_POINT_NUM_MAX, __app_rhythm_in_time_cb, &sg_rhythm_info.rhythm_hdl));

    TUYA_CALL_ERR_RETURN(__app_light_tm_rhythm_memory_init(&sg_rhythm_info));

    sg_rhythm_info.inform_cb = inform_cb;

    TAL_PR_INFO("rhythm timer init ok!");

    return OPRT_OK;
}

/**
 * @brief        设置照明生物节律定时
 *
 * @param[in] : p_cfg    设置参数
 *
 * @return none
 */
VOID_T app_light_set_rhythm_timer(LIG_TM_RHYTHM_CFG_T *p_cfg)
{
    OPERATE_RET rt = OPRT_OK;

    rt = __app_rhythm_timer_config(p_cfg);
    if(OPRT_OK != rt) {
        TAL_PR_ERR("rhythm config and start error");
        return ;
    }

    tbl_light_start_write_timer(LIG_KEY_TM_RHYTHM);

    app_light_tm_rhythm_syn();

    return;
}

/**
 * @brief        第一次启动单次生物节律定时
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_light_rhythm_single_run(VOID_T)
{
    if(sg_rhythm_info.cfg.only_once) {
        sg_rhythm_info.cfg.enable = FALSE;
        tbl_light_start_write_timer(LIG_KEY_TM_RHYTHM);
        app_light_tm_rhythm_syn();
    }
}

/**
 * @brief  关闭生物节律定时
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_disable_rhythm_timer(VOID_T)
{
    if(FALSE == sg_rhythm_info.cfg.enable) {
        return;
    }

    //stop timer
    tbl_light_rhythm_stop(sg_rhythm_info.rhythm_hdl);

    // disable flag
    sg_rhythm_info.is_timming = FALSE;
    sg_rhythm_info.cfg.enable = FALSE;
    
    tbl_light_start_write_timer(LIG_KEY_TM_RHYTHM);

    app_light_tm_rhythm_syn();

    TAL_PR_NOTICE("close rhythm timer");

    return;
}

/**
 * @brief  停止今天的生物节律定时
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_stop_today_rhythm_timer(VOID_T)
{
    tbl_light_rhythm_stop_today_timer(sg_rhythm_info.rhythm_hdl);
    sg_rhythm_info.is_timming = FALSE;
    
    return;
}

/**
 * @brief   当前是否处于生物节律定时时间段内
 *
 * @param  none
 *
 * @return  TRUE:在    FALSE: 不在
 */
BOOL_T app_light_rhythm_is_in_time(VOID_T)
{
    return sg_rhythm_info.is_timming;
}

/**
 * @brief   同步生物节律定时
 *
 * @param   none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T app_light_tm_rhythm_syn(VOID_T)
{
    __app_rhythm_upload_dp(&sg_rhythm_info.cfg);

    return;
}

/**
 * @brief   清除生物节律定时
 *
 * @param   none
 *
 * @return none
 */
VOID_T app_light_tm_rhythm_reset_data(VOID_T)
{
    //stop timer
    tbl_light_rhythm_stop(sg_rhythm_info.rhythm_hdl);

    // disable flag
    sg_rhythm_info.is_timming = FALSE;
    memset((UCHAR_T *)&sg_rhythm_info.cfg, 0x00, SIZEOF(LIG_TM_RHYTHM_CFG_T));

    tbl_light_cancel_write_timer(LIG_KEY_TM_RHYTHM);
    tbl_light_erase_data(LIG_KEY_TM_RHYTHM);

    return;
}

/**
 * @brief    解析生物节律 DP 数据
 *
 * @param[in] : p_dp        data point DP 数据
 * @param[in] : dp_len      DP 数据长度
 * @param[out] : p_cfg      生物节律定时的配置参数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_rhythm_dp_analysis(IN UCHAR_T *p_dp, IN UINT_T dp_len, OUT LIG_TM_RHYTHM_CFG_T **p_rhythm_cfg)
{
    TM_RHYTHM_PROT_T *p_prot = NULL;
    LIG_TM_RHYTHM_CFG_T *p_cfg = NULL;
    UCHAR_T i = 0;

    TY_APP_PARAM_CHECK(p_dp != NULL);
    TY_APP_PARAM_CHECK(p_rhythm_cfg != NULL);

    p_prot = (TM_RHYTHM_PROT_T *)p_dp;

    if(dp_len < (SIZEOF(TM_RHYTHM_PROT_T) + SIZEOF(RHYTHM_POINT_PROT_T)*p_prot->point_cnt)) {
        TAL_PR_ERR("dp len:%d not enough", dp_len);
        return OPRT_INVALID_PARM;
    }

    if(p_prot->point_cnt > LIG_TM_RHYTHM_POINT_NUM_MAX) {
        TAL_PR_ERR("point cnt:%d is over max:%d", p_prot->point_cnt, LIG_TM_RHYTHM_POINT_NUM_MAX);
        return OPRT_INVALID_PARM;
    }

    p_cfg = (LIG_TM_RHYTHM_CFG_T *)tal_malloc(SIZEOF(LIG_TM_RHYTHM_CFG_T));
    if(NULL == p_cfg) {
        return OPRT_MALLOC_FAILED;
    }
    memset((UCHAR_T *)p_cfg, 0x00, SIZEOF(LIG_TM_RHYTHM_CFG_T));

    p_cfg->enable         = p_prot->enable;
    p_cfg->shade_time_min = p_prot->mode;
    p_cfg->wday.week      = p_prot->week;
    p_cfg->only_once      = FALSE;
    p_cfg->point_cnt      = p_prot->point_cnt;

    if(TRUE == p_cfg->enable) {
        if((p_prot->week & 0x7F) == 0) {
            p_cfg->only_once = TRUE;
        }
    }

    for(i = 0; i<p_prot->point_cnt; i++) {
        p_cfg->point_arr[i].valid    = p_prot->point_arr[i].valid;
        p_cfg->point_arr[i].time_min = p_prot->point_arr[i].hour*60 + p_prot->point_arr[i].minute;

        p_cfg->point_arr[i].hsvbt.hue = p_prot->point_arr[i].dec_hue_h*100 + p_prot->point_arr[i].dec_hue_l;

        p_cfg->point_arr[i].hsvbt.sat = LIG_PERCENT_TO_INT(p_prot->point_arr[i].per_sat, LIGHT_COLOR_RESOLUTION);
        p_cfg->point_arr[i].hsvbt.val = LIG_PERCENT_TO_INT(p_prot->point_arr[i].per_val, LIGHT_COLOR_RESOLUTION);

        p_cfg->point_arr[i].hsvbt.bright = LIG_PERCENT_TO_INT(p_prot->point_arr[i].per_bright, LIGHT_COLOR_RESOLUTION);
        p_cfg->point_arr[i].hsvbt.temper = LIG_PERCENT_TO_INT(p_prot->point_arr[i].per_temper, LIGHT_COLOR_RESOLUTION);
    }

    *p_rhythm_cfg = p_cfg;

    return OPRT_OK;
}

#endif