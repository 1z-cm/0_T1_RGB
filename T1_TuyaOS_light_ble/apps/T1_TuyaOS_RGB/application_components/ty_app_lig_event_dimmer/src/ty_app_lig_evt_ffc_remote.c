/**
 * @file ty_app_lig_evt_ffc_remote.c
 * @author www.tuya.com
 * @version 0.1
 * @date 2025-5-27
 *
 * @copyright Copyright (c) tuya.inc 2024
 *
 */

#include "tuya_iot_wifi_api.h"
#include "ty_app_lig_event.h"
#include "ty_sys.h"
#include "ty_app_lig_module.h"
#include "tuya_uf_db.h"
#include "tuya_app_config.h"

#include "app_dimmer_paint_method.h"
// #include "app_light_ffc.h"

#if defined(ENABLE_LIGHT_FFC_REMOTE) && (ENABLE_LIGHT_FFC_REMOTE)

#include "ty_app_lig_evt_remote_private.h"

/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/


/***********************************************************
***********************variable define**********************
***********************************************************/
STATIC UCHAR_T bright_reentry_flag = 0;//接收到亮度+-的协议时，一定时间内只处理一次
STATIC TIMER_ID sg_bright_filter_timer = NULL;
/***********************************************************
***********************function define**********************
***********************************************************/

STATIC OPERATE_RET __ty_app_remote_brightdata(IN USHORT_T bri, IN BOOL_T upflag, INOUT UCHAR_T *bright_num)
{
    UCHAR_T i = 0;
    OPERATE_RET opRet = OPRT_OK;
    CONST USHORT_T bright_level[5] = {200, 400, 600, 800, 1000};
    
    for(i = 0; i < 5; i++) {
        if(bri <= bright_level[i]) {
            break;
        }
    }
    
    if( upflag ) {
        if(i < 4) {
            if( bri == bright_level[i] ) {
                i++;
            }
        }
    } else {
        if( i > 0 ){
            i--;
        }else{
            return OPRT_COM_ERROR;//当前亮度小于20%，不做处理，直接返回
        }
    }

    *bright_num = i;

    return OPRT_OK;
}
STATIC VOID_T  __ty_app_remote_lig_set_bright_increment(UCHAR_T *event_data)
{
    BOOL_T upflag = FALSE;
    OPERATE_RET rt = OPRT_OK;
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    LIGHT_MODE_E cur_mode = LIGHT_MODE_INVALID, set_mode = LIGHT_MODE_INVALID; 
    LIGHT_PAINT_T paint = {0};
    UCHAR_T percent = 20;
    UCHAR_T bright_num = 0;
    USHORT_T bright_level[5] = {200, 400, 600, 800, 1000};

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);

    upflag = event_data[0];
    cur_mode = app_light_get_running_mode();
    switch (cur_mode){
    case LIGHT_MODE_WHITE:
        set_mode = LIGHT_MODE_WHITE;
        break;
    case LIGHT_MODE_COLOR:
        if(set_mode == LIGHT_MODE_INVALID){
            set_mode = LIGHT_MODE_COLOR;
        }
        break;
    case LIGHT_MODE_SCENE:
        if(set_mode == LIGHT_MODE_INVALID){
            if ((tp & LIGHT_C_BIT) || (tp & LIGHT_W_BIT)) {
                set_mode = LIGHT_MODE_WHITE;
            }else if ((tp & LIGHT_R_BIT)||(tp & LIGHT_G_BIT)||(tp & LIGHT_B_BIT)) {
                set_mode = LIGHT_MODE_COLOR;
            }else{
                break;//找不到模式,不用停止场景
            }
        }
    #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
        app_dimmer_exit_scene();
    #endif
        break;
    case LIGHT_MODE_MUSIC:
        if(set_mode == LIGHT_MODE_INVALID){
            if ((tp & LIGHT_C_BIT) || (tp & LIGHT_W_BIT)) {
                set_mode = LIGHT_MODE_WHITE;
            }else if ((tp & LIGHT_R_BIT)||(tp & LIGHT_G_BIT)||(tp & LIGHT_B_BIT)) {
                set_mode = LIGHT_MODE_COLOR;
            }else{
                break;//找不到模式,不用停止音乐
            }
        }
    #if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
        app_dimmer_exit_music();
    #endif
        break;
    default:
        break;
    }
    
    rt = app_light_set_mode(set_mode);
    if(rt != OPRT_OK){
        TAL_PR_ERR("ble remote not ctrl");
        return;
    }
    
    app_dimmer_get_paint_color(&paint);
    paint.mode = set_mode;
    app_dimmer_set_cache_paint(&paint, FALSE, FALSE);//同步调光模式
    

    if (set_mode == LIGHT_MODE_WHITE){
        if(__ty_app_remote_brightdata(paint.bt.bright,upflag,&bright_num) != OPRT_OK)
        {
            return;
        }
        paint.bt.bright = bright_level[bright_num];
    }else if(set_mode == LIGHT_MODE_COLOR){
        if(__ty_app_remote_brightdata(paint.hsv.val,upflag,&bright_num) != OPRT_OK)
        {
            return;
        }
        paint.hsv.val = bright_level[bright_num];
    }

    app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);

    return;
}

STATIC VOID_T __ty_app_remote_lig_set_onoff(UCHAR_T *p_switch)
{
    BOOL_T onoff = FALSE;
    BOOL_T ret = FALSE;
    UCHAR_T switch_status;

    switch_status = p_switch[0];
    if(switch_status > 0x01){
        switch_status = 0x01;
    }

    onoff = app_light_get_switch_state();
    if (switch_status) {
        TAL_PR_NOTICE("remoter turn on!");
        if(!onoff) {
            ty_app_lig_ctrl_switch(TRUE);
            ret = TRUE;
        }
    } else {
        TAL_PR_NOTICE("remoter turn off!");
        if(onoff) {
            ty_app_lig_ctrl_switch(FALSE);
            ret = TRUE;
        }
    }

    if(switch_status == onoff){
        TAL_PR_NOTICE("switch is same");
    }

    return ret;


}

STATIC VOID __ty_app_reentry_timercb(IN UINT_T timerID, IN PVOID_T pTimerArg)
{
    bright_reentry_flag = 0;
}

/**
 * @brief        ffc remote event process
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */

VOID_T ty_app_lig_event_ffc_remote(APP_EVENT_MSG_S *event)
{
    OPERATE_RET rt = OPRT_OK;
    
    if(NULL == event) {
        return;
    }

    //配网提示中,不允许执行遥控器命令
    #if defined(ENABLE_LIGHT_NET_INDICATE) && (ENABLE_LIGHT_NET_INDICATE)
    if(app_light_net_indicate_is_running() == TRUE){
        TAL_PR_ERR("net indicate is running");
        return;
    }
    #endif

    //关灯下只允许开灯命令执行
    if(app_light_get_switch_state() == FALSE){
        if(event->event_id == EVT_LIG_FFC_EVT_SWITCH_ONOFF || \
            event->event_id == EVT_LIG_FFC_DP_PROC || event->event_id == EVT_LIG_FFC_BIND_INDICATE){
        }else{
            TAL_PR_ERR("light is off");
            return;
        }
    }

    if(event->event_id != EVT_LIG_FFC_DP_PROC){
        if(event->event_id == EVT_LIG_FFC_EVT_FAVORITES){
            if(ty_app_remote_lig_stop_favourite((UCHAR_T *)event->data) == FALSE)
            {
                return;
            }else{
                ty_app_lig_interrupt_timing();
            }
        }else{
            ty_app_lig_interrupt_timing();
        }
    }


    //退出提示
    app_pait_indicate_exit();

    //退出按键准备
    #if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
    app_dimmer_exit_button_ctrl_prepare();
    #endif

    switch(event->event_id){
        case EVT_LIG_FFC_EVT_BRIGHT_STEP:{
            //亮度步进调节
            ty_app_remote_lig_set_bright((UCHAR_T *)event->data, event->size);
        }break;

        case EVT_LIG_FFC_EVT_TEMP_STEP:{
            //色温步进调节
            ty_app_remote_lig_set_tempr((UCHAR_T *)event->data, event->size, FFC_REMOTE);
        }break;
        
        case EVT_LIG_FFC_EVT_H_STEP:
        {
            ty_app_remote_lig_set_hsv((UCHAR_T *)event->data, event->size, FFC_REMOTE);
        }break;

        case EVT_LIG_FFC_EVT_COLOR_H_SPELESS:{
            //彩光无极调节
            ty_app_remote_lig_set_hsv_stepless((UCHAR_T *)event->data, event->size);
        }break;

        case EVT_LIG_FFC_EVT_COLOR_HSV_SET:{
            //HSV控制 实际未启用 
            //ty_app_remote_lig_set_hsv((UCHAR_T *)event->data, event->size, FFC_REMOTE);
        }break;

        case EVT_LIG_FFC_EVT_SWITCH_SCENES:{
            //情景切换
            ty_app_remote_lig_change_scene((UCHAR_T *)event->data, event->size);
        }break;

        case EVT_LIG_FFC_EVT_FAVORITES:{
            //喜好收藏
            ty_app_remote_lig_favorites((UCHAR_T *)event->data, event->size);
        }break;

        case EVT_LIG_FFC_EVT_BRIGHT_STEPLESS:{
            //亮度无极调节
            ty_app_remote_lig_set_bright_stepless((UCHAR_T *)event->data, event->size);
        }break;

        case EVT_LIG_FFC_EVT_TEMP_STEPLESS:{
            //色温无极调节
            ty_app_remote_lig_set_tempr_stepless((UCHAR_T *)event->data, event->size, FFC_REMOTE);
        }break;

        case EVT_LIG_FFC_EVT_NIGHT:{
            //夜灯
            ty_app_remote_lig_night((UCHAR_T *)event->data, event->size, FFC_REMOTE);
        }break;

        case EVT_LIG_FFC_EVT_SCHEDULED_CLOSE:
        {
            ty_app_lig_remote_countdown((UCHAR_T *)event->data, event->size);
        }break;

        case EVT_LIG_FFC_EVT_COLOR_CHANGE:
        {
            ty_app_remote_lig_set_seven_color((UCHAR_T *)event->data, event->size);
        }break;

        case EVT_LIG_FFC_EVT_MESH_BTIGHT_INCREMENT:
        {
            if(sg_bright_filter_timer == NULL)
            {
                TUYA_CALL_ERR_RETURN(tal_sw_timer_create(__ty_app_reentry_timercb, NULL, &sg_bright_filter_timer));
            }
            if(bright_reentry_flag == 0){
                __ty_app_remote_lig_set_bright_increment((UCHAR_T *)event->data);
                bright_reentry_flag = 1;
                tal_sw_timer_start(sg_bright_filter_timer, 400, TAL_TIMER_ONCE);
            }
        }break;

        case EVT_LIG_FFC_EVT_SWITCH_ONOFF:
        {
            __ty_app_remote_lig_set_onoff((UCHAR_T *)event->data);
        }break;
        case EVT_LIG_FFC_BIND_INDICATE:
        {
            ty_app_remote_lig_indicate(3);
        }break;

        case EVT_LIG_FFC_DP_PROC:
        {
            app_ffc_enable_proc(*(BOOL_T *)event->data);
        }break;

        default:{
        }break;
    }
}

#endif