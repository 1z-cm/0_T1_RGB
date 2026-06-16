#include "ate_app.h"
#include "include.h"

#if ATE_APP_FUN

#if (!CFG_SUPPORT_ALIOS)
#include "app.h"
#include "wlan_cli_pub.h"
#endif
#include "start_type_pub.h"
#include "sys_ctrl_pub.h"

char ate_mode_state = 0;

void ate_gpio_init(void)
{
    uint32_t param;

    param = GPIO_CFG_PARAM(ATE_GPIO_ID, GMODE_INPUT_PULLUP);
    gpio_ctrl( CMD_GPIO_CFG, &param);
}

uint32_t ate_mode_check(void)
{
    uint32_t ret;
    uint32_t param;

    param = ATE_GPIO_ID;
    ret = gpio_ctrl( CMD_GPIO_INPUT, &param);

    return (0 == ret);
}

void ate_app_init(void)
{
    uint32_t mode = 0;
    ate_gpio_init();

    mode = ate_mode_check();
    if(mode)
    {
        ate_mode_state = (char)1;
    }
	else if (RESET_SOURCE_FORCE_ATE == bk_misc_get_start_type())
	{
		ate_mode_state = (char)1;
	}
    else
    {
        ate_mode_state = (char)0;
    }

#if (CFG_BUILD_MODE == BUILD_MODE_FULL_ATE) || (CFG_BUILD_MODE == BUILD_MODE_CALI_ATE)
    ate_mode_state = (char)1;
#endif
    if ((CFG_CLI_UART == 0) && (ate_mode_state != 0))
    {
        set_printf_port(UART1_PORT);
    }
}

uint32_t get_ate_mode_state(void)
{
    if(ate_mode_state != (char)0)
        return 1;
    return 0;
}

#if (!CFG_SUPPORT_ALIOS)
void ate_start(void)
{
    app_pre_start();

    cli_init();

#if CFG_SUPPORT_BLE && (CFG_BUILD_MODE != BUILD_MODE_CALI_ATE)
	extern void ble_entry(void);
	ble_entry();
#endif
    power_save_rf_hold_bit_set(RF_HOLD_RF_SLEEP_BIT);
    ATE_PRT("ate_start\r\n");
}
#endif

#else
void ate_app_init(void)
{
}

uint32_t get_ate_mode_state(void)
{
	return 0;
}

#if (!CFG_SUPPORT_ALIOS)
void ate_start(void)
{
}
#endif
#endif /*ATE_APP_FUN */
// eof
