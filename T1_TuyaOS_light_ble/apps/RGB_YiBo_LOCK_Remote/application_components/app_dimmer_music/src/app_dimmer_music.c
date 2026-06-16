/**
 * @file app_dimmer_music.c
 * @author www.tuya.com
 * @version 0.1
 * @date 2022-03-16
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#include "ty_sys.h"
#include "tuya_app_config.h"

#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
#include "tdu_light_types.h"
#include "tdl_dimmer_manage.h"
#include "tbs_light_color_converter.h"

#if defined(ENABLE_DIMMER_REAL_MUSIC) && (ENABLE_DIMMER_REAL_MUSIC)
#include "tfm_color_shade.h"
#endif

#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
#include "app_dimmer_local_music.h"
#endif

#include "app_dimmer_music.h"
/***********************************************************
*************************macro define***********************
***********************************************************/
#define DIMMER_REAL_MUSIC_SPEEDMS 150u

/***********************************************************
***********************typedef define***********************
***********************************************************/
#if defined(ENABLE_DIMMER_REAL_MUSIC) && (ENABLE_DIMMER_REAL_MUSIC)
typedef struct {
    TDL_DIMMER_HANDLE   dimmer_handle;
    LIGHT_CTRL_HANDLE   light_ctrl_handle;
    TFM_SHADE_HANDEL_T  shade_handle;
    BOOL_T is_running;
} REAL_MUSIC_PARAM_T;
#endif

/***********************************************************
***********************variable define**********************
***********************************************************/
#if defined(ENABLE_DIMMER_REAL_MUSIC) && (ENABLE_DIMMER_REAL_MUSIC)
STATIC REAL_MUSIC_PARAM_T sg_real_music_param = {0};
STATIC COLOR_HSV_T sg_real_music_color = {0};
#endif

#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
STATIC BOOL_T             sg_enable_local_music = TRUE;
#else 
STATIC BOOL_T             sg_enable_local_music = FALSE;
#endif

STATIC BOOL_T             sg_is_running     = FALSE;
/***********************************************************
***********************function define**********************
***********************************************************/
STATIC OPERATE_RET __app_dimmer_set_standby_color(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    TDL_DIMMER_HANDLE dev_handle = NULL;
    LIGHT_CTRL_HANDLE color_hdl  = NULL;
    LIGHT_HSVBT_T hsvbt = {0,0,0,0,0};
    LIGHT_RGBCW_T rgbcw = {0,0,0,0,0};


    hsvbt.hue = LIGHT_COLOR_HUE_RED;
    hsvbt.sat = LIGHT_COLOR_RESOLUTION;
    hsvbt.val = LIGHT_COLOR_RESOLUTION;
    TUYA_CALL_ERR_RETURN(tbs_light_color_converter_find(LIGHT_DEV_NAME, &color_hdl));
    TUYA_CALL_ERR_RETURN(tbs_light_hsvbt_convert_rgbcw(color_hdl, &hsvbt, &rgbcw));

    TUYA_CALL_ERR_RETURN(tdl_dimmer_find(LIGHT_DEV_NAME, &dev_handle));
    TUYA_CALL_ERR_RETURN(tdl_dimmer_output(dev_handle, &rgbcw)); 

    return OPRT_OK;
}


#if defined(ENABLE_DIMMER_REAL_MUSIC) && (ENABLE_DIMMER_REAL_MUSIC)

/**
 * @brief   获取音乐实时
 *
 * @param[in]   none
 *
 */
VOID app_dimmer_get_real_music_color(COLOR_HSV_T *music_color)
{
    memcpy(music_color, &sg_real_music_color, sizeof(COLOR_HSV_T));
    return;
}

STATIC VOID_T __app_real_music_shade_color_step_cb(TFM_SHADE_HANDEL_T handle, LIGHT_RGBCW_T *src_rgbcw, LIGHT_RGBCW_T *curr_rgbcw, \
                                        LIGHT_RGBCW_T *target_rgbcw, UCHAR_T num, UCHAR_T shade_color, VOID_T*arg)
{
    tdl_dimmer_output_for_shade(sg_real_music_param.dimmer_handle, src_rgbcw, curr_rgbcw, target_rgbcw);
}

STATIC OPERATE_RET __app_dimmer_real_music_create_shade_task(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    TUYA_CALL_ERR_RETURN(tfm_color_shade_task_create(1, __app_real_music_shade_color_step_cb, \
                                                     NULL, LIGHT_CTRL_TYPE_RGBCW, LIGHT_COLOR_RESOLUTION, &sg_real_music_param.shade_handle));

    return rt;
}

STATIC OPERATE_RET __app_dimmer_real_music_ctrl_color(DIMMER_REAL_MUSIC_CTRL_T *p_ctrl)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_RGBCW_T curent_color = {0};
    LIGHT_RGBCW_T color_data = {0};
    COLOR_HSV_T temp_color = {0};

    temp_color.hue = p_ctrl->hsvbt_data.hue;
    temp_color.sat = p_ctrl->hsvbt_data.sat;
    temp_color.val = p_ctrl->hsvbt_data.val;

    memcpy(&sg_real_music_color, &temp_color, sizeof(COLOR_HSV_T));

    TUYA_CALL_ERR_RETURN(tbs_light_hsv_convert_rgbcw(sg_real_music_param.light_ctrl_handle, &temp_color, &color_data));

    rt = tdl_dimmer_get_current_rgbcw(sg_real_music_param.dimmer_handle, &curent_color);
    if(OPRT_OK != rt){
        TAL_PR_ERR("real music get rgbcw err=%d",rt);
        return rt;
    }

    switch (p_ctrl->change_mode) {
    case JUMP_CHANGE:{
        TUYA_CALL_ERR_RETURN(tdl_dimmer_output(sg_real_music_param.dimmer_handle, &color_data));

    } break;
    case SHADE_CHANGE:{
        if (NULL == sg_real_music_param.shade_handle) {
            TUYA_CALL_ERR_RETURN(__app_dimmer_real_music_create_shade_task());
        } else {
            if(TRUE == tfm_is_color_shade_task_running(sg_real_music_param.shade_handle)) {
                tfm_color_shade_task_stop(sg_real_music_param.shade_handle);
            }
        }

        TUYA_CALL_ERR_RETURN(tfm_color_shade_task_start(sg_real_music_param.shade_handle, \
                             &curent_color, &color_data, 1, DIMMER_REAL_MUSIC_SPEEDMS));

    } break;
    default:
        break;
    }

    return OPRT_OK;
}

STATIC OPERATE_RET __app_dimmer_real_music_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    
    TUYA_CALL_ERR_RETURN(tdl_dimmer_find(LIGHT_DEV_NAME, &sg_real_music_param.dimmer_handle));
    TUYA_CALL_ERR_RETURN(tbs_light_color_converter_find(LIGHT_DEV_NAME, &sg_real_music_param.light_ctrl_handle));
    
    sg_real_music_param.shade_handle = NULL;

    TAL_PR_INFO("dimmer music init OK!");
    
    return OPRT_OK;
}

STATIC OPERATE_RET __app_dimmer_enter_real_music(DIMMER_REAL_MUSIC_CTRL_T *p_ctrl)
{
    OPERATE_RET rt = OPRT_OK;

    TY_APP_PARAM_CHECK(NULL != p_ctrl);

    TUYA_CALL_ERR_RETURN(__app_dimmer_real_music_ctrl_color(p_ctrl));

    sg_real_music_param.is_running = TRUE;

    return OPRT_OK;
}

STATIC OPERATE_RET __app_dimmer_exit_real_music(VOID_T)
{
    if(FALSE == sg_real_music_param.is_running) {
        return OPRT_OK;
    }

    if (NULL != sg_real_music_param.shade_handle) {
        if(TRUE == tfm_is_color_shade_task_running(sg_real_music_param.shade_handle)) {
            tfm_color_shade_task_stop(sg_real_music_param.shade_handle);
        }

        tfm_color_shade_task_release(sg_real_music_param.shade_handle);
        sg_real_music_param.shade_handle = NULL;
    }

    sg_real_music_param.is_running = FALSE;

    return OPRT_OK;
}

STATIC OPERATE_RET __app_dimmer_pause_real_music(VOID_T)
{
    if(FALSE == sg_real_music_param.is_running) {
        return OPRT_OK;
    }

    sg_real_music_param.is_running = FALSE;

    return OPRT_OK;
}




STATIC OPERATE_RET __app_dimmer_recover_real_music(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    sg_real_music_param.is_running = TRUE;

    return rt;
}
#endif

/**
 * @brief   禁止本地音乐功能
 *
 * @param[in]   none
 *
 * @return  none
 */
VOID_T app_dimmer_disable_local_music(VOID_T)
{
    #if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
    if(TRUE == sg_is_running && LOCAL_MUSIC_TYPE == app_dimmer_get_music_type()) {
        app_dimmer_exit_local_music();
    }
    #endif

    sg_enable_local_music = FALSE;

    return;
}

/**
 * @brief   本地音乐功能是否使能
 *
 * @param[in]   none
 *
 * @return  TRUE 本地音乐功能使能  FALSE 本地音乐功能不使能
 */
BOOL_T app_dimmer_is_local_music_enable(VOID_T)
{
    return sg_enable_local_music;
}


/**
 * @brief 全彩音乐节律初始化
 *
 * @param none
 *
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_music_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

#if defined(ENABLE_DIMMER_REAL_MUSIC) && (ENABLE_DIMMER_REAL_MUSIC)
    TUYA_CALL_ERR_RETURN(__app_dimmer_real_music_init());
#endif

#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
    if(TRUE == sg_enable_local_music) {
        TUYA_CALL_ERR_RETURN(app_dimmer_local_music_init());
    }
#endif

    return rt;
}

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
/**
 * @brief    recover memory data
 * 
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_music_recover_memory_data(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    #if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
    if(TRUE == sg_enable_local_music) {
        TUYA_CALL_ERR_RETURN(app_dimmer_local_music_recover_memory_data());
    }
    #endif

    return rt;
}
#endif

/**
 * @brief   进入音乐节律
 *
 * @param[in]   music_tp               音乐模式 本地音乐/在线音乐
 * @param[in]   p_local_music_cfg      本地音乐控制参数，如果选择在线音乐，该参数可传入NULL
 * @param[in]   p_real_music_cfg       在线音乐控制参数，如果选择本地音乐，该参数可传入NULL
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_music(APP_MUSIC_TYPE_E music_tp, \
                                   DIMMER_LOCAL_MUSIC_CTRL_T *p_local_music_cfg, \
                                   DIMMER_REAL_MUSIC_CTRL_T *p_real_music_cfg)
{
    OPERATE_RET rt = OPRT_OK;

    switch(music_tp) {
#if defined(ENABLE_DIMMER_REAL_MUSIC) && (ENABLE_DIMMER_REAL_MUSIC)
        case REAL_MUSIC_TYPE:
            TUYA_CALL_ERR_RETURN(__app_dimmer_enter_real_music(p_real_music_cfg));
            #if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
            app_dimmer_set_local_music_state(FALSE);
            #endif
        break;
#endif
#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
        case LOCAL_MUSIC_TYPE:{
            __app_dimmer_set_standby_color();

            TUYA_CALL_ERR_RETURN(app_dimmer_enter_local_music(p_local_music_cfg));
        }
        break;
#endif
        default:
            TAL_PR_ERR("not support music type:%d", music_tp);
        return OPRT_NOT_SUPPORTED;
    }

    sg_is_running = TRUE;

    return rt;   
}

#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
/**
 * @brief   进入某一个音乐节律
 *
 * @param[in]   music_tp               音乐模式 本地音乐/在线音乐
 * @param[in]   music_mode             本地音乐模式
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_selected_music_mode(APP_MUSIC_TYPE_E music_tp, \
                                                DIMMER_LOCAL_MUSIC_MODE_E music_mode)
{
    OPERATE_RET rt = OPRT_OK;

    if(REAL_MUSIC_TYPE == music_tp) {
        TAL_PR_ERR("not support music type:%d", music_tp);
        return OPRT_NOT_SUPPORTED;
    }

    app_dimmer_enter_selected_local_music_mode(music_mode);

    sg_is_running = TRUE;

    return rt;
}

/**
 * @brief   顺序切换本地音乐模式
 *
 * @param[in]   music_tp               音乐模式 本地音乐/在线音乐
 * @param[in]   is_add                 TRUE:  每切换一次,本地音乐序列递增 FALSE: 每切换一次,本地音乐序列递减
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_change_music_mode(APP_MUSIC_TYPE_E music_tp, BOOL_T is_add)
{
    OPERATE_RET rt = OPRT_OK;

    if(REAL_MUSIC_TYPE == music_tp) {
        TAL_PR_ERR("not support music type:%d", music_tp);
        return OPRT_NOT_SUPPORTED;
    }

    app_dimmer_change_local_music_mode(is_add);

    sg_is_running = TRUE;

    return rt;   
}
#endif

/**
 * @brief   退出本地音乐
 *
 * @param[in]   none      
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_exit_music(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    if(FALSE == sg_is_running) {
        return OPRT_OK;
    }

    #if defined(ENABLE_DIMMER_REAL_MUSIC) && (ENABLE_DIMMER_REAL_MUSIC)
    TUYA_CALL_ERR_RETURN(__app_dimmer_exit_real_music());
    #endif

    #if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
    if(TRUE == sg_enable_local_music) {
        TUYA_CALL_ERR_RETURN(app_dimmer_exit_local_music());
    }
    #endif

    sg_is_running = FALSE;

    return rt;
}

/**
 * @brief   暂停本地音乐
 *
 * @param[in]   none      
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_pause_music(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    if(FALSE == sg_is_running) {
        return OPRT_OK;
    }

    #if defined(ENABLE_DIMMER_REAL_MUSIC) && (ENABLE_DIMMER_REAL_MUSIC)
    TUYA_CALL_ERR_RETURN(__app_dimmer_pause_real_music());
    #endif

    #if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
    if(TRUE == sg_enable_local_music) {
        TUYA_CALL_ERR_RETURN(app_dimmer_pause_local_music());
    }
    #endif

    sg_is_running = FALSE;

    return rt;
}

/**
 * @brief   恢复本地音乐
 *
 * @param[in]   none      
 * 
 * @return none
 */
VOID_T app_dimmer_recover_music(VOID_T)
{
    APP_MUSIC_TYPE_E music_tp  = MUSIC_TYPE_INVALID;

    if(TRUE == sg_is_running) {
        return;
    }

    music_tp = app_dimmer_get_music_type();

    __app_dimmer_set_standby_color();

    switch(music_tp) {
        case REAL_MUSIC_TYPE: {
        #if defined(ENABLE_DIMMER_REAL_MUSIC) && (ENABLE_DIMMER_REAL_MUSIC)
            __app_dimmer_recover_real_music();
        #else 
            TAL_PR_ERR("not support music type:%d", music_tp);
        #endif
        } break;

        case LOCAL_MUSIC_TYPE: {
        #if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
            if(TRUE == sg_enable_local_music) {
                app_dimmer_recover_local_music();
            }else {
                TAL_PR_ERR("local music disable"); 
            }
        #else 
            TAL_PR_ERR("not support music type:%d", music_tp);
        #endif
        }break;

        default:
            TAL_PR_ERR("not support music type:%d", music_tp);
        return;
    }

    sg_is_running = TRUE;

    return;
}

/**
 * @brief   当前本地音乐是否正在运行
 *
 * @param   none
 *
 * @return TRUE: 正在运行   FALSE: 不在运行状态
 */
BOOL_T app_dimmer_music_is_running(VOID_T)
{
    return sg_is_running;
}

/**
 * @brief   本地音乐上报同步
 *
 * @param[in]   none
 *
 * @return none
 */
VOID_T app_dimmer_music_syn(VOID_T)
{
#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
    if(TRUE == sg_enable_local_music) {
        app_dimmer_local_music_syn();
    }
#endif

    return;
}

/**
 * @brief 清除音乐数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_music_reset_data(VOID_T)
{
#if defined(ENABLE_DIMMER_REAL_MUSIC) && (ENABLE_DIMMER_REAL_MUSIC)
    __app_dimmer_exit_real_music();
#endif

#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
    if(TRUE == sg_enable_local_music) {
        app_dimmer_local_music_reset_data();
    }
#endif  

    return;
}

/**
 * @brief 恢复音乐默认数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_music_recover_default_data(VOID_T)
{
#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
    if(TRUE == sg_enable_local_music) {
        app_dimmer_local_music_recover_default_data();
    }
#endif 

    return;
}


/**
 * @brief   获取音乐类型
 *
 * @param[in]   none
 *
 * @return  APP_MUSIC_TYPE_E
 */
APP_MUSIC_TYPE_E app_dimmer_get_music_type(VOID_T)
{
    APP_MUSIC_TYPE_E music_tp  = MUSIC_TYPE_INVALID;

#if defined(ENABLE_DIMMER_REAL_MUSIC) && (ENABLE_DIMMER_REAL_MUSIC)
    /* default type */
    music_tp = REAL_MUSIC_TYPE;
#endif

#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
    if(TRUE == sg_enable_local_music && (TRUE == app_dimmer_is_local_music_open())) {
        music_tp = LOCAL_MUSIC_TYPE;
    }
#endif

    return music_tp;
}





#endif