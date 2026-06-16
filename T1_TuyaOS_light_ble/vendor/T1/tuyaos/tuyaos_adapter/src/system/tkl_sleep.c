#include "tkl_sleep.h"
#include "wlan_ui_pub.h"
#include "manual_ps_pub.h"
#include "sys_ctrl_pub.h"

unsigned char cpu_lp_flag = 0;
extern PS_DEEP_CTRL_PARAM wakup_source;
extern void sctrl_set_deep_sleep_gpio_floating_map(UINT32 gpio_last_floating_map);

/**
* @brief Set the low power mode of CPU
*
* @param[in] enable: enable switch
* @param[in] mode:   cpu sleep mode
*
* @note This API is used for setting the low power mode of CPU.
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET tkl_cpu_sleep_mode_set(BOOL_T enable, TUYA_CPU_SLEEP_MODE_E mode)
{
    PS_DEEP_CTRL_PARAM ps_cfg;
    os_printf("*******************************tuya_os_adapt_set_cpu_lp_mode,en = %d, mode = %d\r\n",enable,mode);

    if(mode == TUYA_CPU_SLEEP) {
        if(enable) {
            if(cpu_lp_flag == 0) {
                cpu_lp_flag = 1;                
                os_printf("pmu_release_wakelock(PMU_OS)\r\n");
            }

            bk_wlan_mcu_ps_mode_enable();
            os_printf("bk_wlan_mcu_ps_mode_enable()\r\n");
        }else {
            bk_wlan_mcu_ps_mode_disable();
            os_printf("bk_wlan_mcu_ps_mode_disable()\r\n");
        }
    } else if (mode == TUYA_CPU_DEEP_SLEEP) {
        if (enable) {
            memset(&ps_cfg, 0, sizeof(ps_cfg));
            if (wakup_source.wake_up_way & (PS_DEEP_WAKEUP_RTC | PS_DEEP_WAKEUP_GPIO)) {
                memcpy(&ps_cfg, &wakup_source, sizeof(PS_DEEP_CTRL_PARAM));
            } else {
                // for manufacture testing
                ps_cfg.wake_up_way = PS_DEEP_WAKEUP_RTC;
                ps_cfg.lpo_32k_src = LPO_SELECT_ROSC;
                ps_cfg.sleep_time = 0xFFFFFFFF;
            }
            os_printf("deep sleep enable\r\n");
#if 0       
            if (wakup_source.wake_up_way & PS_DEEP_WAKEUP_GPIO) {
                sctrl_set_deep_sleep_gpio_floating_map(wakup_source.gpio_index_map);
            }
#endif                
            bk_enter_deep_sleep_mode(&ps_cfg);
        } else {
            os_printf("deep sleep disable\r\n");
        }
    } else {
        return OPRT_OS_ADAPTER_CPU_LPMODE_SET_FAILED;
    }

    return OPRT_OK;
}


