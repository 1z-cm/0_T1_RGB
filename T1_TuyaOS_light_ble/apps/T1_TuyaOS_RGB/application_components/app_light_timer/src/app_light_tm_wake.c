/**
 * @file app_alarm_clock_wake.c
 * @brief app_alarm_clock_wake module is used to
 * @version 0.1
 * @date 2022-09-27
 */
#include "ty_sys.h"
#include "tuya_app_config.h"

#if defined(ENABLE_LIGHT_TM_WAKE) && (ENABLE_LIGHT_TM_WAKE)
#include "tdu_light_types.h"

#include "tbl_light_storage.h"

#include "app_light_tm_wake.h"
/***********************************************************
************************macro define************************
***********************************************************/
#define LIG_TM_WAKE_SAVE_BUF_LEN_MAX           50u

#define WAKE_GRADUAL_BASE_PERIOD_S             10u  

#define WAKE_BRIGHT_MIN_PERCENT               (1u)
#define LIG_TM_WAKE_BRIGHT_MIN                (LIGHT_COLOR_RESOLUTION*WAKE_BRIGHT_MIN_PERCENT)/100

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef struct {
    UCHAR_T                  gradual_time;   // 渐变时长
    UCHAR_T                  keep_time;
    TIMER_ID                 gradual_timer_id;
    TIMER_ID                 keep_timer_id;
    SHORT_T                  curr_bright;
    UINT_T                   remain_time_cnt;
    LIGHT_PAINT_T            src_paint; 
}WAKE_TM_INFO_T;

/***********************************************************
***********************variable define**********************
***********************************************************/
STATIC BASIC_TM_HANDLE_T  sg_wake_tm_hdl = NULL;
STATIC TM_WAKE_INFORM_CB sg_wake_inform_cb = NULL;
STATIC BASIC_TM_POINT_HANDLE_T sg_running_point_hdl = NULL;
STATIC BOOL_T sg_is_init =  FALSE;
STATIC BOOL_T sg_wake_is_timing =  FALSE;
/***********************************************************
***********************function define**********************
***********************************************************/
STATIC VOID_T __app_get_cache_wake_point_cfg(UCHAR_T point_id, OUT LIG_TM_WAKE_POINT_CFG_T *p_point_cfg)
{
    OPERATE_RET rt = OPRT_OK;
    BASIC_TM_POINT_T tm_point;
    WAKE_TM_INFO_T *p_wake = NULL;  
    BASIC_TM_POINT_HANDLE_T point_hdl = NULL;

    if(NULL == p_point_cfg) {
        return;
    }

    memset((UCHAR_T *)&tm_point, 0x00, SIZEOF(BASIC_TM_POINT_T));

    TUYA_CALL_ERR_LOG(tfm_basic_timer_find_point_handle(sg_wake_tm_hdl, point_id, &point_hdl));
    TUYA_CALL_ERR_LOG(tfm_basic_timer_get_point_cfg(sg_wake_tm_hdl, point_hdl, &tm_point));
    p_wake = (WAKE_TM_INFO_T *)tfm_basic_timer_get_point_args(sg_wake_tm_hdl, point_hdl);
    if(NULL == p_wake) {
        return;
    }

    p_point_cfg->cfg_bit.en      = tm_point.cfg_bit.en;
    p_point_cfg->cfg_bit.obj_idx = tm_point.cfg_bit.obj_idx;

    p_point_cfg->week       = tm_point.week;
    p_point_cfg->start_time = tm_point.start_time/60;

    p_point_cfg->gradual_time  = p_wake->gradual_time;
    p_point_cfg->keep_time     = p_wake->keep_time;
    memcpy(&p_point_cfg->paint, &p_wake->src_paint, SIZEOF(LIGHT_PAINT_T));

    return;
}

STATIC OPERATE_RET __app_light_tm_wake_creat_cache_cfg(LIG_TM_WAKE_CFG_T **p_cache_cfg)
{
    LIG_TM_WAKE_CFG_T *p_cfg = NULL;
    UCHAR_T point_num = 0, i = 0;

    if(NULL == p_cache_cfg) {
        return OPRT_INVALID_PARM;
    }

    point_num = tfm_basic_timer_get_point_num(sg_wake_tm_hdl);
    if(point_num > LIG_TM_WAKE_POINT_NUM_MAX) {
        return OPRT_COM_ERROR;
    }

    p_cfg = (LIG_TM_WAKE_CFG_T *)tal_malloc(SIZEOF(LIG_TM_WAKE_CFG_T));
    if(NULL == p_cfg) {
        return OPRT_MALLOC_FAILED;
    }
    memset((UCHAR_T *)p_cfg, 0x00, SIZEOF(LIG_TM_WAKE_CFG_T));

    p_cfg->point_cnt = point_num;

    for(i=0; i<point_num; i++){
        __app_get_cache_wake_point_cfg(i, &p_cfg->point_arr[i]);
    }

    *p_cache_cfg = p_cfg;

    return OPRT_OK;
}

STATIC USHORT_T __app_wake_get_current_paint_infor(USHORT_T last_val, UINT_T remain_time_cnt,\
                                                   IN LIGHT_PAINT_T *p_src_paint, OUT LIGHT_PAINT_T *p_dst_paint)
{
    USHORT_T step_val = 0, src_val = 0, dst_val = 0;

    if(NULL == p_src_paint || NULL == p_dst_paint) {
        return 0;
    }

    memcpy(p_dst_paint, p_src_paint, SIZEOF(LIGHT_PAINT_T));

    src_val = (LIGHT_PAINT_MODE_WHITE == p_src_paint->mode) ? p_src_paint->bt.bright : p_src_paint->hsv.val;

    if(0 == remain_time_cnt || last_val >= src_val) {
        dst_val = src_val;
    }else {
        step_val = (src_val - last_val) / remain_time_cnt;
        dst_val = ((last_val+step_val) >= src_val) ? src_val : last_val+step_val;
    }

    if(LIGHT_PAINT_MODE_WHITE == p_src_paint->mode) {
        p_dst_paint->bt.bright = dst_val;
    }else {
        p_dst_paint->hsv.val = dst_val;
    }

    return dst_val;
}

STATIC VOID __app_keep_end_wake_time_cb(IN TIMER_ID timerID, IN PVOID_T pTimerArg)
{
    TM_WAKE_INFORM_T infor;
    WAKE_TM_INFO_T *p_wake = NULL;
    BASIC_TM_POINT_HANDLE_T tm_point_hdl = NULL;

    if(NULL == pTimerArg) {
        return;
    }

    tm_point_hdl = (BASIC_TM_POINT_HANDLE_T)pTimerArg;

    p_wake = (WAKE_TM_INFO_T *)tfm_basic_timer_get_point_args(sg_wake_tm_hdl, tm_point_hdl);    
    if(NULL == p_wake) {
        return;
    }

    infor.switch_state = FALSE;
    memcpy(&infor.paint, &p_wake->src_paint, SIZEOF(LIGHT_PAINT_T)); 

    sg_wake_inform_cb(&infor, LIG_TM_WAKE_STATE_RECOVER);
    sg_wake_is_timing = FALSE;

    sg_running_point_hdl = NULL;

    return;
}

STATIC VOID __app_gradual_wake_time_cb(IN TIMER_ID timerID, IN PVOID_T pTimerArg)
{
    TM_WAKE_INFORM_T infor;
    WAKE_TM_INFO_T *p_wake = NULL;
    BASIC_TM_POINT_HANDLE_T tm_point_hdl = NULL;
    LIG_TM_WAKE_STATE_E tm_state = 0;

    if(NULL == pTimerArg) {
        return;
    }

    tm_point_hdl = (BASIC_TM_POINT_HANDLE_T)pTimerArg;

    p_wake = (WAKE_TM_INFO_T *)tfm_basic_timer_get_point_args(sg_wake_tm_hdl, tm_point_hdl);    
    if(NULL == p_wake) {
        return;
    }

    if(0 == p_wake->remain_time_cnt) {
        tm_state = LIG_TM_WAKE_STATE_KEEP;
        tal_sw_timer_stop(timerID);

        if(p_wake->keep_time) {
            if(NULL == p_wake->keep_timer_id) {
                tal_sw_timer_create(__app_keep_end_wake_time_cb, tm_point_hdl, &p_wake->keep_timer_id); 
            }

            tal_sw_timer_start(p_wake->keep_timer_id, p_wake->keep_time*60*1000, TAL_TIMER_ONCE);
        }else {
            sg_running_point_hdl = NULL;
        }
    }else {
        p_wake->remain_time_cnt--; 
        tm_state = LIG_TM_WAKE_STATE_GRADUAL;
    }

    p_wake->curr_bright = __app_wake_get_current_paint_infor(p_wake->curr_bright, p_wake->remain_time_cnt,\
                                                            &p_wake->src_paint, &infor.paint); 

    infor.switch_state = (0 == p_wake->curr_bright) ? FALSE: TRUE; 

    sg_wake_inform_cb(&infor, tm_state);

    return;
}

STATIC BOOL_T __app_light_wake_basic_time_cb(BASIC_TM_INFORM_T *p_infor, BASIC_TM_STATE_E tm_state,\
                                              POSIX_TM_S *p_curr_time, PVOID_T args)
{
    BOOL_T ret = TRUE;
    USHORT_T init_bri = 0;
    TM_WAKE_INFORM_T infor;
    WAKE_TM_INFO_T *p_wake = NULL;

    if(NULL == p_infor || NULL == p_curr_time || NULL == args) {
        return FALSE;
    }

    p_wake = (WAKE_TM_INFO_T *)args;

    if(NULL == p_wake->gradual_timer_id) {
        tal_sw_timer_create(__app_gradual_wake_time_cb, p_infor->tm_point_hdl, &p_wake->gradual_timer_id); 
    } 

    //init 
    init_bri = LIG_TM_WAKE_BRIGHT_MIN;
    p_wake->remain_time_cnt = p_wake->gradual_time * BASIC_TM_ONE_MIN_SEC / WAKE_GRADUAL_BASE_PERIOD_S; 

    memcpy(&infor.paint, &p_wake->src_paint, SIZEOF(LIGHT_PAINT_T));

    if(LIGHT_PAINT_MODE_WHITE == p_wake->src_paint.mode) {
        infor.paint.bt.bright = init_bri;
    } else {
        infor.paint.hsv.val = init_bri;
    }
    
    p_wake->curr_bright = init_bri;

    infor.switch_state = (0 == p_wake->curr_bright) ? FALSE: TRUE;

    ret = sg_wake_inform_cb(&infor, LIG_TM_WAKE_STATE_START);
    if(ret == FALSE) {
        return FALSE;
    }
    sg_wake_is_timing = TRUE;

    tal_sw_timer_start(p_wake->gradual_timer_id, WAKE_GRADUAL_BASE_PERIOD_S*1000u, TAL_TIMER_CYCLE);
    sg_running_point_hdl = p_infor->tm_point_hdl;

    if(BASIC_TM_STATE_END_FOREVER == tm_state) {
        //单次定时结束后需要更新上报dp+保存dp
        app_light_tm_wake_syn();
        tbl_light_start_write_timer(LIG_KEY_TM_WAKE);
    }

    return TRUE;
}

OPERATE_RET __app_light_tm_wake_add_point(LIG_TM_WAKE_POINT_CFG_T *p_cfg)
{
    OPERATE_RET rt = OPRT_OK;
    BASIC_TM_POINT_T tm_point;
    WAKE_TM_INFO_T *p_wake = NULL;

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
    p_wake = (WAKE_TM_INFO_T *)tal_malloc(SIZEOF(WAKE_TM_INFO_T));
    if(NULL == p_wake) {
        return OPRT_MALLOC_FAILED;
    }
    memset((UCHAR_T *)p_wake, 0x00, SIZEOF(WAKE_TM_INFO_T));

    p_wake->gradual_time = p_cfg->gradual_time;
    p_wake->keep_time    = p_cfg->keep_time;

    memcpy(&p_wake->src_paint, &p_cfg->paint, SIZEOF(LIGHT_PAINT_T));

    rt = tfm_basic_timer_add_point(sg_wake_tm_hdl, &tm_point, (PVOID_T)p_wake, NULL);
    if(OPRT_OK != rt) {
        tal_free(p_wake);
    }

    return rt;
}

OPERATE_RET __app_light_tm_wake_delete_all_point(VOID_T)
{
    UINT_T point_num = 0, i = 0;
    BASIC_TM_POINT_HANDLE_T point_hdl = NULL;
    WAKE_TM_INFO_T *p_wake = NULL;

    point_num = tfm_basic_timer_get_point_num(sg_wake_tm_hdl);
    if(0 == point_num) {
        return OPRT_OK;
    }

    for(i = 0; i<point_num; i++) {
        tfm_basic_timer_find_point_handle(sg_wake_tm_hdl, i, &point_hdl);

        p_wake = (WAKE_TM_INFO_T *)tfm_basic_timer_get_point_args(sg_wake_tm_hdl, point_hdl);    
        if(NULL == p_wake) {
            TAL_PR_ERR("get point args failed");
            continue;
        }

        if(p_wake->gradual_timer_id) {
            if(TRUE == tal_sw_timer_is_running(p_wake->gradual_timer_id)) {
                tal_sw_timer_stop(p_wake->gradual_timer_id);
            }
            tal_sw_timer_delete(p_wake->gradual_timer_id);
            p_wake->gradual_timer_id = NULL;
        }

        if(p_wake->keep_timer_id) {
            if(TRUE == tal_sw_timer_is_running(p_wake->keep_timer_id)) {
                tal_sw_timer_stop(p_wake->keep_timer_id);
            }
            tal_sw_timer_delete(p_wake->keep_timer_id);
            p_wake->keep_timer_id = NULL;
        }

        tal_free(p_wake);
    }  
    
    sg_wake_is_timing = FALSE;
    return tfm_basic_timer_delete_all_point(sg_wake_tm_hdl); 
}

STATIC OPERATE_RET __app_light_wake_upload_state(LIG_TM_WAKE_CFG_T *p_cfg)
{
    OPERATE_RET rt =OPRT_OK;
    UCHAR_T *p_dp = NULL;
    UINT_T dp_len = 0;

    rt = app_light_tm_wake_dp_compose(p_cfg, &p_dp, &dp_len);
    if(rt != OPRT_OK) {
        return rt;
    }

    rt = dev_report_dp_raw_async(NULL, LIGHT_TM_WAKE_DP, p_dp, dp_len, 5);
    tal_free(p_dp), p_dp = NULL;   

    return rt;
}

STATIC VOID __app_light_tm_wake_save_cb(CHAR_T *p_key, VOID_T *args)
{
    OPERATE_RET rt =OPRT_OK;
    LIG_TM_WAKE_CFG_T *p_cache_cfg = NULL;
    UCHAR_T *p_dp = NULL;
    UINT_T dp_len = 0;

    rt = __app_light_tm_wake_creat_cache_cfg(&p_cache_cfg);
    if(OPRT_OK != rt) {
        TAL_PR_ERR("get cache cfg err:%d", rt);
        return;
    }

    if(0 == p_cache_cfg->point_cnt) {
        tbl_light_erase_data(LIG_KEY_TM_WAKE);  
        tal_free(p_cache_cfg), p_cache_cfg = NULL; 
    }else {
        rt = app_light_tm_wake_dp_compose(p_cache_cfg, &p_dp, &dp_len);
        tal_free(p_cache_cfg), p_cache_cfg = NULL;
        if(OPRT_OK != rt) {
            TAL_PR_ERR("compose dp err:%d", rt);
            return;
        }

        tbl_light_write_data(LIG_KEY_TM_WAKE, p_dp, dp_len);

        tal_free(p_dp), p_dp = NULL;
    }

    return;
}

STATIC OPERATE_RET __app_light_tm_wake_memory_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    UINT_T save_buf_len = 0, read_len = 0, i = 0;
    UCHAR_T *p_save_buf = NULL;
    LIG_TM_WAKE_CFG_T *p_cfg = NULL;

    TUYA_CALL_ERR_RETURN(tbl_light_create_write_timer(LIG_KEY_TM_WAKE, __app_light_tm_wake_save_cb, NULL));

    //read memory data
    save_buf_len = LIG_TM_WAKE_SAVE_BUF_LEN_MAX;
    p_save_buf = (UCHAR_T *)tal_malloc(save_buf_len);
    if(NULL == p_save_buf) {
        return OPRT_MALLOC_FAILED;
    }
    memset((UCHAR_T *)p_save_buf, 0x00, save_buf_len);

    read_len = tbl_light_read_data(LIG_KEY_TM_WAKE, p_save_buf, save_buf_len);
    if(0 == read_len) {
        tal_free(p_save_buf), p_save_buf = NULL;
        return OPRT_OK;
    }

    //anlysis data
    rt = app_light_tm_wake_dp_analysis(p_save_buf, read_len, &p_cfg);
    tal_free(p_save_buf), p_save_buf = NULL;
    if(OPRT_OK != rt) {
        return rt;
    }

    //set config
    for(i = 0; i < p_cfg->point_cnt; i++) {
        __app_light_tm_wake_add_point(&p_cfg->point_arr[i]);
    }

    if(p_cfg->point_cnt) {
        tfm_basic_timer_start(sg_wake_tm_hdl);
    }

    tal_free(p_cfg), p_cfg = NULL;

    return OPRT_OK;
}

/**
 * @brief       唤醒功能初始化
 *
 * @param[in]   cb  唤醒功能回调函数
 *
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_wake_init(TM_WAKE_INFORM_CB cb)
{
    OPERATE_RET rt =OPRT_OK;

    if(TRUE == sg_is_init) {
        TAL_PR_ERR("already initialized");
        return OPRT_COM_ERROR;
    }

    TY_APP_PARAM_CHECK(cb != NULL);

    TUYA_CALL_ERR_RETURN(tfm_basic_timer_create(BASIC_TM_START_TP_HALF, \
                                                __app_light_wake_basic_time_cb, &sg_wake_tm_hdl));

    TUYA_CALL_ERR_RETURN(__app_light_tm_wake_memory_init());

    sg_wake_inform_cb = cb;

    sg_is_init = TRUE;

    TAL_PR_INFO("wake timer init ok!");

    return OPRT_OK;
}


/**
 * @brief       设置唤醒
 *
 * @param[in]   p_cfg  唤醒功能配置参数
 *
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_wake_timer(LIG_TM_WAKE_CFG_T *p_cfg)
{
    OPERATE_RET rt = OPRT_OK;
    UCHAR_T i = 0;

    if(NULL == p_cfg){
        return OPRT_INVALID_PARM;
    }

    tfm_basic_timer_stop(sg_wake_tm_hdl);
    __app_light_tm_wake_delete_all_point();
    sg_running_point_hdl = NULL;

    for(i = 0; i < p_cfg->point_cnt; i++) {
        TUYA_CALL_ERR_RETURN(__app_light_tm_wake_add_point(&p_cfg->point_arr[i]));
    }

    if(p_cfg->point_cnt) {
        TUYA_CALL_ERR_RETURN(tfm_basic_timer_start(sg_wake_tm_hdl));
    }

    __app_light_wake_upload_state(p_cfg);

    tbl_light_start_write_timer(LIG_KEY_TM_WAKE);

    return OPRT_OK;
}

/**
 * @brief    停止正在定时的入睡定时 单次定时则永远停止，循环定时等待下一个周期
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_stop_timing_wake_timer(VOID_T)
{
    WAKE_TM_INFO_T *p_wake = NULL;

    if(NULL == sg_running_point_hdl) {
        return;
    }

    sg_wake_is_timing = FALSE;
    p_wake = (WAKE_TM_INFO_T *)tfm_basic_timer_get_point_args(sg_wake_tm_hdl, sg_running_point_hdl);    
    if(NULL == p_wake) {
        return;
    }

    if(p_wake->gradual_timer_id) {
        if(TRUE == tal_sw_timer_is_running(p_wake->gradual_timer_id)) {
            tal_sw_timer_stop(p_wake->gradual_timer_id);
        }
    }

    if(p_wake->keep_timer_id) {
        if(TRUE == tal_sw_timer_is_running(p_wake->keep_timer_id)) {
            tal_sw_timer_stop(p_wake->keep_timer_id);
        }
    }

    sg_running_point_hdl = NULL;

    TAL_PR_NOTICE("stop timing wake timer");

    return;
}

/**
 * @brief       同步唤醒定时数据
 *
 * @param[in]   none
 *
 * @return none
 */
VOID_T app_light_tm_wake_syn(VOID_T)
{
    OPERATE_RET rt =OPRT_OK;
    LIG_TM_WAKE_CFG_T *p_cache_cfg = NULL;

    TUYA_CALL_ERR_LOG(__app_light_tm_wake_creat_cache_cfg(&p_cache_cfg));
    
    TUYA_CALL_ERR_LOG(__app_light_wake_upload_state(p_cache_cfg));

    tal_free(p_cache_cfg), p_cache_cfg = NULL;

    return;
}

/**
 * @brief       清除唤醒定时数据
 *
 * @param[in]   none
 *
 * @return none
 */
VOID_T app_light_tm_wake_reset_data(VOID_T)
{
    tfm_basic_timer_stop(sg_wake_tm_hdl);
    __app_light_tm_wake_delete_all_point();
    sg_running_point_hdl = NULL;

    tbl_light_cancel_write_timer(LIG_KEY_TM_WAKE);
    tbl_light_erase_data(LIG_KEY_TM_WAKE);

    return;
}

/**
 * @brief       检查唤醒定时器是否处于运行状态
 *
 * @param[in]   BOOL_T 返回唤醒定时器当前运行状态
 *     - TRUE: 唤醒定时器正在运行
 *     - FALSE: 唤醒定时器未运行
 *
 * @return none
 */
BOOL_T app_light_tm_wake_is_timing(VOID_T)
{
    return sg_wake_is_timing;
}
#endif