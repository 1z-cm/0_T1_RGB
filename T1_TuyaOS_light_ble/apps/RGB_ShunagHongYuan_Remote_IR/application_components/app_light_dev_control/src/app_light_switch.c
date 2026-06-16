/**
 * @file app_light_switch.c
 * @author www.tuya.com
 * @brief app_light_switch module is used to control device switch on/off
 * @version 0.1
 * @date 2022-06-27
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#include "ty_sys.h"
#include "tuya_app_config.h"

#if defined(ENABLE_LIGHT_CTRL_PIN) && (ENABLE_LIGHT_CTRL_PIN)
#include "tkl_gpio.h"
#endif

#include "tdu_light_types.h"

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
#include "tdl_dimmer_manage.h"
#endif

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
#include "tdl_pixel_color_manage.h"
#endif

#include "tfm_color_shade.h"

#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
#include "tbl_light_matter.h"
#endif

#include "app_light_switch.h"
/***********************************************************
************************macro define************************
***********************************************************/
#define SET_CCT_SHUTDOWN_DELAY_MS         2000u  
#define SET_EXIT_LOWPOWER_DELAY_MS        100u  

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef struct {
    BOOL_T              is_init;
    BOOL_T              state;
    UCHAR_T             shade_version;
    UINT_T              shade_on_time_ms;
    UINT_T              shade_off_time_ms;
    TFM_SHADE_HANDEL_T  shade_handle;
}APP_LIG_SWITCH_T;

#pragma pack(1)
typedef struct {
    UCHAR_T version;
    UCHAR_T on_tm_h;
    UCHAR_T on_tm_m;
    UCHAR_T on_tm_l;
    UCHAR_T off_tm_h;
    UCHAR_T off_tm_m;
    UCHAR_T off_tm_l;
}SWITCH_GRADUAL_PROT_T;

#pragma pack()

typedef struct {
    UCHAR_T version;
    UINT_T  on_time_ms;
    UINT_T  off_time_ms;
}SWITCH_GRADUAL_SAVE_T;

/***********************************************************
********************function declaration********************
***********************************************************/

/***********************************************************
***********************variable define**********************
***********************************************************/
STATIC APP_LIG_SWITCH_T sg_switch = {
    .is_init       = FALSE,
    .state         = FALSE,
    .shade_on_time_ms = SWITCH_GRADUAL_DEF_TIME_MS,
    .shade_off_time_ms = SWITCH_GRADUAL_DEF_TIME_MS,
};
STATIC BOOL_T   sg_is_drv_cct = FALSE;
STATIC TIMER_ID sg_cct_shutdown_timer = NULL;
STATIC BOOL_T sg_is_cpu_low_power = TRUE;

#if defined(ENABLE_LIGHT_CTRL_PIN) && (ENABLE_LIGHT_CTRL_PIN)
STATIC BOOL_T sg_is_pin_init = FALSE;
STATIC LIGHT_SWITCH_PIN_CFG_T sg_ctrl_pin = {
    .enable    = TRUE,
    .pin       = LIGHT_CTRL_PIN,
    .active_lv = LIGHT_CTRL_PIN_LEVEL
};
#endif

/***********************************************************
***********************function define**********************
***********************************************************/
#if defined(ENABLE_LIGHT_CTRL_PIN) && (ENABLE_LIGHT_CTRL_PIN)

/**
 * @brief 控制管脚使能
 *
 * @param[in] status
 * @return
 */
STATIC VOID_T __app_light_ctrl_pin_enable(BOOL_T status)
{
    TUYA_GPIO_LEVEL_E pin_state = TUYA_GPIO_LEVEL_LOW;

    if (FALSE == sg_is_pin_init) {
        return;
    }

    pin_state = (TRUE == status) ? (sg_ctrl_pin.active_lv) : (!sg_ctrl_pin.active_lv);

    tkl_gpio_write(sg_ctrl_pin.pin, pin_state);

    return;
}

/**
 * @brief 控制管脚初始化
 *
 * @param[in]  ctrl_pin     控制引脚
 * @param[in]  pin_lv       引脚有效电平
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET app_light_ctrl_pin_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    if(TRUE == sg_is_pin_init) {
        TAL_PR_ERR("is already init");
        return OPRT_COM_ERROR;
    }

    TUYA_GPIO_BASE_CFG_T gpio_cfg = {
        .mode   = TUYA_GPIO_PUSH_PULL,
        .direct = TUYA_GPIO_OUTPUT,
        .level  = !sg_ctrl_pin.active_lv,
    };

    TUYA_CALL_ERR_RETURN(tkl_gpio_init(sg_ctrl_pin.pin, &gpio_cfg));

    sg_is_pin_init  = TRUE;

    return OPRT_OK;
}

/**
 * @brief 控制管脚功能配置
 *
 * @param[in]  ctrl_pin     控制引脚
 * @param[in]  pin_lv       引脚有效电平
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_control_pin_cfg(BOOL_T enable, UCHAR_T pin, BOOL_T lvl)
{
    if(TRUE == sg_switch.is_init) {
        TAL_PR_ERR("please before init");
        return OPRT_COM_ERROR;
    }

    sg_ctrl_pin.enable    = enable;
    sg_ctrl_pin.pin       = pin;
    sg_ctrl_pin.active_lv = lvl;

    return OPRT_OK;
}

/**
 * @brief 获取控制管脚功能配置参数
 *
 * @param[out]  p_cfg   :获取到配置参数
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_get_control_pin_cfg(OUT LIGHT_SWITCH_PIN_CFG_T *p_cfg)
{
    if(NULL == p_cfg) {
        return OPRT_INVALID_PARM;
    }

    memcpy(p_cfg, &sg_ctrl_pin, SIZEOF(LIGHT_SWITCH_PIN_CFG_T));
    
    return OPRT_OK;
}

#endif

STATIC VOID_T __app_light_upload_switch_state(BOOL_T state)
{
#if defined(LIGHT_SWITCH_DP) && (LIGHT_SWITCH_DP)
    TY_OBJ_DP_S dp_obj_data = {0};

    dp_obj_data.dpid          = LIGHT_SWITCH_DP;
    dp_obj_data.type          = PROP_BOOL;
    dp_obj_data.value.dp_bool = state;

    dev_report_dp_json_async(NULL, &dp_obj_data, 1);
#endif

#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
    UCHAR_T matter_switch = state;
    TBL_MATTER_ATTR_S matter_attr = {0};
    matter_attr.cluster_id = ZCL_ON_OFF_CLUSTER_ID;
    matter_attr.attr_id = ZCL_ON_OFF_ATTRIBUTE_ID;
    matter_attr.p_data = &matter_switch;
    matter_attr.data_size = SIZEOF(matter_switch);

    tbl_light_matter_report_attr(MATTER_ENDPOINT, &matter_attr, 1);
#endif

    return;
}

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)

STATIC BOOL_T sg_lp_enable_flag = FALSE;       //IOT前台配置的低功耗标志

/*
 * @brief  设置低功耗状态
 *
 * @param  none
 *
 * @return  TRUE:支持低功耗 FALSE:不支持低功耗
 */
VOID_T app_light_set_lp_flag(BOOL_T lp_state)
{
    sg_lp_enable_flag = lp_state;
}

/*
 * @brief  获取低功耗状态
 *
 * @param  none
 *
 * @return  TRUE:支持低功耗 FALSE:不支持低功耗
 */
BOOL_T app_light_get_lp_flag(VOID_T)
{
    return sg_lp_enable_flag;
}

STATIC VOID __app_light_exit_lowpower(VOID)
{
    if (TRUE == app_light_get_lp_flag()) {
        if(sg_is_cpu_low_power == TRUE){
            TAL_PR_DEBUG("exit low power");
            tal_cpu_sleep_mode_set(FALSE, TUYA_CPU_SLEEP);
            sg_is_cpu_low_power = FALSE;
        }
    }

    return;
}

STATIC VOID __app_light_enter_lowpower(VOID)
{
    if (TRUE == app_light_get_lp_flag()) {
        if(sg_is_cpu_low_power == FALSE){
            TAL_PR_DEBUG("enter low power");
            tal_cpu_sleep_mode_set(TRUE, TUYA_CPU_SLEEP);
            sg_is_cpu_low_power = TRUE;
        }
    }

    return;
}
#else

STATIC VOID __app_light_exit_lowpower(VOID)
{
    if (TRUE == tal_cpu_get_lp_mode()) {
        if(sg_is_cpu_low_power == TRUE){
            TAL_PR_DEBUG("exit low power");
            tal_cpu_lp_disable();
            sg_is_cpu_low_power = FALSE;
        }
    }

    return;
}

STATIC VOID __app_light_enter_lowpower(VOID)
{
    if (TRUE == tal_cpu_get_lp_mode()) {
        if(sg_is_cpu_low_power == FALSE){
            TAL_PR_DEBUG("enter low power");
            tal_cpu_lp_enable();
            sg_is_cpu_low_power = TRUE;
        }
    }

    return;
}

#endif

//判断驱动是否cct类型驱动
STATIC BOOL_T __app_light_is_cct_drv(VOID_T)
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

//完全关闭 cct 驱动
STATIC VOID_T __app_set_cct_shutdown(TIMER_ID timer_id, VOID_T *arg)
{
    if(TRUE == sg_switch.state) {
        return;
    }

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
    TDL_DIMMER_HANDLE dimmer = NULL;
    LIGHT_RGBCW_T rst_color = {0, 0 ,0, 0, 0};

    tdl_dimmer_find(LIGHT_DEV_NAME, &dimmer);
    tdl_dimmer_output(dimmer, &rst_color);
#endif 

    #if defined(ENABLE_LIGHT_CTRL_PIN) && (ENABLE_LIGHT_CTRL_PIN)
    tal_system_sleep(10);
    __app_light_ctrl_pin_enable(FALSE);  
    #endif 

    __app_light_enter_lowpower();

    return;
}


STATIC VOID_T __app_light_ctrl_on(VOID_T)
{
    if((TRUE == sg_is_drv_cct) && (TRUE == tal_sw_timer_is_running(sg_cct_shutdown_timer))) {
        tal_sw_timer_stop(sg_cct_shutdown_timer);
    }

    if(tfm_is_color_shade_task_running(sg_switch.shade_handle) == TRUE){
        tfm_color_shade_task_stop(sg_switch.shade_handle);
    }

    __app_light_exit_lowpower();
#if defined(ENABLE_LIGHT_CTRL_PIN) && (ENABLE_LIGHT_CTRL_PIN)
    __app_light_ctrl_pin_enable(TRUE);
#endif

    return;
}

STATIC VOID_T __app_light_ctrl_off(VOID_T)
{
    LIGHT_RGBCW_T rst_color = {0, 0 ,0, 0, 0};

    // set led off
#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
    TDL_DIMMER_HANDLE dimmer_handle = NULL;

    tdl_dimmer_find(LIGHT_DEV_NAME, &dimmer_handle);
    tdl_dimmer_output(dimmer_handle, &rst_color);
#endif

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
    PIXEL_HANDLE_T pixel_handle = NULL;

    tdl_pixel_dev_find(LIGHT_DEV_NAME, &pixel_handle);
    tdl_pixel_set_single_color_all(pixel_handle, &rst_color);
    tdl_pixel_set_single_white_all(pixel_handle, &rst_color);
    tdl_pixel_dev_refresh(pixel_handle);
#endif 

    if(FALSE == sg_is_drv_cct) {
        #if defined(ENABLE_LIGHT_CTRL_PIN) && (ENABLE_LIGHT_CTRL_PIN)
        tal_system_sleep(10);
        __app_light_ctrl_pin_enable(FALSE);
        #endif

        __app_light_enter_lowpower(); 
    }else {
        tal_sw_timer_start(sg_cct_shutdown_timer, SET_CCT_SHUTDOWN_DELAY_MS, TAL_TIMER_ONCE);
    }

    return;
}

VOID_T __app_switch_gradual_off_step(TFM_SHADE_HANDEL_T handle,LIGHT_RGBCW_T *src_arr, LIGHT_RGBCW_T *curr_arr, \
                                     LIGHT_RGBCW_T *target_arr, UCHAR_T arr_num, UCHAR_T shade_color, VOID_T*arg)
{

//关闭
if(0 == memcmp(target_arr, curr_arr, SIZEOF(LIGHT_RGBCW_T))) {
    __app_light_ctrl_off();
}else {
    //渐变关的过程
    #if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
        TDL_DIMMER_HANDLE dimmer_handle = NULL;

        tdl_dimmer_find(LIGHT_DEV_NAME, &dimmer_handle);
        tdl_dimmer_output_for_shade(dimmer_handle, src_arr, curr_arr, target_arr);

    #endif

    #if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
        PIXEL_HANDLE_T pixel_handle = NULL;
        tdl_pixel_dev_find(LIGHT_DEV_NAME, &pixel_handle);
        tdl_pixel_set_single_white_all(pixel_handle, curr_arr);
        tdl_pixel_set_single_color_all(pixel_handle, curr_arr);
        tdl_pixel_dev_refresh(pixel_handle);
    #endif
}

    return;
}
                            
STATIC VOID_T __app_light_ctrl_gradual_off(VOID_T)
{
    LIGHT_RGBCW_T curr_color = {0,0,0,0,0};
    LIGHT_RGBCW_T rst_color = {0,0,0,0,0};

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
    TDL_DIMMER_HANDLE dimmer_handle = NULL;

    tdl_dimmer_find(LIGHT_DEV_NAME, &dimmer_handle);
    tdl_dimmer_get_current_rgbcw(dimmer_handle, &curr_color);
#endif

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
    PIXEL_HANDLE_T pixel_handle = NULL;
    tdl_pixel_dev_find(LIGHT_DEV_NAME, &pixel_handle);    
    tdl_pixel_get_color(pixel_handle, 0, &curr_color);
    memset(&curr_color, 0, SIZEOF(USHORT_T) * 3);
#endif

    tfm_color_shade_task_start(sg_switch.shade_handle, &curr_color, &rst_color,\
                               1, sg_switch.shade_off_time_ms);

    return;
}

//控制开关
STATIC VOID_T __app_light_ctrl_onoff(BOOL_T state)
{
    if (state == sg_switch.state) {
         return;
    }

    if(TRUE == state) {
        __app_light_ctrl_on();
    }else {
        if(sg_switch.shade_off_time_ms != 0){
            __app_light_ctrl_gradual_off();
        }else{
            __app_light_ctrl_off();
        }
    }

    sg_switch.state  = state;  

    return;
}

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)

STATIC VOID __app_light_switch_save_cb(CHAR_T *p_key, VOID_T *args)
{
    OPERATE_RET rt = OPRT_OK;

    TAL_PR_NOTICE("save memory switch state:%d", sg_switch.state);

    TUYA_CALL_ERR_LOG(tbl_light_write_data(LIG_KEY_SWITCH, (UCHAR_T *)&sg_switch.state, SIZEOF(sg_switch.state)));
    
    return;
}

#endif

#if defined(LIGHT_CFG_GRADUAL_SWITCH_TIME_DP) && (LIGHT_CFG_GRADUAL_SWITCH_TIME_DP)

STATIC VOID_T __app_light_switch_gradual_time_save_cb(CHAR_T *p_key, VOID_T *args)
{
    OPERATE_RET rt = OPRT_OK;
    SWITCH_GRADUAL_SAVE_T sw_gradual_save;

    memset((UCHAR_T *)&sw_gradual_save, 0x00, SIZEOF(SWITCH_GRADUAL_SAVE_T));
    sw_gradual_save.version     = sg_switch.shade_version;
    sw_gradual_save.on_time_ms  = sg_switch.shade_on_time_ms;
    sw_gradual_save.off_time_ms = sg_switch.shade_off_time_ms;

    TUYA_CALL_ERR_LOG(tbl_light_write_data(LIG_KEY_SWITCH_GRADUAL, (UCHAR_T *)&sw_gradual_save, SIZEOF(SWITCH_GRADUAL_SAVE_T)));
    
    return;
}

STATIC VOID_T __app_light_get_memory_switch_gradual_time(VOID_T)
{
    SWITCH_GRADUAL_SAVE_T sw_gradual_save;

    memset((UCHAR_T *)&sw_gradual_save, 0x00, SIZEOF(SWITCH_GRADUAL_SAVE_T));

    if(tbl_light_read_data(LIG_KEY_SWITCH_GRADUAL, (UCHAR_T *)&sw_gradual_save, SIZEOF(SWITCH_GRADUAL_SAVE_T))) {
        sg_switch.shade_version     = sw_gradual_save.version;
        sg_switch.shade_on_time_ms  = sw_gradual_save.on_time_ms;
        sg_switch.shade_off_time_ms = sw_gradual_save.off_time_ms;
    }else {
        TAL_PR_ERR("read switch gradual time error");
    }

    return;
}

STATIC VOID_T __app_light_upload_switch_gradual_time(VOID_T)
{
    SWITCH_GRADUAL_PROT_T prot;

    memset((UCHAR_T *)&prot, 0x00, SIZEOF(SWITCH_GRADUAL_PROT_T));

    prot.version = sg_switch.shade_version;

    prot.on_tm_h =  sg_switch.shade_on_time_ms >> 16;
    prot.on_tm_m = (sg_switch.shade_on_time_ms >> 8) & 0xFF;
    prot.on_tm_l =  sg_switch.shade_on_time_ms & 0xFF;

    prot.off_tm_h =  sg_switch.shade_off_time_ms >> 16;
    prot.off_tm_m = (sg_switch.shade_off_time_ms >> 8) & 0xFF;
    prot.off_tm_l =  sg_switch.shade_off_time_ms & 0xFF;

    dev_report_dp_raw_async(NULL, LIGHT_CFG_GRADUAL_SWITCH_TIME_DP, (UCHAR_T *)&prot, SIZEOF(SWITCH_GRADUAL_PROT_T), 5);

    return;
}

#endif

/**
 * @brief      配置开关默认渐变时间
 *
 * @param[in]  time_ms    渐变时间
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_switch_default_gradual_time(UINT_T time_ms)
{
    if(TRUE == sg_switch.is_init) {
        TAL_PR_ERR("please set before init");
        return OPRT_COM_ERROR;
    }

    sg_switch.shade_on_time_ms  = time_ms;
    sg_switch.shade_off_time_ms = time_ms;

    return OPRT_OK;
}

/**
 * @brief     设备总控开关初始化
 *     
 * @param     none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_switch_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    if(TRUE == sg_switch.is_init) {
        TAL_PR_NOTICE("switch already init");
        return OPRT_OK;
    }

    sg_is_drv_cct = __app_light_is_cct_drv();
    if(TRUE == sg_is_drv_cct) {
        TUYA_CALL_ERR_RETURN(tal_sw_timer_create(__app_set_cct_shutdown, NULL, &sg_cct_shutdown_timer));
    }

#if defined(ENABLE_LIGHT_CTRL_PIN) && (ENABLE_LIGHT_CTRL_PIN)
    if (sg_ctrl_pin.enable) {
        app_light_ctrl_pin_init();
    }
#endif

    TUYA_CALL_ERR_RETURN(tfm_color_shade_task_create(1, __app_switch_gradual_off_step, NULL, LIGHT_CTRL_TYPE_RGBCW,\
                                                     LIGHT_COLOR_RESOLUTION, &sg_switch.shade_handle));

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    TUYA_CALL_ERR_RETURN(tbl_light_create_write_timer(LIG_KEY_SWITCH, __app_light_switch_save_cb, NULL));
#endif

#if defined(LIGHT_CFG_GRADUAL_SWITCH_TIME_DP) && (LIGHT_CFG_GRADUAL_SWITCH_TIME_DP)
    TUYA_CALL_ERR_RETURN(tbl_light_create_write_timer(LIG_KEY_SWITCH_GRADUAL, __app_light_switch_gradual_time_save_cb, NULL));

    __app_light_get_memory_switch_gradual_time();
#endif


    sg_switch.is_init = TRUE;
    TAL_PR_INFO("app light switch init OK");

    return rt;
}

/**
 * @brief     获取设备总控记忆的状态
 *     
 * @param     none
 * 
 * @return TRUE:on FALSE:off
 */
BOOL_T app_light_get_memory_switch_state(VOID_T)
{
    BOOL_T switch_state = TRUE;

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    if(0 == tbl_light_read_data(LIG_KEY_SWITCH, (UCHAR_T *)&switch_state, SIZEOF(BOOL_T))) {
        TAL_PR_DEBUG("read switch state error");
    }
#endif

    return switch_state;
}

/**
 * @brief          设置开关
 *
 * @param[in]     state   开关状态
 * 
 * @return
 */
VOID_T app_light_set_switch_state(BOOL_T state)
{
    TY_APP_PARAM_CHECK_NO_RET(TRUE == sg_switch.is_init);

    __app_light_upload_switch_state(state);

    if (state == sg_switch.state) {
        TAL_PR_NOTICE("switch is same=%d",state);
        return;
    }

    __app_light_ctrl_onoff(state);

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    tbl_light_start_write_timer(LIG_KEY_SWITCH);
#endif

    return;    
}

/**
 * @brief  获取开关状态
 *
 * @param   none
 *
 * @return  TRUE:on FALSE:off
 */
BOOL_T app_light_get_switch_state(VOID_T)
{
    return sg_switch.state;
}

/**
 * @brief 同步当前开关状态
 *
 * @param none
 * 
 * @return none
 */
VOID_T app_light_switch_state_syn(VOID_T)
{
    TY_APP_PARAM_CHECK_NO_RET(TRUE == sg_switch.is_init);
    __app_light_upload_switch_state(sg_switch.state);

#if defined(LIGHT_CFG_GRADUAL_SWITCH_TIME_DP) && (LIGHT_CFG_GRADUAL_SWITCH_TIME_DP)
    __app_light_upload_switch_gradual_time();
#endif

    return;
}

/**
 * @brief 清除开关数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_light_reset_switch_state(VOID_T)
{
    /*default light on*/
    __app_light_ctrl_onoff(TRUE);

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    tbl_light_cancel_write_timer(LIG_KEY_SWITCH);
    tbl_light_erase_data(LIG_KEY_SWITCH);
#endif

#if defined(LIGHT_CFG_GRADUAL_SWITCH_TIME_DP) && (LIGHT_CFG_GRADUAL_SWITCH_TIME_DP)
    tbl_light_cancel_write_timer(LIG_KEY_SWITCH_GRADUAL);
    tbl_light_erase_data(LIG_KEY_SWITCH_GRADUAL);
#endif 

    return;
}

/**
 * @brief        控制设备开关
 *
 * @param[in]  state            开关状态
 * @param[in]  is_upload       是否需要上报
 * @param[in]  is_save         是否需要保存
 * 
 * @return none
 */
VOID_T app_light_ctrl_switch_onoff(BOOL_T state, BOOL_T is_upload, BOOL_T is_save)
{
    TY_APP_PARAM_CHECK_NO_RET(TRUE == sg_switch.is_init);

    __app_light_ctrl_onoff(state);

    if(TRUE == is_upload) {
        __app_light_upload_switch_state(state);
    }

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    if(is_save) {
        tbl_light_start_write_timer(LIG_KEY_SWITCH);
    }
#endif

    return;
}

/**
 * @brief   获取关渐变时间
 *
 * @param[in]   none
 *
 * @return shade_time_ms
 */
UINT_T app_light_get_switch_gradual_off_time(VOID_T)
{
    TAL_PR_DEBUG("off shade_time_ms:%d", sg_switch.shade_off_time_ms);
    
    return sg_switch.shade_off_time_ms;
}

/**
 * @brief   获取开渐变时间
 *
 * @param[in]   none
 *
 * @return shade_time_ms
 */
UINT_T app_light_get_switch_gradual_on_time(VOID_T)
{
    TAL_PR_DEBUG("on shade_time_ms:%d", sg_switch.shade_on_time_ms);
    
    return sg_switch.shade_on_time_ms;
}

#if defined(LIGHT_CFG_GRADUAL_SWITCH_TIME_DP) && (LIGHT_CFG_GRADUAL_SWITCH_TIME_DP)

/**
 * @brief   设置开关渐变时间
 *
 * @param[in]   p_cfg    开关渐变的时间
 *
 * @return none
 */
VOID app_light_set_switch_gradual_time(SWITCH_GRADUAL_TIME_CFG_T *p_cfg)
{
    TY_APP_PARAM_CHECK_NO_RET(TRUE == sg_switch.is_init);
    TY_APP_PARAM_CHECK_NO_RET(p_cfg != NULL);

    sg_switch.shade_version     = p_cfg->version;
    sg_switch.shade_on_time_ms  = p_cfg->on_time_ms;
    sg_switch.shade_off_time_ms = p_cfg->off_time_ms;

    __app_light_upload_switch_gradual_time();

    //save
    tbl_light_start_write_timer(LIG_KEY_SWITCH_GRADUAL);

    return;
}

/**
 * @brief       解析渐变开关dp数据
 *
 * @param[in]   p_dp      dp 数据
 * @param[in]   dp_len    dp 数据长度
 * @param[out]  p_cfg     开关渐变时间
 * 
 * @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
OPERATE_RET app_light_switch_gradual_time_dp_anlysis(IN UCHAR_T *p_dp, USHORT_T dp_len, OUT SWITCH_GRADUAL_TIME_CFG_T *p_cfg)
{
    SWITCH_GRADUAL_PROT_T *p_prot = NULL;

    TY_APP_PARAM_CHECK(p_cfg != NULL);
    TY_APP_PARAM_CHECK(p_dp != NULL);
    TY_APP_PARAM_CHECK(dp_len >= SIZEOF(SWITCH_GRADUAL_PROT_T));

    p_prot = (SWITCH_GRADUAL_PROT_T *)p_dp;

    p_cfg->version     = p_prot->version;
    p_cfg->on_time_ms  = (p_prot->on_tm_h<<16) | (p_prot->on_tm_m<<8) | p_prot->on_tm_l;
    p_cfg->off_time_ms = (p_prot->off_tm_h<<16) | (p_prot->off_tm_m<<8) | p_prot->off_tm_l;

    return OPRT_OK;
}

#endif