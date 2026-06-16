/**
 * @file app_light_button.c
 * @author www.tuya.com
 * @brief app_light_button module is used to app button init
 * @version 0.1
 * @date 2023-02-04
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */
#include "tuya_app_config.h"
#include "ty_sys.h"

#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON) 
#include "tdu_light_types.h"

#include "app_light_button.h"

/***********************************************************
*********************** macro define ***********************
***********************************************************/
#define BUTTON_NAME(seq)                    LIGHT_BUTTON_##seq
#define BUTTON_LONG_PRESS_TIME(seq)         LIGHT_BUTTON_##seq##_LONG_PRESS_TIME
#define BUTTON_HOLD_PRESS_TIME(seq)         LIGHT_BUTTON_##seq##_HOLD_PRESS_TIME
#define BUTTON_DEBOUNCE_TIME(seq)           LIGHT_BUTTON_##seq##_DEBOUNCE_TIME
#define BUTTON_REPEAT_CLICK_CNT(seq)        LIGHT_BUTTON_##seq##_REPEAT_CLICK_CNT
#define BUTTON_REPEAT_CLICK_TIME(seq)       LIGHT_BUTTON_##seq##_REPEAT_CLICK_TIME
#define BUTTON_SINGLE_CLICK(seq)            LIGHT_BUTTON_##seq##_SINGLE_CLICK
#define BUTTON_DOUBLE_CLICK(seq)            LIGHT_BUTTON_##seq##_DOUBLE_CLICK
#define BUTTON_LONG_PRESS(seq)              LIGHT_BUTTON_##seq##_LONG_PRESS

#define BUTTON_DEV_DEF_PAR_INIT(seq)                                \
{\
    .name                          = BUTTON_NAME(seq),              \
    .cfg.long_start_vaild_time     = BUTTON_LONG_PRESS_TIME(seq),   \
    .cfg.long_keep_timer           = BUTTON_HOLD_PRESS_TIME(seq),   \
    .cfg.button_debounce_time      = BUTTON_DEBOUNCE_TIME(seq),     \
    .cfg.button_repeat_vaild_time  = BUTTON_REPEAT_CLICK_TIME(seq), \
    .cfg.button_repeat_vaild_count = BUTTON_REPEAT_CLICK_CNT(seq),  \
    .fun.short_press               = BUTTON_SINGLE_CLICK(seq),      \
    .fun.double_click              = BUTTON_DOUBLE_CLICK(seq),      \
    .fun.long_press                = BUTTON_LONG_PRESS(seq),        \
}\
/***********************************************************
********************** typedef define **********************
***********************************************************/
typedef struct {
    LIG_BUTTON_FUN_E    short_press;
    LIG_BUTTON_FUN_E    double_click;
    LIG_BUTTON_FUN_E    long_press;
    LIG_BUTTON_FUN_E    release;
}APP_BUTTON_FUN_T;

typedef struct {
    CHAR_T              *name;
    TDL_BUTTON_CFG_T     cfg;
    APP_BUTTON_FUN_T     fun;
}BUTTON_DEV_T;


/***********************************************************
********************** variable define *********************
***********************************************************/
STATIC BUTTON_DEV_T sg_button_dev_arr[LIGHT_BUTTON_NUM_MAX] = {
#if (defined(ENABLE_LIGHT_BUTTON_1) && (ENABLE_LIGHT_BUTTON_1)) 
    BUTTON_DEV_DEF_PAR_INIT(1),
#endif

#if (defined(ENABLE_LIGHT_BUTTON_2) && (ENABLE_LIGHT_BUTTON_2)) 
    BUTTON_DEV_DEF_PAR_INIT(2),
#endif

#if (defined(ENABLE_LIGHT_BUTTON_3) && (ENABLE_LIGHT_BUTTON_3)) 
    BUTTON_DEV_DEF_PAR_INIT(3),
#endif

#if (defined(ENABLE_LIGHT_BUTTON_4) && (ENABLE_LIGHT_BUTTON_4)) 
    BUTTON_DEV_DEF_PAR_INIT(4),
#endif
};

STATIC APP_LIG_BUTTON_FUN_CB sg_button_fun_cb = NULL;
STATIC BOOL_T sg_is_button_init = FALSE;
STATIC UINT_T sg_button_num = LIGHT_BUTTON_NUM_MAX;

STATIC UCHAR_T sg_button_single_dimming_dir[LIGHT_BUTTON_NUM_MAX] = {0}; //每个按键点击和双击调光方向
STATIC UCHAR_T sg_button_long_dimming_dir[LIGHT_BUTTON_NUM_MAX] = {0};   //每个按键长按调光方向

/***********************************************************
********************** function define *********************
***********************************************************/
STATIC BUTTON_DEV_T *__app_light_get_button_dev(CHAR_T *name)
{
    UINT_T i = 0;

    if (NULL == name) {
        return NULL;
    }

    for (i = 0; i < sg_button_num; i++) {
        if (NULL == sg_button_dev_arr[i].name) {
            continue;
        }

        if (0 == strcmp(name, sg_button_dev_arr[i].name)) {
            return &sg_button_dev_arr[i];
        }
    }

    return NULL;
}

STATIC VOID_T __app_lig_button_event_cb(IN CHAR_T *name, IN TDL_BUTTON_TOUCH_EVENT_E event, IN VOID *arg)
{
    BUTTON_DEV_T *p_dev = NULL;
    LIG_BUTTON_MODE_E mode = LIG_BUTTON_SHORT;
    LIG_BUTTON_FUN_E  fun  = BUTTON_FUN_EMPTY;

    p_dev = __app_light_get_button_dev(name);
    if(NULL == p_dev) {
        return;
    }

    //get mode and fun
    if(TDL_BUTTON_PRESS_SINGLE_CLICK == event) {
        mode = LIG_BUTTON_SHORT;
        fun  = p_dev->fun.short_press;
    }else if(TDL_BUTTON_PRESS_DOUBLE_CLICK == event) {
        mode = LIG_BUTTON_DOUBLE_CLICK;
        fun  = p_dev->fun.double_click; 
    }else if(TDL_BUTTON_LONG_PRESS_START == event) {
        mode = LIG_BUTTON_LONG;
        fun  = p_dev->fun.long_press;         
    }else if(TDL_BUTTON_PRESS_UP == event) {
        mode = LIG_BUTTON_RELEASE;
        fun  = p_dev->fun.release;  
    }else {
        TAL_PR_ERR("not support button event:%d", event);
    }

    //button function callback
    if(BUTTON_FUN_EMPTY != fun && sg_button_fun_cb) {
        sg_button_fun_cb(name, mode, fun);
    }

    return;
}

STATIC OPERATE_RET __app_lig_button_open(CHAR_T *p_dev_name, TDL_BUTTON_CFG_T *p_dev_cfg, APP_BUTTON_FUN_T *p_fun)
{
    OPERATE_RET op_ret = OPRT_OK;
    TDL_BUTTON_HANDLE button_handle = NULL;

    op_ret = tdl_button_create(p_dev_name, p_dev_cfg, &button_handle);
    if (op_ret != OPRT_OK) {
        TAL_PR_ERR("button:%s create err, ret=%d", p_dev_name, op_ret);
        return op_ret;
    }

    if (p_fun->short_press != BUTTON_FUN_EMPTY) {
        tdl_button_event_register(button_handle, TDL_BUTTON_PRESS_SINGLE_CLICK, __app_lig_button_event_cb);
    }

    if (p_fun->double_click != BUTTON_FUN_EMPTY) {
        tdl_button_event_register(button_handle, TDL_BUTTON_PRESS_DOUBLE_CLICK, __app_lig_button_event_cb);
    }

    if (p_fun->long_press != BUTTON_FUN_EMPTY) {
        tdl_button_event_register(button_handle, TDL_BUTTON_LONG_PRESS_START, __app_lig_button_event_cb);
    }
    
    if (p_fun->release != BUTTON_FUN_EMPTY) {
        tdl_button_event_register(button_handle, TDL_BUTTON_PRESS_UP, __app_lig_button_event_cb);     
    }

    return op_ret;
}

/**
 * @brief          设置按键长按开始有效时间
 *
 * @param[in] :   idx      button index (0<idx<LIGHT_BUTTON_NUM_MAX)
 * @param[in] :   time_ms   长按开始有效时间 (ms)
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_button_long_start_time(UINT_T idx, UINT_T time_ms)
{
    BUTTON_DEV_T *p_dev = NULL;

    if(idx >= sg_button_num || 0 == time_ms) {
        return OPRT_INVALID_PARM;
    }

    if(TRUE == sg_is_button_init) {
        TAL_PR_ERR("please config button before button init");
        return OPRT_COM_ERROR;
    }

    p_dev = &sg_button_dev_arr[idx];

    p_dev->cfg.long_start_vaild_time = time_ms;

    return OPRT_OK;
}

/**
 * @brief          按键功能配置
 *
 * @param[in] :   idx     button index (0<idx<LIGHT_BUTTON_NUM_MAX)
 * @param[in] :   p_fun   button function id
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_button_fun_cfg(UINT_T idx, BUTTON_FUN_CFG_T *p_fun)
{
    BUTTON_DEV_T *p_dev = NULL;

    if(idx >= sg_button_num) {
        return OPRT_INVALID_PARM;
    }

    if(TRUE == sg_is_button_init) {
        TAL_PR_ERR("please config button before button init");
        return OPRT_COM_ERROR;
    }

    p_dev = &sg_button_dev_arr[idx];

    if(p_fun) {
        p_dev->fun.short_press  = p_fun->short_press;
        p_dev->fun.double_click = p_fun->double_click;
        p_dev->fun.long_press   = p_fun->long_press;
    }

    return OPRT_OK;
}

/**
* @brief        按键功能初始化 
*
* @param[in]    trigger_cb    按键功能回调
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET app_light_button_init(APP_LIG_BUTTON_FUN_CB fun_cb)
{
    OPERATE_RET rt = OPRT_OK;
    BUTTON_DEV_T *p_dev = NULL;
    UINT_T i = 0; 

    if(NULL == fun_cb) {
        return OPRT_INVALID_PARM;
    }

    if(TRUE == sg_is_button_init) {
        TAL_PR_ERR("app button already init");
        return OPRT_COM_ERROR;
    }

    if (sg_button_num == 0) {
        TAL_PR_NOTICE("app button do not need init");
        return OPRT_OK;
    }

    for(i=0; i<sg_button_num; i++) {
        p_dev = &sg_button_dev_arr[i];

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
        if (p_dev->fun.long_press == BUTTON_STEP_SET_BRIGHT     ||\
            p_dev->fun.long_press == BUTTON_STEP_SET_HUE        ||\
            p_dev->fun.long_press == BUTTON_STEPLESS_SET_BRIGHT ||\
            p_dev->fun.long_press == BUTTON_STEPLESS_SET_HUE    ||\
            p_dev->fun.long_press == BUTTON_STEPLESS_SET_TEMPER ||\
            p_dev->fun.long_press == BUTTON_STEP_SET_TEMPER) {

            p_dev->fun.release = BUTTON_STOP_CONTINUE_PAINT;
        }
#else
        if (p_dev->fun.long_press == BUTTON_STEPLESS_SET_DIMMING_BRIGHT     ||\
            p_dev->fun.long_press == BUTTON_STEPLESS_SET_BLOCK_BRIGHT       ||\
            p_dev->fun.long_press == BUTTON_AUTO_SIX_COLOR_CYCLE            ||\
            p_dev->fun.long_press == BUTTON_AUTO_WARM3_COLOR_CYCLE          ||\
            p_dev->fun.long_press == BUTTON_AUTO_WARM5_COLOR_CYCLE          ||\
            p_dev->fun.long_press == BUTTON_STEPLESS_SET_DIMMING_TEMPER     ||\
            p_dev->fun.long_press == BUTTON_STEPLESS_SET_BLOCK_TEMPER       ||\
            p_dev->fun.long_press == BUTTON_STEPLESS_TWENTY_COLOR_CYCLE) {

            p_dev->fun.release = BUTTON_STOP_LONG_PRESS;
        }
#endif
        TUYA_CALL_ERR_RETURN(__app_lig_button_open(p_dev->name, &p_dev->cfg, &p_dev->fun));  
    }
    
    sg_button_fun_cb  = fun_cb;
    sg_is_button_init = TRUE;

    TAL_PR_INFO("app light button init OK");

    return OPRT_OK;
}

/**
 * @brief         设置按键数量
 *
 * @param[in] :   num   按键个数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T app_set_button_num(UINT_T num)
{
    sg_button_num = num;

    return;
}

/**
 * @brief       获取按键索引
 *
 * @param[in] :    name     按键名称
 *
 * @return 按键索引
 */
UCHAR_T app_light_get_button_index(CHAR_T *name)
{
    UINT_T i = 0;

    if (NULL == name) {
        return NULL;
    }

    for (i = 0; i < sg_button_num; i++) {
        if (NULL == sg_button_dev_arr[i].name) {
            continue;
        }

        if (0 == strcmp(name, sg_button_dev_arr[i].name)) {
            return i;
        }
    }

    return 0;
}

/**
 * @brief       获取按键调光方向
 *
 * @param[in] :    index     按键编号
 *
 * @return 按键调光方向
 */
UCHAR_T app_light_get_button_single_dimming_dir(UCHAR_T index)
{
    if (index > LIGHT_BUTTON_NUM_MAX) {
        return 0xFF;
    }

    return sg_button_single_dimming_dir[index];
}

/**
 * @brief            获取按键长按调光方向
 *
 * @param[in] :     index           按键编号
 *
 * @return 长按按键调光方向
 */
UCHAR_T app_light_get_button_long_dimming_dir(UCHAR_T index)
{
    if (index > LIGHT_BUTTON_NUM_MAX) {
        return 0xFF;
    }

    return sg_button_long_dimming_dir[index];
}

/**
 * @brief            设置短按/双击每个按键长按调光方向
 *
 * @param[in] :   dir              TRUE:   短按/双击默认降低亮度/色温
 *                                 FALSE:  短按/双击默认增加亮度/色温
 *
 * @return none
 */
VOID_T app_light_button_set_single_dimming_dir_follow(UCHAR_T *dir)
{
    if(NULL == dir) {
        TAL_PR_ERR("single dir is NULL");
        return;
    }

    memcpy(&sg_button_single_dimming_dir, dir, SIZEOF(sg_button_single_dimming_dir));
}

/**
 * @brief            设置长按每个按键长按调光方向
 *
 * @param[in] :   dir              TRUE:   长按默认降低亮度/色温
 *                                 FALSE:  长按默认增加亮度/色温
 *
 * @return none
 */
VOID_T app_light_button_set_long_dimming_dir_follow(UCHAR_T *dir)
{
    if(NULL == dir) {
        TAL_PR_ERR("long dir is NULL");
        return;
    }

    memcpy(&sg_button_long_dimming_dir, dir, SIZEOF(sg_button_long_dimming_dir));
}

/**
 * @brief           退出按键控制准备
 * 
 * @return none
 */
VOID_T app_dimmer_exit_button_ctrl_prepare(VOID_T)
{
    //停止无极调节任务
    app_paint_stop_continue_set();

    //设置按键功能复位
    app_paint_set_warm_color_cnt_reset();
    app_paint_set_seven_color_order_reset();
    app_paint_set_twenty_color_hue_sat_order_reset();
    app_dimmer_set_scene_index_cnt_reset();
    app_dimmer_set_music_index_cnt_reset();
}

#endif