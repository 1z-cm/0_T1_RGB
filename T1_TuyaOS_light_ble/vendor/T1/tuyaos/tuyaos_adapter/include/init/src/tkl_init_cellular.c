/**
* @file tkl_init_cellular.c
* @brief Common process - tkl init cellular description
* @version 0.1
* @date 2022-01-14
*
* @copyright Copyright 2022 Tuya Inc. All Rights Reserved.
*
*/
#include "tkl_init_cellular.h"


TKL_CELL_BASE_INTF_T c_cell_base_desc = {
    .base_init      = tkl_cellular_base_init,
    .get_ability    = tkl_cellular_base_get_ability,
    .switch_sim     = tkl_cellular_base_switch_sim,
    .register_sim_state_notify = tkl_cellular_base_register_sim_state_notify,
    .sim_hotplug_enable = tkl_cellular_base_enable_sim_hotplug,
    .sim_get_status = tkl_cellular_base_sim_get_status,
    .get_cfun_mode  = tkl_cellular_base_get_cfun_mode,
    .set_cfun_mode  = tkl_cellular_base_set_cfun_mode,
    .get_imsi       = tkl_cellular_base_get_imsi,
    .get_iccid      = tkl_cellular_base_get_iccid,
    .get_imei       = tkl_cellular_base_get_imei,
    .set_imei       = tkl_cellular_base_set_imei,
    .get_rsrp       = tkl_cellular_base_get_rsrp,
    .get_sinr       = tkl_cellular_base_get_sinr,
    .get_lbs        = tkl_cellular_base_get_lbs,
    .rf_calibrated   = tkl_cellular_base_rf_calibrated,
    .enable_sim_detect = tkl_cellular_base_enable_sim_detect,
    .get_default_simid  = tkl_cellular_base_get_default_simid,
    .ioctl              = tkl_cellular_base_ioctl
};



/**
 * @brief register cellular base function description to tuya object manage
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
TKL_CELL_BASE_INTF_T* tkl_cellular_base_desc_get()
{
    return &c_cell_base_desc;
}

#if defined(ENABLE_CATX_CALL) && (ENABLE_CATX_CALL == 1)
TKL_CELL_CALL_INTF_T c_cell_call_desc = {
    .call_service_available = tkl_cellular_call_service_available,
    .call                   = tkl_cellular_call,
    .answer                 = tkl_cellular_call_answer,
    .hungup                 = tkl_cellular_call_hungup,
    .cb_register            = tkl_cellular_call_cb_register,
    .set_callin_mute        = tkl_cellular_call_set_callin_mute,
    .set_volte              = tkl_cellular_call_set_volte,
    .set_voice_mute         = tkl_cellular_call_set_voice_mute,
    .get_voice_mute         = tkl_cellular_call_get_voice_mute,
    .set_voice_vol          = tkl_cellular_call_set_voice_vol,
    .get_voice_vol          = tkl_cellular_call_get_voice_vol,
    .play_tone              = tkl_cellular_call_play_tone,
    .stop_tone              = tkl_cellular_call_stop_tone,
    .dtmf2voice             = tkl_cellular_call_dtmf2voice,
    .reg_KTDetect           = tkl_cellular_call_reg_KTDetect,
    .ctrl_KTDetect          = tkl_cellular_call_ctrl_KTDetect
};
#else
TKL_CELL_CALL_INTF_T c_cell_call_desc = {
    .call_service_available = NULL,
    .call                   = NULL,
    .answer                 = NULL,
    .hungup                 = NULL,
    .cb_register            = NULL,
    .set_callin_mute        = NULL,
    .set_volte              = NULL,
    .set_voice_mute         = NULL,
    .get_voice_mute         = NULL,
    .set_voice_vol          = NULL,
    .get_voice_vol          = NULL,
    .play_tone              = NULL,
    .stop_tone              = NULL,
    .dtmf2voice             = NULL,
    .reg_KTDetect           = NULL,
    .ctrl_KTDetect          = NULL
};
#endif
TKL_CELL_CALL_INTF_T* tkl_cellular_call_desc_get()
{
    return &c_cell_call_desc;
}

TKL_CELL_MDS_INTF_T c_cell_mds_desc = {
    .mds_init                           = tkl_cellular_mds_init,
    .get_mds_status                     = tkl_cellular_mds_get_status,
    .pdp_active                     = tkl_cellular_mds_pdp_active,
    .adv_pdp_active                = tkl_cellular_mds_adv_pdp_active,
    .pdp_deactive                   = tkl_cellular_mds_pdp_deactive,
    .adv_pdp_deactive               = tkl_cellular_mds_adv_pdp_deactive,
    .pdp_auto_reactive_enable       = tkl_cellular_mds_pdp_auto_reactive,
    .registr_mds_net_notify         = tkl_cellular_mds_register_state_notify,
    .get_ip                         = tkl_cellular_mds_get_ip,
    .adv_get_ip                     = tkl_cellular_mds_adv_get_ip
};


TKL_CELL_MDS_INTF_T* tkl_cellular_mds_desc_get()
{
    return  &c_cell_mds_desc;
}
#if defined(ENABLE_CATX_SMS) && (ENABLE_CATX_SMS == 1)
TKL_CELL_SMS_INTF_T c_cell_sms_desc = {
    .send               =  tkl_cellular_sms_send ,
    .recv_cb_register   =  tkl_cellular_sms_recv_cb_register,
    .sms_mute           =  tkl_cellular_sms_mute,
    .convert_str        =  tkl_cellular_sms_convert_str,
};
#else
TKL_CELL_SMS_INTF_T c_cell_sms_desc = {
    .send               =  NULL ,
    .recv_cb_register   =  NULL,
    .sms_mute           =  NULL,
    .convert_str        =  NULL,
};
#endif
TKL_CELL_SMS_INTF_T* tkl_cellular_sms_desc_get()
{
    return &c_cell_sms_desc;
}
#if defined(ENABLE_CATX_VBAT) && (ENABLE_CATX_VBAT == 1)
TKL_CELL_VBAT_INTF_T c_cell_vbat_desc = {
    .get_rsoc               = tkl_cellular_vbat_get_rsoc,
    .ntc_enable             = tkl_cellular_vbat_ntc_enable,
    .set_charge_current     = tkl_cellular_vbat_set_charge_current,
    .get_charger_state      = tkl_cellular_vbat_get_charger_state,
    .charge_cb_register     = tkl_cellular_vbat_cb_register,
    .get_voltage            = tkl_cellular_vbat_get_voltage,
    .low_volt_poweroff_enable   = tkl_cellular_vbat_low_volt_poweroff_enable
};
#else
TKL_CELL_VBAT_INTF_T c_cell_vbat_desc = {
    .get_rsoc               = NULL,
    .ntc_enable             = NULL,
    .set_charge_current     = NULL,
    .get_charger_state      = NULL,
    .charge_cb_register     = NULL,
    .get_voltage            = NULL,
    .low_volt_poweroff_enable   = NULL
};
#endif
TKL_CELL_VBAT_INTF_T* tkl_cellular_vbat_desc_get()
{
    return &c_cell_vbat_desc;
}

#if defined(ENABLE_CATX_PLAYER) && (ENABLE_CATX_PLAYER == 1)
TKL_CELL_PLAYER_INTF_T c_cell_player_desc = {
    .audio_play         = tkl_cellular_player_start,
    .audio_pause        = tkl_cellular_player_pause,
    .audio_resume       = tkl_cellular_player_resume,
    .audio_stop         = tkl_cellular_player_stop,
    .audio_set_vol      = tkl_cellular_player_set_vol,
    .audio_get_vol      = tkl_cellular_player_get_vol,
    .audio_set_mute     = tkl_cellular_player_set_mute,
    .audio_get_mute     = tkl_cellular_player_get_mute,
    .audio_mem_play     = tkl_cellular_player_mem_start,
    .audio_set_output   = tkl_cellular_player_set_audio_output,
    .audio_get_output   = tkl_cellular_player_get_audio_output,
    .audio_set_input    = tkl_cellular_player_set_audio_input,
    .audio_get_input    = tkl_cellular_player_get_audio_input,
    .audio_get_status   = tkl_cellular_player_get_status,
    .audio_play_stream  = tkl_cellular_player_start_stream,
    .audio_stop_stream  = tkl_cellular_player_stop_stream
};
#else
TKL_CELL_PLAYER_INTF_T c_cell_player_desc = {
    .audio_play         = NULL,
    .audio_pause        = NULL,
    .audio_resume       = NULL,
    .audio_stop         = NULL,
    .audio_set_vol      = NULL,
    .audio_get_vol      = NULL,
    .audio_set_mute     = NULL,
    .audio_get_mute     = NULL,
    .audio_mem_play     = NULL,
    .audio_set_output   = NULL,
    .audio_get_output   = NULL,
    .audio_set_input    = NULL,
    .audio_get_input    = NULL,
    .audio_get_status   = NULL,
    .audio_play_stream  = NULL,
    .audio_stop_stream  = NULL
};
#endif

TKL_CELL_PLAYER_INTF_T* tkl_cellular_player_desc_get()
{
    return &c_cell_player_desc;
}

#if defined(ENABLE_CATX_KEYPAD) && (ENABLE_CATX_KEYPAD == 1)
TKL_CELL_KEYPAD_INTF_T  c_cell_keypad_desc = {
    .init                   = tkl_cellular_keypad_init,
    .key_listener_add       = tkl_cellular_keypad_key_listener_add,
    .key_listener_delete    = tkl_cellular_keypad_key_listener_delete,
    .key_state_get          = tkl_cellular_keypad_key_state_get,
    .key_ioctl              = tkl_cellular_keypad_key_ioctl
};
#else
TKL_CELL_KEYPAD_INTF_T  c_cell_keypad_desc = {
    .init                   = NULL,
    .key_listener_add       = NULL,
    .key_listener_delete    = NULL,
    .key_state_get          = NULL,
    .key_ioctl              = NULL
};
#endif

TKL_CELL_KEYPAD_INTF_T* tkl_cellular_keypad_desc_get()
{
    return &c_cell_keypad_desc;
}