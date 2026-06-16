/**
 * @file app_light_net_indicate.c
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-02-03
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */
#include "tuya_app_config.h"
#include "ty_sys.h"

#if defined(ENABLE_LIGHT_NET_INDICATE) && (ENABLE_LIGHT_NET_INDICATE)
#include "tdu_light_types.h"

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
#include "tdl_dimmer_manage.h"
#endif

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
#include "tdl_pixel_color_manage.h"
#endif

#include "tbs_color_calc.h"
#include "tbs_light_color_converter.h"
#include "tfm_color_shade.h"

#include "app_light_net_indicate.h"
/***********************************************************
************************macro define************************
***********************************************************/
#define HALF_PERIOD_BREATH_FAST         1000u    // 2秒一个呼吸周期  
#define HALF_PERIOD_BREATH_SLOW         3000u    // 6S一个呼吸周期
#define HALF_PERIOD_BLINK_FAST          250u     // 快闪提醒，闪烁周期0.5秒
#define HALF_PERIOD_BLINK_SLOW          1500u    // 慢闪提醒，闪烁周期3秒

#define INDICATE_TIMER_INTERVAL_MS      50u
/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef struct {
    BOOL_T                      is_running;
    USHORT_T                    def_bright;
    USHORT_T                    def_temper;
    LIGHT_COLOR_E               def_color;
    USHORT_T                    min_bright;
    LIG_NET_INDICATE_E          indicate_mode;
    LIG_INDICATE_MODE_E         show_mode;
    UINT_T                      show_time;
    LIG_INDICATE_FREQ_E         freq_mode;
    UINT_T                      half_period;
    LIGHT_RGBCW_T               color;
    LIGHT_RGBCW_T               rst_color;
    BOOL_T                      run_state;
    UINT_T                      run_time;
    UCHAR_T                     color_index;
    LIG_INDICATE_STOP_SHOW_E    stop_show;
}NET_INDICATE_INFO_T;

/***********************************************************
***********************variable define**********************
***********************************************************/
STATIC NET_INDICATE_INFO_T sg_indicate_infor = {
    .def_bright = LIGHT_NET_INDICATE_BRIGHT,
    .def_temper = LIGHT_NET_INDICATE_TEMPER,
    .def_color  = LIGHT_NET_INDICATE_COLOR,
    .show_mode  = LIGHT_NET_INDICATE_MODE,
    .freq_mode  = LIGHT_NET_INDICATE_FREQ_MODE,
    .show_time  = LIGHT_CONN_NET_REMIND_TIME*1000,
    .stop_show  = LIGHT_NET_INDICATE_STOP_SHOW,
};

STATIC TIMER_ID            sg_indicat_timer_id = NULL;
STATIC TFM_SHADE_HANDEL_T  sg_shade_handle = NULL;
STATIC BOOL_T              sg_is_indicate_init = FALSE;

/***********************************************************
***********************function define**********************
***********************************************************/
//显示指定颜色
STATIC VOID_T __app_lig_dev_show_color(LIGHT_RGBCW_T *p_color)
{
#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
    TDL_DIMMER_HANDLE dimmer_handle = NULL;

    tdl_dimmer_find(LIGHT_DEV_NAME, &dimmer_handle);
    tdl_dimmer_output(dimmer_handle, p_color);
#endif

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
    PIXEL_HANDLE_T pixels_handle = NULL;

    tdl_pixel_dev_find(LIGHT_DEV_NAME, &pixels_handle);
    tdl_pixel_set_single_color_all(pixels_handle, p_color);
    tdl_pixel_set_single_white_all(pixels_handle, p_color);
    tdl_pixel_dev_refresh(pixels_handle);   
#endif

    return;
}
//呼吸步进回调
STATIC VOID_T __app_lig_breath_shade_color_step(TFM_SHADE_HANDEL_T handle, LIGHT_RGBCW_T *src_arr, LIGHT_RGBCW_T *curr_arr,\
                                                LIGHT_RGBCW_T *target_arr, UCHAR_T arr_num, UCHAR_T shade_color, VOID_T*arg)
{
#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
    TDL_DIMMER_HANDLE dimmer_handle = NULL;

    tdl_dimmer_find(LIGHT_DEV_NAME, &dimmer_handle);
    tdl_dimmer_output_for_shade(dimmer_handle, src_arr, curr_arr, target_arr);
#endif

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
    PIXEL_HANDLE_T pixels_handle = NULL;

    tdl_pixel_dev_find(LIGHT_DEV_NAME, &pixels_handle);
    tdl_pixel_set_single_color_all(pixels_handle, curr_arr);
    tdl_pixel_set_single_white_all(pixels_handle, curr_arr);
    tdl_pixel_dev_refresh(pixels_handle);   
#endif

    return;
}
//切换显示状态
STATIC VOID_T __app_indicate_switch_show(VOID_T)
{
    LIGHT_RGBCW_T *p_src_color = NULL;
    LIGHT_RGBCW_T *p_dst_color = NULL;

    p_src_color = (0 == sg_indicate_infor.run_state)?(&sg_indicate_infor.rst_color):(&sg_indicate_infor.color);
    p_dst_color = (0 == sg_indicate_infor.run_state)?(&sg_indicate_infor.color):(&sg_indicate_infor.rst_color);

    if(INDICATE_MODE_BREATH == sg_indicate_infor.show_mode) {
        tfm_color_shade_task_stop(sg_shade_handle);
        tfm_color_shade_task_start(sg_shade_handle, p_src_color, p_dst_color,\
                                   1, sg_indicate_infor.half_period);
    }else {
        __app_lig_dev_show_color(p_dst_color);
    }

    sg_indicate_infor.run_state = !sg_indicate_infor.run_state;

    return;
}

OPERATE_RET __app_indicate_rgb_change(IN UCHAR_T index)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_CTRL_HANDLE color_ctrl = NULL;
    LIGHT_HSVBT_T tmp_hsvbt[3] = {{0,   1000, 1000, 0, 0},
                                  {240, 1000, 1000, 0, 0},
                                  {120, 1000, 1000, 0, 0}};
    LIGHT_RGBCW_T p_dst_color = {0};

    TY_APP_PARAM_CHECK(index < 3);

    TUYA_CALL_ERR_RETURN(tbs_light_color_converter_find(LIGHT_DEV_NAME, &color_ctrl));
    TUYA_CALL_ERR_RETURN(tbs_light_hsvbt_convert_rgbcw(color_ctrl, &tmp_hsvbt[index], &p_dst_color));

    __app_lig_dev_show_color(&p_dst_color);

    return rt;
}

STATIC VOID_T __app_indicat_show_timer_cb(TIMER_ID timer_id, VOID_T *arg)
{
    if(FALSE == sg_indicate_infor.is_running) {
        return;
    }

    if(0 != sg_indicate_infor.show_time && \
       sg_indicate_infor.run_time >= sg_indicate_infor.show_time) {
       app_light_net_indicate_stop();
       return;
    }

    if(0 == (sg_indicate_infor.run_time % sg_indicate_infor.half_period)) {
        if(sg_indicate_infor.color_index < 3) {
            __app_indicate_rgb_change(sg_indicate_infor.color_index);
            sg_indicate_infor.color_index++;
        } else {
            __app_indicate_switch_show();
        }
    }

    sg_indicate_infor.run_time += INDICATE_TIMER_INTERVAL_MS;

    return;
}

/**
 * @brief           配网指示配置
 *
 * @param[in] : indicate_mode      配网提醒方式
 * @param[in] : indicate_time_s    指示时长
 * @param[in] : bright             指示亮度
 * @param[in] : color              指示颜色
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_net_indicate_cfg(LIG_NET_INDICATE_E indicate_mode, UINT_T indicate_time_s, \
                                        USHORT_T bright, USHORT_T temper, LIGHT_COLOR_E color, USHORT_T min_bright)
{
    LIG_INDICATE_MODE_E show_mode = INDICATE_MODE_BREATH;
    LIG_INDICATE_FREQ_E freq_mode = INDICATE_FREQ_SLOW;

    if(indicate_mode > NET_INDICATE_BLINK_BREATH_MODE_MAX || color >= LIGHT_COLOR_NUM_MAX){
        return OPRT_INVALID_PARM;
    }

    if(TRUE == sg_is_indicate_init) {
        TAL_PR_ERR("please cfg net indicate before init");
        return OPRT_COM_ERROR;
    }

    if((indicate_mode == NET_INDICATE_SLOW_BLINK_MODE) || (indicate_mode == NET_INDICATE_FAST_BLINK_MODE)){
        show_mode = INDICATE_MODE_BLINK;
    }else if((indicate_mode == NET_INDICATE_SLOW_BREATH_MODE) || (indicate_mode == NET_INDICATE_FAST_BREATH_MODE)){
        show_mode = INDICATE_MODE_BREATH;
    }else if(indicate_mode == NET_INDICATE_BLINK_BREATH_CHANGE_MODE){
        show_mode = INDICATE_MODE_BREATH;
    } else {
        show_mode = INDICATE_MODE_BREATH;
    }

    if((indicate_mode == NET_INDICATE_SLOW_BLINK_MODE) || (indicate_mode == NET_INDICATE_SLOW_BREATH_MODE)){
        freq_mode = INDICATE_FREQ_SLOW;
    }else if((indicate_mode == NET_INDICATE_FAST_BLINK_MODE) || (indicate_mode == NET_INDICATE_FAST_BREATH_MODE)){
        freq_mode = INDICATE_FREQ_FAST;
    }else if(indicate_mode == NET_INDICATE_BLINK_BREATH_CHANGE_MODE){
        freq_mode = INDICATE_FREQ_FAST;
    }else {
        freq_mode = INDICATE_FREQ_FAST;
    }

    sg_indicate_infor.def_bright = bright;
    sg_indicate_infor.def_temper = temper;
    sg_indicate_infor.def_color  = color;
    sg_indicate_infor.min_bright = min_bright;
    sg_indicate_infor.indicate_mode = indicate_mode;
    sg_indicate_infor.show_mode  = show_mode;
    sg_indicate_infor.freq_mode = freq_mode;
    sg_indicate_infor.show_time  = (indicate_time_s >= LIGHT_CONN_NET_REMIND_MAX_TIME) ? (0):(indicate_time_s*1000);

    TAL_PR_DEBUG("net indicate show time ms:%d", sg_indicate_infor.show_time);

    return OPRT_OK;
}

/**
 * @brief  配网指示初始化
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_net_indicate_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_HSVBT_T tmp_hsvbt = {0,0,0,0,0};
    LIGHT_CTRL_HANDLE color_ctrl = NULL;
    UINT_T bright_val = 0, temper_val = 0;
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    USHORT_T breath_min_bright = 0;

    if(TRUE == sg_is_indicate_init) {
        TAL_PR_ERR("net indicate is already init");
        return OPRT_COM_ERROR;
    }

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);

    bright_val = LIG_PERCENT_TO_INT(sg_indicate_infor.def_bright, LIGHT_COLOR_RESOLUTION);
    temper_val = LIG_PERCENT_TO_INT(sg_indicate_infor.def_temper, LIGHT_COLOR_RESOLUTION);
    TUYA_CALL_ERR_RETURN(tbs_color_enum_to_hsvbt(bright_val, temper_val, LIGHT_COLOR_RESOLUTION, sg_indicate_infor.def_color, &tmp_hsvbt));
    TUYA_CALL_ERR_RETURN(tbs_light_color_converter_find(LIGHT_DEV_NAME, &color_ctrl));
    TUYA_CALL_ERR_RETURN(tbs_light_hsvbt_convert_rgbcw(color_ctrl, &tmp_hsvbt, &sg_indicate_infor.color));

    //create timer
    TUYA_CALL_ERR_RETURN(tal_sw_timer_create(__app_indicat_show_timer_cb, NULL, &sg_indicat_timer_id));

    sg_indicate_infor.color_index = 3;

    if(NET_INDICATE_BLINK_BREATH_CHANGE_MODE == sg_indicate_infor.indicate_mode) {
        // 3路灯以上，才会有RGB切换，否则只有白光呼吸
        if(LIGHT_RGB_BIT & tp) {
            sg_indicate_infor.color_index = 0;
        }
    }

    if(INDICATE_MODE_BREATH == sg_indicate_infor.show_mode) {
        if(NET_INDICATE_BLINK_BREATH_CHANGE_MODE == sg_indicate_infor.indicate_mode) {
            // 此模式最小亮度为25%
            breath_min_bright = LIGHT_COLOR_RESOLUTION/5;
        } else {
            breath_min_bright = sg_indicate_infor.min_bright;
        }
        TUYA_CALL_ERR_RETURN(tbs_color_enum_to_hsvbt(breath_min_bright, temper_val, LIGHT_COLOR_RESOLUTION, sg_indicate_infor.def_color, &tmp_hsvbt));
        TUYA_CALL_ERR_RETURN(tbs_light_hsvbt_convert_rgbcw(color_ctrl, &tmp_hsvbt, &sg_indicate_infor.rst_color));

        TUYA_CALL_ERR_RETURN(tfm_color_shade_task_create(1, __app_lig_breath_shade_color_step, NULL, LIGHT_CTRL_TYPE_RGBCW, LIGHT_COLOR_RESOLUTION, &sg_shade_handle));
        tfm_color_shade_set_shade_time_type(sg_shade_handle, TFM_TARGET_SHADE_TIME);
    } else {
        memset(&sg_indicate_infor.rst_color, 0, SIZEOF(LIGHT_RGBCW_T));
    }

    sg_is_indicate_init = TRUE;

    TAL_PR_INFO("app light net indicate init OK");

    return OPRT_OK;
}

/**
 * @brief             开始指示
 *
 * @param[in] :    freq_mode            灯光变化频率
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_net_indicate_start(LIG_INDICATE_FREQ_E freq_mode)
{
    if(freq_mode > INDICATE_FREQ_MODE_MAX) {
        return OPRT_INVALID_PARM;
    }

    if(FALSE == sg_is_indicate_init) {
        TAL_PR_ERR("net indicate not init");
        return OPRT_COM_ERROR;
    }

    if(TRUE == sg_indicate_infor.is_running) {
        TAL_PR_ERR("indicate is already start, please stop first");
        return OPRT_COM_ERROR;
    }

    TAL_PR_NOTICE("--->net ind start : %d", freq_mode);

    if (INDICATE_FREQ_FAST == freq_mode) {
        if (INDICATE_MODE_BLINK == sg_indicate_infor.show_mode) {
            sg_indicate_infor.half_period = HALF_PERIOD_BLINK_FAST;
        } else {
            sg_indicate_infor.half_period = HALF_PERIOD_BREATH_FAST;
        }
    } else {
        if (INDICATE_MODE_BLINK == sg_indicate_infor.show_mode) {
            sg_indicate_infor.half_period = HALF_PERIOD_BLINK_SLOW;
        } else {
            sg_indicate_infor.half_period = HALF_PERIOD_BREATH_SLOW;
        }
    }

    sg_indicate_infor.run_time   = 0;
    sg_indicate_infor.run_state  = 0;
    sg_indicate_infor.is_running = TRUE;

    tal_sw_timer_start(sg_indicat_timer_id, INDICATE_TIMER_INTERVAL_MS, TAL_TIMER_CYCLE);
    tal_sw_timer_trigger(sg_indicat_timer_id);

    return OPRT_OK;
}

/**
 * @brief               停止指示
 *
 * @param        none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_net_indicate_stop(VOID_T)
{
    if(FALSE == sg_is_indicate_init) {
        TAL_PR_ERR("net indicate not init");
        return OPRT_COM_ERROR;    
    }

    if(FALSE == sg_indicate_infor.is_running) {
        return OPRT_OK;
    }

    if(TRUE == tal_sw_timer_is_running(sg_indicat_timer_id)) {
        tal_sw_timer_stop(sg_indicat_timer_id);
    }

    if(INDICATE_MODE_BREATH == sg_indicate_infor.show_mode) {
        tfm_color_shade_task_stop(sg_shade_handle);
    }
    
    /*last status*/
    if (INDICATE_STOP_SHOW_RST_COLOR == sg_indicate_infor.stop_show) {
        /*last status*/
        __app_lig_dev_show_color(&sg_indicate_infor.color);            
    } else {
        LIGHT_CTRL_HANDLE handle = NULL;
        LIGHT_HSVBT_T hsvbt = {0,0,0,0,0}; 
        LIGHT_RGBCW_T rgbcw = {0,0,0,0,0};   
        /*get default color*/
        tbs_light_color_converter_find(LIGHT_DEV_NAME, &handle);
        tbs_light_default_color_convert_hsvbt(handle, &hsvbt); 
        tbs_light_hsvbt_convert_rgbcw(handle, &hsvbt, &rgbcw);
        __app_lig_dev_show_color(&rgbcw);           
    }
    TAL_PR_NOTICE("--->net ind stop");

    sg_indicate_infor.run_time   = 0;
    sg_indicate_infor.color_index = 0;
    sg_indicate_infor.run_state  = 0;
    sg_indicate_infor.is_running = FALSE;

    return OPRT_OK;
}

/**
 * @brief     当前是否正在指示配网状态
 *
 * @param      none
 *
 * @return  TRUE:正在运行      FALSE:不在运行状态
 */
BOOL_T app_light_net_indicate_is_running(VOID_T)
{
    return sg_indicate_infor.is_running;
}

/**
 * @brief          获取灯光指示频率
 *
 * @param[in] :    none
 *
 * @return LIG_INDICATE_FREQ_E: 灯光指示频率
 */
LIG_INDICATE_FREQ_E app_light_get_net_indicate_freq(VOID_T)
{
    return sg_indicate_infor.freq_mode;
}

#endif
