#include "include.h"
#include "arm_arch.h"
#include "gpio_pub.h"
#include "gpio.h"
#include "drv_model_pub.h"
#include "sys_ctrl_pub.h"
#include "uart_pub.h"
#include "intc_pub.h"
#include "icu_pub.h"

static void (*p_gpio_intr_handler[GPIONUM])(unsigned char );

static SDD_OPERATIONS gpio_op =
{
    gpio_ctrl
};
static int gpio_ops_filter_flag = 0;

static uint16_t gpio_cfg_saved[GPIONUM];

void gpio_isr(void)
{
    int i;
    unsigned long ulIntStatus;

    ulIntStatus = *(volatile UINT32 *)REG_GPIO_INTSTA;
    for (i = 0; i < GPIONUM; i++)
    {
        if (ulIntStatus & (0x01UL << i))
        {
            if (p_gpio_intr_handler[i] != NULL)
            {
                (void)p_gpio_intr_handler[i]((unsigned char)i);
            }
        }
    }

    *(volatile UINT32 *)REG_GPIO_INTSTA = ulIntStatus;
}

static UINT32 gpio_ops_filter(UINT32 index)
{
    UINT32 ret;

    ret = GPIO_FAILURE;

#ifdef JTAG_GPIO_FILTER
    if(gpio_ops_filter_flag)
    {
        return ret;
    }

#if (CFG_SOC_NAME == SOC_BK7238)
	if((GPIO6 <= index) && (index <= GPIO9))
#else
    if((GPIO20 == index)
            || (GPIO21 == index)
            || (GPIO22 == index)
            || (GPIO23 == index))
#endif
    {
        FATAL_PRT("[JTAG]gpio_filter_%d\r\n", index);
        ret = GPIO_SUCCESS;

        goto filter_exit;
    }
#endif

#ifdef JTAG_GPIO_FILTER
filter_exit:
#endif

    return ret;
}

void gpio_ops_disable_filter(void)
{
    gpio_ops_filter_flag = 1;
}

static UINT32 gpio_get_uart_print_port_pin(void)
{
    UINT32 gpio_indx;
    if (UART1_PORT == get_printf_port())
    {
        gpio_indx = GPIO10;
    }
    else
    {
        gpio_indx = GPIO1;
    }
    return gpio_indx;
}

static UINT32 gpio_is_uart_print_port_pin(UINT32 gpio_indx)
{
    UINT32 ret = 0;
    if (UART1_PORT == get_printf_port())
    {
        if ((gpio_indx == GPIO10) || (gpio_indx == GPIO11))
        {
            ret = 1;
        }
    }
    else
    {
        if ((gpio_indx == GPIO1) || (gpio_indx == GPIO0))
        {
            ret = 1;
        }
    }
    return ret;
}

UINT32 gpio_get_wakeup_pin(void)
{
    return gpio_get_uart_print_port_pin();
}

void gpio_wakeup_pin_suspend_second_function(UINT32 index)
{
    if(gpio_is_uart_print_port_pin(index))
    {
        uart_print_port_suspend();
    }
}

void gpio_wakeup_pin_recover_second_function(UINT32 index)
{
    if(gpio_is_uart_print_port_pin(index))
    {
        uart_print_port_recover();
    }
}

void gpio_config(UINT32 index, UINT32 mode)
{
    UINT32 val;
    UINT32 overstep = 0;
    volatile UINT32 *gpio_cfg_addr;

    if(GPIO_SUCCESS == gpio_ops_filter(index))
    {
        goto cfg_exit;
    }

    if(index >= GPIONUM)
    {
        WARN_PRT("gpio_id_cross_border\r\n");

        goto cfg_exit;
    }
    
#if ((SOC_BK7221U == CFG_SOC_NAME) || (SOC_BK7231U == CFG_SOC_NAME))
	if(index < GPIO32) {
	    gpio_cfg_addr = (volatile UINT32 *)(REG_GPIO_CFG_BASE_ADDR + index * 4);
	}
	else if(index >= GPIO32) {
		gpio_cfg_addr = (volatile UINT32 *)(REG_GPIO_32_CONFIG + (index - 32) * 4);
	}
#else
    gpio_cfg_addr = (volatile UINT32 *)(REG_GPIO_CFG_BASE_ADDR + index * 4);
#endif

    switch(mode)
    {
    case GMODE_INPUT_PULLDOWN:
        val = 0x2C;
        break;

    case GMODE_OUTPUT:
        val = 0x00;
        break;

    case GMODE_SECOND_FUNC:
        val = 0x48;
        break;

    case GMODE_INPUT_PULLUP:
        val = 0x3C;
        break;

    case GMODE_INPUT:
        val = 0x0C;
        break;
	
    case GMODE_SECOND_FUNC_PULL_UP:
        val = 0x78;
        break;

    case GMODE_DEEP_PS:
	case GMODE_SET_HIGH_IMPENDANCE:
		val = 0x08;
		break;
	
    default:
        overstep = 1;
        WARN_PRT("gpio_mode_exception:%d\r\n", mode);
        break;
    }

    if(0 == overstep)
    {
        REG_WRITE(gpio_cfg_addr, val);
    }

cfg_exit:
    return;
}

#if ((SOC_BK7231U == CFG_SOC_NAME) || (SOC_BK7221U == CFG_SOC_NAME))
void gpio_usb_second_function(void)
{
    UINT32 val;

	val = REG_READ(REG_GPIO_FUNC_CFG_2);
	val &= (~(GPIO_PCFG2_MASK(GPIO_USB_DP_PIN)
                | GPIO_PCFG2_MASK(GPIO_USB_DN_PIN)));
	val |= ( GPIO_PCFG2_2_FUNC(GPIO_USB_DP_PIN)
                | GPIO_PCFG2_2_FUNC(GPIO_USB_DN_PIN));
                            
	REG_WRITE(REG_GPIO_FUNC_CFG_2, val);
}
#endif 

#if (CFG_SOC_NAME == SOC_BK7238)
void gpio_i2c_select_io(UINT32 func_mode)
{
    UINT32 reg;
    reg = REG_READ(REG_GPIO_DPLL_UNLOCK);

    reg &= ~(GPIO_EXTRAL_INT_MASK);
    if(func_mode == GFUNC_MODE_I2C2)
    {
        reg |= I2C_IO_SEL_BIT;
    }
    else
    {
        reg &= ~(I2C_IO_SEL_BIT);
    }
    REG_WRITE(REG_GPIO_DPLL_UNLOCK, reg);
}

static void gpio_enable_second_function(UINT32 func_mode)
{
    UINT32 i;
    UINT32 reg;
    UINT32 modul_select = GPIO_MODUL_NONE;
    UINT32 pmode = PERIAL_MODE_1;
    UINT32 pmask = 0;
    UINT32 end_index = 0;
    UINT32 start_index = 0;
    UINT32 config_mode = GMODE_SECOND_FUNC;

    UINT32 regist = 0, shift = 0;

    switch(func_mode)
    {
    case GFUNC_MODE_UART2:
        start_index = 0;
        end_index = 1;
        pmode = PERIAL_MODE_1;
        config_mode = GMODE_SECOND_FUNC_PULL_UP;
        break;

    case GFUNC_MODE_ADC1:
        start_index = 26;
        end_index = 26;
        pmode = PERIAL_MODE_4;
        config_mode = GMODE_SET_HIGH_IMPENDANCE;
        break;

    case GFUNC_MODE_ADC2:
        start_index = 24;
        end_index = 24;
        pmode = PERIAL_MODE_4;
        config_mode = GMODE_SET_HIGH_IMPENDANCE;
        break;

    case GFUNC_MODE_CLK13M:
        start_index = 6;
        end_index = 6;
        pmode = PERIAL_MODE_1;
        break;

    case GFUNC_MODE_PWM0:
        start_index = 6;
        end_index = 6;
        pmode = PERIAL_MODE_2;
        break;

    case GFUNC_MODE_PWM1:
        start_index = 7;
        end_index = 7;
        pmode = PERIAL_MODE_1;
        break;

    case GFUNC_MODE_PWM2:
        start_index = 8;
        end_index = 8;
        pmode = PERIAL_MODE_1;
        break;

    case GFUNC_MODE_PWM3:
        start_index = 9;
        end_index = 9;
        pmode = PERIAL_MODE_1;
        break;

    case GFUNC_MODE_UART1:
        start_index = 10;
        end_index = 11;
        pmode = PERIAL_MODE_1;
        config_mode = GMODE_SECOND_FUNC_PULL_UP;
        break;

    case GFUNC_MODE_SPI_DMA:
        start_index = 14;
        end_index = 17;
        pmode = PERIAL_MODE_1;
        modul_select = GPIO_SPI_DMA_MODULE;
        pmask = GPIO_SPI_MODULE_MASK;
        break;

    case GFUNC_MODE_SPI:
        start_index = 14;
        end_index = 17;
        pmode = PERIAL_MODE_1;
        modul_select = GPIO_SPI_MODULE;
        pmask = GPIO_SPI_MODULE_MASK;
        break;

    case GFUNC_MODE_SPI_GPIO_14:
        start_index = 14;
        end_index = 14;
        pmode = PERIAL_MODE_1;
        modul_select = GPIO_SPI_MODULE;
        pmask = GPIO_SPI_MODULE_MASK;
        break;

    case GFUNC_MODE_SPI_GPIO_16_17:
        start_index = 16;
        end_index = 17;
        pmode = PERIAL_MODE_1;
        modul_select = GPIO_SPI_MODULE;
        pmask = GPIO_SPI_MODULE_MASK;
        break;

    case GFUNC_MODE_PWM4:
        start_index = 24;
        end_index = 24;
        pmode = PERIAL_MODE_2;
        break;

    case GFUNC_MODE_PWM5:
        start_index = 26;
        end_index = 26;
        pmode = PERIAL_MODE_1;
        break;

    case GFUNC_MODE_I2C1:
        start_index = 15;
        end_index = 17;
        pmode = PERIAL_MODE_3;
        config_mode = GMODE_SECOND_FUNC_PULL_UP;
        gpio_i2c_select_io(GFUNC_MODE_I2C1);
        break;

    case GFUNC_MODE_I2C2:
        start_index = 24;
        end_index = 26;
        pmode = PERIAL_MODE_3;
        config_mode = GMODE_SECOND_FUNC_PULL_UP;
        gpio_i2c_select_io(GFUNC_MODE_I2C2);
        break;

    case GFUNC_MODE_JTAG:
        start_index = 6;
        end_index = 9;
        pmode = PERIAL_MODE_2;
        break;

    case GFUNC_MODE_CLK26M:
        start_index = 8;
        end_index = 8;
        pmode = PERIAL_MODE_4;
        break;

    case GFUNC_MODE_ADC3:
        start_index = 20;
        end_index = 20;
        pmode = PERIAL_MODE_1;
        config_mode = GMODE_SET_HIGH_IMPENDANCE;
        break;

    case GFUNC_MODE_ADC4:
        start_index = 28;
        end_index = 28;
        pmode = PERIAL_MODE_1;
        config_mode = GMODE_SET_HIGH_IMPENDANCE;
        break;

    case GFUNC_MODE_ADC5:
        start_index = 1;
        end_index = 1;
        pmode = PERIAL_MODE_3;
        config_mode = GMODE_SET_HIGH_IMPENDANCE;
        break;

    case GFUNC_MODE_ADC6:
        start_index = 10;
        end_index = 10;
        pmode = PERIAL_MODE_2;
        config_mode = GMODE_SET_HIGH_IMPENDANCE;
        break;

    case GFUNC_MODE_QSPI_1LINE:
        start_index = 16;
        end_index = 17;
        pmode = PERIAL_MODE_3;
		config_mode = GMODE_SECOND_FUNC_PULL_UP;
        break;

	case GFUNC_MODE_QSPI_4LINE:
        start_index = 18;
        end_index = 19;
        pmode = PERIAL_MODE_2;
        break;    
		
	case GFUNC_MODE_QSPI_CLK:
        start_index = 24;
        end_index = 24;
        pmode = PERIAL_MODE_3;
        break;	
		
	case GFUNC_MODE_QSPI_CSN:
        start_index = 26;
        end_index = 26;
        pmode = PERIAL_MODE_3;
        break;

    default:
        break;
    }

    for(i = start_index; i <= end_index; i++)
    {
		if(GPIO_SUCCESS == gpio_ops_filter(i))
		{
			WARN_PRT("gpio_function_fail\r\n");
			return;
		}

        if((func_mode == GFUNC_MODE_DCMI) && (i == GPIO28))
            continue;

        if(func_mode == GFUNC_MODE_I2C2)
        {
            if(i == GPIO25)
                continue;
            else if(i == GPIO24)
                pmode = PERIAL_MODE_4;
            else if(i == GPIO26)
                pmode = PERIAL_MODE_3;
        }

        if(func_mode == GFUNC_MODE_I2C1)
        {
            if(i == GPIO16)
                continue;
        }

        if(i < GPIO16) {
            regist = REG_GPIO_FUNC_CFG;
            shift = i * 2;
        }
        else if(i < GPIONUM) {
            regist = REG_GPIO_FUNC_CFG_2;
            shift = (i - 16) * 2;
        }
        reg = REG_READ(regist);

        reg = (reg & ~(0x3u << shift)) | ((pmode & 0x3u) << shift);
        REG_WRITE(regist, reg);

	    gpio_config(i, config_mode);
    }

    if(modul_select != GPIO_MODUL_NONE)
    {
        reg = REG_READ(REG_GPIO_MODULE_SELECT);
        reg &= ~ (pmask);
        reg |= modul_select;
        REG_WRITE(REG_GPIO_MODULE_SELECT, reg);
    }
    return;
}

void gpio_i2c_remap_config(void)
{
	UINT32 reg = 0;

#if (!CFG_I2C_GPIO_MAP)
	reg = REG_READ(REG_GPIO_DPLL_UNLOCK);
	reg = reg & (~I2C_REMAP_GPIO_MASK) | I2C_REMAP_GPIO_24_26;
#else
	reg = reg & (~I2C_REMAP_GPIO_MASK);
#endif

	REG_WRITE(REG_GPIO_DPLL_UNLOCK, reg);
}


static UINT8 gpio_pwm_remap_check(UINT32 channel)
{
	UINT32 reg;
	UINT32 map_gpio = 0;

    if(channel >= 6)
    {
		bk_printf("PWM:channel error\r\n");
        return -1;
    }

	reg = REG_READ(REG_GPIO_DPLL_UNLOCK);

	for(UINT8 i = 0; i < 6; i++) {
		map_gpio = (reg >> GPIO_REMAP_PWM_CHECK_POSI(i)) & GPIO_REMAP_PWM_CHECK_MASK;
		if(map_gpio == channel) {
			if(i == 4)
				return GPIO24;
			else if (i == 5)
				return GPIO26;
			else
				return (GPIO6+i);
		}
		else
			return -1;
	}
}

UINT8 gpio_pwm_remap_config(UINT32 gpio_id,UINT32 channel)
{
	UINT32 reg = 0;
	UINT8  remap_gpio= 0;
    UINT32 param;

	remap_gpio = gpio_pwm_remap_check(channel);

	gpio_config(remap_gpio,GMODE_OUTPUT);

	reg = REG_READ(REG_GPIO_DPLL_UNLOCK);

	switch(remap_gpio)
	{
		case GPIO6:
			reg |= GPIO6_REMAP_PWM_MASK;
			break;

		case GPIO7:
			reg |= GPIO7_REMAP_PWM_MASK;
			break;

		case GPIO8:
			reg |= GPIO8_REMAP_PWM_MASK;
			break;

		case GPIO9:
			reg |= GPIO9_REMAP_PWM_MASK;
			break;

		case GPIO24:
			reg |= GPIO24_REMAP_PWM_MASK;
			break;

		case GPIO26:
			reg |= GPIO26_REMAP_PWM_MASK;
			break;

		default:
			break;
	}

	switch(gpio_id)
	{
		case GPIO6:
			reg = (reg & (~GPIO6_REMAP_PWM_MASK))|GPIO6_REMAP_PWM_x(channel);
			param = GFUNC_MODE_PWM0;
			break;

		case GPIO7:
			reg = (reg & (~GPIO7_REMAP_PWM_MASK))|GPIO7_REMAP_PWM_x(channel);
			param = GFUNC_MODE_PWM1;
			break;

		case GPIO8:
			reg = (reg & (~GPIO8_REMAP_PWM_MASK))|GPIO8_REMAP_PWM_x(channel);
			param = GFUNC_MODE_PWM2;
			break;

		case GPIO9:
			reg = (reg & (~GPIO9_REMAP_PWM_MASK))|GPIO9_REMAP_PWM_x(channel);
			param = GFUNC_MODE_PWM3;
			break;

		case GPIO24:
			reg = (reg & (~GPIO24_REMAP_PWM_MASK))|GPIO24_REMAP_PWM_x(channel);
			param = GFUNC_MODE_PWM4;
			break;

		case GPIO26:
			reg = (reg & (~GPIO26_REMAP_PWM_MASK))|GPIO26_REMAP_PWM_x(channel);
			param = GFUNC_MODE_PWM5;
			break;

		default:
			break;
	}

	sddev_control(GPIO_DEV_NAME, CMD_GPIO_ENABLE_SECOND, &param);

	REG_WRITE(REG_GPIO_DPLL_UNLOCK, reg);

	return remap_gpio;
}

#else

static void gpio_enable_second_function(UINT32 func_mode)
{
    UINT32 i;
    UINT32 reg;
    UINT32 modul_select = GPIO_MODUL_NONE;
    UINT32 pmode = PERIAL_MODE_1;
    UINT32 pmask = 0;
    UINT32 end_index = 0;
    UINT32 start_index = 0;
    UINT32 config_mode = GMODE_SECOND_FUNC;

#if ((SOC_BK7231U == CFG_SOC_NAME) || (SOC_BK7221U == CFG_SOC_NAME) || (SOC_BK7231N == CFG_SOC_NAME) || (SOC_BK7238 == CFG_SOC_NAME))
    UINT32 regist = 0, shift = 0;
#endif // (CFG_SOC_NAME != SOC_BK7231)

    switch(func_mode)
    {
    case GFUNC_MODE_UART2:
        start_index = 0;
        end_index = 1;
        pmode = PERIAL_MODE_1;
        config_mode = GMODE_SECOND_FUNC_PULL_UP;
        break;

    case GFUNC_MODE_I2C2:
        start_index = 0;
        end_index = 1;
        pmode = PERIAL_MODE_2;
        break;

    case GFUNC_MODE_I2S:
        start_index = 2;
        end_index = 5;
        pmode = PERIAL_MODE_1;
        break;

    case GFUNC_MODE_ADC1:
#if (SOC_BK7231N == CFG_SOC_NAME) || (SOC_BK7238 == CFG_SOC_NAME)
        start_index = 26;
        end_index = 26;
        pmode = PERIAL_MODE_1;
        config_mode = GMODE_SET_HIGH_IMPENDANCE;
#else
        start_index = 4;
        end_index = 4;
        pmode = PERIAL_MODE_2;
#endif
        break;

    case GFUNC_MODE_ADC2:
#if (SOC_BK7231N == CFG_SOC_NAME) || (SOC_BK7238 == CFG_SOC_NAME)
        start_index = 24;
        end_index = 24;
        pmode = PERIAL_MODE_3;
        config_mode = GMODE_SET_HIGH_IMPENDANCE;
#else
        start_index = 5;
        end_index = 5;
        pmode = PERIAL_MODE_2;
#endif
        break;

    case GFUNC_MODE_CLK13M:
        start_index = 6;
        end_index = 6;
        pmode = PERIAL_MODE_1;
        break;

    case GFUNC_MODE_PWM0:
        start_index = 6;
        end_index = 6;
        pmode = PERIAL_MODE_2;
        break;

    case GFUNC_MODE_PWM1:
        start_index = 7;
        end_index = 7;
        pmode = PERIAL_MODE_2;
        break;

    case GFUNC_MODE_PWM2:
        start_index = 8;
        end_index = 8;
        pmode = PERIAL_MODE_2;
        break;

    case GFUNC_MODE_PWM3:
        start_index = 9;
        end_index = 9;
        pmode = PERIAL_MODE_2;
        break;

    case GFUNC_MODE_BT_PRIORITY:
        start_index = 9;
        end_index = 9;
        pmode = PERIAL_MODE_1;
        break;

    case GFUNC_MODE_WIFI_ACTIVE:
        start_index = 7;
        end_index = 7;
        pmode = PERIAL_MODE_1;
        break;

    case GFUNC_MODE_BT_ACTIVE:
        start_index = 8;
        end_index = 8;
        pmode = PERIAL_MODE_1;
        break;

    case GFUNC_MODE_UART1:
        start_index = 10;
        end_index = 13;
        pmode = PERIAL_MODE_1;
        config_mode = GMODE_SECOND_FUNC_PULL_UP;
        break;

    case GFUNC_MODE_SD_DMA:
        start_index = 14;
        end_index = 19;
        pmode = PERIAL_MODE_1;
        modul_select = GPIO_SD_DMA_MODULE;
        pmask = GPIO_SD_MODULE_MASK;
        break;

    case GFUNC_MODE_SD_HOST:
        start_index = 14;
        end_index = 19;
        pmode = PERIAL_MODE_1;
		config_mode = GMODE_SECOND_FUNC_PULL_UP;
        modul_select = GPIO_SD_HOST_MODULE;
        pmask = GPIO_SD_MODULE_MASK;
        break;

    case GFUNC_MODE_SPI_DMA:
        start_index = 14;
        end_index = 17;
        pmode = PERIAL_MODE_2;
        modul_select = GPIO_SPI_DMA_MODULE;
        pmask = GPIO_SPI_MODULE_MASK;
        break;

    case GFUNC_MODE_SPI:
        start_index = 14;
        end_index = 17;
        pmode = PERIAL_MODE_2;
        modul_select = GPIO_SPI_MODULE;
        pmask = GPIO_SPI_MODULE_MASK;
        break;

    case GFUNC_MODE_PWM4:
#if (CFG_SOC_NAME == SOC_BK7231)
        start_index = 18;
        end_index = 18;
#else
        start_index = 24;
        end_index = 24;
#endif
        pmode = PERIAL_MODE_2;
        break;

    case GFUNC_MODE_PWM5:
#if (CFG_SOC_NAME == SOC_BK7231)
        start_index = 19;
        end_index = 19;
#else
        start_index = 26;
        end_index = 26;
#endif
        pmode = PERIAL_MODE_2;
        break;

    case GFUNC_MODE_I2C1:
        start_index = 20;
        end_index = 21;
        pmode = PERIAL_MODE_1;
        break;

    case GFUNC_MODE_JTAG:
        start_index = 20;
        end_index = 23;
        pmode = PERIAL_MODE_2;
        break;

    case GFUNC_MODE_CLK26M:
        start_index = 22;
        end_index = 22;
        pmode = PERIAL_MODE_1;
        break;

    case GFUNC_MODE_ADC3:
        start_index = 23;
        end_index = 23;
        pmode = PERIAL_MODE_1;
        break;

#if ((SOC_BK7231U == CFG_SOC_NAME) || (SOC_BK7221U == CFG_SOC_NAME) || (SOC_BK7231N == CFG_SOC_NAME) || (SOC_BK7238 == CFG_SOC_NAME))
    case GFUNC_MODE_DCMI:
        start_index = 27;
        end_index = 39;
        pmode = PERIAL_MODE_1;
        break;

    case GFUNC_MODE_ADC4:
#if (SOC_BK7231N == CFG_SOC_NAME) || (SOC_BK7238 == CFG_SOC_NAME)
        start_index = 28;
        end_index = 28;
        pmode = PERIAL_MODE_2;
        config_mode = GMODE_SET_HIGH_IMPENDANCE;
#else
        start_index = 3;
        end_index = 3;
        pmode = PERIAL_MODE_2;
#endif
        break;

    case GFUNC_MODE_ADC5:
#if (SOC_BK7231N == CFG_SOC_NAME) || (SOC_BK7238 == CFG_SOC_NAME)
        start_index = 22;
        end_index = 22;
        pmode = PERIAL_MODE_1;
        config_mode = GMODE_SET_HIGH_IMPENDANCE;
#else
        start_index = 2;
        end_index = 2;
        pmode = PERIAL_MODE_2;
#endif
        break;

    case GFUNC_MODE_ADC6:
#if (SOC_BK7231N == CFG_SOC_NAME) || (SOC_BK7238 == CFG_SOC_NAME)
        start_index = 21;
        end_index = 21;
        pmode = PERIAL_MODE_1;
        config_mode = GMODE_SET_HIGH_IMPENDANCE;
#else
        start_index = 12;
        end_index = 12;
        pmode = PERIAL_MODE_2;
#endif
        break;

   case GFUNC_MODE_ADC7:
        start_index = 13;
        end_index = 13;
        pmode = PERIAL_MODE_2;
        break;
    case GFUNC_MODE_SD1_HOST:
        start_index = 34;
        end_index = 39;
        pmode = PERIAL_MODE_2;
        config_mode = GMODE_SECOND_FUNC_PULL_UP;
        modul_select = GPIO_SD1_HOST_MODULE;
        pmask = GPIO_SD_MODULE_MASK;
        break;
    case GFUNC_MODE_SPI1:
        start_index = 30;
        end_index = 33;
        pmode = PERIAL_MODE_2;
        modul_select = GPIO_SPI1_MODULE;
        pmask = GPIO_SPI_MODULE_MASK;
        break;
    case GFUNC_MODE_SPI_DMA1:
        start_index = 30;
        end_index = 33;
        pmode = PERIAL_MODE_2;
        modul_select = GPIO_SPI1_DMA_MODULE;
        pmask = GPIO_SPI_MODULE_MASK;
        break;
#endif // (CFG_SOC_NAME != SOC_BK7231)

    default:
        break;
    }

    for(i = start_index; i <= end_index; i++)
    {
        #if ((SOC_BK7231U == CFG_SOC_NAME) || (SOC_BK7221U == CFG_SOC_NAME) || (SOC_BK7231N == CFG_SOC_NAME) || (SOC_BK7238 == CFG_SOC_NAME))
        if((func_mode == GFUNC_MODE_DCMI) && (i == GPIO28))
            continue;        
        #endif // (CFG_SOC_NAME != SOC_BK7231)
        
        #if ((SOC_BK7231U == CFG_SOC_NAME) || (SOC_BK7221U == CFG_SOC_NAME) || (SOC_BK7231N == CFG_SOC_NAME) || (SOC_BK7238 == CFG_SOC_NAME))
        if(i < GPIO16) {
            regist = REG_GPIO_FUNC_CFG;
            shift = i * 2;
        }
        else if(i < GPIO32) {
            regist = REG_GPIO_FUNC_CFG_2;
            shift = (i - 16) * 2;
        }
        else if(i < GPIONUM) {
            regist = REG_GPIO_FUNC_CFG_3;
            shift = (i - 32) * 2;
        }
        reg = REG_READ(regist);

        reg = (reg & ~(0x3u << shift)) | ((pmode & 0x3u) << shift);
        REG_WRITE(regist, reg);
        #else
        reg = REG_READ(REG_GPIO_FUNC_CFG);
        if(PERIAL_MODE_1 == pmode)
        {
            reg &= ~(BIT(i));
        }
        else /*(PERIAL_MODE_2 == pmode)*/
        {
            reg |= BIT(i);
        }
        REG_WRITE(REG_GPIO_FUNC_CFG, reg);
        #endif // (CFG_SOC_NAME != SOC_BK7231)

	    gpio_config(i, config_mode);
    }


    if(modul_select != GPIO_MODUL_NONE)
    {
        reg = REG_READ(REG_GPIO_MODULE_SELECT);
        reg &= ~ (pmask);
        reg |= modul_select;
        REG_WRITE(REG_GPIO_MODULE_SELECT, reg);
    }
    return;
}
#endif

UINT32 gpio_input(UINT32 id)
{
    UINT32 val = 0;
    volatile UINT32 *gpio_cfg_addr;

    if(GPIO_SUCCESS == gpio_ops_filter(id))
    {
        WARN_PRT("gpio_input_fail\r\n");
        goto input_exit;
    }
	
#if ((SOC_BK7221U == CFG_SOC_NAME) || (SOC_BK7231U == CFG_SOC_NAME))
	if(id <= GPIO31) {
	    gpio_cfg_addr = (volatile UINT32 *)(REG_GPIO_CFG_BASE_ADDR + id * 4);
	}
	else if(id >= GPIO32) {
		gpio_cfg_addr = (volatile UINT32 *)(REG_GPIO_32_CONFIG + (id - 32) * 4);
	}
#else
    gpio_cfg_addr = (volatile UINT32 *)(REG_GPIO_CFG_BASE_ADDR + id * 4);
#endif

    val = REG_READ(gpio_cfg_addr);

input_exit:
    return (val & GCFG_INPUT_BIT);
}

void gpio_output(UINT32 id, UINT32 val)
{
    UINT32 reg_val;
    volatile UINT32 *gpio_cfg_addr;

    if(GPIO_SUCCESS == gpio_ops_filter(id))
    {
        WARN_PRT("gpio_output_fail\r\n");
        goto output_exit;
    }
	
#if ((SOC_BK7221U == CFG_SOC_NAME) || (SOC_BK7231U == CFG_SOC_NAME))
	if(id <= GPIO31) {
		gpio_cfg_addr = (volatile UINT32 *)(REG_GPIO_CFG_BASE_ADDR + id * 4);
	}
	else if(id >= GPIO32) {
		gpio_cfg_addr = (volatile UINT32 *)(REG_GPIO_32_CONFIG + (id - 32) * 4);
	}
#else
    gpio_cfg_addr = (volatile UINT32 *)(REG_GPIO_CFG_BASE_ADDR + id * 4);
#endif
	
    reg_val = REG_READ(gpio_cfg_addr);

    reg_val &= ~GCFG_OUTPUT_BIT;
    reg_val |= (val & 0x01) << GCFG_OUTPUT_POS;
    REG_WRITE(gpio_cfg_addr, reg_val);

output_exit:
    return;
}

static void gpio_output_reverse(UINT32 id)
{
    UINT32 reg_val;
    volatile UINT32 *gpio_cfg_addr;

    if(GPIO_SUCCESS == gpio_ops_filter(id))
    {
        WARN_PRT("gpio_output_reverse_fail\r\n");
        goto reverse_exit;
    }

#if ((SOC_BK7221U == CFG_SOC_NAME) || (SOC_BK7231U == CFG_SOC_NAME))
	if (id <= GPIO31)
		gpio_cfg_addr = (volatile UINT32 *)(REG_GPIO_CFG_BASE_ADDR + id * 4);
	else if (id >= GPIO32)
		gpio_cfg_addr = (volatile UINT32 *)(REG_GPIO_32_CONFIG + (id - 32) * 4);
#else
	gpio_cfg_addr = (volatile UINT32 *)(REG_GPIO_CFG_BASE_ADDR + id * 4);
#endif

	reg_val = REG_READ(gpio_cfg_addr);
	reg_val ^= GCFG_OUTPUT_BIT;
	REG_WRITE(gpio_cfg_addr, reg_val);

reverse_exit:
	return;
}

static void gpio_disable_jtag(void)
{
#ifndef JTAG_GPIO_FILTER
    int id;

    /*config GPIO_PCFG*/
    //#error "todo"

    for(id = GPIO20; id <= GPIO23; id ++)
    {
        //gpio_config(id, GMODE_OUTPUT);
    }
#endif
}

void gpio_test_isr(unsigned char ucChannel)
{
    gpio_output(4, 1);      // 161ms
}

void gpio_int_disable(UINT32 index)
{
#if ((SOC_BK7221U == CFG_SOC_NAME) || (SOC_BK7231U == CFG_SOC_NAME))
	if(index <= GPIO31) {
	    *(volatile UINT32 *)REG_GPIO_INTEN &= ~(0x01U << index);
	}
	else if(index >= GPIO32) {
		 *(volatile UINT32 *)REG_GPIO_INTEN2 &= ~(0x01U << (index - 32));
	}
#else
	*(volatile UINT32 *)REG_GPIO_INTEN &= ~(0x01 << index);
#endif
}

void gpio_int_enable(UINT32 index, UINT32 mode, void (*p_Int_Handler)(unsigned char))
{
    UINT32 param;
    intc_service_register(IRQ_GPIO, PRI_IRQ_GPIO, gpio_isr);
    param = IRQ_GPIO_BIT;
    sddev_control(ICU_DEV_NAME, CMD_ICU_INT_ENABLE, &param);

    if(index >= GPIONUM)
    {
        WARN_PRT("gpio_id_cross_border\r\n");

        return;
    }

    mode &= 0x03;
    if ((mode == 0) || (mode == 3))
    {
        gpio_config(index, GMODE_INPUT_PULLUP);
    }
    else
    {
        gpio_config(index, GMODE_INPUT_PULLDOWN);
    }

    if (index < 16)
    {
        *(volatile UINT32 *)REG_GPIO_INTLV0 = (*(volatile UINT32 *)REG_GPIO_INTLV0 & (~(0x03 << (index << 1)))) | (mode << (index << 1));
    }
    else
    {
        *(volatile UINT32 *)REG_GPIO_INTLV1 = (*(volatile UINT32 *)REG_GPIO_INTLV1 & (~(0x03 << ((index - 16) << 1)))) | (mode << ((index - 16) << 1));
    }

    p_gpio_intr_handler[index] = p_Int_Handler;
    *(volatile UINT32 *)REG_GPIO_INTEN |= (0x01 << index);
}

/*******************************************************************/
void gpio_init(void)
{
#if CFG_SYS_START_TIME
    UINT32 param;
#endif
    gpio_disable_jtag();

    sddev_register_dev(GPIO_DEV_NAME, &gpio_op);
#if CFG_SYS_START_TIME
    param = 3 | (GMODE_OUTPUT << 8);
    gpio_ctrl(CMD_GPIO_CFG, &param);
    gpio_output(3, 0);					//141ms  delta time = 13ms
    param = 4 | (GMODE_OUTPUT << 8);
    gpio_ctrl(CMD_GPIO_CFG, &param);
    gpio_output(4, 0);
    param = 5 | (GMODE_OUTPUT << 8);
    gpio_ctrl(CMD_GPIO_CFG, &param);
    gpio_output(5, 0);

    intc_service_register(IRQ_GPIO, PRI_IRQ_GPIO, gpio_isr);
    param = IRQ_GPIO_BIT;
    sddev_control(ICU_DEV_NAME, CMD_ICU_INT_ENABLE, &param);

    gpio_int_enable(2, 2, gpio_test_isr);
    gpio_output(3, 1);					// delta time = 3.1ms, delta time = 780us
#endif
}

void gpio_exit(void)
{
    sddev_unregister_dev(GPIO_DEV_NAME);
}

UINT32 gpio_ctrl(UINT32 cmd, void *param)
{
    UINT32 ret;
    ret = GPIO_SUCCESS;

    switch(cmd)
    {
    case CMD_GPIO_CFG:
    {
        UINT32 id;
        UINT32 mode;

        id = GPIO_CFG_PARAM_DEMUX_ID(*(UINT32 *)param);
        mode = GPIO_CFG_PARAM_DEMUX_MODE(*(UINT32 *)param);

        gpio_config(id, mode);

        break;
    }

    case CMD_GPIO_OUTPUT_REVERSE:
        ASSERT(param);

        gpio_output_reverse(*(UINT32 *)param);
        break;

    case CMD_GPIO_OUTPUT:
    {
        UINT32 id;
        UINT32 val;

        id = GPIO_OUTPUT_DEMUX_ID(*(UINT32 *)param);
        val = GPIO_OUTPUT_DEMUX_VAL(*(UINT32 *)param);

        gpio_output(id, val);
        break;
    }

    case CMD_GPIO_INPUT:
    {
        UINT32 id;
        UINT32 val;

        ASSERT(param);

        id = *(UINT32 *)param;
        val = gpio_input(id);

        ret = val;
        break;
    }

    case CMD_GPIO_ENABLE_SECOND:
    {
        UINT32 second_mode;

        ASSERT(param);

        second_mode = *(UINT32 *)param;
        gpio_enable_second_function(second_mode);
        break;
    }
    
#if (SOC_BK7231 == CFG_SOC_NAME)
    case CMD_GPIO_CLR_DPLL_UNLOOK_INT_BIT:
        REG_WRITE(REG_GPIO_EXTRAL_INT_CFG, DPLL_UNLOCK_INT);
        break;
#else
    case CMD_GPIO_CLR_DPLL_UNLOOK_INT_BIT:
    {
        UINT32 reg = REG_READ(REG_GPIO_DPLL_UNLOCK);
        reg &= ~GPIO_EXTRAL_INT_MASK;
        reg |= DPLL_UNLOCK_INT;
        REG_WRITE(REG_GPIO_DPLL_UNLOCK, reg);
        break;
    }
        
    case CMD_GPIO_EN_DPLL_UNLOOK_INT:
    {
        UINT32 reg = REG_READ(REG_GPIO_DPLL_UNLOCK);
        ASSERT(param);
        UINT32 enable = *(UINT32 *)param;
        if(enable) {
            reg &= ~GPIO_EXTRAL_INT_MASK;
            reg |= DPLL_UNLOCK_INT_EN;
            REG_WRITE(REG_GPIO_DPLL_UNLOCK, reg);
        } else {
            reg &= ~GPIO_EXTRAL_INT_MASK;
            reg &= ~DPLL_UNLOCK_INT_EN;
            REG_WRITE(REG_GPIO_DPLL_UNLOCK, reg);
        }
        break;
    }
#if (SOC_BK7221U == CFG_SOC_NAME)
    case CMD_GPIO_EN_USB_PLUG_IN_INT:
    {
        INT32 reg = REG_READ(REG_GPIO_EXTRAL_INT_CFG);
        ASSERT(param);
        UINT32 enable = *(UINT32 *)param;
        if(enable) {
            reg &= ~GPIO_EXTRAL_INT_MASK;
            reg |= USB_PLUG_IN_INT_EN;
            REG_WRITE(REG_GPIO_EXTRAL_INT_CFG, reg);
        } else {
            reg &= ~GPIO_EXTRAL_INT_MASK;
            reg &= ~USB_PLUG_IN_INT_EN;
            REG_WRITE(REG_GPIO_EXTRAL_INT_CFG, reg);
        }
        break;
    }
    
    case CMD_GPIO_EN_USB_PLUG_OUT_INT:
    {
        INT32 reg = REG_READ(REG_GPIO_EXTRAL_INT_CFG);
        ASSERT(param);
        UINT32 enable = *(UINT32 *)param;
        if(enable) {
            reg &= ~GPIO_EXTRAL_INT_MASK;
            reg |= USB_PLUG_OUT_INT_EN;
            REG_WRITE(REG_GPIO_EXTRAL_INT_CFG, reg);
        } else {
            reg &= ~GPIO_EXTRAL_INT_MASK;
            reg &= ~USB_PLUG_OUT_INT_EN;
            REG_WRITE(REG_GPIO_EXTRAL_INT_CFG, reg);
        }
        break;
    }

#endif // (SOC_BK7221U == CFG_SOC_NAME)
#endif // (SOC_BK7231 == CFG_SOC_NAME)

    case CMD_GPIO_INT_ENABLE:
    {
        GPIO_INT_ST *ptr = param;
        gpio_int_enable(ptr->id, ptr->mode, ptr->phandler);
        break;
    }
    case CMD_GPIO_INT_DISABLE:
    {
        UINT32 id ;
        id = *(UINT32 *)param;
        gpio_int_disable(id);
        break;
    }
    case CMD_GPIO_CFG_BACKUP:
    {
        UINT32 id = *(UINT32 *)param;
        gpio_cfg_saved[id] = REG_READ(REG_GPIO_X_CONGFIG_ADDR(id));
        break;
    }
    case CMD_GPIO_CFG_RESTORE:
    {
        UINT32 id = *(UINT32 *)param;
        REG_WRITE(REG_GPIO_X_CONGFIG_ADDR(id), gpio_cfg_saved[id]);
        break;
    }
    default:
        break;
    }

    return ret;
}

void gpio_out(UINT32 id, UINT32 val)
 {
//	return;

     GLOBAL_INT_DECLARATION();
     GLOBAL_INT_DISABLE();
     id = id << 2;
     *(volatile unsigned int *)(GPIO_BASE_ADDR + id) = (val<<1);
     GLOBAL_INT_RESTORE();
 }
 void gpio_output_pulse(UINT32 id)
 {        
//	return;

     GLOBAL_INT_DECLARATION();
     GLOBAL_INT_DISABLE();
     id = id << 2;
     *(volatile unsigned int *)(GPIO_BASE_ADDR + id) = (1<<1);
     *(volatile unsigned int *)(GPIO_BASE_ADDR + id) = 0;
     GLOBAL_INT_RESTORE();
}

// EOF
