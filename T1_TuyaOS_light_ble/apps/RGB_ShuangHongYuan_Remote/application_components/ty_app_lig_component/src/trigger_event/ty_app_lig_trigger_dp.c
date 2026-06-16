/**
 * @file ty_app_lig_trigger_dp.c
 * @author www.tuya.com
 * @version 0.1
 * @date 2022-05-31
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */
#include "tuya_app_config.h"
#include "ty_sys.h"

#include "tbs_light_color_converter.h"
#include "tdu_light_types.h"

#include "ty_app_starts_up_intf.h"
#include "ty_app_lig_event.h"
#include "ty_app_lig_module.h"

#if defined(ENABLE_RGB_LINE_SEQUENCE_SET_ENALBE) && (ENABLE_RGB_LINE_SEQUENCE_SET_ENALBE)
#include "tdd_pixel_type.h"
#endif
/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/

/***********************************************************
***********************variable define**********************
***********************************************************/

/***********************************************************
***********************function define**********************
***********************************************************/

#if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
STATIC BOOL_T last_switch_all = FALSE;
STATIC BOOL_T cur_switch_all = FALSE;
VOID_T __check_cur_all_switch_state(IN CONST TY_RECV_OBJ_DP_S *dp)
{
    int i = 0;
    cur_switch_all = FALSE;

    for (i = 0; i < dp->dps_cnt; i++) {
        if(LIGHT_SWITCH_DP == dp->dps[i].dpid) {
            cur_switch_all |= dp->dps[i].value.dp_bool;
        }else if (LIGHT_NIGHT_DP == dp->dps[i].dpid) {
            cur_switch_all |= dp->dps[i].value.dp_bool;
        }
    }
}

VOID_T __check_last_all_switch_state(VOID_T)
{
    BOOL_T switch_state = app_light_get_switch_state();
    BOOL_T night_state = app_light_get_night_state();

    last_switch_all = switch_state | night_state;
}


BOOL_T ty_app_get_last_all_switch_state(VOID_T)
{
    return last_switch_all;
}
BOOL_T ty_app_get_cur_all_switch_state(VOID_T)
{
    return cur_switch_all;
}

#endif

/**
 * @brief  进入模式切换前期处理
 *
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET ty_app_lig_mode_check_prepare(IN LIGHT_MODE_E mode)
{
    OPERATE_RET ret = OPRT_OK;
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);

    //3路灯白光、1路/2路灯彩光、大于5路灯
    if(((LIGHT_RGB_BIT == tp) && (LIGHT_MODE_WHITE == mode)) || \
        (((LIGHT_C_BIT == tp) || (LIGHT_CW_BIT == tp)) && (LIGHT_MODE_COLOR == mode)) || \
        (tp > LIGHT_RGBCW_BIT)) {
        TAL_PR_ERR("mode(%d) check err", mode);
        return OPRT_NOT_SUPPORTED;
    }

    //1/2路灯，没有music模式
    if(((LIGHT_C_BIT == tp) || (LIGHT_CW_BIT == tp)) && (LIGHT_MODE_MUSIC == mode)) {
        TAL_PR_ERR("1/2 way no music mode:%d", mode);
        return OPRT_NOT_SUPPORTED;
    }

    return ret;
}


/**
* @brief 光源普通dp处理回调
*
* @param[in] root
* @return TRUE:sucess FALSE:failed
*/
STATIC BOOL_T __ty_app_lig_obj_dp_proc(TY_OBJ_DP_S *root)
{
    UCHAR_T dpid = 0;
    OPERATE_RET rt = OPRT_COM_ERROR;

    dpid = root->dpid;

    TAL_PR_NOTICE("obj dpid:%d", dpid);

    switch (dpid) {
#if defined(LIGHT_SWITCH_DP) && (LIGHT_SWITCH_DP)
    case LIGHT_SWITCH_DP:{
        if(TRUE == root->value.dp_bool) {
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_SWITCH_ON, NULL, 0);
        }else {
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_SWITCH_OFF, NULL, 0);
        }
    }
    break;
#endif

#if defined(LIGHT_NIGHT_DP) && (LIGHT_NIGHT_DP)
    case LIGHT_NIGHT_DP:{
        if(TRUE == root->value.dp_bool) {
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_NIGHT_ON, NULL, 0);
        }else {
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_NIGHT_OFF, NULL, 0);
        }
    }
    break;
#endif

#if defined(LIGHT_MODE_DP) && (LIGHT_MODE_DP)
    case LIGHT_MODE_DP:{
        LIGHT_MODE_E light_mode = root->value.dp_enum;

        rt = ty_app_lig_mode_check_prepare(light_mode);
        if(OPRT_OK != rt) {
            break;
        }

#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
        if (LIGHT_MODE_WHITE == light_mode) {
            app_light_matter_update_mode(MATTER_COLOR_MODE_CT);
        } else if (LIGHT_MODE_COLOR == light_mode) {
            app_light_matter_update_mode(MATTER_COLOR_MODE_HS);
        }
#endif
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_MODE, &light_mode, SIZEOF(LIGHT_MODE_E));
    }
    break;
#endif

#if defined(ENABLE_LIGHT_POR_DND) && (ENABLE_LIGHT_POR_DND)   
    case LIGHT_POR_DND_DP:{
        if(TRUE == root->value.dp_bool) {
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_ENABLE_POR_DND, NULL, 0);
        }else {
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_DISABLE_POR_DND, NULL, 0);
        }
    }
    break;
#endif

#if defined(ENABLE_PIXELS_DIRECT_COLOR_CONTROL) && (ENABLE_PIXELS_DIRECT_COLOR_CONTROL)
    case PIXELS_PAINT_COLOR_DP:{
        LIG_SMEAR_CFG_T *smear_cfg = NULL;
        UINT_T cfg_len = 0;

        rt = app_smear_analysis_color_dp(root->value.dp_str, &smear_cfg, &cfg_len);
        if (rt != OPRT_OK) {
            TAL_PR_ERR("color dp analysis is err:%d", rt);
            break;
        }

        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_PIXELS_SMEAR_ENTER, smear_cfg, cfg_len);

        tal_free(smear_cfg), smear_cfg = NULL;
    }
    break;
#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
    case LIGHT_MATTER_HS_DP:{
        LIG_SMEAR_CFG_T *smear_cfg = NULL;
        UINT_T cfg_len = 0;

        rt = ty_app_lig_mode_check_prepare(LIGHT_MODE_COLOR);
        if(OPRT_OK != rt) {
            break;
        }

        app_smear_analysis_color_hs_dp(root->value.dp_str, &smear_cfg, &cfg_len);

        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_HUE_SAT, (VOID_T *)smear_cfg, cfg_len);

        tal_free(smear_cfg), smear_cfg = NULL;
    }
    break;       
    case LIGHT_MATTER_LEVEL_DP :{
        UCHAR_T matter_level = root->value.dp_bool;
        USHORT_T brightness = 0; 

        LIGHT_CTRL_HANDLE color_hdl = NULL;
        tbs_light_color_converter_find(LIGHT_DEV_NAME, &color_hdl);
        tbs_light_matter_level_convert_brightness(color_hdl, matter_level, &brightness);
        MATTER_ENHANCDE_COLOR_MODE_E matter_mode = app_light_matter_get_mode();
        if (COLOR_MODE_EH_CT == matter_mode) {
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_BRIGHT, &brightness, SIZEOF(brightness));
        } else {
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_VAL, &brightness, sizeof(brightness));
        }
    }
    break; 
#endif
#endif
#if defined(ENABLE_PIXELS_DIRECT_WHITE_CONTROL) && (ENABLE_PIXELS_DIRECT_WHITE_CONTROL)
    case PIXELS_PAINT_TEMPER_DP:{
        USHORT_T temper = root->value.dp_value; 
#if (defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER==1))       
        app_light_matter_update_mode(MATTER_COLOR_MODE_CT);
        LIGHT_CTRL_HANDLE p_light_ctrl = NULL;
        tbs_light_color_converter_find(LIGHT_DEV_NAME, &p_light_ctrl);
        tbs_light_matter_calvin_convert_temp(p_light_ctrl, root->value.dp_value, &temper);
#endif

        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_TEMPER, &temper,
                          SIZEOF(temper));
    }
    break;
    case PIXELS_PAINT_BRIGHT_DP:{
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_BRIGHT, &root->value.dp_value,
                          SIZEOF(root->value.dp_value)); 
    }
    break;
#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
    case LIGHT_MATTER_TEMPER_DP:{
        rt = ty_app_lig_mode_check_prepare(LIGHT_MODE_WHITE);
        if(OPRT_OK != rt) {
            break;
        }

        USHORT_T temper = 0;
        LIGHT_CTRL_HANDLE color_hdl = NULL;
        tbs_light_color_converter_find(LIGHT_DEV_NAME, &color_hdl);
        tbs_light_matter_calvin_convert_temp(color_hdl, root->value.dp_value, &temper);
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_TEMPER, &temper, SIZEOF(temper));
    }
    break; 
#endif
#endif
#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT) 
    #if defined(ENABLE_DIMMING_PAINT_WHITE_CONTROL) && (ENABLE_DIMMING_PAINT_WHITE_CONTROL)
    case DIMMER_PAINT_BRIGHT_DP:
        rt = ty_app_lig_mode_check_prepare(LIGHT_MODE_WHITE);
        if(OPRT_OK != rt) {
            break;
        }
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_BRIGHT, &root->value.dp_value,
                          SIZEOF(root->value.dp_value));        
    break;
    case DIMMER_PAINT_TEMPER_DP:
        rt = ty_app_lig_mode_check_prepare(LIGHT_MODE_WHITE);
        if(OPRT_OK != rt) {
            break;
        }
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_TEMPER, &root->value.dp_value,
                          SIZEOF(root->value.dp_value));   
    break;   
    #endif
    #if defined (ENABLE_DIMMING_PAINT_COLOR_CONTROL) && (ENABLE_DIMMING_PAINT_COLOR_CONTROL)
    case DIMMER_PAINT_COLOR_DP:{
        COLOR_HSV_T hsv = {0,0,0};
        rt = ty_app_lig_mode_check_prepare(LIGHT_MODE_COLOR);
        if(OPRT_OK != rt) {
            break;
        }
        app_dimmer_analysis_paint_color_dp(root->value.dp_str, &hsv);
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_HSV, &hsv, SIZEOF(COLOR_HSV_T)); 
    }
    break;
    #endif
    case DIMMER_DEBUG_GAMMA_DP:{
        DIMMER_PAINT_CFG_T cfg;

        memset((UCHAR_T *)&cfg, 0x00, SIZEOF(DIMMER_PAINT_CFG_T));
        app_dimmer_analysis_dimming_dp(root->value.dp_str, &cfg);

        if(LIGHT_PAINT_MODE_COLOR == cfg.paint.mode) {
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_COLOR_GAMMA_DEBUG, &cfg, SIZEOF(DIMMER_PAINT_CFG_T));
        }else {   
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_WHITE_GAMMA_DEBUG, &cfg, SIZEOF(DIMMER_PAINT_CFG_T));
        } 
    }
    break; 
    case DIMMER_REALTIME_PAINT_DP:{
        DIMMER_PAINT_CFG_T cfg;

        memset((UCHAR_T *)&cfg, 0x00, SIZEOF(DIMMER_PAINT_CFG_T));
        app_dimmer_analysis_dimming_dp(root->value.dp_str, &cfg);

        rt = ty_app_lig_mode_check_prepare(cfg.paint.mode);
        if(OPRT_OK != rt) {
            break;
        }

        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_WHITE_COLOR_RT_CTRL, &cfg, SIZEOF(DIMMER_PAINT_CFG_T));
    }
    break;
#endif
#if defined(ENABLE_LIGHT_TM_COUNT_DOWN) && (ENABLE_LIGHT_TM_COUNT_DOWN) 
    case LIGHT_TM_COUNT_DOWN_DP:{
        UINT32_T time = root->value.dp_value;
        if (time > 0) {
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_COUNTDOWN_START, &time, SIZEOF(time));
        }else {
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_COUNTDOWN_STOP, NULL, 0);
        }
    }
    break;
#endif
#if defined(ENABLE_LIGHT_PIXELS_APP_MUSIC) && (ENABLE_LIGHT_PIXELS_APP_MUSIC) 
    case LIGHT_PIXELS_APP_MUSIC_DP: {
        TY_PIXELS_REAL_MUSIC_CTRL_T *p_ctrl = NULL;
        
        p_ctrl = (TY_PIXELS_REAL_MUSIC_CTRL_T *)tal_malloc(SIZEOF(TY_PIXELS_REAL_MUSIC_CTRL_T));
        if (NULL == p_ctrl) {
            TAL_PR_ERR("Malloc failed");
            break;
        }
        
        app_pixels_real_music_dp_analyse((UCHAR_T *)root->value.dp_str, p_ctrl);
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_REAL_MUSIC_START, \
                         p_ctrl, SIZEOF(TY_PIXELS_REAL_MUSIC_CTRL_T));
                         
        tal_free(p_ctrl), p_ctrl = NULL;
    } break;
#endif

#if defined(ENABLE_DIMMER_REAL_MUSIC) && (ENABLE_DIMMER_REAL_MUSIC) 
    case DIMMER_REAL_MUSIC_DP: {
        OPERATE_RET rt = OPRT_OK;
        DIMMER_REAL_MUSIC_CTRL_T *p_real_music = NULL;

        rt = ty_app_lig_mode_check_prepare(LIGHT_MODE_MUSIC);
        if(OPRT_OK != rt) {
            break;
        }

        p_real_music = (DIMMER_REAL_MUSIC_CTRL_T *)tal_malloc(SIZEOF(DIMMER_REAL_MUSIC_CTRL_T));
        if (NULL == p_real_music) {
            break;
        }

        rt = app_dimmer_real_music_dp_analyse((UCHAR_T *)root->value.dp_str, p_real_music);
        if(OPRT_OK != rt){
            tal_free(p_real_music);
            p_real_music = NULL;
            break;
        }

        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_REAL_MUSIC_START, \
                         p_real_music, SIZEOF(DIMMER_REAL_MUSIC_CTRL_T));
                         
        tal_free(p_real_music), p_real_music = NULL;
    }
    break;
#endif
#if defined(ENABLE_LIGHT_CLIP) && (ENABLE_LIGHT_CLIP) 
    case LIGHT_CLIP_DP:
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_PIXELS_CLIP_START, &root->value.dp_value,
                          SIZEOF(root->value.dp_value));
        break;
#endif
#if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE) 
    case DIMMER_SCENE_STANDARD_DP: {
        OPERATE_RET rt = OPRT_OK;
        APP_DIMMER_SCENE_CFG_T *p_scene_cfg = NULL;

        p_scene_cfg = (APP_DIMMER_SCENE_CFG_T *)tal_malloc(SIZEOF(APP_DIMMER_SCENE_CFG_T));
        if(NULL == p_scene_cfg) {
            break;
        }
        memset((UCHAR_T *)p_scene_cfg, 0x00, SIZEOF(APP_DIMMER_SCENE_CFG_T));
        rt = app_dimmer_scene_dp_anlysis(root->value.dp_str, strlen(root->value.dp_str), p_scene_cfg);
        if(OPRT_OK != rt){
            tal_free(p_scene_cfg);
            p_scene_cfg = NULL;
            break;
        }

        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SCENE_START, (VOID_T *)(p_scene_cfg), SIZEOF(APP_DIMMER_SCENE_CFG_T));
        tal_free(p_scene_cfg), p_scene_cfg = NULL;
    } 
    break;
#endif
#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC) 
    case DIMMER_LOCAL_MUSIC_DP: {
        OPERATE_RET rt = OPRT_OK;
        BOOL_T local_music_switch = FALSE;
        DIMMER_LOCAL_MUSIC_CTRL_T *p_local_music = NULL;

        p_local_music = (DIMMER_LOCAL_MUSIC_CTRL_T *)tal_malloc(SIZEOF(DIMMER_LOCAL_MUSIC_CTRL_T));
        if (NULL == p_local_music) {
            break;
        }

        rt = app_dimmer_local_music_dp_data_ananlyse((UCHAR_T *)root->value.dp_str, strlen(root->value.dp_str), p_local_music, &local_music_switch);
        if(OPRT_OK != rt){
            tal_free(p_local_music);
            p_local_music = NULL;
            break;
        }

        if (local_music_switch == TRUE) {
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_LOCAL_MUSIC_START, \
                              (VOID_T *)p_local_music, SIZEOF(DIMMER_LOCAL_MUSIC_CTRL_T));
        } else {
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_LOCAL_MUSIC_STOP, NULL, 0);
        }
        tal_free(p_local_music), p_local_music = NULL;
    }
    break;
#endif

#if defined(LIGHT_RGB_ORDER_DP) && (LIGHT_RGB_ORDER_DP)
    case LIGHT_RGB_ORDER_DP: {
        RGB_ORDER_MODE_E light_rgb_order = root->value.dp_enum;
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_PIXELS_SMEAR_RGB_ORDER_SET, &light_rgb_order, SIZEOF(RGB_ORDER_MODE_E));
    }
    break;
#endif
#if defined(LIGHT_FFC_DP) && (LIGHT_FFC_DP)
    case LIGHT_FFC_DP:{   
        if(root->type != PROP_BOOL) {
            break;
        }
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_FFC_DP_PROC, &root->value.dp_bool, SIZEOF(root->value.dp_bool));
    }break;
#endif
    default:
        TAL_PR_ERR("dpid:%d not support!", dpid);
        break;
    }

    return TRUE;
}

/**
* @brief 普通dp回调
*
* @param[in] dp
* @return 
*/
VOID_T ty_app_obj_dp_handle(IN CONST TY_RECV_OBJ_DP_S *dp)
{
    UCHAR_T i = 0;

    if (NULL == dp) {
        TAL_PR_ERR("dp error");
        return;
    }

    TAL_PR_DEBUG("## dp_cnt:%d,cmd_tp:%d,dtt_tp:%d ##,", dp->dps_cnt, dp->cmd_tp, dp->dtt_tp);
    
#if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
    __check_last_all_switch_state();
    __check_cur_all_switch_state(dp);
#endif

    for (i = 0; i < dp->dps_cnt; i++) {
        __ty_app_lig_obj_dp_proc((TY_OBJ_DP_S *)&(dp->dps[i]));
    }
}

/**
* @brief raw dp 处理回调
*
* @param[in] dp
* @return 
*/
VOID_T ty_app_raw_dp_handle(IN CONST TY_RECV_RAW_DP_S *dp)
{
    TAL_PR_NOTICE("raw dpid=%d,%d", dp->dpid, dp->len);
    
#if 0
    for(UINT_T i = 0; i < dp->len; i++) {
        TAL_PR_DEBUG_RAW("%02X ", dp->data[i]);
    }
    TAL_PR_DEBUG_RAW("\r\n");
#endif

    switch (dp->dpid) {
#if defined(ENABLE_LIGHT_DYNAMICALLY_CFG_STARTUP_SHOW) && (ENABLE_LIGHT_DYNAMICALLY_CFG_STARTUP_SHOW)      
    case LIGHT_DYNAMICALLY_CFG_STARTUP_SHOW_DP:{
        LIG_STARTUP_SHOW_T show;

        memset((UCHAR_T *)&show, 0x00, SIZEOF(LIG_STARTUP_SHOW_T));
        app_light_dynamically_cfg_startup_show_dp_anlysis((UCHAR_T *)dp->data, dp->len, &show);
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_CFG_STARTUP_SHOW, (VOID_T *)(&show), SIZEOF(LIG_STARTUP_SHOW_T));  
    }
    break;
#endif

#if defined(ENABLE_LIGHT_SEGMENT_DIMMING_SHOW) && (ENABLE_LIGHT_SEGMENT_DIMMING_SHOW)
    case LIGHT_SEGMENT_DIMMING_SHOW_DP:{
        SEGMENT_DIMMING_SHOW_T segment_show;

        memset((UCHAR_T *)&segment_show, 0x00, SIZEOF(SEGMENT_DIMMING_SHOW_T));
        app_light_segment_dimming_show_dp_anlysis((UCHAR_T *)dp->data, dp->len, &segment_show);
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_CFG_SEGMENT_DIMMING, (VOID_T *)(&segment_show), SIZEOF(SEGMENT_DIMMING_SHOW_T));  
    }break;
#endif

#if defined(ENABLE_LIGHT_PIXELS_SCENE) && (ENABLE_LIGHT_PIXELS_SCENE) 
    case LIGHT_PIXELS_SCENE_DP: {
        TY_PIXELS_SCENE_CTRL_T *p_scene_cfg = NULL;
        p_scene_cfg = (TY_PIXELS_SCENE_CTRL_T *)tal_malloc(SIZEOF(TY_PIXELS_SCENE_CTRL_T));
        if(NULL == p_scene_cfg) {
            break;
        }
        memset((UCHAR_T *)p_scene_cfg, 0x00, SIZEOF(TY_PIXELS_SCENE_CTRL_T));
        app_pixels_scene_dp_anlysis((UCHAR_T *)dp->data, dp->len, p_scene_cfg);

        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SCENE_START, (VOID_T *)(p_scene_cfg), SIZEOF(TY_PIXELS_SCENE_CTRL_T));
        tal_free(p_scene_cfg), p_scene_cfg = NULL;
    } 
    break;
#endif

#if defined(ENABLE_LIGHT_PIXELS_LOCAL_MUSIC) && (ENABLE_LIGHT_PIXELS_LOCAL_MUSIC) 
    case LIGHT_PIXELS_LOCAL_MUSIC_DP: {
        TY_PIXELS_LOCAL_MUSIC_CTRL_T *p_ctrl = NULL;
        BOOL_T switch_status = FALSE;

        p_ctrl = (TY_PIXELS_LOCAL_MUSIC_CTRL_T *)tal_malloc(SIZEOF(TY_PIXELS_LOCAL_MUSIC_CTRL_T));
        if (NULL == p_ctrl) {
            break;
        }
        memset(p_ctrl, 0, SIZEOF(TY_PIXELS_LOCAL_MUSIC_CTRL_T));

        app_pixels_local_music_dp_analysize((UCHAR_T *)dp->data, dp->len, p_ctrl, &switch_status);

        if (TRUE == switch_status) {
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_LOCAL_MUSIC_START, \
                               p_ctrl, SIZEOF(TY_PIXELS_LOCAL_MUSIC_CTRL_T));
        } else {
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_LOCAL_MUSIC_STOP, NULL, 0);
        }

        tal_free(p_ctrl), p_ctrl = NULL;
    } break;
#endif

#if defined(ENABLE_LIGHT_SMEAR) && (ENABLE_LIGHT_SMEAR) 
    case LIGHT_SMEAR_DP: {
        OPERATE_RET op_ret = OPRT_OK;
        LIG_SMEAR_CFG_T *smear_cfg = NULL;
        UINT_T cfg_len = 0;

        op_ret = app_smear_analysis_dp(dp->data, dp->len, &smear_cfg, &cfg_len);
        if (op_ret != OPRT_OK) {
            TAL_PR_ERR("smear dp analysis is err:%d", op_ret);
            break;
        }

        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_PIXELS_SMEAR_ENTER, (VOID_T *)smear_cfg, cfg_len);

        tal_free(smear_cfg), smear_cfg = NULL;
    } break;
#endif

#if defined(ENABLE_LIGHT_TM_RHYTHM) && (ENABLE_LIGHT_TM_RHYTHM) 
    case LIGHT_TM_RHYTHM_DP: {
        OPERATE_RET rt = OPRT_OK;
        LIG_TM_RHYTHM_CFG_T *p_rhythm_cfg = NULL;

        TUYA_CALL_ERR_LOG(app_light_tm_rhythm_dp_analysis((UCHAR_T *)dp->data, dp->len, &p_rhythm_cfg));
        if(OPRT_OK != rt) {
            break;
        }

        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_RHYTHM_TM, (VOID_T *)p_rhythm_cfg, SIZEOF(LIG_TM_RHYTHM_CFG_T));
        tal_free(p_rhythm_cfg), p_rhythm_cfg = NULL;
    }
    break;
#endif

#if defined(ENABLE_LIGHT_TM_SLEEP) && (ENABLE_LIGHT_TM_SLEEP)
    case LIGHT_TM_SLEEP_DP: {
        OPERATE_RET rt = OPRT_OK;
        LIG_TM_SLEEP_CFG_T *p_sleep_cfg = NULL;

        TUYA_CALL_ERR_LOG(app_light_tm_sleep_dp_analysis((UCHAR_T *)dp->data, dp->len, &p_sleep_cfg));
        if(OPRT_OK != rt) {
            break;
        }

        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_SLEEP_TM, (VOID_T *)p_sleep_cfg, SIZEOF(LIG_TM_SLEEP_CFG_T));
        tal_free(p_sleep_cfg), p_sleep_cfg = NULL;
    } 
    break;
#endif

#if defined(ENABLE_LIGHT_TM_WAKE) && (ENABLE_LIGHT_TM_WAKE)
    case LIGHT_TM_WAKE_DP: {
        OPERATE_RET rt = OPRT_OK;
        LIG_TM_WAKE_CFG_T *p_wake_cfg = NULL;

        TUYA_CALL_ERR_LOG(app_light_tm_wake_dp_analysis((UCHAR_T *)dp->data, dp->len, &p_wake_cfg));
        if(OPRT_OK != rt) {
            break;
        }

        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_WAKE_TM, (VOID_T *)p_wake_cfg, SIZEOF(LIG_TM_WAKE_CFG_T));
        tal_free(p_wake_cfg), p_wake_cfg = NULL;
    } 
    break;
#endif

#if defined(ENABLE_LIGHT_TM_CYCLE) && (ENABLE_LIGHT_TM_CYCLE) 
    case LIGHT_TM_CYCLE_DP: {
        OPERATE_RET rt = OPRT_OK;
        LIG_TM_CYCLE_CFG_T *p_cycle_cfg = NULL;

        TUYA_CALL_ERR_LOG(app_light_tm_cycle_dp_analysis((UCHAR_T *)dp->data, dp->len, &p_cycle_cfg));
        if(OPRT_OK != rt) {
            break;
        }

        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_CYCLE_TM, (VOID_T *)p_cycle_cfg, SIZEOF(LIG_TM_CYCLE_CFG_T));
        tal_free(p_cycle_cfg), p_cycle_cfg = NULL;
    }
    break;
#endif

#if defined(ENABLE_LIGHT_TM_RANDOM) && (ENABLE_LIGHT_TM_RANDOM) 
    case LIGHT_TM_RANDOM_DP: {
        OPERATE_RET rt = OPRT_OK;
        LIG_TM_RANDOM_CFG_T *p_random_cfg = NULL;

        TUYA_CALL_ERR_LOG(app_light_tm_random_dp_analysis((UCHAR_T *)dp->data, dp->len, &p_random_cfg));
        if(OPRT_OK != rt) {
            break;
        }

        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_RANDOM_TM, (VOID_T *)p_random_cfg, SIZEOF(LIG_TM_RANDOM_CFG_T));
        tal_free(p_random_cfg), p_random_cfg = NULL; 
    }
    break;
#endif

#if defined(LIGHT_CFG_GRADUAL_SWITCH_TIME_DP) && (LIGHT_CFG_GRADUAL_SWITCH_TIME_DP)
    case LIGHT_CFG_GRADUAL_SWITCH_TIME_DP: {
        OPERATE_RET rt = OPRT_OK;
        SWITCH_GRADUAL_TIME_CFG_T gradual_cfg;
        
        TUYA_CALL_ERR_LOG(app_light_switch_gradual_time_dp_anlysis((UCHAR_T *)dp->data, dp->len, &gradual_cfg));
        if(OPRT_OK != rt) {
            break;
        }

        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_CFG_SWITCH_GRADUAL_TIME, (VOID_T *)&gradual_cfg, SIZEOF(SWITCH_GRADUAL_TIME_CFG_T));
    }
    break;
#endif

#if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR)
    case DIMMER_MIXED_WHITE_COLOR_DP: {
        DIMMER_MIXED_CFG_T cfg;

        memset((UCHAR_T *)&cfg, 0x00, SIZEOF(DIMMER_MIXED_CFG_T));
        app_dimmer_analysis_mixed_dimming_dp((UCHAR_T *)dp->data, dp->len, &cfg);

        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_MIXED_WHITE_COLOR, (VOID_T *)&cfg, SIZEOF(DIMMER_MIXED_CFG_T));
    }
    break;
#endif

#if defined(ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE) 
    case DIMMER_MIXED_SCENE_DP: {
        OPERATE_RET rt = OPRT_OK;
        APP_DIMMER_MIXED_SCENE_CFG_T *p_scene_cfg = NULL;
        p_scene_cfg = (APP_DIMMER_MIXED_SCENE_CFG_T *)tal_malloc(SIZEOF(APP_DIMMER_MIXED_SCENE_CFG_T));
        if(NULL == p_scene_cfg) {
            break;
        }
        memset((UCHAR_T *)p_scene_cfg, 0x00, SIZEOF(APP_DIMMER_MIXED_SCENE_CFG_T));
        rt = app_dimmer_mixed_scene_dp_anlysis((UCHAR_T *)dp->data, dp->len, p_scene_cfg);
        if(OPRT_OK != rt){
            tal_free(p_scene_cfg);
            p_scene_cfg = NULL;
            break;
        }

        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_MIXED_SCENE_START, (VOID_T *)(p_scene_cfg), SIZEOF(APP_DIMMER_MIXED_SCENE_CFG_T));
        tal_free(p_scene_cfg), p_scene_cfg = NULL;
    } 
    break;
#endif

#if defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE) 
    case DIMMER_CANDLE_SCENE_DP: {
        OPERATE_RET rt = OPRT_OK;
        APP_DIMMER_CANDLE_SCENE_CTRL_T *p_candle_scene_cfg = NULL;

        p_candle_scene_cfg = (APP_DIMMER_CANDLE_SCENE_CTRL_T *)tal_malloc(SIZEOF(APP_DIMMER_CANDLE_SCENE_CTRL_T));
        if(NULL == p_candle_scene_cfg) {
            break;
        }
        memset((UCHAR_T *)p_candle_scene_cfg, 0x00, SIZEOF(APP_DIMMER_CANDLE_SCENE_CTRL_T));
        rt = app_dimmer_candle_scene_dp_anlysis((UCHAR_T *)dp->data, dp->len, p_candle_scene_cfg);
        if(OPRT_OK != rt){
            tal_free(p_candle_scene_cfg);
            p_candle_scene_cfg = NULL;
            break;
        }

        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_CANDLE_SCENE_START, (VOID_T *)(p_candle_scene_cfg), SIZEOF(APP_DIMMER_CANDLE_SCENE_CTRL_T));
        tal_free(p_candle_scene_cfg), p_candle_scene_cfg = NULL;
    }
    break;
#endif

    default:
        TAL_PR_ERR("dpid:%d not support!", dp->dpid);
        break;
    }
}

/**
* @brief dp查询回调
*
* @param[in] dp_qry
* @return 
*/
VOID_T ty_app_dp_query_handle(IN CONST TY_DP_QUERY_S *dp_qry)
{
    TAL_PR_NOTICE("wifi dp query cb");

    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_REPORT_DEV_STATE, NULL, 0);
}

/**
* @brief dp查询回调
*
* @param[in] dp_qry
* @return 
*/
VOID_T ty_app_ble_dp_query_handle(VOID_T)
{
    TAL_PR_NOTICE("ble dp query cb");

    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_REPORT_DEV_STATE, NULL, 0);
}