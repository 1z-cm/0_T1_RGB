/**
* @file tkl_init_nbiot.c
* @brief Common process - tkl init nbiot description
* @version 0.1
* @date 2021-09-15
*
* @copyright Copyright 2020-2021 Tuya Inc. All Rights Reserved.
*
*/

#include "tkl_init_nbiot.h"

CONST TKL_NBIOT_DESC_T c_nbiot_desc = {
    //ctcc
    .ctcc_lwm2m_register                    = tkl_nbiot_ctcc_lwm2m_register,
    .ctcc_lwm2m_deregister                  = tkl_nbiot_ctcc_lwm2m_deregister,
    .ctcc_data_send                         = tkl_nbiot_ctcc_data_send,
    .ctcc_lifetime_update                   = tkl_nbiot_ctcc_lifetime_update,
    //cmcc
    .cmcc_register                          = tkl_nbiot_cmcc_register,
    .cmcc_deregister                        = tkl_nbiot_cmcc_deregister,
    .cmcc_data_send                         = tkl_nbiot_cmcc_data_send,
    .cmcc_lifetime_update                   = tkl_nbiot_cmcc_lifetime_update,
    //psm
    .psm_plat_config                        = tkl_nbiot_psm_plat_config,
    .psm_sleep_notify_reg                   = tkl_nbiot_psm_sleep_notify_reg,
    .psm_create_sleeplock                   = tkl_nbiot_psm_create_sleeplock,
    .psm_acquire_sleeplock                  = tkl_nbiot_psm_acquire_sleeplock,
    .psm_release_sleeplock                  = tkl_nbiot_psm_release_sleeplock,
    .psm_force_sleep                        = tkl_nbiot_psm_force_sleep,
    .psm_get_poweron_result                 = tkl_nbiot_psm_get_poweron_result,
    .psm_get_wakeup_source                  = tkl_nbiot_psm_get_wakeup_source,
    .psm_rtc_timer_create                   = tkl_nbiot_psm_rtc_timer_create,
    .psm_rtc_timer_start                    = tkl_nbiot_psm_rtc_timer_start,
    .psm_rtc_timer_stop                     = tkl_nbiot_psm_rtc_timer_stop,
    .psm_rtc_timer_delete                   = tkl_nbiot_psm_rtc_timer_delete,
    .psm_usb_is_active                      = tkl_nbiot_psm_usb_is_active,
    .psm_wakeup_pin_cfg                     = tkl_nbiot_psm_wakeup_pin_cfg,
    //ril
    .ril_init                               = tkl_nbiot_ril_init,
    .ril_register_event_callback            = tkl_nbiot_ril_register_event_callback,
    .ril_attach_event_inquire               = tkl_nbiot_ril_attach_event_inquire,
    .ril_is_sim_ready                       = tkl_nbiot_ril_is_sim_ready,
    .ril_get_cesq                           = tkl_nbiot_ril_get_cesq,
    .ril_get_t3324                          = tkl_nbiot_ril_get_t3324,
    .ril_get_t3412                          = tkl_nbiot_ril_get_t3412,
    .ril_set_t3412                          = tkl_nbiot_ril_set_t3412,
    .ril_set_t3324                          = tkl_nbiot_ril_set_t3324,
    .ril_set_apn                            = tkl_nbiot_ril_set_apn,
    .ril_get_apn                            = tkl_nbiot_ril_get_apn,
    .ril_get_rssi                           = tkl_nbiot_ril_get_rssi,
    .ril_get_imsi                           = tkl_nbiot_ril_get_imsi,
    .ril_get_iccid                          = tkl_nbiot_ril_get_iccid,
    .ril_get_plmn_info                      = tkl_nbiot_ril_get_plmn_info,
    .ril_set_cfun                           = tkl_nbiot_ril_set_cfun,
    .ril_get_cfun                           = tkl_nbiot_ril_get_cfun,
    .ril_get_rf_flag                        = tkl_nbiot_ril_get_rf_flag,
    .ril_set_imei                           = tkl_nbiot_ril_set_imei,
    .ril_get_imei                           = tkl_nbiot_ril_get_imei,
    .ril_release_rrc                        = tkl_nbiot_ril_release_rrc,
    .ril_set_area_attach_info               = tkl_nbiot_ril_set_area_attach_info,
    .ril_set_band                           = tkl_nbiot_ril_set_band,
    .ril_get_band                           = tkl_nbiot_ril_get_band,
    .ril_psm_mode_enable                    = tkl_nbiot_ril_psm_mode_enable,
    .ril_edrx_mode_enable                   = tkl_nbiot_ril_edrx_mode_enable,
    .ril_get_serving_cellid                 = tkl_nbiot_ril_get_serving_cellid,
    .ril_get_neightbor_cellid               = tkl_nbiot_ril_get_neightbor_cellid,
     //misc
    .misc_chip_type                         = tkl_nbiot_chip_type,
    .misc_is_atcmd_serial_port_on           = tkl_nbiot_is_atcmd_serial_port_on,
    .misc_atcmd_serial_port_off             = tkl_nbiot_atcmd_serial_port_off,
    .misc_atcmd_serial_port_on              = tkl_nbiot_atcmd_serial_port_on,
    .misc_get_app_offset                    = tkl_nbiot_get_app_offset,
    .misc_get_app_len                       = tkl_nbiot_get_app_len,
    .misc_fota_update_start                 = tkl_nbiot_fota_update_start,
    .misc_fota_status_acquire               = tkl_nbiot_fota_status_acquire,
    .misc_fota_update_end                   = tkl_nbiot_fota_update_end,
    .misc_get_fota_offset                   = tkl_nbiot_get_fota_offset,
    .misc_get_fota_len                      = tkl_nbiot_get_fota_len,
    .misc_get_fota_update_info_offset       = tkl_nbiot_get_fota_update_info_offset,
    .misc_get_fota_trigger_flag_offset      = tkl_nbiot_get_fota_trigger_flag_offset,
};

/**
 * @brief register nbiot description to tuya object manage
 *
 * @return nbiot descriptor handler pointer
 */
TUYA_WEAK_ATTRIBUTE TKL_NBIOT_DESC_T* tkl_nbiot_desc_get()
{
    return (TKL_NBIOT_DESC_T*)&c_nbiot_desc;
}

