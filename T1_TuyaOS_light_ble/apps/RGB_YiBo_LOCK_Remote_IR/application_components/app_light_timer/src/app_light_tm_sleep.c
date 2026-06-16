/**
 * @file app_alarm_clock_sleep.c
 * @brief app_alarm_clock_sleep module is used to
 * @version 0.1
 * @date 2022-09-27
 */
#include "ty_sys.h"
#include "tuya_app_config.h"

#if defined(ENABLE_LIGHT_TM_SLEEP) && (ENABLE_LIGHT_TM_SLEEP)
#include "tdu_light_types.h"

#include "tbl_light_storage.h"

#include "app_light_tm_sleep.h"
/***********************************************************
************************macro define************************
***********************************************************/
#define LIG_TM_SLEEP_BRIGHT_MIN                 10u
#define LIG_TM_SLEEP_SAVE_BUF_LEN_MAX           50u

#define SLEEP_GRADUAL_BASE_PERIOD_S             10u  

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef struct {
    UCHAR_T                  gradual_time;   // 渐变时长
    TIMER_ID                 timer_id;
    USHORT_T                 curr_bright;
    UINT_T                   remain_time_cnt;
    LIGHT_PAINT_T            src_paint; 
}SLEEP_TM_INFO_T;

/***********************************************************
***********************variable define**********************
***********************************************************/
STATIC BASIC_TM_HANDLE_T  sg_sleep_tm_hdl = NULL;
STATIC TM_SLEEP_INFORM_CB sg_sleep_inform_cb = NULL;
STATIC BASIC_TM_POINT_HANDLE_T sg_running_point_hdl = NULL;
STATIC BOOL_T sg_is_init =  FALSE;
STATIC BOOL_T sg_sleep_is_timing =  FALSE;

/***********************************************************
***********************function define**********************
***********************************************************/
STATIC VOID_T __app_get_cache_sleep_point_cfg(UCHAR_T point_id, OUT LIG_TM_SLEEP_POINT_CFG_T *p_point_cfg)
{
    OPERATE_RET rt = OPRT_OK;
    BASIC_TM_POINT_T tm_point;
    SLEEP_TM_INFO_T *p_sleep = NULL;  
    BASIC_TM_POINT_HANDLE_T point_hdl = NULL;

    if(NULL == p_point_cfg) {
        return;
    }

    memset((UCHAR_T *)&tm_point, 0x00, SIZEOF(BASIC_TM_POINT_T));

    TUYA_CALL_ERR_LOG(tfm_basic_timer_find_point_handle(sg_sleep_tm_hdl, point_id, &point_hdl));
    TUYA_CALL_ERR_LOG(tfm_basic_timer_get_point_cfg(sg_sleep_tm_hdl, point_hdl, &tm_point));
    p_sleep = (SLEEP_TM_INFO_T *)tfm_basic_timer_get_point_args(sg_sleep_tm_hdl, point_hdl);
    if(NULL == p_sleep) {
        return;
    }

    p_point_cfg->cfg_bit.en      = tm_point.cfg_bit.en;
    p_point_cfg->cfg_bit.obj_idx = tm_point.cfg_bit.obj_idx;

    p_point_cfg->week       = tm_point.week;
    p_point_cfg->start_time = tm_point.start_time/60;

    p_point_cfg->gradual_time  = p_sleep->gradual_time;
    memcpy(&p_point_cfg->paint, &p_sleep->src_paint, SIZEOF(LIGHT_PAINT_T));

    return;
}

STATIC OPERATE_RET __app_light_tm_sleep_creat_cache_cfg(LIG_TM_SLEEP_CFG_T **p_cache_cfg)
{
    LIG_TM_SLEEP_CFG_T *p_cfg = NULL;
    UCHAR_T point_num = 0, i = 0;

    if(NULL == p_cache_cfg) {
        return OPRT_INVALID_PARM;
    }

    point_num = tfm_basic_timer_get_point_num(sg_sleep_tm_hdl);
    if(point_num > LIG_TM_SLEEP_POINT_NUM_MAX) {
        return OPRT_COM_ERROR;
    }

    p_cfg = (LIG_TM_SLEEP_CFG_T *)tal_malloc(SIZEOF(LIG_TM_SLEEP_CFG_T));
    if(NULL == p_cfg) {
        return OPRT_MALLOC_FAILED;
    }
    memset((UCHAR_T *)p_cfg, 0x00, SIZEOF(LIG_TM_SLEEP_CFG_T));

    p_cfg->point_cnt = point_num;

    for(i=0; i<point_num; i++){
        __app_get_cache_sleep_point_cfg(i, &p_cfg->point_arr[i]);
    }

    *p_cache_cfg = p_cfg;

    return OPRT_OK;
}

STATIC USHORT_T __app_sleep_get_current_paint_infor(USHORT_T last_val, UINT_T remain_time_cnt,\
                                                    IN LIGHT_PAINT_T *p_src_paint, OUT LIGHT_PAINT_T *p_dst_paint)
{
    USHORT_T step_val = 0, dst_val = 0;

    if(NULL == p_src_paint || NULL == p_dst_paint) {
        return last_val;
    }

    memcpy(p_dst_paint, p_src_paint, SIZEOF(LIGHT_PAINT_T));

    if(0 == remain_time_cnt || last_val < LIG_TM_SLEEP_BRIGHT_MIN) {
        dst_val = 0;
    }else {
        step_val = (last_val - LIG_TM_SLEEP_BRIGHT_MIN) / remain_time_cnt;
        dst_val  = (last_val >= step_val) ? (last_val - step_val) : 0;
        dst_val  = (dst_val < LIG_TM_SLEEP_BRIGHT_MIN) ? 0 : dst_val;
    }

    if(LIGHT_PAINT_MODE_WHITE == p_src_paint->mode) {
        p_dst_paint->bt.bright = dst_val;
    }else {
        p_dst_paint->hsv.val = dst_val;
    }

    return dst_val;
}

STATIC VOID __app_gradual_sleep_time_cb(IN TIMER_ID timerID, IN PVOID_T pTimerArg)
{
    TM_SLEEP_INFORM_T infor;
    SLEEP_TM_INFO_T *p_sleep = NULL;
    BASIC_TM_POINT_HANDLE_T *tm_point_hdl = NULL;
    LIG_TM_SLEEP_STATE_E tm_state  = LIG_TM_SLEEP_STATE_RUNNING;

    if(NULL == pTimerArg) {
        return;
    }

    tm_point_hdl = (BASIC_TM_POINT_HANDLE_T)pTimerArg;

    p_sleep = (SLEEP_TM_INFO_T *)tfm_basic_timer_get_point_args(sg_sleep_tm_hdl, tm_point_hdl);    
    if(NULL == p_sleep) {
        return;
    }

    p_sleep->curr_bright = __app_sleep_get_current_paint_infor(p_sleep->curr_bright, p_sleep->remain_time_cnt,\
                                                              &p_sleep->src_paint, &infor.paint); 
    
    if(0 == p_sleep->curr_bright) {
        infor.switch_state = FALSE;

        /*stop timwer*/
        p_sleep->remain_time_cnt = 0;
        tm_state = LIG_TM_SLEEP_STATE_END;
        sg_sleep_is_timing = FALSE;
        tal_sw_timer_stop(timerID);
        sg_running_point_hdl = NULL;
    }else {
        infor.switch_state = TRUE;

        /*continue timwer*/
        p_sleep->remain_time_cnt--; 
        tm_state = LIG_TM_SLEEP_STATE_RUNNING;
    }

    sg_sleep_inform_cb(&infor, tm_state);

    return;
}

STATIC BOOL_T __app_light_sleep_basic_time_cb(BASIC_TM_INFORM_T *p_infor, BASIC_TM_STATE_E tm_state,\
                                              POSIX_TM_S *p_curr_time, PVOID_T args)
{
    BOOL_T ret = TRUE;
    USHORT_T init_bri = 0;
    TM_SLEEP_INFORM_T infor;
    SLEEP_TM_INFO_T *p_sleep = NULL;

    if(NULL == p_infor || NULL == p_curr_time || NULL == args) {
        return FALSE;
    }

    p_sleep = (SLEEP_TM_INFO_T *)args;

    if(NULL == p_sleep->timer_id) {
        tal_sw_timer_create(__app_gradual_sleep_time_cb, p_infor->tm_point_hdl, &p_sleep->timer_id); 
    } 

    //init 
    init_bri = (LIGHT_PAINT_MODE_WHITE == p_sleep->src_paint.mode) ? p_sleep->src_paint.bt.bright : p_sleep->src_paint.hsv.val;
    p_sleep->remain_time_cnt = p_sleep->gradual_time * BASIC_TM_ONE_MIN_SEC / SLEEP_GRADUAL_BASE_PERIOD_S; 

    memcpy(&infor.paint, &p_sleep->src_paint, SIZEOF(LIGHT_PAINT_T));

    p_sleep->curr_bright = init_bri;
    
    infor.switch_state = (0 == p_sleep->curr_bright) ? FALSE: TRUE;

    ret = sg_sleep_inform_cb(&infor, LIG_TM_SLEEP_STATE_START);
    if(ret == FALSE) {
        return FALSE;
    }

    sg_sleep_is_timing = TRUE;
    tal_sw_timer_start(p_sleep->timer_id, SLEEP_GRADUAL_BASE_PERIOD_S*1000u, TAL_TIMER_CYCLE);
    sg_running_point_hdl = p_infor->tm_point_hdl;

    if(BASIC_TM_STATE_END_FOREVER == tm_state) {
        //单次定时结束后需要更新上报dp+保存dp
        app_light_tm_sleep_syn();
        tbl_light_start_write_timer(LIG_KEY_TM_SLEEP);
    }

    return TRUE;
}

OPERATE_RET __app_light_tm_sleep_add_point(LIG_TM_SLEEP_POINT_CFG_T *p_cfg)
{
    OPERATE_RET rt = OPRT_OK;
    BASIC_TM_POINT_T tm_point;
    SLEEP_TM_INFO_T *p_sleep = NULL;

    if(NULL == p_cfg || 0 == p_cfg->gradual_time) {
        return OPRT_INVALID_PARM;
    }

    memset((UCHAR_T *)&tm_point, 0x00, SIZEOF(BASIC_TM_POINT_T));
    tm_point.cfg_bit.en      = p_cfg->cfg_bit.en;
    tm_point.cfg_bit.obj_idx = p_cfg->cfg_bit.obj_idx;
    tm_point.week            = p_cfg->week;
    tm_point.start_time      = p_cfg->start_time*60;
    tm_point.end_time        = BASIC_TM_INVALID_TIME;

    //args
    p_sleep = (SLEEP_TM_INFO_T *)tal_malloc(SIZEOF(SLEEP_TM_INFO_T));
    if(NULL == p_sleep) {
        return OPRT_MALLOC_FAILED;
    }
    memset((UCHAR_T *)p_sleep, 0x00, SIZEOF(SLEEP_TM_INFO_T));

    p_sleep->gradual_time = p_cfg->gradual_time;

    memcpy(&p_sleep->src_paint, &p_cfg->paint, SIZEOF(LIGHT_PAINT_T));

    rt = tfm_basic_timer_add_point(sg_sleep_tm_hdl, &tm_point, (PVOID_T)p_sleep, NULL);
    if(OPRT_OK != rt) {
        tal_free(p_sleep);
    }

    return rt;
}

OPERATE_RET __app_light_tm_sleep_delete_all_point(VOID_T)
{
    UINT_T point_num = 0, i = 0;
    BASIC_TM_POINT_HANDLE_T point_hdl = NULL;
    SLEEP_TM_INFO_T *p_sleep = NULL;

    point_num = tfm_basic_timer_get_point_num(sg_sleep_tm_hdl);
    if(0 == point_num) {
        return OPRT_OK;
    }

    for(i = 0; i<point_num; i++) {
        tfm_basic_timer_find_point_handle(sg_sleep_tm_hdl, i, &point_hdl);

        p_sleep = (SLEEP_TM_INFO_T *)tfm_basic_timer_get_point_args(sg_sleep_tm_hdl, point_hdl);    
        if(NULL == p_sleep) {
            TAL_PR_ERR("get point args failed");
            continue;
        }

        if(p_sleep->timer_id) {
            if(TRUE == tal_sw_timer_is_running(p_sleep->timer_id)) {
                tal_sw_timer_stop(p_sleep->timer_id);
            }
            tal_sw_timer_delete(p_sleep->timer_id);
            p_sleep->timer_id = NULL;
        }

        tal_free(p_sleep);
    }  
    
    sg_sleep_is_timing = FALSE;
    return tfm_basic_timer_delete_all_point(sg_sleep_tm_hdl); 
}

STATIC OPERATE_RET __app_light_sleep_upload_state(LIG_TM_SLEEP_CFG_T *p_cfg)
{
    OPERATE_RET rt =OPRT_OK;
    UCHAR_T *p_dp = NULL;
    UINT_T dp_len = 0;

    rt = app_light_tm_sleep_dp_compose(p_cfg, &p_dp, &dp_len);
    if(rt != OPRT_OK) {
        return rt;
    }

    rt = dev_report_dp_raw_async(NULL, LIGHT_TM_SLEEP_DP, p_dp, dp_len, 5);
    tal_free(p_dp), p_dp = NULL;   

    return rt;
}

STATIC VOID __app_light_tm_sleep_save_cb(CHAR_T *p_key, VOID_T *args)
{
    OPERATE_RET rt =OPRT_OK;
    LIG_TM_SLEEP_CFG_T *p_cache_cfg = NULL;
    UCHAR_T *p_dp = NULL;
    UINT_T dp_len = 0;

    rt = __app_light_tm_sleep_creat_cache_cfg(&p_cache_cfg);
    if(OPRT_OK != rt) {
        TAL_PR_ERR("get cache cfg err:%d", rt);
        return;
    }

    if(0 == p_cache_cfg->point_cnt) {
        tbl_light_erase_data(LIG_KEY_TM_SLEEP);  
        tal_free(p_cache_cfg), p_cache_cfg = NULL; 
    }else {
        rt = app_light_tm_sleep_dp_compose(p_cache_cfg, &p_dp, &dp_len);
        tal_free(p_cache_cfg), p_cache_cfg = NULL;
        if(OPRT_OK != rt) {
            TAL_PR_ERR("compose dp err:%d", rt);
            return;
        }

        tbl_light_write_data(LIG_KEY_TM_SLEEP, p_dp, dp_len);

        tal_free(p_dp), p_dp = NULL;
    }

    return;
}

STATIC OPERATE_RET __app_light_tm_sleep_memory_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    UINT_T save_buf_len = 0, read_len = 0, i = 0;
    UCHAR_T *p_save_buf = NULL;
    LIG_TM_SLEEP_CFG_T *p_cfg = NULL;

    TUYA_CALL_ERR_RETURN(tbl_light_create_write_timer(LIG_KEY_TM_SLEEP, __app_light_tm_sleep_save_cb, NULL));

    //read memory data
    save_buf_len = LIG_TM_SLEEP_SAVE_BUF_LEN_MAX;
    p_save_buf = (UCHAR_T *)tal_malloc(save_buf_len);
    if(NULL == p_save_buf) {
        return OPRT_MALLOC_FAILED;
    }
    memset((UCHAR_T *)p_save_buf, 0x00, save_buf_len);

    read_len = tbl_light_read_data(LIG_KEY_TM_SLEEP, p_save_buf, save_buf_len);
    if(0 == read_len) {
        tal_free(p_save_buf), p_save_buf = NULL;
        return OPRT_OK;
    }

    //anlysis data
    rt = app_light_tm_sleep_dp_analysis(p_save_buf, read_len, &p_cfg);
    tal_free(p_save_buf), p_save_buf = NULL;
    if(OPRT_OK != rt) {
        return rt;
    }

    if(LIG_TM_SLEEP_POINT_NUM_MAX < p_cfg->point_cnt){
        TAL_PR_ERR("sleep cnt > %d", LIG_TM_SLEEP_POINT_NUM_MAX);
        return OPRT_COM_ERROR;
    }

    //set config
    for(i = 0; i < p_cfg->point_cnt; i++) {
        __app_light_tm_sleep_add_point(&p_cfg->point_arr[i]);
    }

    if(p_cfg->point_cnt) {
        tfm_basic_timer_start(sg_sleep_tm_hdl);
    }

    tal_free(p_cfg), p_cfg = NULL;

    return OPRT_OK;
}

/**
 * @brief       入睡功能初始化
 *
 * @param[in]   cb  入睡功能回调函数
 *
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_sleep_init(TM_SLEEP_INFORM_CB cb)
{
    OPERATE_RET rt =OPRT_OK;

    if(TRUE == sg_is_init) {
        TAL_PR_ERR("already initialized");
        return OPRT_COM_ERROR;
    }

    TY_APP_PARAM_CHECK(cb != NULL);

    TUYA_CALL_ERR_RETURN(tfm_basic_timer_create(BASIC_TM_START_TP_FULL, \
                                                __app_light_sleep_basic_time_cb, &sg_sleep_tm_hdl));

    TUYA_CALL_ERR_RETURN(__app_light_tm_sleep_memory_init());

    sg_sleep_inform_cb = cb;

    sg_is_init = TRUE;

    TAL_PR_INFO("sleep timer init ok!");

    return OPRT_OK;
}

/**
 * @brief       设置入睡
 *
 * @param[in]   p_cfg  入睡功能配置参数
 *
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_sleep_timer(LIG_TM_SLEEP_CFG_T *p_cfg)
{
    OPERATE_RET rt = OPRT_OK;
    UCHAR_T i = 0;

    if(NULL == p_cfg){
        return OPRT_INVALID_PARM;
    }

    TUYA_CALL_ERR_RETURN(tfm_basic_timer_stop(sg_sleep_tm_hdl));
    TUYA_CALL_ERR_RETURN(__app_light_tm_sleep_delete_all_point());
    sg_running_point_hdl = NULL;

    for(i = 0; i < p_cfg->point_cnt; i++) {
        TUYA_CALL_ERR_RETURN(__app_light_tm_sleep_add_point(&p_cfg->point_arr[i]));
    }

    if(p_cfg->point_cnt) {
        TUYA_CALL_ERR_RETURN(tfm_basic_timer_start(sg_sleep_tm_hdl));
    }

    __app_light_sleep_upload_state(p_cfg);

    tbl_light_start_write_timer(LIG_KEY_TM_SLEEP);

    return OPRT_OK;
}

/**
 * @brief    停止正在定时的入睡定时 单次定时则永远停止，循环定时等待下一个周期
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_stop_timing_sleep_timer(VOID_T)
{
    SLEEP_TM_INFO_T *p_sleep = NULL;

    if(NULL == sg_running_point_hdl) {
        return;
    }

    sg_sleep_is_timing = FALSE;
    p_sleep = (SLEEP_TM_INFO_T *)tfm_basic_timer_get_point_args(sg_sleep_tm_hdl, sg_running_point_hdl);    
    if(NULL == p_sleep) {
        return;
    }

    if(p_sleep->timer_id) {
        if(TRUE == tal_sw_timer_is_running(p_sleep->timer_id)) {
            tal_sw_timer_stop(p_sleep->timer_id);
        }
    }

    sg_running_point_hdl = NULL;

    TAL_PR_NOTICE("stop timing sleep timer");

    return;

}

/**
 * @brief       同步入睡定时数据
 *
 * @param[in]   none
 *
 * @return none
 */
VOID_T app_light_tm_sleep_syn(VOID)
{
    OPERATE_RET rt =OPRT_OK;
    LIG_TM_SLEEP_CFG_T *p_cache_cfg = NULL;

    TUYA_CALL_ERR_LOG(__app_light_tm_sleep_creat_cache_cfg(&p_cache_cfg));
    
    TUYA_CALL_ERR_LOG(__app_light_sleep_upload_state(p_cache_cfg));

    tal_free(p_cache_cfg), p_cache_cfg = NULL;

    return;
}

/**
 * @brief       清除入睡定时数据
 *
 * @param[in]   none
 *
 * @return  none
 */
VOID app_light_tm_sleep_reset_data(VOID)
{
    tfm_basic_timer_stop(sg_sleep_tm_hdl);
    __app_light_tm_sleep_delete_all_point();
    sg_running_point_hdl = NULL;

    tbl_light_cancel_write_timer(LIG_KEY_TM_SLEEP);
    tbl_light_erase_data(LIG_KEY_TM_SLEEP);

    return;
}

/**
 * @brief       获取系统睡眠定时器当前运行状态
 *
 * @param[in]   none
 *
 * @return  BOOL_T - 布尔类型，表示睡眠定时器运行状态
 *                     TRUE: 睡眠定时器正在运行
 *                     FALSE: 睡眠定时器未运行
 */
BOOL_T app_light_tm_sleep_is_timing(VOID)
{
    return sg_sleep_is_timing;
}

#endif