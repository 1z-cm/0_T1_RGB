/**
 * @file app_light_buzzer.c
 * @author www.tuya.com
 * @brief app_light_buzzer module is used to control device buzzer 
 * @version 0.1
 * @date 2025-03-28
 *
 * @copyright Copyright (c) tuya.inc 2025
 *
 */

#include "ty_sys.h"
#include "tuya_app_config.h"

#if defined(ENABLE_LIGHT_BUZZER) && (ENABLE_LIGHT_BUZZER)
#include "tkl_pinmux.h"
#include "tkl_pwm.h"
#include "app_light_buzzer.h"

/***********************************************************
************************macro define************************
***********************************************************/

#define BUZZER_VOICE_DEFAULT_DUTY          5000    	//0~10000

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef struct {
    VOICE_TYPE_E type;
    USHORT_T short_cnt;   //短滴次数
    USHORT_T duty;
}APP_BUZZER_CTRL_T;

typedef struct {
    BOOL_T enable;
    BOOL_T init;
    TIMER_ID timer_id;
    UCHAR_T  pin;
    TUYA_PWM_NUM_E ch;
    INT_T   pwm_frequrncy;
    APP_BUZZER_CTRL_T ctrl;
}APP_BUZZER_INFO_T;
/***********************************************************
********************function declaration********************
***********************************************************/

/***********************************************************
***********************variable define**********************
***********************************************************/
STATIC APP_BUZZER_INFO_T sg_buzzer = {
    .enable    = ENABLE_LIGHT_BUZZER,
    .init      = FALSE,
    .timer_id  = NULL,
    .pin       = LIGHT_BUZZER_PIN,
    .ch        = TUYA_PWM_NUM_MAX,
    .pwm_frequrncy = LIGHT_BUZZER_PWM_FREQURNCY
};

/***********************************************************
***********************function define**********************
***********************************************************/

//短滴
STATIC VOID_T __app_light_buzzer_short_ctrl(VOID_T)
{
    STATIC UCHAR_T cnt = 0;

    if((VOICE_TYPE_SHORT != sg_buzzer.ctrl.type) || (0 == sg_buzzer.ctrl.short_cnt)) {
        return;
    }

    cnt++;

    if(cnt > (sg_buzzer.ctrl.short_cnt * 2 - 1)){
        cnt = 0;
        sg_buzzer.ctrl.short_cnt = 0;
        tkl_pwm_stop(sg_buzzer.ch);
        tal_sw_timer_stop(sg_buzzer.timer_id);
        return;
    }

    tkl_pwm_duty_set(sg_buzzer.ch, sg_buzzer.ctrl.duty);

    if(cnt % 2 == 0) {
        tkl_pwm_stop(sg_buzzer.ch);
    }else{
        tkl_pwm_start(sg_buzzer.ch);
    }

    return;
}


//长滴
STATIC VOID_T __app_light_buzzer_long_ctrl(VOID_T)
{
    if(VOICE_TYPE_LONG != sg_buzzer.ctrl.type){
        return;
    }

    tkl_pwm_duty_set(sg_buzzer.ch, sg_buzzer.ctrl.duty);
    tkl_pwm_start(sg_buzzer.ch);
}


VOID_T __buzzer_ctrl_timer_cb(TIMER_ID timer_id, VOID_T *arg)
{
    if(VOICE_TYPE_SHORT == sg_buzzer.ctrl.type){
        __app_light_buzzer_short_ctrl();
    }else if (VOICE_TYPE_LONG == sg_buzzer.ctrl.type){
        tkl_pwm_stop(sg_buzzer.ch);
        tal_sw_timer_stop(sg_buzzer.timer_id);
    }

    return;
}


/**
 * @brief      蜂鸣器功能配置
 *
 * @param[in]  enable       是否使能蜂鸣器
 * @param[in]  pin          蜂鸣器引脚
 * @param[in]  pwm_freq     pwm频率
 * 
 * @attention  please call this function before app_light_buzzer_init
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_buzzer_cfg(BOOL_T enable, UCHAR_T pin, INT_T pwm_freq)
{
    if(TRUE == sg_buzzer.init) {
        TAL_PR_ERR("please before init");
        return OPRT_COM_ERROR;
    }

    sg_buzzer.enable        = enable;
    sg_buzzer.pin           = pin;
    sg_buzzer.pwm_frequrncy = pwm_freq;

    return OPRT_OK;
}


/**
 * @brief      蜂鸣器初始化
 * 
 * @param[in]  none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_buzzer_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    TUYA_PWM_BASE_CFG_T pwm_cfg = {0};

    if(FALSE == sg_buzzer.enable){
        TAL_PR_NOTICE("buzzer is disable");
        return OPRT_OK;
    }

    if(TRUE == sg_buzzer.init) {
        TAL_PR_ERR("buzzer is already init");
        return OPRT_COM_ERROR;
    }

    memset((UCHAR_T *)&pwm_cfg, 0x00, SIZEOF(pwm_cfg));

    pwm_cfg.frequency = sg_buzzer.pwm_frequrncy;
    pwm_cfg.polarity  = TUYA_PWM_POSITIVE;
    pwm_cfg.duty      = 0;

    sg_buzzer.ch = (TUYA_PWM_NUM_E)tkl_io_pin_to_func((UINT32_T)sg_buzzer.pin, TUYA_IO_TYPE_PWM);

    TUYA_CALL_ERR_RETURN(tkl_pwm_init(sg_buzzer.ch, &pwm_cfg));

    TUYA_CALL_ERR_RETURN(tal_sw_timer_create(__buzzer_ctrl_timer_cb, NULL, &sg_buzzer.timer_id));

    sg_buzzer.ctrl.duty = BUZZER_VOICE_DEFAULT_DUTY;
    sg_buzzer.init  = TRUE;

    return OPRT_OK;
}


/**
 * @brief       设置蜂鸣器短滴声音
 *
 * @param[in]   ms  声音持续时间与间隔时间
 * @param[in]   cnt 声音发出次数
 * 
 * @return
 */
VOID_T app_light_set_buzzer_short(TIME_MS ms, UCHAR_T cnt)
{
    if(FALSE == sg_buzzer.init) {
        return;
    }

    tkl_pwm_stop(sg_buzzer.ch);
    tal_sw_timer_stop(sg_buzzer.timer_id);

    sg_buzzer.ctrl.type = VOICE_TYPE_SHORT;
    sg_buzzer.ctrl.short_cnt = cnt;

    tal_sw_timer_start(sg_buzzer.timer_id, ms, TAL_TIMER_CYCLE);
    tal_sw_timer_trigger(sg_buzzer.timer_id);

    return;
}


/**
 * @brief       设置蜂鸣器长滴声音
 *
 * @param[in]   ms  声音持续时间
 * 
 * @return
 */
VOID_T app_light_set_buzzer_long(TIME_MS ms)
{
    if(FALSE == sg_buzzer.init) {
        return;
    }

    tkl_pwm_stop(sg_buzzer.ch);
    tal_sw_timer_stop(sg_buzzer.timer_id);

    sg_buzzer.ctrl.type = VOICE_TYPE_LONG;
    sg_buzzer.ctrl.short_cnt = 0;

    __app_light_buzzer_long_ctrl();

    tal_sw_timer_start(sg_buzzer.timer_id, ms, TAL_TIMER_ONCE);

    return;
}


/**
 * @brief  获取蜂鸣器是否使能
 *
 * @param   none
 *
 * @return  TRUE:enable  FALSE:disable
 */
BOOL_T app_light_get_buzzer_enable(VOID_T)
{
    return sg_buzzer.enable;
}


#endif


