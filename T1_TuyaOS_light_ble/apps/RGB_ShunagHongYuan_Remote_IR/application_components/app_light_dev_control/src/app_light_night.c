/**
 * @file app_light_night.c
 * @author www.tuya.com
 * @brief app_light_night module is used to control device night led switch on/off
 * @version 0.1
 * @date 2025-03-26
 *
 * @copyright Copyright (c) tuya.inc 2025
 *
 */

#include "ty_sys.h"
#include "tuya_app_config.h"

#if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
#include "tkl_gpio.h"
#include "tbl_light_storage.h"
#include "app_light_night.h"

/***********************************************************
************************macro define************************
***********************************************************/
#define  LIG_KEY_NIGHT   "night"
#define  LIG_KEY_LAST_SWITCH_STATE  "last_sw_state"

/***********************************************************
***********************typedef define***********************
***********************************************************/

typedef struct {
    BOOL_T enable;
    UCHAR_T  pin;
    BOOL_T   active_lv;
}APP_NIGHT_CTRL_T;

typedef struct{
    BOOL_T state;   //夜灯开关状态
}APP_NIGHT_DATA_T;

/***********************************************************
********************function declaration********************
***********************************************************/

/***********************************************************
***********************variable define**********************
***********************************************************/
STATIC BOOL_T sg_night_init = FALSE;
STATIC APP_NIGHT_CTRL_T sg_night_ctrl = {
    .enable    = ENABLE_LIGHT_NIGHT,
    .pin       = LIGHT_NIGHT_PIN,
    .active_lv = LIGHT_NIGHT_PIN_LEVEL
};

STATIC APP_NIGHT_DATA_T sg_night_data = {
    .state = FALSE
};

STATIC LAST_SWITCH_STATE_BIT_E sg_last_switch_state = LAST_SWITCH_BIT; 

/***********************************************************
***********************function define**********************
***********************************************************/
#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
STATIC VOID_T __app_light_night_save_cb(CHAR_T *p_key, VOID_T *args)
{
    OPERATE_RET rt = OPRT_OK;

    TUYA_CALL_ERR_LOG(tbl_light_write_data(LIG_KEY_NIGHT, (UCHAR_T *)&sg_night_data.state, SIZEOF(sg_night_data.state)));
    
    return;
}

STATIC VOID_T __app_light_last_switch_save_cb(CHAR_T *p_key, VOID_T *args)
{
    OPERATE_RET rt = OPRT_OK;

    TUYA_CALL_ERR_LOG(tbl_light_write_data(LIG_KEY_LAST_SWITCH_STATE, (UCHAR_T *)&sg_last_switch_state, SIZEOF(UCHAR_T)));
    
    return;
}

/**
 * @brief      设置最后关灯前的开关状态
 *
 * @param[in]  none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_last_switch(LAST_SWITCH_STATE_BIT_E bit)
{
    if(LAST_SWITCH_MAX <= bit) {
        return OPRT_INVALID_PARM;
    }

    sg_last_switch_state = (1 << bit);
    TAL_PR_NOTICE("last_state=%02x", sg_last_switch_state);

    return tbl_light_start_write_timer(LIG_KEY_LAST_SWITCH_STATE);
}

/**
 * @brief      读取最后关灯前的开关状态
 *
 * @param[in]  none
 * 
 * @return LAST_SWITCH_STATE_BIT_E
 */
LAST_SWITCH_STATE_BIT_E app_light_get_memory_last_switch(VOID_T)
{
    if(0 == tbl_light_read_data(LIG_KEY_LAST_SWITCH_STATE, (UCHAR_T *)&sg_last_switch_state, SIZEOF(UCHAR_T))) {
        TAL_PR_DEBUG("read last sw state error");
    }

    return sg_last_switch_state;
}


#endif


STATIC VOID_T __app_light_night_ctrl(BOOL_T state)
{
    TUYA_GPIO_LEVEL_E pin_state = TUYA_GPIO_LEVEL_LOW;

    if (FALSE == sg_night_init) {
        return;
    }

    pin_state = (TRUE == state) ? (sg_night_ctrl.active_lv) : (!sg_night_ctrl.active_lv);

    tkl_gpio_write(sg_night_ctrl.pin, pin_state);

    return;
}


STATIC VOID_T __app_light_upload_night_state(BOOL_T state)
{
    TY_OBJ_DP_S dp_obj_data = {0};

    dp_obj_data.dpid          = LIGHT_NIGHT_DP;
    dp_obj_data.type          = PROP_BOOL;
    dp_obj_data.value.dp_bool = state;

    dev_report_dp_json_async(NULL, &dp_obj_data, 1);
}


/**
 * @brief 夜灯功能配置
 *
 * @param[in]  enable  是否使能夜灯
 * @param[in]  pin     夜灯引脚
 * @param[in]  lv      引脚有效电平
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_night_pin_cfg(BOOL_T enable, UCHAR_T pin, BOOL_T lv)
{
    if(TRUE == sg_night_init) {
        TAL_PR_ERR("please before init");
        return OPRT_COM_ERROR;
    }

    sg_night_ctrl.enable    = enable;
    sg_night_ctrl.pin       = pin;
    sg_night_ctrl.active_lv = lv;

    return OPRT_OK;
}


/**
 * @brief 夜灯初始化
 * 
 * @param[in]  none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_night_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    if(TRUE == sg_night_init) {
        TAL_PR_ERR("is already init");
        return OPRT_COM_ERROR;
    }

    if(FALSE == sg_night_ctrl.enable){
        TAL_PR_NOTICE("night is disable");
        return OPRT_OK;
    }

    TUYA_GPIO_BASE_CFG_T gpio_cfg = {
        .mode   = TUYA_GPIO_PUSH_PULL,
        .direct = TUYA_GPIO_OUTPUT,
        .level  = !sg_night_ctrl.active_lv,
    };

    TUYA_CALL_ERR_RETURN(tkl_gpio_init(sg_night_ctrl.pin, &gpio_cfg));
    
#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    TUYA_CALL_ERR_RETURN(tbl_light_create_write_timer(LIG_KEY_NIGHT, __app_light_night_save_cb, NULL));
    TUYA_CALL_ERR_RETURN(tbl_light_create_write_timer(LIG_KEY_LAST_SWITCH_STATE, __app_light_last_switch_save_cb, NULL));
#endif

    sg_night_init  = TRUE;

    return OPRT_OK;
}



/**
 * @brief       设置夜灯
 *
 * @param[in]   status TRUE:open  FALSE:close
 * 
 * @return
 */
VOID_T app_light_set_night_state(BOOL_T state)
{
    if(FALSE == sg_night_init) {
        TAL_PR_NOTICE("night is not init");
        return;
    }

    __app_light_upload_night_state(state);

    if (state == sg_night_data.state) {
        TAL_PR_NOTICE("night is same=%d",state);
        return;
    }

    sg_night_data.state = state;
    __app_light_night_ctrl(state);

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    tbl_light_start_write_timer(LIG_KEY_NIGHT);
#endif

    return;
}


/**
 * @brief       设置夜灯缓存
 *
 * @param[in]   status TRUE:open  FALSE:close
 * 
 * @return
 */
VOID_T app_light_set_cache_night_state(BOOL_T state)
{
    if(FALSE == sg_night_init) {
        TAL_PR_NOTICE("night is not init");
        return;
    }

    if (state == sg_night_data.state) {
        TAL_PR_NOTICE("night is same=%d",state);
        return;
    }

    sg_night_data.state = state;
}


/**
 * @brief       控制夜灯
 *
 * @param[in]   none
 * 
 * @return
 */
VOID_T app_light_ctrl_night_state(VOID_T)
{
    if(FALSE == sg_night_init) {
        TAL_PR_NOTICE("night is not init");
        return;
    }

    __app_light_night_ctrl(sg_night_data.state);

    return;
}


/**
 * @brief  获取夜灯状态
 *
 * @param   none
 *
 * @return  TRUE:on FALSE:off
 */
BOOL_T app_light_get_night_state(VOID_T)
{
    return sg_night_data.state;
}


/**
 * @brief     获取夜灯记忆的状态
 *     
 * @param     none
 * 
 * @return    TRUE:on  FALSE:off
 */
BOOL_T app_light_get_memory_night_state(VOID_T)
{
    APP_NIGHT_DATA_T night_data;

    night_data.state = FALSE;
#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    if(0 == tbl_light_read_data(LIG_KEY_NIGHT, (UCHAR_T *)&night_data, SIZEOF(APP_NIGHT_DATA_T))) {
        TAL_PR_DEBUG("read night state error");
    }
#endif

    return night_data.state;
}


/**
 * @brief  获取夜灯是否使能
 *
 * @param   none
 *
 * @return  TRUE:enable  FALSE:disable
 */
BOOL_T app_light_get_night_enable(VOID_T)
{
    return sg_night_ctrl.enable;
}


/**
 * @brief  同步夜灯状态
 *
 * @param   none
 *
 * @return
 */
VOID_T app_light_night_syn(VOID_T)
{
    if (FALSE == sg_night_init) {
        return;
    }

    __app_light_upload_night_state(sg_night_data.state);
}


/**
 * @brief  重置夜灯数据
 *
 * @param   none
 *
 * @return
 */
VOID_T app_light_night_reset_state(VOID_T)
{
    /*default night light off*/
    __app_light_night_ctrl(FALSE);

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    tbl_light_cancel_write_timer(LIG_KEY_NIGHT);
    tbl_light_erase_data(LIG_KEY_NIGHT);
#endif

    return;
}

#endif


