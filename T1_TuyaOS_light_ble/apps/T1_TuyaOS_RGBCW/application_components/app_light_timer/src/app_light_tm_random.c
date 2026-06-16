/**
 * @file app_light_tm_random.c
 * @author www.tuya.com
 * 
 * @version 0.1
 * @date 2023-03-30
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */
#include "ty_sys.h"
#include "tuya_app_config.h"

#if defined(ENABLE_LIGHT_TM_RANDOM) && (ENABLE_LIGHT_TM_RANDOM) 
#include "tdu_light_types.h"

#include "tbl_light_storage.h"
#include "tbl_senior_timer_random.h"

#include "app_light_tm_random.h"

/***********************************************************
*********************** macro define ***********************
***********************************************************/
#define LIG_RANDOM_DP_PROT_VERSION               0  

/***********************************************************
********************** typedef define **********************
***********************************************************/
#pragma pack(1)

typedef struct {
    UCHAR_T   enable:    1;
    UCHAR_T   reserved:  7;
}CTRL_BIT_T;

typedef struct {
    CTRL_BIT_T   ctrl;
    UCHAR_T      week;
    UCHAR_T      start_time_h;
    UCHAR_T      start_time_l;
    UCHAR_T      end_time_h;
    UCHAR_T      end_time_l;   
    UCHAR_T      dec_hue_h;
    UCHAR_T      dec_hue_l;
    UCHAR_T      per_sat;
    UCHAR_T      per_val;
    UCHAR_T      per_bright;
    UCHAR_T      per_temper;
}RANDOM_POINT_PROT_T;

typedef struct {
    UCHAR_T              version;
    UCHAR_T              point_len;
    RANDOM_POINT_PROT_T  point_arr[0];
}TM_RANDOM_PROT_T;

#pragma pack()

/***********************************************************
********************** variable define *********************
***********************************************************/
STATIC TM_RANDOM_INFORM_CB sg_random_inform_cb = NULL;
STATIC UCHAR_T sg_running_point_id = BASIC_TM_POINT_INVALID_ID;
STATIC LIG_TM_RANDOM_STATE_E sg_timer_state = LIG_TM_RANDOM_STATE_IDEL;

/***********************************************************
********************** function define *********************
***********************************************************/
STATIC OPERATE_RET __app_light_tm_random_creat_cache_cfg(LIG_TM_RANDOM_CFG_T **p_cache_cfg)
{
    OPERATE_RET rt = OPRT_OK;
    LIG_TM_RANDOM_CFG_T *p_cfg = NULL;
    UCHAR_T point_cnt = 0, i = 0;
    LIGHT_PAINT_T *p_paint = NULL;
    
    if(NULL == p_cache_cfg) {
        return OPRT_INVALID_PARM;
    }

    point_cnt = tbl_random_timer_get_point_num();
    if(point_cnt > LIG_TM_RANDOM_POINT_NUM_MAX) {
        return OPRT_COM_ERROR;
    }
    
    p_cfg = (LIG_TM_RANDOM_CFG_T *)tal_malloc(SIZEOF(LIG_TM_RANDOM_CFG_T));
    if(NULL == p_cfg) {
        return OPRT_MALLOC_FAILED;
    }
    memset((UCHAR_T *)p_cfg, 0x00, SIZEOF(LIG_TM_RANDOM_CFG_T));

    p_cfg->point_cnt = point_cnt;

    for(i=0; i<point_cnt; i++) {
        rt = tbl_random_timer_get_point_cfg(i, &p_cfg->point_arr[i].basic_cfg);
        if(OPRT_OK != rt) {
            tal_free(p_cfg);
            TAL_PR_ERR("get point cfg err:%d", rt);
            return rt;
        }

        p_paint = (LIGHT_PAINT_T *)tbl_random_timer_get_point_args(i, NULL);
        if(NULL == p_paint) {
            tal_free(p_cfg);
            TAL_PR_ERR("get paint err");
            return OPRT_COM_ERROR; 
        }

        memcpy(&p_cfg->point_arr[i].paint, p_paint, SIZEOF(LIGHT_PAINT_T));
    } 

    *p_cache_cfg = p_cfg;

    return OPRT_OK;
}

STATIC OPERATE_RET __app_light_tm_random_dp_compose(LIG_TM_RANDOM_CFG_T *p_cfg, OUT UCHAR_T **p_dp, OUT UINT_T *p_dp_len)
{
    TM_RANDOM_PROT_T *p_prot = NULL;
    UINT_T prot_len = 0, i = 0;

    if(NULL == p_cfg || NULL == p_dp || NULL == p_dp_len) {
        return OPRT_INVALID_PARM;
    }

    prot_len = SIZEOF(TM_RANDOM_PROT_T) + SIZEOF(RANDOM_POINT_PROT_T) * p_cfg->point_cnt;

    p_prot = (TM_RANDOM_PROT_T *)tal_malloc(prot_len);
    if(NULL == p_prot) {
        return OPRT_MALLOC_FAILED;
    }
    memset((UCHAR_T *)p_prot, 0x00, prot_len);

    p_prot->version   = LIG_RANDOM_DP_PROT_VERSION;
    p_prot->point_len = SIZEOF(RANDOM_POINT_PROT_T);

    for(i = 0; i<p_cfg->point_cnt; i++){
        p_prot->point_arr[i].ctrl.enable = p_cfg->point_arr[i].basic_cfg.cfg_bit.en;
        p_prot->point_arr[i].week = p_cfg->point_arr[i].basic_cfg.week;

        p_prot->point_arr[i].start_time_h = p_cfg->point_arr[i].basic_cfg.start_time>>8;
        p_prot->point_arr[i].start_time_l = p_cfg->point_arr[i].basic_cfg.start_time&0x00FF;
        p_prot->point_arr[i].end_time_h   = p_cfg->point_arr[i].basic_cfg.end_time>>8;
        p_prot->point_arr[i].end_time_l   = p_cfg->point_arr[i].basic_cfg.end_time&0x00FF;

        p_prot->point_arr[i].dec_hue_h  = p_cfg->point_arr[i].paint.hsv.hue/100;
        p_prot->point_arr[i].dec_hue_l  = p_cfg->point_arr[i].paint.hsv.hue%100;
        p_prot->point_arr[i].per_sat    = p_cfg->point_arr[i].paint.hsv.sat*100/LIGHT_COLOR_RESOLUTION;
        p_prot->point_arr[i].per_val    = p_cfg->point_arr[i].paint.hsv.val*100/LIGHT_COLOR_RESOLUTION;
        p_prot->point_arr[i].per_bright = p_cfg->point_arr[i].paint.bt.bright*100/LIGHT_COLOR_RESOLUTION;
        p_prot->point_arr[i].per_temper = p_cfg->point_arr[i].paint.bt.temper*100/LIGHT_COLOR_RESOLUTION;
    } 

    *p_dp = (UCHAR_T *)p_prot;
    *p_dp_len = prot_len;

    return OPRT_OK;
}

STATIC VOID_T __app_light_random_time_cb(UCHAR_T point_id, BASIC_TM_STATE_E timer_stata)
{
    OPERATE_RET rt =OPRT_OK;
    TM_RANDOM_INFORM_T infor;
    LIGHT_PAINT_T *p_paint = NULL;

    if( BASIC_TM_STATE_START == timer_stata) { 
        sg_timer_state = LIG_TM_RANDOM_STATE_START;
        sg_running_point_id = point_id;
    }else {
        sg_timer_state = LIG_TM_RANDOM_STATE_END;
    }

    p_paint = (LIGHT_PAINT_T *)tbl_random_timer_get_point_args(point_id, NULL);
    if(NULL == p_paint) {
        TAL_PR_ERR("get paint infor error");
        return;
    }

    memcpy(&infor.paint, p_paint, SIZEOF(LIGHT_PAINT_T));

    sg_random_inform_cb(&infor, sg_timer_state);

    if(BASIC_TM_STATE_END_FOREVER == timer_stata) {
        //单次定时到时间后，需要同步数据并更新存储的数据
        TUYA_CALL_ERR_LOG(tbl_light_start_write_timer(LIG_KEY_TM_RANDOM));
        app_light_tm_random_syn();
    }

    if(LIG_TM_RANDOM_STATE_END == sg_timer_state) {
        sg_timer_state = LIG_TM_RANDOM_STATE_IDEL;
        sg_running_point_id = BASIC_TM_POINT_INVALID_ID;
    }

    return;
}

STATIC OPERATE_RET __app_light_random_upload_state(LIG_TM_RANDOM_CFG_T *p_cfg)
{
    OPERATE_RET rt =OPRT_OK;
    UCHAR_T *p_dp = NULL;
    UINT_T dp_len = 0;

    rt = __app_light_tm_random_dp_compose(p_cfg, &p_dp, &dp_len);
    if(rt != OPRT_OK) {
        return rt;
    }

    rt = dev_report_dp_raw_async(NULL, LIGHT_TM_RANDOM_DP, p_dp, dp_len, 5);
    tal_free(p_dp), p_dp = NULL;   

    return rt;
}

STATIC VOID __app_light_tm_random_save_cb(CHAR_T *p_key, VOID_T *args)
{
    OPERATE_RET rt =OPRT_OK;
    LIG_TM_RANDOM_CFG_T *p_cache_cfg = NULL;
    UCHAR_T *p_dp = NULL;
    UINT_T dp_len = 0;

    rt = __app_light_tm_random_creat_cache_cfg(&p_cache_cfg);
    if(OPRT_OK != rt) {
        TAL_PR_ERR("get cache cfg err:%d", rt);
        return;
    }

    if(0 == p_cache_cfg->point_cnt) {
        tbl_light_erase_data(LIG_KEY_TM_RANDOM); 
        tal_free(p_cache_cfg), p_cache_cfg = NULL; 
    }else {
        rt = __app_light_tm_random_dp_compose(p_cache_cfg, &p_dp, &dp_len);
        tal_free(p_cache_cfg), p_cache_cfg = NULL;
        if(OPRT_OK != rt) {
            TAL_PR_ERR("compose dp err:%d", rt);
            return;
        }

        tbl_light_write_data(LIG_KEY_TM_RANDOM, p_dp, dp_len);

        tal_free(p_dp), p_dp = NULL;
    }

    return;
}

STATIC OPERATE_RET __app_light_tm_random_memory_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    UINT_T save_buf_len = 0, read_len = 0, i = 0;
    UCHAR_T *p_save_buf = NULL;
    LIG_TM_RANDOM_CFG_T *p_cfg = NULL;

    TUYA_CALL_ERR_RETURN(tbl_light_create_write_timer(LIG_KEY_TM_RANDOM, __app_light_tm_random_save_cb, NULL));

    //read memory data
    save_buf_len = SIZEOF(TM_RANDOM_PROT_T) + LIG_TM_RANDOM_POINT_NUM_MAX * SIZEOF(RANDOM_POINT_PROT_T);
    p_save_buf = (UCHAR_T *)tal_malloc(save_buf_len);
    if(NULL == p_save_buf) {
        return OPRT_MALLOC_FAILED;
    }
    memset((UCHAR_T *)p_save_buf, 0x00, save_buf_len);

    read_len = tbl_light_read_data(LIG_KEY_TM_RANDOM, p_save_buf, save_buf_len);
    if(0 == read_len) {
        tal_free(p_save_buf), p_save_buf = NULL;
        return OPRT_OK;
    }

    //anlysis data
    rt = app_light_tm_random_dp_analysis(p_save_buf, read_len, &p_cfg);
    tal_free(p_save_buf), p_save_buf = NULL;
    if(OPRT_OK != rt) {
        return rt;
    }

    //set config
    for(i = 0; i<p_cfg->point_cnt; i++) {
            tbl_random_timer_add_point(&p_cfg->point_arr[i].basic_cfg,\
                                  (UCHAR_T *)&p_cfg->point_arr[i].paint, SIZEOF(LIGHT_PAINT_T));
        }

    tal_free(p_cfg), p_cfg = NULL;

    tbl_random_timer_start();

    return OPRT_OK;
}


/**
 * @brief           照明随机定时初始化
 *
 * @param[in] :  inform_cb    时间到达时的回调通知
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_random_init(TM_RANDOM_INFORM_CB inform_cb)
{
    OPERATE_RET rt = OPRT_OK;

    TY_APP_PARAM_CHECK(inform_cb != NULL);

    TUYA_CALL_ERR_RETURN(tbl_random_timer_init(BASIC_TM_START_TP_FULL, __app_light_random_time_cb));

    TUYA_CALL_ERR_RETURN(__app_light_tm_random_memory_init());

    sg_random_inform_cb = inform_cb;

    TAL_PR_INFO("random timer init ok!");

    return OPRT_OK;
}

/**
 * @brief    随机定时数据预处理 
 *
 * @param[in] :p_cfg        定时节点控制参数
 * @param[in] :args         扩展参数
 * @param[in] :args_len     扩展参数长度
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET tbl_random_timer_point_preproc(LIG_TM_RANDOM_CFG_T *p_cfg)
{
    UCHAR_T i = 0, j = 0;
    BOOL_T cloud_need_add_flag[LIG_TM_RANDOM_POINT_NUM_MAX] = {0};
    BOOL_T local_need_del[LIG_TM_RANDOM_POINT_NUM_MAX] = {0};
    UCHAR_T local_exit_point_cnt = 0;
    OPERATE_RET rt = OPRT_OK;
    LIG_TM_RANDOM_CFG_T *p_cache_cfg = NULL;

    if (p_cfg == NULL) {
        TAL_PR_ERR("Invalid parameter");
        return OPRT_INVALID_PARM;
    }

    local_exit_point_cnt = tbl_random_timer_get_point_num();
    if(local_exit_point_cnt == 0) {
        for(i = 0;i < p_cfg->point_cnt;i++){
            tbl_random_timer_add_point(&p_cfg->point_arr[i].basic_cfg,\
                        (UCHAR_T *)&p_cfg->point_arr[i].paint, SIZEOF(LIGHT_PAINT_T));
        }
        return OPRT_OK;
    }

    rt = __app_light_tm_random_creat_cache_cfg(&p_cache_cfg);
    if(OPRT_OK != rt) {
        TAL_PR_ERR("get cache cfg err:%d", rt);
        return OPRT_COM_ERROR;
    }
    //初始化标志位    
    for (i = 0; i < LIG_TM_RANDOM_POINT_NUM_MAX; i++) {
        local_need_del[i] = TRUE;
        cloud_need_add_flag[i] = TRUE;
    }

    //****!!! 此处使用 memcmp 进行增删改查，如果需要启用保留字节仔细审查   
    for(i = 0; i < p_cache_cfg->point_cnt; i++) {
        for(j = 0; j < p_cfg->point_cnt; j++){
            if(memcmp(&p_cache_cfg->point_arr[i], &p_cfg->point_arr[j], sizeof(LIG_TM_RANDOM_POINT_CFG_T)) == 0)//存在一样的节点 
            {
                TAL_PR_DEBUG("find old randomtime start %02d:%02d", p_cache_cfg->point_arr[i].basic_cfg.start_time/60,p_cache_cfg->point_arr[i].basic_cfg.start_time%60);  
                cloud_need_add_flag[j] = FALSE;//完全一致，云端的不需要再添加，本地的也不需要删除 
                local_need_del[i] = FALSE;
                break; // 匹配后跳出内层循环 
            }
        }
    }
    // 删除旧节点 
    for(i = 0; i < p_cache_cfg->point_cnt; i++){
        if(local_need_del[i] == TRUE){
            tbl_random_timer_delete_point_cfg(&p_cache_cfg->point_arr[i].basic_cfg);
        }
    } 
    // 增加新节点 
    for(i = 0;i < p_cfg->point_cnt; i++){
        if(cloud_need_add_flag[i] == TRUE){
            tbl_random_timer_add_point(&p_cfg->point_arr[i].basic_cfg,\
                    (UCHAR_T *)&p_cfg->point_arr[i].paint, SIZEOF(LIGHT_PAINT_T));
        }
    } 
    tal_free(p_cache_cfg), p_cache_cfg = NULL;

    return OPRT_OK;
}


/**
 * @brief        设置随机定时
 *
 * @param[in] : p_cfg    设置参数
 *
 * @return none
 */
VOID_T app_light_set_random_timer(LIG_TM_RANDOM_CFG_T *p_cfg)
{
    OPERATE_RET rt = OPRT_OK;

    TY_APP_PARAM_CHECK_NO_RET(p_cfg != NULL);
    TY_APP_PARAM_CHECK_NO_RET(p_cfg->point_cnt <= LIG_TM_RANDOM_POINT_NUM_MAX);


    TUYA_CALL_ERR_LOG(tbl_random_timer_pause());
    
    if(p_cfg->point_cnt == 0)
    {
        tbl_random_timer_delete_all_point();
    }else{
        TUYA_CALL_ERR_LOG(tbl_random_timer_point_preproc(p_cfg));
        TUYA_CALL_ERR_LOG(tbl_random_timer_start());
    }

    TUYA_CALL_ERR_LOG(tbl_light_start_write_timer(LIG_KEY_TM_RANDOM));

    TUYA_CALL_ERR_LOG(__app_light_random_upload_state(p_cfg));

    return;
}

/**
 * @brief  当时是否处于随机定时中
 *
 * @param  none
 *
 * @return TRUE: in time FALSE: not in time
 */
BOOL_T app_light_is_random_timer_timing(VOID_T)
{
    return (LIG_TM_RANDOM_STATE_IDEL == sg_timer_state) ? FALSE : TRUE;
}

/**
 * @brief    停止正在定时的随机定时 单次定时则永远停止，循环定时等待下一个周期
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_stop_timing_random_timer(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    if(LIG_TM_RANDOM_STATE_IDEL == sg_timer_state || BASIC_TM_POINT_INVALID_ID == sg_running_point_id) {
        return;
    }

    tbl_random_timer_pause_running_point(sg_running_point_id);
    
    if(TRUE == tbl_random_timer_is_point_once(sg_running_point_id)) {
        TUYA_CALL_ERR_LOG(tbl_light_start_write_timer(LIG_KEY_TM_RANDOM));
        app_light_tm_random_syn();
    }

    sg_timer_state = LIG_TM_RANDOM_STATE_IDEL;
    sg_running_point_id = BASIC_TM_POINT_INVALID_ID;

    TAL_PR_NOTICE("stop timing random timer");

    return;
}

/**
 * @brief   同步随机定时数据
 *
 * @param   none
 *
 * @return none
 */
VOID_T app_light_tm_random_syn(VOID_T)
{
    OPERATE_RET rt =OPRT_OK;
    LIG_TM_RANDOM_CFG_T *p_cache_cfg = NULL;

    TUYA_CALL_ERR_LOG(__app_light_tm_random_creat_cache_cfg(&p_cache_cfg));
    
    TUYA_CALL_ERR_LOG(__app_light_random_upload_state(p_cache_cfg));

    tal_free(p_cache_cfg), p_cache_cfg = NULL;

    return;
}

/**
 * @brief   清除随机定时
 *
 * @param   none
 *
 * @return none
 */
VOID_T app_light_tm_random_reset_data(VOID_T)
{
    tbl_random_timer_stop();
    tbl_random_timer_delete_all_point();

    sg_running_point_id = BASIC_TM_POINT_INVALID_ID;
    sg_timer_state      = LIG_TM_RANDOM_STATE_IDEL;

    tbl_light_cancel_write_timer(LIG_KEY_TM_RANDOM);
    tbl_light_erase_data(LIG_KEY_TM_RANDOM);  

    return;    
}

/**
 * @brief    解析随机定时 DP 数据
 *
 * @param[in] : p_dp             data point DP 数据
 * @param[in] : dp_len           DP 数据长度
 * @param[out] : p_random_cfg    随机定时的配置参数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_random_dp_analysis(IN UCHAR_T *p_dp, IN UINT_T dp_len, OUT LIG_TM_RANDOM_CFG_T **p_random_cfg)
{
    TM_RANDOM_PROT_T *p_prot = NULL;
    LIG_TM_RANDOM_POINT_CFG_T *p_point_cfg = NULL;
    UCHAR_T point_cnt = 0, i = 0;
    LIG_TM_RANDOM_CFG_T *p_cfg = NULL;

    TY_APP_PARAM_CHECK(p_dp != NULL && p_random_cfg != NULL);
    TY_APP_PARAM_CHECK(dp_len >= SIZEOF(TM_RANDOM_PROT_T));

    p_prot = (TM_RANDOM_PROT_T *)p_dp;

    point_cnt = (dp_len - SIZEOF(TM_RANDOM_PROT_T))/SIZEOF(RANDOM_POINT_PROT_T);
    if(point_cnt > LIG_TM_RANDOM_POINT_NUM_MAX) {
        point_cnt = LIG_TM_RANDOM_POINT_NUM_MAX;
    }

    p_cfg = (LIG_TM_RANDOM_CFG_T *)tal_malloc(SIZEOF(LIG_TM_RANDOM_CFG_T));
    if(NULL == p_cfg) {
        return OPRT_MALLOC_FAILED; 
    }
    memset((UCHAR_T *)p_cfg, 0x00, SIZEOF(LIG_TM_RANDOM_CFG_T));  

    p_cfg->point_cnt = point_cnt;

    for(i = 0; i<point_cnt; i++) {
        p_point_cfg = &p_cfg->point_arr[i];

        p_point_cfg->basic_cfg.cfg_bit.en = p_prot->point_arr[i].ctrl.enable;

        p_point_cfg->basic_cfg.week = p_prot->point_arr[i].week;

        p_point_cfg->basic_cfg.start_time = ((p_prot->point_arr[i].start_time_h << 8)&0xFF00) + p_prot->point_arr[i].start_time_l;
        p_point_cfg->basic_cfg.end_time   = ((p_prot->point_arr[i].end_time_h << 8)&0xFF00)   + p_prot->point_arr[i].end_time_l;

        p_point_cfg->paint.hsv.hue   = p_prot->point_arr[i].dec_hue_h*100 + p_prot->point_arr[i].dec_hue_l;
        p_point_cfg->paint.hsv.sat   = LIG_PERCENT_TO_INT(p_prot->point_arr[i].per_sat, LIGHT_COLOR_RESOLUTION);
        p_point_cfg->paint.hsv.val   = LIG_PERCENT_TO_INT(p_prot->point_arr[i].per_val, LIGHT_COLOR_RESOLUTION);
        p_point_cfg->paint.bt.bright = LIG_PERCENT_TO_INT(p_prot->point_arr[i].per_bright, LIGHT_COLOR_RESOLUTION);
        p_point_cfg->paint.bt.temper = LIG_PERCENT_TO_INT(p_prot->point_arr[i].per_temper, LIGHT_COLOR_RESOLUTION);

        if(p_point_cfg->paint.hsv.val) {
            p_point_cfg->paint.mode = LIGHT_PAINT_MODE_COLOR;
        }else if(p_point_cfg->paint.bt.bright){
            p_point_cfg->paint.mode = LIGHT_PAINT_MODE_WHITE;
        }else {
            p_point_cfg->paint.mode = LIGHT_PAINT_MODE_INVALID;
        }
    } 

    *p_random_cfg = p_cfg;

    return OPRT_OK;
}

#endif