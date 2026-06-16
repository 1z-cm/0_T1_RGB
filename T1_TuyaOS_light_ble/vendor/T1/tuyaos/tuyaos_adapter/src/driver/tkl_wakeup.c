#include "sys_rtos.h"
#include "rtos_pub.h"
#include "rtos_error.h"
#include "stdarg.h"
#include "include.h"
#include "mem_pub.h"
#include "str_pub.h"

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tkl_semaphore.h"
#include "tkl_queue.h"
#include "tkl_thread.h"
#include "tkl_memory.h"
#include "tkl_output.h"
#include "tkl_system.h"
#include "tkl_wakeup.h"

#include "manual_ps_pub.h"
#include "sys_ctrl_pub.h"

PS_DEEP_CTRL_PARAM wakup_source = { 0 };

/**
 * @brief wake up source set
 * 
 * @param[in] param: wake up source set,
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tkl_wakeup_source_set(CONST TUYA_WAKEUP_SOURCE_BASE_CFG_T  *param)
{
    if (NULL == param || param->source >= TUYA_WAKEUP_SOURCE_MAX) {
        return OPRT_INVALID_PARM;
    }

    if (TUYA_WAKEUP_SOURCE_TIMER == param->source) {
        wakup_source.wake_up_way |= PS_DEEP_WAKEUP_RTC;
        wakup_source.lpo_32k_src = LPO_SELECT_ROSC;
        wakup_source.sleep_time = (param->wakeup_para.timer_param.ms < 1000) ? 1 : ((param->wakeup_para.timer_param.ms + 1000 - 1) / 1000);
    } else if (TUYA_WAKEUP_SOURCE_GPIO == param->source) {
        wakup_source.wake_up_way |= PS_DEEP_WAKEUP_GPIO;
        wakup_source.gpio_index_map |= BIT(param->wakeup_para.gpio_param.gpio_num);
        if (   (param->wakeup_para.gpio_param.level == TUYA_GPIO_WAKEUP_LOW)
            || (param->wakeup_para.gpio_param.level == TUYA_GPIO_WAKEUP_FALL)) {
            wakup_source.gpio_edge_map |= BIT(param->wakeup_para.gpio_param.gpio_num);
        } else {
            wakup_source.gpio_edge_map &= (~BIT(param->wakeup_para.gpio_param.gpio_num));
        }
    } else {
        return OPRT_NOT_SUPPORTED;
    }

    bk_printf("%s: wake_up_way 0x%x sleep_time %d gpio_index_map 0x%x gpio_edge_map 0x%x "
        "gpio_last_index_map 0x%x gpio_last_edge_map 0x%x\r\n",
        __func__, wakup_source.wake_up_way, wakup_source.sleep_time, wakup_source.gpio_index_map,
        wakup_source.gpio_edge_map, wakup_source.gpio_last_index_map, wakup_source.gpio_last_edge_map);

    return OPRT_OK;
}

/**
 * @brief wake up source clear
 * 
 * @param[in] param:  wake up source clear,
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tkl_wakeup_source_clear(CONST TUYA_WAKEUP_SOURCE_BASE_CFG_T *param)
{
    if (NULL == param || param->source >= TUYA_WAKEUP_SOURCE_MAX) {
        return OPRT_INVALID_PARM;
    }

    if (TUYA_WAKEUP_SOURCE_TIMER == param->source) {
        wakup_source.wake_up_way &= (~PS_DEEP_WAKEUP_RTC);
    } else if (TUYA_WAKEUP_SOURCE_GPIO == param->source) {
        wakup_source.wake_up_way &= (~PS_DEEP_WAKEUP_GPIO);
    } else if (TUYA_WAKEUP_SOURCE_RTC == param->source) {
        //wakup_source.wake_up_way &= (~PS_DEEP_WAKEUP_RTC);
    }

    return OPRT_OK; 
}

/**
 * @brief wake up source get
 * 
 * @param[out] param: wake up source get,
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tkl_wakeup_source_type_get(TUYA_WAKEUP_SOURCE_BASE_CFG_T *param)
{
    RESET_SOURCE_STATUS weke_up_way;

    if (NULL == param) {
        return OPRT_INVALID_PARM;
    } 

    weke_up_way = sctrl_get_deep_sleep_wake_soure();
    if (RESET_SOURCE_DEEPPS_RTC == weke_up_way) {
        param->source = TUYA_WAKEUP_SOURCE_TIMER;
    } else if (RESET_SOURCE_DEEPPS_GPIO == weke_up_way) {
        param->source = TUYA_WAKEUP_SOURCE_GPIO;
    } else {
        param->source = TUYA_WAKEUP_SOURCE_MAX;
    }

    if (TUYA_WAKEUP_SOURCE_GPIO == param->source) {
        param->wakeup_para.gpio_param.gpio_num = bk_misc_wakeup_get_gpio_num();
    }

    //bk_printf("%s: weke_up_way %d source %d gpio_num %d\r\n",
    //    __func__, weke_up_way, param->source, param->wakeup_para.gpio_param.gpio_num);
    return OPRT_OK; 
}

#if 0
void wakeup_unit_test(void)
{
    TUYA_WAKEUP_SOURCE_BASE_CFG_T cfg;

    memset(&cfg, 0, sizeof(cfg));

    cfg.source = TUYA_WAKEUP_SOURCE_TIMER;
    cfg.wakeup_para.timer_param.ms = 60000;

    tkl_wakeup_source_set(&cfg);

    cfg.source = TUYA_WAKEUP_SOURCE_GPIO;
    cfg.wakeup_para.gpio_param.gpio_num = 21;
    cfg.wakeup_para.gpio_param.level = TUYA_GPIO_WAKEUP_HIGH;
    tkl_wakeup_source_set(&cfg);

    cfg.wakeup_para.gpio_param.gpio_num = 28;
    cfg.wakeup_para.gpio_param.level = TUYA_GPIO_WAKEUP_HIGH;
    tkl_wakeup_source_set(&cfg);

    //cfg.source = TUYA_WAKEUP_SOURCE_GPIO;
    //tkl_wakeup_source_clear(&cfg);

    //cfg.source = TUYA_WAKEUP_SOURCE_TIMER;
    //tkl_wakeup_source_clear(&cfg);

    tkl_cpu_sleep_mode_set(1, TUYA_CPU_DEEP_SLEEP);
}
#endif
