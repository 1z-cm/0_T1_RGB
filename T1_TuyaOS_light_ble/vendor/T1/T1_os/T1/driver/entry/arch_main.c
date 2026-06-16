/**
 ****************************************************************************************
 *
 * @file arch_main.c
 *
 * @brief Main loop of the application.
 *
 * Copyright (C) Beken Corp 2011-2020
 *
 ****************************************************************************************
 */
#include "include.h"
#include "driver_pub.h"
#include "func_pub.h"
#include "app.h"
#include "uart.h"
#include "arm_arch.h"
#include "ate_app.h"
#include "bk7011_cal_pub.h"
#include "start_type_pub.h"
#include "power_save_pub.h"
#include "intc.h"
#include "BkDriverGpio.h"
#if defined(SWITCH_LOG_UART_EN) && (SWITCH_LOG_UART_EN == 1)
#if CFG_USE_SIM_UART
#include "sim_uart.h"
#endif
#endif

beken_semaphore_t extended_app_sema = NULL;
uint32_t  extended_app_stack_size = 2048;
#define  APP_STACK_SIZE 4096

extern void user_main_entry(void);
extern int bk_init_deep_wakeup_gpio_status(void);

void extended_app_launch_over(void)
{  
	OSStatus ret;
	ret = rtos_set_semaphore(&extended_app_sema);
	
	(void)ret;
}
    
void extended_app_waiting_for_launch(void)
{
	OSStatus ret;

	ret = rtos_get_semaphore(&extended_app_sema, BEKEN_WAIT_FOREVER);
	ASSERT(kNoErr == ret);
	
	(void)ret;
}

void improve_rx_sensitivity(void)
{
#if (CFG_SOC_NAME == SOC_BK7231N)
	/* set TRX_REG12<8:7>=2 for rx */
	rwnx_cal_set_reg_adda_ldo(2);
	/* set MDM_REG202<23>=1 for rx */
	mdm_cpemode_setf(1);
	/* set MDM_REG206<17:16>=3 for band20 */
	mdm_cfgsmooth_setf(3);
	rwnx_cal_dis_rx_filter_offset();
	bk7011_reduce_vdddig_for_rx(1);
#elif (CFG_SOC_NAME == SOC_BK7238)
	rwnx_cal_en_rx_filter_offset();
#endif
}

static void extended_app_task_handler(void *arg)
{
    /* step 0: function layer initialization*/
    func_init_extended();  
	
#ifdef VCS_RELEASE_VERSION
	bk_printf("Version:%s\r\n",VCS_RELEASE_VERSION);
#endif

#if(CFG_LOW_VOLTAGE_PS == 1) || (CFG_CLI_UART != 0)
	TUYA_LwIP_Init();
#endif

    /* step 1: startup application layer*/
	#if CFG_ENABLE_ATE_FEATURE
    if(get_ate_mode_state())
    {
        TUYA_LwIP_Init();
	    ate_start();
    }
    else
	#endif // CFG_ENABLE_ATE_FEATURE
    {
		power_save_rf_hold_bit_set(RF_HOLD_BY_INIT_BIT);
		improve_rx_sensitivity();
		power_save_rf_hold_bit_clear(RF_HOLD_BY_INIT_BIT);
	    app_start();
    }
         
	extended_app_launch_over();
	
    rtos_delete_thread( NULL );
}

void extended_app_launch(void)
{
	OSStatus ret;
	
    ret = rtos_init_semaphore(&extended_app_sema, 1);
	ASSERT(kNoErr == ret);

	ret = rtos_create_thread(NULL,
					   THD_EXTENDED_APP_PRIORITY,
					   "extended_app",
					   (beken_thread_function_t)extended_app_task_handler,
					   extended_app_stack_size,
					   (beken_thread_arg_t)0);
	ASSERT(kNoErr == ret);
}

#if (!CFG_SUPPORT_ALIOS && !CFG_SUPPORT_RTT)
extern void  user_main(void);
#if 0
void __attribute__((weak)) user_main(void)
{
}
#endif
static void init_app_thread( void *arg )
{
    #if(CFG_CLI_UART == 0)
    tuya_app_main();
    #endif
    rtos_delete_thread( NULL );
}
#endif

void user_main_entry(void)
{
    extern void tuya_app_main(void);
	extern int tuya_upgrade_main(void);
	extern void tkl_system_heap_init(void);
    extern int tuya_ota_peripheral_status_keep(void);
    extern void tuya_ota_peripheral_status_release(void);
    //extern int tuya_nvs_init(void);
    //tuya_nvs_init();

	if(0 != tuya_upgrade_main()) {
		tuya_app_main();
        tuya_ota_peripheral_status_release();
	} else {
        tuya_ota_peripheral_status_keep();
    }
}

void entry_main(void)
{
    *((volatile uint32_t *)0x400000) = (uint32_t)&do_irq;
    *((volatile uint32_t *)0x400004) = (uint32_t)&do_fiq;
    *((volatile uint32_t *)0x400008) = (uint32_t)&do_swi;
    *((volatile uint32_t *)0x40000c) = (uint32_t)&do_undefined;
    *((volatile uint32_t *)0x400010) = (uint32_t)&do_pabort;
    *((volatile uint32_t *)0x400014) = (uint32_t)&do_dabort;
    *((volatile uint32_t *)0x400018) = (uint32_t)&do_reserved;
	
#if defined(SWITCH_LOG_UART_EN) && (SWITCH_LOG_UART_EN == 1)
#if CFG_USE_SIM_UART
	bk_sim_log_uart_enable();
#endif
#endif

    /* disable ATE when enable JTAG since TUYA using GPIO21 as check port */
#if ATE_APP_FUN
    ate_app_init();
#endif
#if CFG_USE_DEEP_PS
    bk_init_deep_wakeup_gpio_status();
#endif
	uart_fast_init();
	
	bk_misc_init_start_type();

    /* step 1: driver layer initialization*/
    driver_init();

	bk_misc_check_start_type();

	func_init_basic();

#if ATE_APP_FUN
   	if(!get_ate_mode_state())
#endif
   	{
#if (CFG_BUILD_MODE != BUILD_MODE_FULL_ATE) && (CFG_BUILD_MODE != BUILD_MODE_CALI_ATE) && (CFG_LOW_VOLTAGE_PS != 1)
		user_main_entry();	
#endif
   	}
	extended_app_launch();

#if (!CFG_SUPPORT_RTT)
    vTaskStartScheduler();
#endif
}
// eof

