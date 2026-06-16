/**
* @file ty_app_lig_trigger_mater.c
* @author www.tuya.com
* @brief ty_app_lig_trigger_mater module is used to 
* @version 0.1
* @date 2023-12-17
*
* @copyright Copyright (c) tuya.inc 2023
*
*/
#include "tal_log.h"
#include "ty_app_lig_module.h"
#include "tbs_light_color_converter.h"
#include "tdu_light_types.h"
#include "tuya_app_config.h"
#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "ty_event_loop.h"
#include "ty_sys.h" 
#include "ty_app_lig_event_code.h"

#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER == 1)

#include "tal_matter_attribute.h"
#include "zcl_attr_template.h"
#include "zcl_cluster_template.h"
#include "tbl_light_matter_storage.h"

#include "tuya_tlv_reader.h"
/***********************************************************
*************************micro define***********************
***********************************************************/
 
/***********************************************************
***********************typedef define***********************
***********************************************************/
 
 
/***********************************************************
***********************variable define**********************
***********************************************************/
STATIC UCHAR_T matter_after_on_off_filter = 0;
STATIC UCHAR_T matter_after_on_off_level_cnt = 0;
STATIC UCHAR_T matter_is_on_off_gradual = 0;
STATIC SYS_TICK_T s_sys_ms = 0;
 
/***********************************************************
***********************function define**********************
***********************************************************/

/**
 *  @brief 
 *  @param[in] level 亮度值
 *  @return TRUE / FALSE
 */
VOID __matter_filter_level_after_onoff_start(VOID)
{
    matter_after_on_off_filter = 1;
    matter_after_on_off_level_cnt = 1;
    matter_is_on_off_gradual = 0;
    s_sys_ms = tal_system_get_millisecond();
}

/**
 *  @brief 
 *  @param[in] level 亮度值
 *  @return TRUE: filter  FALSE: no filter
 *  @brief 为什么要过滤：matter下发关灯之后还会来2条level，所以scene/music下面如果不过滤会被level指令切到white/color，导致开灯模式不一致
 */
BOOL_T __matter_filter_level_after_onoff_proc(UCHAR_T level)
{
    SYS_TICK_T s_sys_ms_current = 0;   // 当前毫秒值
    UCHAR_T mode = LIGHT_MODE_WHITE;
    mode = app_light_get_running_mode();

    s_sys_ms_current = tal_system_get_millisecond();
    if(s_sys_ms_current - s_sys_ms <= 500) {
        //scene/music下过滤on/off之后的level
        if(0 != matter_after_on_off_filter) {
            if(1 == level) {
                //第一条过滤
                matter_after_on_off_filter = 2;
                return TRUE;
            } else {
                if(2 == matter_after_on_off_filter){
                    //第二条过滤
                    matter_after_on_off_filter = 0;
                    return TRUE;
                }else{
                    //第一条 level ！= 1 不过滤,正常调光
                    matter_after_on_off_filter = 0;
                    matter_is_on_off_gradual = 0;
                    return FALSE;
                }
            }
        }else{
            ;
        }
    } else {
        matter_after_on_off_filter = 0;
        matter_is_on_off_gradual = 0;
        matter_after_on_off_level_cnt = 0;
    }
    TAL_PR_NOTICE("filter level %d %d %d", s_sys_ms_current, s_sys_ms, s_sys_ms_current - s_sys_ms);

    return FALSE;
}

/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_color_control_current_hue_function(IN UCHAR_T *value, IN USHORT_T size)
{
    //no need do anything && when receive hue must have sat!!!
    TAL_PR_NOTICE("Receive matter hue %d ", *value);
    return OPRT_OK;
}

/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_color_control_current_sat_function(IN UCHAR_T *value, IN USHORT_T size)
{
    LIG_SMEAR_CFG_T *smear_cfg = NULL;
    UINT_T cfg_len = 0;
    LIGHT_CHAR_HS_T hs_value = {0};
    CHAR_T dp_str[4 + 1] = {0};

    hs_value.sat = *value;
    tbl_light_matter_attr_read(MATTER_ENDPOINT, ZCL_COLOR_CONTROL_CLUSTER_ID, ZCL_COLOR_CONTROL_CURRENT_HUE_ATTRIBUTE_ID, 0, 1, &hs_value.hue);
    TAL_PR_NOTICE("Receive matter sat %d %d", *value, hs_value.hue);
    snprintf(dp_str, SIZEOF(dp_str), "%02x%02x", hs_value.hue, hs_value.sat);
    app_smear_analysis_color_hs_dp(dp_str, &smear_cfg, &cfg_len);
    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_HUE_SAT, (VOID_T *)smear_cfg, cfg_len);
    tal_free(smear_cfg), smear_cfg = NULL;
    return OPRT_OK;
}

/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_color_control_current_x_function(IN UCHAR_T *value, IN USHORT_T size)
{
    TAL_PR_NOTICE("Receive matter x %d ", *value);
    return OPRT_OK;
}

/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_color_control_current_y_function(IN UCHAR_T *value, IN USHORT_T size)
{
    LIG_SMEAR_CFG_T *smear_cfg = NULL;
    UINT_T cfg_len = 0;
    LIGHT_XY_T color_xy = {0};
    memcpy(&color_xy.y , value, size);
    tbl_light_matter_attr_read(MATTER_ENDPOINT, ZCL_COLOR_CONTROL_CLUSTER_ID, ZCL_COLOR_CONTROL_CURRENT_X_ATTRIBUTE_ID, 0, 2, (UCHAR_T *)&color_xy.x);
    app_smear_analysis_color_xy_dp(&color_xy, &smear_cfg, &cfg_len);
    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_PIXELS_SMEAR_ENTER, (VOID_T *)smear_cfg, cfg_len);
    tal_free(smear_cfg), smear_cfg = NULL;    
    app_light_matter_update_mode(COLOR_MODE_EH_XY);
    return OPRT_OK;
}

/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_color_control_current_tempeature_mireds_function(IN UCHAR_T *value, IN USHORT_T size)
{
    USHORT_T temper = 0;
    LIGHT_CTRL_HANDLE color_hdl = NULL;
    tbs_light_color_converter_find(LIGHT_DEV_NAME, &color_hdl);
    tbs_light_matter_calvin_convert_temp(color_hdl, (*(value + 1) << 8 | *value), &temper);
    TAL_PR_NOTICE(">>receive temper %d %d",(*(value + 1) << 8 | *value),temper);
    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_TEMPER, &temper, SIZEOF(temper));
    return OPRT_OK;
}

/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_color_control_color_mode_function(IN UCHAR_T *value, IN USHORT_T size)
{
    return OPRT_OK;
}

/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_color_control_options_function(IN UCHAR_T *value, IN USHORT_T size)
{

    return OPRT_OK;
}

/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_color_control_enhanced_color_mode_function(IN UCHAR_T *value, IN USHORT_T size)
{

    return OPRT_OK;
}

/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_color_control_color_capabilities_function(IN UCHAR_T *value, IN USHORT_T size)
{

    return OPRT_OK;
}

/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_color_control_couple_color_temp_to_level_min_mireds_function(IN UCHAR_T *value, IN USHORT_T size)
{

    return OPRT_OK;
}

/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_color_control_startup_color_temp_function(IN UCHAR_T *value, IN USHORT_T size)
{


    return OPRT_OK;
}






VOID app_light_matter_cluster_color_control_change_cb(UINT32_T attr_id, UINT16_T len, UINT8_T *raw_buffer) 
{
    switch(attr_id) {
        case ZCL_COLOR_CONTROL_CURRENT_HUE_ATTRIBUTE_ID:{ 
            __matter_attr_color_control_current_hue_function(raw_buffer, len); 
            break;
        }
        case ZCL_COLOR_CONTROL_CURRENT_SATURATION_ATTRIBUTE_ID:{
            __matter_attr_color_control_current_sat_function(raw_buffer, len); 
            break;
        }
        case ZCL_COLOR_CONTROL_REMAINING_TIME_ATTRIBUTE_ID:{
            // TAL_PR_NOTICE(">remain time %d", (*(raw_buffer + 1) << 8 | *raw_buffer));
        }break;
        case ZCL_COLOR_CONTROL_CURRENT_X_ATTRIBUTE_ID: {
            __matter_attr_color_control_current_x_function(raw_buffer, len); 
            break;
        }
        case ZCL_COLOR_CONTROL_CURRENT_Y_ATTRIBUTE_ID: {
            __matter_attr_color_control_current_y_function(raw_buffer, len);  
            break;
        }
        case ZCL_COLOR_CONTROL_COLOR_TEMPERATURE_ATTRIBUTE_ID: {
            __matter_attr_color_control_current_tempeature_mireds_function(raw_buffer, len); 
            break;
        }
        case ZCL_COLOR_CONTROL_COLOR_MODE_ATTRIBUTE_ID: {
            __matter_attr_color_control_color_mode_function(raw_buffer, len); 
            break;
        }
        case ZCL_COLOR_CONTROL_OPTIONS_ATTRIBUTE_ID:{
            __matter_attr_color_control_options_function(raw_buffer, len); 
            break;
        }
        case ZCL_COLOR_CONTROL_ENHANCED_COLOR_MODE_ATTRIBUTE_ID:{
            __matter_attr_color_control_enhanced_color_mode_function(raw_buffer, len); 
            break;
        }
        case ZCL_COLOR_CONTROL_COLOR_CAPABILITIES_ATTRIBUTE_ID:{
            __matter_attr_color_control_color_capabilities_function(raw_buffer, len); 
            break;
        }
        case ZCL_COLOR_CONTROL_TEMPERATURE_LEVEL_MIN_MIREDS_ATTRIBUTE_ID:{
            __matter_attr_color_control_couple_color_temp_to_level_min_mireds_function(raw_buffer, len); 
            break;
        }
        case ZCL_START_UP_COLOR_TEMPERATURE_MIREDS_ATTRIBUTE_ID:{
            __matter_attr_color_control_startup_color_temp_function(raw_buffer, len); 
            break;
        }
        default:
        TAL_PR_DEBUG("not match exited attr id %04x",attr_id);
        break;
    }
}



STATIC OPERATE_RET __matter_attr_custom_work_mode_function(IN UCHAR_T *value, IN USHORT_T size)
{    
  UINT_T tuya_work_mode = *(UINT_T *)value;
  TAL_PR_NOTICE(">matter change work mode %d",tuya_work_mode);
 
  LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;

  tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
        
        if (LIGHT_MODE_WHITE == tuya_work_mode && LIGHT_DEV_TP_RGB == tp) {
            TAL_PR_NOTICE("RGB light don't support white mode!");
            return OPRT_OK;
  }
        
  ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_MODE, &tuya_work_mode, SIZEOF(LIGHT_MODE_E));
   return OPRT_OK;
}

STATIC OPERATE_RET __matter_attr_custom_scene_data_function(IN UCHAR_T *value, IN USHORT_T size)
{

    return OPRT_OK;
}

#if defined(ENABLE_LIGHT_TM_COUNT_DOWN) && (ENABLE_LIGHT_TM_COUNT_DOWN) 
STATIC OPERATE_RET __matter_attr_custom_count_down_function(IN UCHAR_T *value, IN USHORT_T size)
{
    UINT_T time = 0;
    time = (UINT_T)((*(value+3) << 24) | (*(value+2) << 16) | (*(value+1) << 8) | (*value));

    TAL_PR_NOTICE("attr countdown value %d", time);

    if (time > 0) {
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_COUNTDOWN_START, &time, SIZEOF(time));
    } else {
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_COUNTDOWN_STOP, NULL, 0);
    }
    return OPRT_OK;
}
#endif

#if (LIGHT_LOCAL_MUSIC_EN == 1)
#if defined(CHOICE_DIMMER_LIGHT_LOCAL_MUSIC_EN) && (CHOICE_DIMMER_LIGHT_LOCAL_MUSIC_EN == 1)
STATIC OPERATE_RET __matter_attr_custom_local_music_function(IN UCHAR_T *value, IN USHORT_T size)
{
    OPERATE_RET op_ret = OPRT_COM_ERROR;
    UCHAR_T attr_music_data_len = *value;
    UCHAR_T *attr_music_data = value + 1;
    UCHAR_T *music_data_end = value + attr_music_data_len + 1;

    LIGHT_SCENE_CTRL_T scene_data;
    memset(&scene_data, 0, sizeof(scene_data));

    *music_data_end = '\0';    //填充结尾符

    PR_NOTICE("len %d", attr_music_data_len);
    PR_INFO("local music %s", attr_music_data);

    BOOL_T local_music_switch = FALSE;
    DIMMER_MUSIC_CONFIG_T local_music_data = {0};
    op_ret = app_dimmer_local_music_dp_data_ananlyse((UCHAR_T *)attr_music_data, attr_music_data_len, &local_music_data, &local_music_switch);
    if (OPRT_OK != op_ret) {
        PR_ERR("local music analyse failed: %d", op_ret);
        return OPRT_COM_ERROR;
    }
    
    UCHAR_T *temp_music_data = tal_malloc(sizeof(DIMMER_MUSIC_CONFIG_T) + sizeof(BOOL_T));
    memset(temp_music_data, 0, sizeof(DIMMER_MUSIC_CONFIG_T) + sizeof(BOOL_T));
    memcpy(temp_music_data, &local_music_data, sizeof(DIMMER_MUSIC_CONFIG_T));
    memcpy(&temp_music_data[sizeof(DIMMER_MUSIC_CONFIG_T)], &local_music_switch, sizeof(BOOL_T));
    ty_app_event_post(APP_GROUP_LIGHT_CTRL, EVT_BASIC_LOCAL_MUSIC_START, (VOID_T *)temp_music_data, sizeof(DIMMER_MUSIC_CONFIG_T) + sizeof(BOOL_T));
    tal_free(temp_music_data);

    return OPRT_OK;
}
#endif
#endif

#if (LIGHT_RHYTHM_EN == 1)
STATIC BOOL_T __matter_attr_custom_tuya_rhythm_function(IN UCHAR_T *value, IN USHORT_T size)
{
    OPERATE_RET rt = OPRT_OK;
    UCHAR_T attr_data_len = *value;
    UCHAR_T *attr_data = value + 1;

    TBL_RHYTHM_CFG_T rhythm_cfg = {0};
    UCHAR_T protocol_version;

    PR_NOTICE("matter set rhythm");
    rt = app_light_rhythm_dp_analysize((UCHAR_T *)attr_data, attr_data_len, &rhythm_cfg, &protocol_version);
    if (OPRT_OK != rt) {
        PR_ERR("app_rhythm_dp_analysize failed: %d", rt);
        return FALSE;
    }
    ty_app_event_post(APP_GROUP_LIGHT_CTRL, EVT_LIGHT_ED_APP_RHYTHM_CFG, (VOID_T *)&rhythm_cfg, SIZEOF(rhythm_cfg));

    return TRUE;
}
#endif

#if (LIGHT_ALARM_CLOCK_EN == 1)
STATIC BOOL_T __matter_attr_custom_tuya_sleep_mode_function(IN UCHAR_T *value, IN USHORT_T size)
{
    UCHAR_T attr_data_len = *value;
    UCHAR_T *attr_data = value + 1;
    UCHAR_T protocol_version;
#if 1
    for (UINT_T i = 0; i < attr_data_len; i++) {
        PR_DEBUG_RAW("%02x ", attr_data[i]);
    }
#endif
    PR_DEBUG_RAW("matter set sleep\r\n");
    TBL_SLEEP_WAKE_CFG_T *sleep_wake_cfg = tal_malloc(SIZEOF(TBL_SLEEP_WAKE_CFG_T));
    memset(sleep_wake_cfg, 0, SIZEOF(TBL_SLEEP_WAKE_CFG_T));
    app_light_sleep_wake_dp_analysize(TBL_PROTEL_TYPE_SLEEP, (UCHAR_T *)attr_data, attr_data_len, sleep_wake_cfg, &protocol_version);
#if 0
    UCHAR_T *pt_buf = (UCHAR_T *)sleep_wake_cfg;
    for (UINT_T i = 0; i < SIZEOF(TBL_SLEEP_WAKE_CFG_T); i++) {
        PR_DEBUG_RAW("%02x ", *pt_buf++);
    }
    PR_DEBUG_RAW("sleep cfg!\r\n");
#endif
    ty_app_event_post(APP_GROUP_LIGHT_CTRL, EVT_LIGHT_ED_APP_ALARM_COLOCK_CFG, (VOID_T *)sleep_wake_cfg, SIZEOF(TBL_SLEEP_WAKE_CFG_T));
    tal_free(sleep_wake_cfg);
    sleep_wake_cfg = NULL;

    return TRUE;
}
#endif

#if (LIGHT_ALARM_CLOCK_EN == 1)
STATIC BOOL_T __matter_attr_custom_tuya_wakeup_mode_function(IN UCHAR_T *value, IN USHORT_T size)
{
    UCHAR_T attr_data_len = *value;
    UCHAR_T *attr_data = value + 1;

    UCHAR_T protocol_version;
#if 1
    for (UINT_T i = 0; i < attr_data_len; i++) {
        PR_DEBUG_RAW("%02x ", attr_data[i]);
    }
#endif
    PR_DEBUG_RAW("metter set wakeup\r\n");
    TBL_SLEEP_WAKE_CFG_T *sleep_wake_cfg = tal_malloc(SIZEOF(TBL_SLEEP_WAKE_CFG_T));
    memset(sleep_wake_cfg, 0, SIZEOF(TBL_SLEEP_WAKE_CFG_T));

    app_light_sleep_wake_dp_analysize(TBL_PROTEL_TYPE_WAKE, (UCHAR_T *)attr_data, attr_data_len, sleep_wake_cfg, &protocol_version);
    
    ty_app_event_post(APP_GROUP_LIGHT_CTRL, EVT_LIGHT_ED_APP_ALARM_COLOCK_CFG, (VOID_T *)sleep_wake_cfg, SIZEOF(TBL_SLEEP_WAKE_CFG_T));
    tal_free(sleep_wake_cfg);
    sleep_wake_cfg = NULL;

    return TRUE;
}
#endif

#if (LIGHT_POWER_OFF_MEMORY_DP_EN == 1)
STATIC BOOL_T __matter_attr_custom_tuya_power_memory_function(IN UCHAR_T *value, IN USHORT_T size)
{
    UCHAR_T attr_data_len = *value;
    UCHAR_T *attr_data = value + 1;
#if 1
    for (UINT_T i = 0; i < attr_data_len; i++) {
        PR_DEBUG_RAW("%02x ", attr_data[i]);
    }
#endif
    PR_DEBUG_RAW("matter set power_memory\r\n");

    ty_app_event_post(APP_GROUP_LIGHT_CTRL, EVT_LIGHT_ED_APP_POWER_COLOR_MEM_CFG, (VOID_T *)attr_data, attr_data_len);

    return TRUE;
}
#endif

#if (LIGHT_UNDISTRUB_EN == 1)
STATIC BOOL_T __matter_attr_custom_tuya_do_not_disturb_function(IN UCHAR_T *value, IN USHORT_T size)
{
    BOOL_T undistrub = 0;
    if(*value == 0){
        undistrub = 0;
    }else{
        undistrub = 1;
    }
    PR_DEBUG("matter set undisturb: %d", undistrub);
    ty_app_event_post(APP_GROUP_LIGHT_CTRL, EVT_LIGHT_ED_APP_POWER_SWITCH_MEM_CFG, &undistrub, SIZEOF(BOOL_T));
    return TRUE;
}
#endif

#if(LIGHT_SWITCH_GRADUAL_DP_EN == 1)
STATIC BOOL_T __matter_attr_custom_tuya_switch_gradient_function(IN UCHAR_T *value, IN USHORT_T size)
{
    OPERATE_RET ret = 0;
    LIG_SWITCH_GRADUAL_T  gradual_cfg = {0};
    UCHAR_T attr_data_len = *value;
    UCHAR_T *attr_data = value + 1;
    PR_DEBUG("matter set switch gradual");
    ret = app_light_switch_gradual_dp_analyse(attr_data, attr_data_len, &gradual_cfg);
    if (OPRT_OK == ret) {
        ty_app_event_post(APP_GROUP_LIGHT_CTRL, EVT_LIGHT_ED_APP_SWITCH_GRADUAL_CFG, &gradual_cfg, SIZEOF(LIG_SWITCH_GRADUAL_T));
    }
    return TRUE;
}
#endif

#if (LIGHT_RANDOM_TIMER_EN == 1)
STATIC BOOL_T __matter_attr_custom_tuya_random_timing_function(IN UCHAR_T *value, IN USHORT_T size)
{
    UCHAR_T attr_data_len = *value;
    UCHAR_T *attr_data = value + 1;

    OPERATE_RET ret = 0;
    UCHAR_T *cfg = NULL;
    UINT_T cfg_len = 0;
    //dev_report_dp_raw_async(NULL, LIGHT_RANDOM_TIMER_DP, dp->data, dp->len, 5);
    PR_NOTICE("matter set random");
    ret = app_light_senior_timer_dp_analysis(TBL_SENIOR_TIMER_RANDOM, (UCHAR_T *)attr_data, attr_data_len, &cfg, &cfg_len);
    if(ret == OPRT_OK){
        ty_app_event_post(APP_GROUP_LIGHT_CTRL, EVT_LIGHT_ED_APP_RANDOM_TIMER_CFG, (VOID_T *)cfg, cfg_len);
    }
    Free(cfg);
    cfg = NULL;

    return TRUE;
}
#endif


VOID app_light_matter_cluster_custom_change_cb(UINT32_T attr_id, UINT16_T len, UINT8_T *raw_buffer) 
{
    OPERATE_RET op_ret;
    switch(attr_id) {
            case LIGHT_MODE_DP:{
                    __matter_attr_custom_work_mode_function(raw_buffer, len);
                    break;
                }
#if defined(ENABLE_LIGHT_TM_COUNT_DOWN) && (ENABLE_LIGHT_TM_COUNT_DOWN) 
                case LIGHT_TM_COUNT_DOWN_DP:{ 
                    __matter_attr_custom_count_down_function(raw_buffer, len);
                    break;
                }
#endif
#if (CHOICE_DIMMER_LIGHT_LOCAL_MUSIC_EN == 1)
                case ATTR_CUSTOM_TUYA_LOCAL_MUSIC:{
                    __matter_attr_custom_local_music_function(raw_buffer, len);
                    break;
                }
#endif
#if (LIGHT_RHYTHM_EN == 1)
                case ATTR_CUSTOM_TUYA_RHYTHM:{
                     __matter_attr_custom_tuya_rhythm_function(raw_buffer, len);
                    break;
                }
#endif
#if (LIGHT_ALARM_CLOCK_EN == 1)
                case ATTR_CUSTOM_TUYA_SLEEP_MODE:{
                    __matter_attr_custom_tuya_sleep_mode_function(raw_buffer, len);
                    break;
                }
                case ATTR_CUSTOM_TUYA_WAKEUP_MODE:{
                    __matter_attr_custom_tuya_wakeup_mode_function(raw_buffer, len);
                    break;
                }
#endif
#if (LIGHT_POWER_OFF_MEMORY_DP_EN == 1)
                case ATTR_CUSTOM_TUYA_POWER_MEMORY:{
                    __matter_attr_custom_tuya_power_memory_function(raw_buffer, len);
                    break;
                },
#endif
#if (LIGHT_UNDISTRUB_EN == 1)
                case ATTR_CUSTOM_TUYA_DO_NOT_DISTURB:{
                    __matter_attr_custom_tuya_do_not_disturb_function(raw_buffer, len);
                    break;
                }
#endif
#if (LIGHT_SWITCH_GRADUAL_DP_EN == 1)
                case ATTR_CUSTOM_TUYA_SWITCH_GRADIENT:{
                    __matter_attr_custom_tuya_switch_gradient_function(raw_buffer, len);
                    break;
                }
#endif
#if (LIGHT_RANDOM_TIMER_EN == 1)
                case ATTR_CUSTOM_TUYA_RANDOM_TIMING:{
                    __matter_attr_custom_tuya_random_timing_function(raw_buffer, len);
                    break;
                }
#endif
                case LIGHT_CLIP_DP:{
                    UINT_T clip_len = *raw_buffer;
                    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_PIXELS_CLIP_START, &clip_len, sizeof(clip_len));
                    break;
                }
                case LIGHT_SWITCH_DP:{
                    UCHAR_T switch_state = *raw_buffer;
                    if(TRUE == switch_state) {
                        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_SWITCH_ON, NULL, 0);
                    }else {
                        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_SWITCH_OFF, NULL, 0);
                    }
                }break;
                case LIGHT_COLOR_DP:{
                    OPERATE_RET rt = OPRT_OK;
                    LIG_SMEAR_CFG_T *smear_cfg = NULL;
                    UCHAR_T *p_data = raw_buffer + 1;
                    UCHAR_T data_arry[13] = {0};
                    memcpy(data_arry, p_data, 12);
                    UINT_T cfg_len = 0;
                    rt = app_smear_analysis_color_dp((CHAR_T *)data_arry, &smear_cfg, &cfg_len);
                    if (rt != OPRT_OK) {
                        TAL_PR_ERR("color dp analysis is err:%d", rt);
                        break;
                    }

                    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_PIXELS_SMEAR_ENTER, smear_cfg, cfg_len);

                    tal_free(smear_cfg), smear_cfg = NULL;
                }break;
                case LIGHT_TEMPER_DP:{
                    USHORT_T temper = 0;
                    memcpy(&temper, raw_buffer, SIZEOF(temper));
                    // temper = WORD_SWAP(temper);
                    LIG_SMEAR_CFG_T *smear_cfg = NULL;
                    UINT_T cfg_len = 0;
                    
                    app_smear_analysis_temper_dp(temper, &smear_cfg, &cfg_len);

                    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_PIXELS_SMEAR_ENTER, (VOID_T *)smear_cfg, cfg_len);

                    tal_free(smear_cfg), smear_cfg = NULL;
                }break;
                case LIGHT_BRIGHT_DP:{
                    USHORT_T bright = 0;
                    memcpy(&bright, raw_buffer, SIZEOF(bright));
                    // bright = WORD_SWAP(bright);
                    LIG_SMEAR_CFG_T *smear_cfg = NULL;
                    UINT_T cfg_len = 0;

                    app_smear_analysis_white_dp(bright, &smear_cfg, &cfg_len);

                    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_PIXELS_SMEAR_ENTER, (VOID_T *)smear_cfg, cfg_len);

                    tal_free(smear_cfg), smear_cfg = NULL;
                }break;
#if defined(ENABLE_LIGHT_SMEAR) && (ENABLE_LIGHT_SMEAR) 
                case LIGHT_SMEAR_DP:{
                    LIG_SMEAR_CFG_T *smear_cfg = NULL;
                    UINT_T cfg_len = 0;
                    UCHAR_T *p_data = raw_buffer + 1;
                    UCHAR_T data_len = *raw_buffer;
                    op_ret = app_smear_analysis_dp(p_data, data_len, &smear_cfg, &cfg_len);
                    if (op_ret != OPRT_OK) {
                        TAL_PR_ERR("smear dp analysis is err:%d", op_ret);
                        break;
                    }

                    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_PIXELS_SMEAR_ENTER, (VOID_T *)smear_cfg, cfg_len);

                    tal_free(smear_cfg), smear_cfg = NULL;
                    break;
                }
#endif

#if defined(ENABLE_LIGHT_PIXELS_LOCAL_MUSIC) && (ENABLE_LIGHT_PIXELS_LOCAL_MUSIC) 
                case LIGHT_LOCAL_MUSIC_DP: {
                    TY_PIXELS_LOCAL_MUSIC_CTRL_T *p_ctrl = NULL;
                    BOOL_T switch_status = FALSE;
                    UCHAR_T *p_data = raw_buffer + 1;
                    UCHAR_T data_len = *raw_buffer;

                    p_ctrl = (TY_PIXELS_LOCAL_MUSIC_CTRL_T *)tal_malloc(SIZEOF(TY_PIXELS_LOCAL_MUSIC_CTRL_T));
                    if (NULL == p_ctrl) {
                        break;
                    }
                    memset(p_ctrl, 0, SIZEOF(TY_PIXELS_LOCAL_MUSIC_CTRL_T));

                    app_pixels_local_music_dp_analysize((UCHAR_T *)p_data, data_len, p_ctrl, &switch_status);

                    if (TRUE == switch_status) {
                        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_LOCAL_MUSIC_START, \
                                    p_ctrl, SIZEOF(TY_PIXELS_LOCAL_MUSIC_CTRL_T));
                    } else {
                        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_LOCAL_MUSIC_STOP, NULL, 0);
                    }

                    tal_free(p_ctrl), p_ctrl = NULL;
                    break;
                } 
#endif
#if defined(ENABLE_LIGHT_PIXELS_SCENE) && (ENABLE_LIGHT_PIXELS_SCENE) 
                case LIGHT_PIXELS_SCENE_DP: {
                    TY_PIXELS_SCENE_CTRL_T *p_scene_cfg = NULL;
                    UCHAR_T *p_data = raw_buffer + 1;
                    UCHAR_T data_len = *raw_buffer;
                    p_scene_cfg = (TY_PIXELS_SCENE_CTRL_T *)tal_malloc(SIZEOF(TY_PIXELS_SCENE_CTRL_T));
                    if(NULL == p_scene_cfg) {
                        break;
                    }
                    memset((UCHAR_T *)p_scene_cfg, 0x00, SIZEOF(TY_PIXELS_SCENE_CTRL_T));
                    app_pixels_scene_dp_anlysis((UCHAR_T *)p_data, data_len, p_scene_cfg);

                    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SCENE_START, (VOID_T *)(p_scene_cfg), SIZEOF(TY_PIXELS_SCENE_CTRL_T));
                    tal_free(p_scene_cfg), p_scene_cfg = NULL;
                    break;
                }           
#endif
        default:
        TAL_PR_ERR("not match exited attr id %04x",attr_id);
        break;
    }
}



/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_identify_type_function(IN UCHAR_T *value, IN USHORT_T size)
{

    UCHAR_T byte1 = *(value+0);
    UCHAR_T byte2 = *(value+1);
    UCHAR_T byte3 = *(value+2);

    TAL_PR_NOTICE("data:%d,%d,%d", byte1, byte2, byte3);
    
    return OPRT_OK;
}



VOID app_light_matter_cluster_indentify_change_cb(UINT32_T attr_id, UINT16_T len, UINT8_T *raw_buffer) 
{
    switch(attr_id) {
        case ZCL_IDENTIFY_TYPE_ATTRIBUTE_ID:{
            __matter_attr_identify_type_function(raw_buffer, len); 
            break;
        }
        default:
        TAL_PR_ERR("not match exited attr id %04x",attr_id);
        break;
    }
}



/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_level_control_current_level_function(IN UCHAR_T *value, IN USHORT_T size)
{
    UCHAR_T matter_level = *value;
    //过滤其他模式下开关灯发过来的level
    if (TRUE == __matter_filter_level_after_onoff_proc(matter_level)){
      TAL_PR_NOTICE("filter level");
      return OPRT_OK;
    }
    
    USHORT_T brightness = 0; 

    LIGHT_CTRL_HANDLE color_hdl = NULL;
    tbs_light_color_converter_find(LIGHT_DEV_NAME, &color_hdl);
    tbs_light_matter_level_convert_brightness(color_hdl, matter_level, &brightness);
    MATTER_ENHANCDE_COLOR_MODE_E matter_mode = app_light_matter_get_mode();
    TAL_PR_NOTICE(">mode:%d level:%d",matter_mode,matter_level);
    if (COLOR_MODE_EH_CT == matter_mode) {
       ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_BRIGHT, &brightness, SIZEOF(brightness));
    } else {
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_VAL, &brightness, sizeof(brightness));
    }           

    return OPRT_OK;
}

/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_level_control_remaining_time_function(IN UCHAR_T *value, IN USHORT_T size)
{

    return OPRT_OK;
}

/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_level_control_on_level_function(IN UCHAR_T *value, IN USHORT_T size)
{

    return OPRT_OK;
}

/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_level_control_options_function(IN UCHAR_T *value, IN USHORT_T size)
{

    return OPRT_OK;
}

/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_level_control_start_up_current_level_function(IN UCHAR_T *value, IN USHORT_T size)
{

    return OPRT_OK;
}


VOID app_light_matter_cluster_level_control_change_cb(UINT32_T attr_id, UINT16_T len, UINT8_T *raw_buffer) 
{
    switch (attr_id) {
        case ZCL_CURRENT_LEVEL_ATTRIBUTE_ID: {
            __matter_attr_level_control_current_level_function(raw_buffer, len); 
            break;
        }
        case ZCL_LEVEL_CONTROL_REMAINING_TIME_ATTRIBUTE_ID: {
            __matter_attr_level_control_remaining_time_function(raw_buffer, len); 
            break;
        }
        case ZCL_ON_LEVEL_ATTRIBUTE_ID: {
            __matter_attr_level_control_on_level_function(raw_buffer, len); 
            break;
        }
        case ZCL_OPTIONS_ATTRIBUTE_ID: {
            __matter_attr_level_control_options_function(raw_buffer, len); 
            break;
        }
        case ZCL_START_UP_CURRENT_LEVEL_ATTRIBUTE_ID: {
            __matter_attr_level_control_start_up_current_level_function(raw_buffer, len); 
            break;
        }
        default:
            TAL_PR_ERR("not match exited attr id %04x",attr_id);
        break;
    }
}


/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_onoff_on_off_function(IN UCHAR_T *value, IN USHORT_T size)
{
    BOOL_T onoff = (BOOL_T)(*value);
    if(TRUE == onoff) {
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_SWITCH_ON, NULL, 0);
    }else {
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_SWITCH_OFF, NULL, 0);
    }

    __matter_filter_level_after_onoff_start();

    return OPRT_OK;
}

/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_onoff_global_scene_ctrl_function(IN UCHAR_T *value, IN USHORT_T size)
{

    return OPRT_OK;
}

/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_onoff_ontime_function(IN UCHAR_T *value, IN USHORT_T size)
{

    return OPRT_OK;
}

/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_onoff_off_wait_time_function(IN UCHAR_T *value, IN USHORT_T size)
{
    
    return OPRT_OK;
}

/**
 *  @brief 
 *  @param[in] *value 数据
 *  @param[in] size 数据长度
 *  @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
STATIC OPERATE_RET __matter_attr_onoff_start_up_on_off_function(IN UCHAR_T *value, IN USHORT_T size)
{
    
    return OPRT_OK;
}

#if (ENABLE_LIGHT_PIXELS_APP_MUSIC == 1)
STATIC OPERATE_RET __matter_cmd_tuya_music_function(IN TalTLVReader hander)
{
    OPERATE_RET rt = OPRT_OK;
    TalTLVElement elementCustom = {0};
    TY_PIXELS_REAL_MUSIC_CTRL_T *p_ctrl = NULL;
    UCHAR_T *p_music = NULL;

    tal_tlv_reader_get_value(hander, &elementCustom);

    p_music = tal_malloc(elementCustom.length + 1);
    memset(p_music, 0, (elementCustom.length + 1));
    memcpy(p_music, elementCustom.value, elementCustom.length);
        
    tal_free(elementCustom.value);
    
    p_ctrl = (TY_PIXELS_REAL_MUSIC_CTRL_T *)tal_malloc(SIZEOF(TY_PIXELS_REAL_MUSIC_CTRL_T));
    if (NULL == p_ctrl) {
        TAL_PR_ERR("Malloc failed");
        goto __EXIT;
    }

    
    TUYA_CALL_ERR_GOTO(app_pixels_real_music_dp_analyse(p_music, p_ctrl), __EXIT);
    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_REAL_MUSIC_START, \
                        p_ctrl, SIZEOF(TY_PIXELS_REAL_MUSIC_CTRL_T));

__EXIT:
    if (NULL != p_music) {
        tal_free(p_music), p_music = NULL; 
    }

    if (NULL != p_ctrl) {
        tal_free(p_ctrl), p_ctrl = NULL;
    }           
    return rt;
}
#endif







VOID app_light_matter_cluster_on_off_change_cb(UINT32_T attr_id, UINT16_T len, UINT8_T *raw_buffer) 
{
    switch(attr_id) {
        case ZCL_ON_OFF_ATTRIBUTE_ID:{
          __matter_attr_onoff_on_off_function(raw_buffer, len); 
          break;
        }
        case ZCL_GLOBAL_SCENE_CONTROL_ATTRIBUTE_ID:{
            __matter_attr_onoff_global_scene_ctrl_function(raw_buffer, len); 
            break;
        }
        case ZCL_ON_TIME_ATTRIBUTE_ID:{
            __matter_attr_onoff_ontime_function(raw_buffer, len); 
            break;
        }
        case ZCL_OFF_WAIT_TIME_ATTRIBUTE_ID :{
            __matter_attr_onoff_off_wait_time_function(raw_buffer, len); 
            break;
        }
        case ZCL_START_UP_ON_OFF_ATTRIBUTE_ID:{ 
            __matter_attr_onoff_start_up_on_off_function(raw_buffer, len); 
            break;
        }
        default:
        TAL_PR_ERR("not match exited attr id %04x",attr_id);
        break;
    }
}


/**
* @brief matter 属性改变通知回调
*
* @param[in] 
* @return 
*/
VOID ty_app_matter_attr_change_handle(UINT16_T endpoint, UINT32_T cluster_id, UINT32_T attr_id, UINT8_T attr_type, UINT16_T len, UINT8_T *raw_buffer)
{

    TAL_PR_NOTICE("attr change[%04x:%04x]",cluster_id,attr_id);
    switch(cluster_id) {
        case ZCL_IDENTIFY_CLUSTER_ID:{
            app_light_matter_cluster_indentify_change_cb(attr_id, len, raw_buffer);
            break;
        }
        case ZCL_ON_OFF_CLUSTER_ID:{
            app_light_matter_cluster_on_off_change_cb(attr_id, len, raw_buffer);
            break;
        }
        case ZCL_LEVEL_CONTROL_CLUSTER_ID: {
            app_light_matter_cluster_level_control_change_cb(attr_id, len, raw_buffer);
            break;
        }
        case ZCL_COLOR_CONTROL_CLUSTER_ID: {
            app_light_matter_cluster_color_control_change_cb(attr_id, len, raw_buffer);
            break;
        }
        case ZCL_LIGHT_CUSTOM_CLUSTER_ID: {
            app_light_matter_cluster_custom_change_cb(attr_id, len, raw_buffer);
            break;
        }
        default:
        break;
    }
}

/**
* @brief matter 命令回调
*
* @param[in] 
* @return 
*/
OPERATE_RET ty_app_matter_command_handle(UINT16_T endpoint, UINT32_T cluster_id, UINT32_T cmd_id, PVOID_T pTlvReader)
{
    if (endpoint != MATTER_ENDPOINT) {
        TAL_PR_NOTICE("endpoint is not currently supported %d", endpoint);
        return OPRT_INVALID_PARM;
    }

    if (NULL == pTlvReader) {
        return OPRT_INVALID_PARM;
    }

    INT_T container_type = 0;

    TalTLVReader readerHandler = tal_tlv_reader_init(pTlvReader);

    tal_tlv_reader_enter_container(readerHandler, &container_type);

    while (tal_tlv_reader_next(readerHandler)) {
        switch(cmd_id) {
    #if (ENABLE_LIGHT_PIXELS_APP_MUSIC == 1)
            case CMD_CUSTOM_TUYA_MUSIC_DATA:{
                __matter_cmd_tuya_music_function(readerHandler);
                break;
            }
    #endif

    #if (LIGHT_REALTIME_CONTROL_EN == 1)
            case CMD_CUSTOM_TUYA_CONTROL_DATA:{
                break;
            }
    #endif
            default:
                TAL_PR_DEBUG("not match any command %04x", cmd_id);
            break;
        }
    }

    tal_tlv_reader_uninit(readerHandler);
    tal_tlv_reader_exit_container(readerHandler, container_type);

    return OPRT_OK;
}

#endif // defined(ENABLE_TY_MATTER)
