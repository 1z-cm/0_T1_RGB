/**
 * @file app_dimmer_paint.c
 * @author www.tuya.com
 * @brief app_light_dimming module is used to
 * @version 0.1
 * @date 2022-08-11
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */
#include "ty_sys.h"
#include "tuya_app_config.h"

#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT)
#include "tdu_light_types.h"
#include "tdl_dimmer_manage.h"

#include "tbs_math_tools.h"
#include "tbs_light_color_converter.h"
#include "tfm_color_shade.h"

#include "app_dimmer_paint_protocol.h"
#include "app_dimmer_paint.h"
/***********************************************************
*************************micro define***********************
***********************************************************/
#define COLOR_HSV_STR_LENGTH                13

#define PAINT_BRIGHT_MIN_PERCENT            (1u)
#define PAINT_BRIGHT_MIN                    (LIGHT_COLOR_RESOLUTION*PAINT_BRIGHT_MIN_PERCENT)/100

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef struct {
    BOOL_T                is_running;
    LIGHT_CTRL_HANDLE     color_hdl;
    LIGHT_PAINT_T         paint;
    UINT_T                shade_time_ms;
    TFM_SHADE_HANDEL_T    shade_hdl;
    BOOL_T               white_color_coexist;
}DIMMER_PAINT_INFO_T;

#pragma pack(1)
typedef struct {
    USHORT_T red;
    USHORT_T green;
    USHORT_T blue;
}RGB_FLASH_T;

typedef struct {
    USHORT_T          bright;
    USHORT_T          temper;
    RGB_FLASH_T       rgb;
    USHORT_T          hue;
    USHORT_T          sat;
    USHORT_T          val;
    UCHAR_T           realtime_dp[COLOR_HSV_STR_LENGTH];
}DIMMER_PAINT_FLASH_T;

#pragma pack()
/***********************************************************
***********************variable define**********************
***********************************************************/
STATIC BOOL_T sg_is_init = FALSE;
STATIC TDL_DIMMER_HANDLE  sg_dimmer_hdl = NULL;
STATIC DIMMER_PAINT_INFO_T sg_dimmer_paint = {
    .shade_time_ms = DIMMING_DEFAULT_GRADUAL_TIME,
    #if defined(ENABLE_LIGHT_WHITE_COLOR_COEXIST) && (ENABLE_LIGHT_WHITE_COLOR_COEXIST)
    .white_color_coexist = ENABLE_LIGHT_WHITE_COLOR_COEXIST,
    #else
    .white_color_coexist = FALSE,
    #endif
};
STATIC MIXED_BIT_T sg_mixed_bit = {0};
/***********************************************************
***********************function define**********************
***********************************************************/
#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)

STATIC VOID __dimming_hsvbt_save_cb(CHAR_T *p_key, VOID_T *arg)
{
    OPERATE_RET rt = OPRT_OK;
    DIMMER_PAINT_FLASH_T *p_save = NULL;

    p_save = (DIMMER_PAINT_FLASH_T *)tal_malloc(SIZEOF(DIMMER_PAINT_FLASH_T));
    if(NULL == p_save) {
        return;
    }
    memset((UCHAR_T *)p_save, 0x00,SIZEOF(DIMMER_PAINT_FLASH_T));

    p_save->bright = sg_dimmer_paint.paint.bt.bright;
    p_save->temper = sg_dimmer_paint.paint.bt.temper;
    p_save->hue    = sg_dimmer_paint.paint.hsv.hue;
    p_save->sat    = sg_dimmer_paint.paint.hsv.sat;
    p_save->val    = sg_dimmer_paint.paint.hsv.val;

    TUYA_CALL_ERR_LOG(tbl_light_write_data(LIG_KEY_DIMMER_PAINT, (UCHAR_T *)p_save, SIZEOF(DIMMER_PAINT_FLASH_T)));

    tal_free(p_save), p_save = NULL;

    return;
}


STATIC VOID __dimming_mixed_save_cb(CHAR_T *p_key, VOID_T *arg)
{
    OPERATE_RET rt = OPRT_OK;

    TUYA_CALL_ERR_LOG(tbl_light_write_data(LIG_KEY_DIMMER_MIXED, (UCHAR_T *)&sg_mixed_bit, SIZEOF(MIXED_BIT_T)));

    return;
}

/**
 * @berief: recover memory data 
 * 
 * @param none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_paint_recover_memory_data(VOID_T)
{
    INT_T read_len = 0;
    DIMMER_PAINT_FLASH_T *p_save = NULL;

    if(FALSE == sg_is_init){
        TAL_PR_ERR("please init dimmer paint first");
        return OPRT_COM_ERROR;
    }

    p_save = (DIMMER_PAINT_FLASH_T *)tal_malloc(SIZEOF(DIMMER_PAINT_FLASH_T));
    if(NULL == p_save) {
        return OPRT_MALLOC_FAILED;
    }
    memset((UCHAR_T *)p_save, 0x00,SIZEOF(DIMMER_PAINT_FLASH_T));

    read_len = tbl_light_read_data(LIG_KEY_DIMMER_PAINT, (UCHAR_T *)p_save, SIZEOF(DIMMER_PAINT_FLASH_T));
    if(0 == read_len || (0 == p_save->val && 0 == p_save->bright)){
        TAL_PR_DEBUG("read memory failed, use default paint param");
        tbl_light_start_write_timer(LIG_KEY_DIMMER_PAINT);
        goto EXIT;
    }

    sg_dimmer_paint.paint.bt.bright  = p_save->bright;                              
    sg_dimmer_paint.paint.bt.temper  = p_save->temper;     
    sg_dimmer_paint.paint.hsv.hue    = p_save->hue;  
    sg_dimmer_paint.paint.hsv.sat    = p_save->sat;   
    sg_dimmer_paint.paint.hsv.val    = p_save->val;  

    sg_dimmer_paint.paint.bt.bright = (sg_dimmer_paint.paint.bt.bright < PAINT_BRIGHT_MIN) ? PAINT_BRIGHT_MIN : sg_dimmer_paint.paint.bt.bright;
    sg_dimmer_paint.paint.hsv.val   = (sg_dimmer_paint.paint.hsv.val < PAINT_BRIGHT_MIN) ? PAINT_BRIGHT_MIN : sg_dimmer_paint.paint.hsv.val;

    sg_dimmer_paint.paint.mode = (sg_dimmer_paint.paint.hsv.val) ? LIGHT_PAINT_MODE_COLOR : LIGHT_PAINT_MODE_WHITE;

    EXIT:
#if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR)
    read_len = tbl_light_read_data(LIG_KEY_DIMMER_MIXED, (UCHAR_T *)&sg_mixed_bit, SIZEOF(MIXED_BIT_T));
    if(0 == read_len) {
        //保存混光默认值
        TAL_PR_DEBUG("read mixed failed, use default mixed param");
        tbl_light_start_write_timer(LIG_KEY_DIMMER_MIXED);
    }
#endif
    tal_free(p_save), p_save = NULL;

    return OPRT_OK;
}

#endif

/**
 * @brief       设置默认调光调色参数
 *
 * 
 * @return none
 */
STATIC VOID_T __app_dimmer_set_default_param(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    COLOR_HSV_T def_hsv = {0,0,0};

    TUYA_CALL_ERR_LOG(tbs_light_convert_get_default_hsv(sg_dimmer_paint.color_hdl, &def_hsv));
    sg_dimmer_paint.paint.mode = (def_hsv.val) ? LIGHT_PAINT_MODE_COLOR : LIGHT_PAINT_MODE_WHITE;

    if(LIGHT_PAINT_MODE_WHITE == sg_dimmer_paint.paint.mode) {
        /*彩光的缓存值取红色*/
        TUYA_CALL_ERR_LOG(tbs_light_color_enum_convert_hsv(sg_dimmer_paint.color_hdl, \
                                                           LIGHT_COLOR_R, \
                                                           &sg_dimmer_paint.paint.hsv));
        /*白光的缓存值取默认值*/
        TUYA_CALL_ERR_LOG(tbs_light_convert_get_default_bt(sg_dimmer_paint.color_hdl, \
                                                           &sg_dimmer_paint.paint.bt.bright,\
                                                           &sg_dimmer_paint.paint.bt.temper));
    #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR)
        sg_mixed_bit.white_on = 1;
        sg_mixed_bit.color_on = 0;
        sg_mixed_bit.mixed_func_enable = 1;
    #endif
    }else {
        /*彩光/白光的缓存值均取默认值*/
        memcpy(&sg_dimmer_paint.paint.hsv, &def_hsv, SIZEOF(COLOR_HSV_T));
        TUYA_CALL_ERR_LOG(tbs_light_convert_get_default_bt(sg_dimmer_paint.color_hdl, \
                                                          &sg_dimmer_paint.paint.bt.bright,\
                                                          &sg_dimmer_paint.paint.bt.temper));
    #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR)
        sg_mixed_bit.white_on = 0;
        sg_mixed_bit.color_on = 1;
        sg_mixed_bit.mixed_func_enable = 1;
    #endif
    }

    return;
}

STATIC LIGHT_CTRL_HANDLE __app_get_no_gamma_color_hdl(VOID_T)
{
    STATIC BOOL_T s_is_init =  FALSE;
    LIGHT_CTRL_HANDLE color_hdl = NULL;

    if(FALSE == s_is_init) {
        LIGHT_CTRL_CFG_T light_ctrl_cfg;
        LIGHT_COLOR_CFG_T color_cfg;
        LIGHT_WHITE_CFG_T white_cfg;

        memset((UCHAR_T *)&light_ctrl_cfg, 0x00, SIZEOF(LIGHT_CTRL_CFG_T));
        memset((UCHAR_T *)&color_cfg,      0x00, SIZEOF(LIGHT_COLOR_CFG_T));
        memset((UCHAR_T *)&white_cfg,      0x00, SIZEOF(LIGHT_WHITE_CFG_T));

        color_cfg.power.max_pct = 300;
        color_cfg.bright.max_pct = 100;
        color_cfg.bright.min_pct = 10;
        color_cfg.fun_sw.gamma_corr_en = FALSE;
        color_cfg.fun_sw.power_limit_en = TRUE;

        white_cfg.power.max_pct = 100;
        white_cfg.bright.max_pct = 100;
        white_cfg.bright.min_pct = 10;

        light_ctrl_cfg.dev_tp = LIGHT_DEV_TP_RGBCW;
        light_ctrl_cfg.data_max = 1000;
        light_ctrl_cfg.color = &color_cfg;
        light_ctrl_cfg.white = &white_cfg;

        tbs_light_color_converter_init("no_gamma", &light_ctrl_cfg);    

        s_is_init = TRUE;
    }

    tbs_light_color_converter_find("no_gamma", &color_hdl);

    return color_hdl;
}

STATIC VOID_T __app_dimming_shade_step_cb(TFM_SHADE_HANDEL_T handle, LIGHT_RGBCW_T *src_rgbcw, LIGHT_RGBCW_T *curr_rgbcw, \
                                        LIGHT_RGBCW_T *target_rgbcw, UCHAR_T num, UCHAR_T shade_color, VOID_T*arg)
{
    tdl_dimmer_output_for_shade(sg_dimmer_hdl, src_rgbcw, curr_rgbcw, target_rgbcw);
}

STATIC VOID_T __app_dimmer_set_rgbcw(UINT_T gradual_time, LIGHT_RGBCW_T *p_rgbcw)
{
    LIGHT_RGBCW_T curr_rgbcw = {0,0,0,0,0};

    if(TRUE == tfm_is_color_shade_task_running(sg_dimmer_paint.shade_hdl)) {
        tfm_color_shade_task_stop(sg_dimmer_paint.shade_hdl);
    }

    if(gradual_time != 0) {
        tdl_dimmer_get_current_rgbcw(sg_dimmer_hdl, &curr_rgbcw);

        tfm_color_shade_task_start(sg_dimmer_paint.shade_hdl, &curr_rgbcw, p_rgbcw, 1, gradual_time);
    }else {
        tdl_dimmer_output(sg_dimmer_hdl, p_rgbcw);
    }   

    return;
}

/**
 * @berief: 白光彩光共存参数设置
 * 
 * @param is_coexist   是否共存
 * 
 * @retval: none
 */
VOID_T app_dimmer_paint_set_white_color_coexist_param(BOOL_T is_coexist)
{
    sg_dimmer_paint.white_color_coexist = is_coexist;
    return;
}


/**
 * @berief: 获取白光彩光是否共存
 * 
 * @param none   
 * 
 * @retval: TRUE: 共存   FALSE: 不共存
 */
BOOL_T app_dimmer_paint_get_white_color_coexist(VOID_T)
{
    return sg_dimmer_paint.white_color_coexist;
}


/**
 * @berief: dimmer paint init
 * 
 * @param none
 * 
 * @retval: OPERATE_RET
 */
OPERATE_RET app_dimmer_paint_init(VOID)
{
    OPERATE_RET rt = OPRT_OK;

    if(TRUE == sg_is_init){
        TAL_PR_NOTICE("dimmer paint already init");
        return OPRT_OK;
    }

    /*create gradual dimming task*/
    TUYA_CALL_ERR_RETURN(tfm_color_shade_task_create(1, __app_dimming_shade_step_cb, NULL, LIGHT_CTRL_TYPE_RGBCW,\
                                                     LIGHT_COLOR_RESOLUTION, &sg_dimmer_paint.shade_hdl));

    /*get device handle*/
    TUYA_CALL_ERR_RETURN(tdl_dimmer_find(LIGHT_DEV_NAME, &sg_dimmer_hdl));

    /*get default color*/
    TUYA_CALL_ERR_RETURN(tbs_light_color_converter_find(LIGHT_DEV_NAME, &sg_dimmer_paint.color_hdl));
    
    __app_dimmer_set_default_param();

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    TUYA_CALL_ERR_RETURN(tbl_light_create_write_timer(LIG_KEY_DIMMER_PAINT, __dimming_hsvbt_save_cb, NULL));
    TUYA_CALL_ERR_RETURN(tbl_light_create_write_timer(LIG_KEY_DIMMER_MIXED, __dimming_mixed_save_cb, NULL));
#endif

    sg_is_init = TRUE;

    TAL_PR_INFO("dimmer paint init ok");

    return rt;
}

#if defined(ENABLE_DIMMING_PAINT_COLOR_CONTROL) && (ENABLE_DIMMING_PAINT_COLOR_CONTROL)
/**
 * @brief        设置彩光
 *
 * @param[in] : p_hsv    彩光参数
 *
 * @return none
 */
VOID_T app_dimmer_paint_color(COLOR_HSV_T *p_hsv)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_RGBCW_T rgbcw = {0,0,0,0,0};

    TY_APP_PARAM_CHECK_NO_RET(p_hsv != NULL);
    TY_APP_PARAM_CHECK_NO_RET(TRUE == sg_is_init);
    TY_APP_PARAM_CHECK_NO_RET(p_hsv->val >= PAINT_BRIGHT_MIN);

    memcpy(&sg_dimmer_paint.paint.hsv, p_hsv, SIZEOF(COLOR_HSV_T));
    sg_dimmer_paint.paint.mode = LIGHT_PAINT_MODE_COLOR;

    TUYA_CALL_ERR_LOG(app_dimmer_paint_upload(&sg_dimmer_paint.paint.hsv,\
                                            APP_DIMMER_COLOR_VAL_MASK, \
                                            APP_DIMMER_COLOR_VAL_MASK));

    TUYA_CALL_ERR_LOG(tbs_light_hsv_convert_rgbcw(sg_dimmer_paint.color_hdl, p_hsv, &rgbcw));
    __app_dimmer_set_rgbcw(sg_dimmer_paint.shade_time_ms, &rgbcw);

    sg_dimmer_paint.is_running = TRUE;

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    TUYA_CALL_ERR_LOG(tbl_light_start_write_timer(LIG_KEY_DIMMER_PAINT));
#endif  

    return;
}

/**
 * @brief        彩光实时控制
 *
 * @param[in]  p_hsv          彩光颜色参数
 * @param[in]  shade_time_ms  渐变时间
 *
 * @return none
 */
VOID_T app_dimmer_realtime_paint_color(COLOR_HSV_T *p_hsv, UINT_T shade_time_ms)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_RGBCW_T rgbcw = {0,0,0,0,0};

    TY_APP_PARAM_CHECK_NO_RET(p_hsv != NULL);
    TY_APP_PARAM_CHECK_NO_RET(TRUE == sg_is_init);

    shade_time_ms = (APP_PAINT_SHADE_DEF_TIME == shade_time_ms) ? sg_dimmer_paint.shade_time_ms : shade_time_ms;

    tfm_color_shade_set_shade_time_type(sg_dimmer_paint.shade_hdl, TFM_TARGET_SHADE_TIME);
    TUYA_CALL_ERR_LOG(tbs_light_hsv_convert_rgbcw(sg_dimmer_paint.color_hdl, p_hsv, &rgbcw));
    __app_dimmer_set_rgbcw(shade_time_ms, &rgbcw);
    tfm_color_shade_set_shade_time_type(sg_dimmer_paint.shade_hdl, TFM_MAXINUM_SHADE_TIME);

    return;
}

/**
 * @berief:    用于彩光 gamma 调试
 * 
 * @param[in]  p_hsv          彩光颜色参数
 * @param[in]  shade_time_ms  渐变时间
 *
 * @return none
 */
VOID_T app_dimmer_gamma_debug_color(COLOR_HSV_T *p_hsv, UINT_T shade_time_ms)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_RGBCW_T rgbcw = {0,0,0,0,0};
    LIGHT_CTRL_HANDLE no_gamma_color_hdl = NULL;

    TY_APP_PARAM_CHECK_NO_RET(p_hsv != NULL);
    TY_APP_PARAM_CHECK_NO_RET(TRUE == sg_is_init);
    TY_APP_PARAM_CHECK_NO_RET(p_hsv->val >= PAINT_BRIGHT_MIN);

    no_gamma_color_hdl = __app_get_no_gamma_color_hdl();
    if(NULL == no_gamma_color_hdl) {
        TAL_PR_ERR("get no gamma color hdl error");
        return;
    }
    
    tfm_color_shade_set_shade_time_type(sg_dimmer_paint.shade_hdl, TFM_TARGET_SHADE_TIME);
    TUYA_CALL_ERR_LOG(tbs_light_hsv_convert_rgbcw(no_gamma_color_hdl, p_hsv, &rgbcw));
    __app_dimmer_set_rgbcw(shade_time_ms, &rgbcw);
    tfm_color_shade_set_shade_time_type(sg_dimmer_paint.shade_hdl, TFM_MAXINUM_SHADE_TIME);

    return;
}

#endif

#if defined(ENABLE_DIMMING_PAINT_WHITE_CONTROL) && (ENABLE_DIMMING_PAINT_WHITE_CONTROL)
/**
 * @brief        设置白光
 *
 * @param[in] : bright    亮度   APP_DIMMER_COLOR_VAL_MASK 该值不设置
 * @param[in] : temper    色温   APP_DIMMER_COLOR_VAL_MASK 该值不设置
 *
 * @return none
 */
VOID_T app_dimmer_paint_white(USHORT_T bright, USHORT_T temper)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_RGBCW_T rgbcw = {0,0,0,0,0};

    TY_APP_PARAM_CHECK_NO_RET(TRUE == sg_is_init);
    TY_APP_PARAM_CHECK_NO_RET((bright != APP_DIMMER_COLOR_VAL_MASK) || (temper != APP_DIMMER_COLOR_VAL_MASK));
    TY_APP_PARAM_CHECK_NO_RET(bright >= PAINT_BRIGHT_MIN);

    if(bright != APP_DIMMER_COLOR_VAL_MASK) {
        sg_dimmer_paint.paint.bt.bright = bright;
    }

    if(temper != APP_DIMMER_COLOR_VAL_MASK) {
        sg_dimmer_paint.paint.bt.temper = temper;
    }

    TUYA_CALL_ERR_LOG(app_dimmer_paint_upload(NULL, \
                                              sg_dimmer_paint.paint.bt.bright, \
                                              sg_dimmer_paint.paint.bt.temper));

    TUYA_CALL_ERR_LOG(tbs_light_bt_convert_rgbcw(sg_dimmer_paint.color_hdl, sg_dimmer_paint.paint.bt.bright, sg_dimmer_paint.paint.bt.temper , &rgbcw));
    __app_dimmer_set_rgbcw(sg_dimmer_paint.shade_time_ms, &rgbcw);

    sg_dimmer_paint.paint.mode = LIGHT_PAINT_MODE_WHITE;

    sg_dimmer_paint.is_running = TRUE;

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    TUYA_CALL_ERR_LOG(tbl_light_start_write_timer(LIG_KEY_DIMMER_PAINT));
#endif  

    return;
}


/**
 * @brief        白光实时控制
 *
 * @param[in]  p_bt           白光颜色参数
 * @param[in]  shade_time_ms  渐变时间
 *
 * @return none
 */
VOID_T app_dimmer_realtime_paint_white(WHITE_BT_T *p_bt, UINT_T shade_time_ms)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_RGBCW_T rgbcw = {0,0,0,0,0};

    TY_APP_PARAM_CHECK_NO_RET(p_bt != NULL);
    TY_APP_PARAM_CHECK_NO_RET(TRUE == sg_is_init);

    shade_time_ms = (APP_PAINT_SHADE_DEF_TIME == shade_time_ms) ? sg_dimmer_paint.shade_time_ms : shade_time_ms;

    tfm_color_shade_set_shade_time_type(sg_dimmer_paint.shade_hdl, TFM_TARGET_SHADE_TIME);
    TUYA_CALL_ERR_LOG(tbs_light_bt_convert_rgbcw(sg_dimmer_paint.color_hdl, p_bt->bright, p_bt->temper, &rgbcw));
    __app_dimmer_set_rgbcw(shade_time_ms, &rgbcw);
    tfm_color_shade_set_shade_time_type(sg_dimmer_paint.shade_hdl, TFM_MAXINUM_SHADE_TIME);

    return;
}

/**
 * @berief:    用于白光 gamma 调试
 * 
 * @param[in] : p_bt           白光颜色参数
 * @param[in] : shade_time_ms  渐变时间
 *
 * @return none
 */
VOID_T app_dimmer_gamma_debug_white(WHITE_BT_T *p_bt, UINT_T shade_time_ms)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_RGBCW_T rgbcw = {0,0,0,0,0};
    LIGHT_CTRL_HANDLE no_gamma_color_hdl = NULL;

    TY_APP_PARAM_CHECK_NO_RET(p_bt != NULL);
    TY_APP_PARAM_CHECK_NO_RET(TRUE == sg_is_init);
    TY_APP_PARAM_CHECK_NO_RET(p_bt->bright >= PAINT_BRIGHT_MIN);

    no_gamma_color_hdl = __app_get_no_gamma_color_hdl();
    if(NULL == no_gamma_color_hdl) {
        TAL_PR_ERR("get no gamma color hdl error");
        return;
    }

    TUYA_CALL_ERR_LOG(tbs_light_bt_convert_rgbcw(no_gamma_color_hdl, p_bt->bright, p_bt->temper, &rgbcw));
    __app_dimmer_set_rgbcw(shade_time_ms, &rgbcw);

    return;
}

#endif


/**
 * @brief        白彩光同时实时控制
 *
 * @param[in]  p_hsv          彩光颜色参数
 * @param[in]  p_bt           白光颜色参数
 * @param[in]  shade_time_ms  渐变时间
 *
 * @return none
 */
VOID_T app_dimmer_realtime_paint(COLOR_HSV_T *p_hsv, WHITE_BT_T *p_bt, UINT_T shade_time_ms)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_RGBCW_T rgbcw = {0,0,0,0,0};

    TY_APP_PARAM_CHECK_NO_RET(p_hsv != NULL);
    TY_APP_PARAM_CHECK_NO_RET(p_bt != NULL);
    TY_APP_PARAM_CHECK_NO_RET(TRUE == sg_is_init);

    tfm_color_shade_set_shade_time_type(sg_dimmer_paint.shade_hdl, TFM_TARGET_SHADE_TIME);
    TUYA_CALL_ERR_LOG(tbs_light_hsv_convert_rgbcw(sg_dimmer_paint.color_hdl, p_hsv, &rgbcw));
    TUYA_CALL_ERR_LOG(tbs_light_bt_convert_rgbcw(sg_dimmer_paint.color_hdl, p_bt->bright, p_bt->temper, &rgbcw));
    __app_dimmer_set_rgbcw(shade_time_ms, &rgbcw);
    tfm_color_shade_set_shade_time_type(sg_dimmer_paint.shade_hdl, TFM_MAXINUM_SHADE_TIME);

    return;
}


/**
 * @brief      退出调光调色
 *
 * @param none
 *
 * @return TRUE : 正在运行  FALSE: 不在运行
 */
VOID_T app_dimmer_exit_paint(VOID_T)
{
    TY_APP_PARAM_CHECK_NO_RET(TRUE == sg_is_init);

    if(FALSE == sg_dimmer_paint.is_running) {
        return ;
    }

    if(TRUE == tfm_is_color_shade_task_running(sg_dimmer_paint.shade_hdl)) {
        tfm_color_shade_task_stop(sg_dimmer_paint.shade_hdl);
    }

    sg_dimmer_paint.is_running = FALSE;

    return;
}

/**
 * @brief        是否处于调光调色中
 *
 * @param[in] : 
 *
 * @return TRUE : 正在运行  FALSE: 不在运行
 */
BOOL_T app_dimmer_paint_is_running(VOID_T)
{
    return sg_dimmer_paint.is_running;
}

/**
 * @brief       恢复调光调色的颜色
 *
 * @param[in]  paint_mode     白光/彩光模式
 * @param[in]  shade_time_ms  渐变调光的颜色
 *                            APP_PAINT_SHADE_DEF_TIME 使用默认的调光调色渐变时间
 * 
 * @return none
 */
VOID_T app_dimmer_recover_paint(LIGHT_PAINT_MODE_E paint_mode, UINT_T shade_time_ms)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_RGBCW_T rgbcw = {0,0,0,0,0};

    TY_APP_PARAM_CHECK_NO_RET(TRUE == sg_is_init);

    if(LIGHT_PAINT_MODE_WHITE == paint_mode) {
        TUYA_CALL_ERR_LOG(tbs_light_bt_convert_rgbcw(sg_dimmer_paint.color_hdl, sg_dimmer_paint.paint.bt.bright,\
                                                     sg_dimmer_paint.paint.bt.temper, &rgbcw));  
    }else if(LIGHT_PAINT_MODE_COLOR == paint_mode) {
        TUYA_CALL_ERR_LOG(tbs_light_hsv_convert_rgbcw(sg_dimmer_paint.color_hdl, &sg_dimmer_paint.paint.hsv, &rgbcw));
    }else if(LIGHT_PAINT_MODE_WHITE_COLOR == paint_mode) {
        TUYA_CALL_ERR_LOG(tbs_light_bt_convert_rgbcw(sg_dimmer_paint.color_hdl, sg_dimmer_paint.paint.bt.bright,\
                                                     sg_dimmer_paint.paint.bt.temper, &rgbcw));  
        TUYA_CALL_ERR_LOG(tbs_light_hsv_convert_rgbcw(sg_dimmer_paint.color_hdl, &sg_dimmer_paint.paint.hsv, &rgbcw));
    }else{
        TAL_PR_ERR("paint mode error");
        return;
    }

    sg_dimmer_paint.paint.mode = paint_mode;

    shade_time_ms = (APP_PAINT_SHADE_DEF_TIME == shade_time_ms) ? sg_dimmer_paint.shade_time_ms : shade_time_ms;

    __app_dimmer_set_rgbcw(shade_time_ms, &rgbcw);

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    TUYA_CALL_ERR_LOG(tbl_light_start_write_timer(LIG_KEY_DIMMER_PAINT));
#endif 

    app_dimmer_paint_syn();

    sg_dimmer_paint.is_running = TRUE;

    return;
}

/**
 * @brief   同步调光调色状态
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_paint_syn(VOID_T)
{
    app_dimmer_paint_upload(&sg_dimmer_paint.paint.hsv, \
                            sg_dimmer_paint.paint.bt.bright,\
                            sg_dimmer_paint.paint.bt.temper);
    return;
}

/**
 * @brief 清除调光调色数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_paint_reset_data(VOID_T)
{
    TY_APP_PARAM_CHECK_NO_RET(TRUE == sg_is_init);

    app_dimmer_exit_paint();

    __app_dimmer_set_default_param();

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    tbl_light_cancel_write_timer(LIG_KEY_DIMMER_PAINT);
    tbl_light_erase_data(LIG_KEY_DIMMER_PAINT);

#if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR)
    tbl_light_cancel_write_timer(LIG_KEY_DIMMER_MIXED);
    tbl_light_erase_data(LIG_KEY_DIMMER_MIXED);
#endif
#endif

    return;
}

/**
 * @brief 恢复默认调光调色数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_paint_recover_default_data(VOID_T)
{
    TY_APP_PARAM_CHECK_NO_RET(TRUE == sg_is_init);

    __app_dimmer_set_default_param();

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    tbl_light_start_write_timer(LIG_KEY_DIMMER_PAINT);

#if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR)
    tbl_light_start_write_timer(LIG_KEY_DIMMER_MIXED);
#endif

#endif

    return;
}

/**
 * @brief       控制颜色显示
 *
 * @param[in]  p_paint         颜色参数
 * @param[in]  shade_time_ms   渐变调光的颜色
 *                             APP_PAINT_SHADE_DEF_TIME 使用默认的调光调色渐变时间
 * @param[in]  is_upload       是否需要上报
 * @param[in]  is_save         是否需要保存
 * 
 * @return none
 */
VOID_T app_dimmer_ctrl_paint_color(LIGHT_PAINT_T *p_paint, UINT_T shade_time_ms, BOOL_T is_upload, BOOL_T is_save)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_RGBCW_T rgbcw = {0,0,0,0,0};

    TY_APP_PARAM_CHECK_NO_RET(p_paint != NULL);
    TY_APP_PARAM_CHECK_NO_RET(TRUE == sg_is_init);

    if(LIGHT_PAINT_MODE_WHITE == p_paint->mode) {
        // TAL_PR_NOTICE("bright=%d", p_paint->bt.bright);
        TY_APP_PARAM_CHECK_NO_RET(p_paint->bt.bright >= PAINT_BRIGHT_MIN);

        TUYA_CALL_ERR_LOG(tbs_light_bt_convert_rgbcw(sg_dimmer_paint.color_hdl, p_paint->bt.bright, p_paint->bt.temper, &rgbcw));

        if(TRUE == is_upload) {
            app_dimmer_paint_upload(NULL, p_paint->bt.bright, p_paint->bt.temper);
        }

        sg_dimmer_paint.paint.bt.bright = p_paint->bt.bright;
        sg_dimmer_paint.paint.bt.temper = p_paint->bt.temper;
        sg_dimmer_paint.paint.mode = LIGHT_PAINT_MODE_WHITE;
    } else {
        TY_APP_PARAM_CHECK_NO_RET(p_paint->hsv.val >= PAINT_BRIGHT_MIN);

        TUYA_CALL_ERR_LOG(tbs_light_hsv_convert_rgbcw(sg_dimmer_paint.color_hdl, &p_paint->hsv, &rgbcw));

        if(TRUE == is_upload) {
            app_dimmer_paint_upload(&p_paint->hsv, APP_DIMMER_COLOR_VAL_MASK, APP_DIMMER_COLOR_VAL_MASK);
        }

        memcpy(&sg_dimmer_paint.paint.hsv, &p_paint->hsv, SIZEOF(COLOR_HSV_T));
        sg_dimmer_paint.paint.mode = LIGHT_PAINT_MODE_COLOR;
    }

    shade_time_ms = (APP_PAINT_SHADE_DEF_TIME == shade_time_ms) ? sg_dimmer_paint.shade_time_ms : shade_time_ms;

    __app_dimmer_set_rgbcw(shade_time_ms, &rgbcw);

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    if(TRUE == is_save) {
        TUYA_CALL_ERR_LOG(tbl_light_start_write_timer(LIG_KEY_DIMMER_PAINT));
    }
#endif  

    sg_dimmer_paint.is_running = TRUE;

    return;
}

/**
 * @brief       获取当前颜色参数
 *
 * @param[out]  p_paint         颜色参数
 * 
 * @return none
 */
VOID_T app_dimmer_get_paint_color(OUT LIGHT_PAINT_T *p_paint)
{
    TY_APP_PARAM_CHECK_NO_RET(p_paint != NULL);

    memcpy(p_paint, &sg_dimmer_paint.paint, SIZEOF(LIGHT_PAINT_T));

    return;
}

/**
 * @brief        设置缓存的色彩参数
 *
 * @param[in]  p_hsv    彩光参数
 * @param[in]  is_upload       是否需要上报
 * @param[in]  is_save         是否需要保存
 * 
 * @return none
 */
VOID_T app_dimmer_set_cache_paint(LIGHT_PAINT_T *p_paint, BOOL_T is_upload, BOOL_T is_save)
{
    OPERATE_RET rt = OPRT_OK;

    TY_APP_PARAM_CHECK_NO_RET(p_paint != NULL);
    TY_APP_PARAM_CHECK_NO_RET(TRUE == sg_is_init);

    if(LIGHT_PAINT_MODE_WHITE == p_paint->mode) {
        if(p_paint->bt.bright < PAINT_BRIGHT_MIN){
            p_paint->bt.bright = PAINT_BRIGHT_MIN;
        }

        if(p_paint->bt.bright != APP_DIMMER_COLOR_VAL_MASK) {
            sg_dimmer_paint.paint.bt.bright = p_paint->bt.bright;
        }

        if(p_paint->bt.temper != APP_DIMMER_COLOR_VAL_MASK) {
            sg_dimmer_paint.paint.bt.temper = p_paint->bt.temper; 
        }
        sg_dimmer_paint.paint.mode = LIGHT_PAINT_MODE_WHITE;
    }else if(LIGHT_PAINT_MODE_COLOR == p_paint->mode){
        if(p_paint->hsv.val < PAINT_BRIGHT_MIN) {
            p_paint->hsv.val = PAINT_BRIGHT_MIN;
        }

        memcpy(&sg_dimmer_paint.paint.hsv, &p_paint->hsv, SIZEOF(COLOR_HSV_T));
        sg_dimmer_paint.paint.mode = LIGHT_PAINT_MODE_COLOR;
    }else if(LIGHT_PAINT_MODE_WHITE_COLOR == p_paint->mode){
        if(p_paint->bt.bright < PAINT_BRIGHT_MIN){
            p_paint->bt.bright = PAINT_BRIGHT_MIN;
        }
        if(p_paint->hsv.val < PAINT_BRIGHT_MIN) {
            p_paint->hsv.val = PAINT_BRIGHT_MIN;
        }
        if(p_paint->bt.bright != APP_DIMMER_COLOR_VAL_MASK) {
            sg_dimmer_paint.paint.bt.bright = p_paint->bt.bright;
        }

        if(p_paint->bt.temper != APP_DIMMER_COLOR_VAL_MASK) {
            sg_dimmer_paint.paint.bt.temper = p_paint->bt.temper; 
        }
        memcpy(&sg_dimmer_paint.paint.hsv, &p_paint->hsv, SIZEOF(COLOR_HSV_T));
        sg_dimmer_paint.paint.mode = LIGHT_PAINT_MODE_WHITE_COLOR;
    }else{
        TAL_PR_ERR("cache paint mode error");
        return;
    }

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    if(TRUE == is_save) {
        TUYA_CALL_ERR_LOG(tbl_light_start_write_timer(LIG_KEY_DIMMER_PAINT));
    }
#endif  

    if(is_upload) {
        app_dimmer_paint_syn();
    }

    return;
}

#if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR)
/**
 * @brief        设置混光参数
 *
 * @param[in]  p_mixed    混光参数
 * 
 * @return none
 */
VOID_T app_dimmer_set_mixed(DIMMER_MIXED_CFG_T *p_mixed)
{
    OPERATE_RET rt = OPRT_OK;

    if(NULL == p_mixed) {
        return;
    }

    memcpy(&sg_mixed_bit, &p_mixed->bit, SIZEOF(MIXED_BIT_T));

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    TUYA_CALL_ERR_LOG(tbl_light_start_write_timer(LIG_KEY_DIMMER_MIXED));
#endif

    app_dimming_mixed_upload(p_mixed);
    return;
}


/**
 * @brief        设置混光控制位(不上报)
 *
 * @param[in]  p_mixed_bit    混光控制位参数
 * @param[in]  is_save        是否需要保存
 * 
 * @return none
 */
VOID_T app_dimmer_set_mixed_bit(MIXED_BIT_T *p_mixed_bit, BOOL_T is_save)
{
    OPERATE_RET rt = OPRT_OK;

    if(NULL == p_mixed_bit) {
        return;
    }

    memcpy(&sg_mixed_bit, p_mixed_bit, SIZEOF(MIXED_BIT_T));

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    if(is_save){
        TUYA_CALL_ERR_LOG(tbl_light_start_write_timer(LIG_KEY_DIMMER_MIXED));
    }
#endif

    return;
}

/**
 * @brief        获取混光参数
 *
 * @param[in]  p_mixed_bit    混光控制位
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_get_mixed_bit(MIXED_BIT_T *p_mixed_bit)
{
    if(NULL == p_mixed_bit) {
        return OPRT_INVALID_PARM;
    }

    memcpy(p_mixed_bit, &sg_mixed_bit, SIZEOF(MIXED_BIT_T));

    return OPRT_OK;
}


/**
 * @brief       控制混光显示
 *
 * @param[in]  p_paint         颜色参数
 * @param[in]  shade_time_ms   渐变调光的颜色
 *                             APP_PAINT_SHADE_DEF_TIME 使用默认的调光调色渐变时间
 * @param[in]  close_mode      1-关闭白光 2-关闭彩光 3-关闭白光彩光 other-不处理
 * @param[in]  is_upload       是否需要上报
 * @param[in]  is_save         是否需要保存
 * 
 * @return none
 */
VOID_T app_dimmer_mixed_ctrl_paint(LIGHT_PAINT_T *p_paint, LIGHT_PAINT_MODE_E close_mode, UINT_T shade_time_ms, BOOL_T is_upload, BOOL_T is_save) 
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_RGBCW_T cur_rgbcw = {0};
    LIGHT_RGBCW_T tar_rgbcw = {0};
    
    TY_APP_PARAM_CHECK_NO_RET(p_paint != NULL);
    TY_APP_PARAM_CHECK_NO_RET(TRUE == sg_is_init);

    tdl_dimmer_get_current_rgbcw(sg_dimmer_hdl, &cur_rgbcw);
    
    switch(p_paint->mode) {
        case LIGHT_PAINT_MODE_WHITE:
            TY_APP_PARAM_CHECK_NO_RET(p_paint->bt.bright >= PAINT_BRIGHT_MIN);
            
            TUYA_CALL_ERR_LOG(tbs_light_bt_convert_rgbcw(sg_dimmer_paint.color_hdl, p_paint->bt.bright, p_paint->bt.temper, &tar_rgbcw));
            tar_rgbcw.red = cur_rgbcw.red;
            tar_rgbcw.green = cur_rgbcw.green;
            tar_rgbcw.blue = cur_rgbcw.blue;

            if(is_upload) {
                app_dimmer_paint_upload(NULL, p_paint->bt.bright, p_paint->bt.temper);
            }

            sg_dimmer_paint.paint.bt.bright = p_paint->bt.bright;
            sg_dimmer_paint.paint.bt.temper = p_paint->bt.temper;
            break;

        case LIGHT_PAINT_MODE_COLOR:
            TY_APP_PARAM_CHECK_NO_RET(p_paint->hsv.val >= PAINT_BRIGHT_MIN);
            
            TUYA_CALL_ERR_LOG(tbs_light_hsv_convert_rgbcw(sg_dimmer_paint.color_hdl, &p_paint->hsv, &tar_rgbcw));
            tar_rgbcw.cold = cur_rgbcw.cold;
            tar_rgbcw.warm = cur_rgbcw.warm;

            if(is_upload) {
                app_dimmer_paint_upload(&p_paint->hsv, APP_DIMMER_COLOR_VAL_MASK, APP_DIMMER_COLOR_VAL_MASK);
            }

            memcpy(&sg_dimmer_paint.paint.hsv, &p_paint->hsv, sizeof(COLOR_HSV_T));
            break;

        case LIGHT_PAINT_MODE_WHITE_COLOR:
            TY_APP_PARAM_CHECK_NO_RET(p_paint->bt.bright >= PAINT_BRIGHT_MIN);
            TY_APP_PARAM_CHECK_NO_RET(p_paint->hsv.val >= PAINT_BRIGHT_MIN);
            
            TUYA_CALL_ERR_LOG(tbs_light_bt_convert_rgbcw(sg_dimmer_paint.color_hdl, p_paint->bt.bright, p_paint->bt.temper, &tar_rgbcw));
            TUYA_CALL_ERR_LOG(tbs_light_hsv_convert_rgbcw(sg_dimmer_paint.color_hdl, &p_paint->hsv, &tar_rgbcw));
            
            if(is_upload) {
                app_dimmer_paint_upload(NULL, p_paint->bt.bright, p_paint->bt.temper);
                app_dimmer_paint_upload(&p_paint->hsv, APP_DIMMER_COLOR_VAL_MASK, APP_DIMMER_COLOR_VAL_MASK);
            }
            memcpy(&sg_dimmer_paint.paint.hsv, &p_paint->hsv, sizeof(COLOR_HSV_T));
            sg_dimmer_paint.paint.bt.bright = p_paint->bt.bright;
            sg_dimmer_paint.paint.bt.temper = p_paint->bt.temper;
            break;
        
            default:
            break;
    }

    if(LIGHT_PAINT_MODE_WHITE == close_mode){
        tar_rgbcw.cold = 0;
        tar_rgbcw.warm = 0;
    }else if(LIGHT_PAINT_MODE_COLOR == close_mode) {
        tar_rgbcw.red = 0;
        tar_rgbcw.green = 0;
        tar_rgbcw.blue = 0;
    }else if(LIGHT_PAINT_MODE_WHITE_COLOR == close_mode) {
        memset(&tar_rgbcw, 0, sizeof(LIGHT_RGBCW_T));
    }

    if(LIGHT_PAINT_MODE_INVALID != p_paint->mode){
        sg_dimmer_paint.paint.mode = p_paint->mode;
    }

    shade_time_ms = (APP_PAINT_SHADE_DEF_TIME == shade_time_ms) ? sg_dimmer_paint.shade_time_ms : shade_time_ms;
    __app_dimmer_set_rgbcw(shade_time_ms, &tar_rgbcw);

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    if(is_save) {
        TUYA_CALL_ERR_LOG(tbl_light_start_write_timer(LIG_KEY_DIMMER_PAINT));
    }
#endif  

    sg_dimmer_paint.is_running = TRUE;
}



/**
 * @brief   同步混光数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_mixed_syn(VOID_T)
{
    DIMMER_MIXED_CFG_T mixed_cfg;

    memset(&mixed_cfg, 0, SIZEOF(DIMMER_MIXED_CFG_T));

    memcpy(&mixed_cfg.bit, &sg_mixed_bit, SIZEOF(MIXED_BIT_T));

    mixed_cfg.hsvbt.hue = sg_dimmer_paint.paint.hsv.hue;
    mixed_cfg.hsvbt.sat = sg_dimmer_paint.paint.hsv.sat;
    mixed_cfg.hsvbt.val = sg_dimmer_paint.paint.hsv.val;
    mixed_cfg.hsvbt.bright = sg_dimmer_paint.paint.bt.bright;
    mixed_cfg.hsvbt.temper = sg_dimmer_paint.paint.bt.temper;

    app_dimming_mixed_upload(&mixed_cfg);

    return;
}

#endif

#endif



