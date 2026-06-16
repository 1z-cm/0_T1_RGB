/****************************************************************************
 * @file port_platform_init.c
 * @brief this module is used to port_platform_init
 * @version 0.0.1
 * @date 2022-05-16
 *
 * @copyright Copyright(C) 2021-2022 Tuya Inc. All Rights Reserved.
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/
#include "tkl_pinmux.h"
#include "tal_memory.h"
#include "uni_log.h"



#include "tuya_ota_peripheral.h"


/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/****************************************************************************
 * Private Type Declarations
 ****************************************************************************/


/****************************************************************************
 * Private Data Declarations
 ****************************************************************************/
 

/****************************************************************************
 * Private Functions
 ****************************************************************************/

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

/************************ pwm ********************************************/

VOID platform_handle_pwm(UCHAR_T pwm_num, struct pwm_ongoing *pwm)
{
    UCHAR_T i = 0;
    UINT_T pwm_period;
    TUYA_PWM_BASE_CFG_T cfg_info;
    UCHAR_T mut_cnt = 0;
    TUYA_PWM_NUM_E mut_ch[2];

    for(i = 0; i < pwm_num; i++) {
        if(pwm[i].mode == PWM_MODE_MUTEX) {
            mut_ch[mut_cnt] = tkl_io_pin_to_func(pwm[i].mut.io, TUYA_IO_TYPE_PWM);
            cfg_info.polarity = TUYA_PWM_POSITIVE;
            cfg_info.duty = (UINT32_T)(pwm[i].mut.duty / 100.0 * 10000);
            cfg_info.frequency = pwm[i].mut.freq;
            tkl_pwm_init(tkl_io_pin_to_func(pwm[i].mut.io, TUYA_IO_TYPE_PWM), &cfg_info);
            mut_cnt++;
            bk_printf("mut:%d, %d, %d\r\n",mut_cnt, mut_ch[0], mut_ch[1]);
            bk_printf("mut:%d, %d, %d\r\n",cfg_info.duty, cfg_info.frequency, pwm[i].mut.duty);
            if(mut_cnt == 2) {
                tkl_pwm_multichannel_start(mut_ch, 2);
            }
            continue;
        }

        if(pwm[i].mode == PWM_MODE_NORMAL) {
            cfg_info.polarity = TUYA_PWM_POSITIVE;
            cfg_info.duty = (UINT32_T)(pwm[i].normal.duty / 100.0 * 10000);
            cfg_info.frequency = pwm[i].normal.freq;

            tkl_pwm_init(tkl_io_pin_to_func(pwm[i].normal.io, TUYA_IO_TYPE_PWM), &cfg_info);
            tkl_pwm_start(tkl_io_pin_to_func(pwm[i].normal.io, TUYA_IO_TYPE_PWM));
        }
    }
}


VOID platform_handle_gpio(UCHAR_T gpio_num, struct gpio_ongoing *gpio)
{
    UCHAR_T i = 0;
    TUYA_GPIO_BASE_CFG_T gpio_cfg;

    for(i = 0; i < gpio_num; i++) {
        if(gpio[i].output_mode == BL_GPIO_OUTPUT || gpio[i].output_mode == BL_GPIO_OUTPUT_PP || gpio[i].output_mode == BL_GPIO_OUTPUT_OD) {
            gpio_cfg.direct = TUYA_GPIO_OUTPUT;
            gpio_cfg.level = gpio[i].level;
            tkl_gpio_init(gpio[i].io, &gpio_cfg);
        }
    }
}


/**
 * @brief keep peripheral status
 *
 * @param[in] address: peripheral status data stored address
 *
 */
VOID platform_perip_setup(struct perip_header *address)
{
    struct perip_header *p = address;
    
    UCHAR_T pwm_num = p->pwm_data_len / sizeof(struct pwm_ongoing);
    struct pwm_ongoing *pwm_base = (struct pwm_ongoing *)((UCHAR_T *)p + sizeof(struct perip_header));
    if(pwm_num != 0)
        platform_handle_pwm(pwm_num, pwm_base);

    UCHAR_T gpio_num = p->gpio_data_len / sizeof(struct gpio_ongoing);
    struct gpio_ongoing *gpio_base = (struct gpio_ongoing *)((UCHAR_T *)p + sizeof(struct perip_header) + p->pwm_data_len);
    if(gpio_num != 0)
        platform_handle_gpio(gpio_num, gpio_base);
    
    return;
}

static UINT_T __bl_peripheral_cfg_check(struct perip_header *p)
{
    UINT_T real_sum = 0, logic_sum = 0;

    if(p->magic != TUYA_PERIPHERAL_CONFIG_MAGIC) {
        bk_printf("magic err !!!\r\n");
        return OPRT_COM_ERROR;
    }

    UINT_T data_size = sizeof(struct perip_header) + \
                         p->pwm_data_len + \
                         p->gpio_data_len + \
                         sizeof(UINT_T);

    UCHAR_T *buf = (UCHAR_T *)p;
    for(UINT_T i = 0; i < data_size - sizeof(UINT_T); i++)
        real_sum += buf[i];

    logic_sum = (buf[data_size - 1] << 24) + \
                (buf[data_size - 2] << 16) + \
                (buf[data_size - 3] << 8) + \
                buf[data_size - 4];

    if(real_sum != logic_sum) {
        bk_printf("__bl_peripheral_keep_check sum err: %x,  %x\r\n",logic_sum, real_sum);
        return OPRT_COM_ERROR;
    }

    return OPRT_OK;
}


int tuya_ota_peripheral_status_keep(void)
{
    int ret = OPRT_OK;
    struct perip_header *g_perp = NULL;

    g_perp = (struct perip_header *)Malloc(PERIPHERAL_MAX_SIZE);

    tkl_flash_read(PERIPHERAL_ADRRESS, g_perp, PERIPHERAL_MAX_SIZE);

    ret = __bl_peripheral_cfg_check(g_perp);
    if(ret != OPRT_OK) {
        Free(g_perp);
        g_perp = NULL;
        return OPRT_COM_ERROR;
    }
   
    platform_perip_setup(g_perp);

    Free(g_perp);
    g_perp = NULL;

    return OPRT_OK;
}

void tuya_ota_peripheral_status_release(void)
{
    UCHAR_T buf[4] = {0};
    UINT_T *magic = NULL;
    tkl_flash_read(PERIPHERAL_ADRRESS, buf, 4);
    magic = (UINT_T *)buf;
    if(*magic == TUYA_PERIPHERAL_CONFIG_MAGIC) {
        tkl_flash_set_protect(FALSE);
        tkl_flash_erase(PERIPHERAL_ADRRESS, PERIPHERAL_MAX_SIZE);
        tkl_flash_set_protect(TRUE);
    }
}








