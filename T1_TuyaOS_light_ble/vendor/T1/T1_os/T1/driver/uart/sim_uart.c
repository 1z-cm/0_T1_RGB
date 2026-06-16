// Copyright 2015-2024 Beken
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "include.h"
#include "arm_arch.h"
#include "uart_pub.h"
#include "uart.h"
#include "drv_model_pub.h"
#include "sys_ctrl_pub.h"
#include "mem_pub.h"
#include "icu_pub.h"
#include "gpio_pub.h"
#include "BkDriverGpio.h"
#include <stdio.h>
#include "mem_pub.h"
#include "intc_pub.h"
#include "timer_delay.h"
#include "sim_uart.h"
#include "gpio.h"
#include "fifo.h"
#include "BkDriverTimer.h"

#include "bk_timer_pub.h"

#if CFG_USE_SIM_UART

#define SIM_UART_EN_RX      0
#define SIM_UART_EN_TX      1

#define SIM_UART_RX_PIN     (GPIO6)
#define SIM_UART_TX_PIN     (GPIO23)
#define TIME_COMPENSATION   (1400)   // x.xxus

#if ((SIM_UART_EN_RX == 0) && (SIM_UART_EN_TX == 0))
#error("Need enable sim uart tx or rx")
#endif

typedef struct
{
    bk_uart_t uart_port;
    bk_gpio_t uart_tx_pin;
    bk_gpio_t uart_rx_pin;
    uint32_t baud_rate;
    uint32_t bit_hold_us;
    uint32_t init_flag;
} sim_uart_config_t;

#define GPIO_UP(id) *(volatile uint32_t*) (GPIO_BASE_ADDR + ((id) << 2)) = 2
#define GPIO_DOWN(id) *(volatile uint32_t*) (GPIO_BASE_ADDR + ((id) << 2)) = 0
#define GPIO_INPUT_PULL_UP(id) *(volatile uint32_t*) (GPIO_BASE_ADDR + ((id) << 2)) = 0x3c
#define GPIO_GET_INPUT_VALUE(id) (*(volatile uint32_t*) (GPIO_BASE_ADDR + ((id) << 2)) & GCFG_INPUT_BIT)

#define UART_TIMER_ID                  BKTIMER1
#define UART_TX_TIMER_ID               BKTIMER1
static sim_uart_config_t s_sim_uart_cfg = {0};

uint8_t sim_uart_rx_pin = SIM_UART_RX_PIN;
uint8_t sim_uart_tx_pin = SIM_UART_TX_PIN;

#if SIM_UART_EN_RX
struct uart_callback_des sim_uart_receive_callback = {{NULL}, {NULL}};

static KFIFO_PTR s_sim_uart_rx_kfifo = {NULL};
beken_thread_t s_sim_uart_rx_thread = NULL;
beken_semaphore_t s_sim_uart_rx_sema = NULL;

static void rx_timerout_callback(u8 param)
{
    bk_timer_stop(UART_TIMER_ID);

    if (sim_uart_receive_callback.callback != 0)
    {
        void *param = sim_uart_receive_callback.param;
        sim_uart_receive_callback.callback(s_sim_uart_cfg.uart_port, param);
    }
}

static void gpio_falling_edge_callback(void *arg)
{
    uint32_t gpio_index = (uint32_t)arg;
    if (gpio_index != s_sim_uart_cfg.uart_rx_pin)
    {
        return;
    }

    if(GPIO_GET_INPUT_VALUE(s_sim_uart_cfg.uart_rx_pin) == 1)
    {
        // if input high,  it may missed start bit, so discard this byte
        return;
    }

    // pepare to sample at 1.5 bit-time for mid-bit sampling
    //timer_delay_us(s_sim_uart_cfg.bit_hold_us / 2);
    BkGpioDisableIRQ(s_sim_uart_cfg.uart_rx_pin);

    if(s_sim_uart_rx_sema)
        rtos_set_semaphore(&s_sim_uart_rx_sema);
}

static uint8_t bk_sim_uart_rx(void)
{
    uint8_t rx_byte = 0;
    for(int i=0; i<8; i++)
    {
        timer_delay_us(s_sim_uart_cfg.bit_hold_us);
        if (GPIO_GET_INPUT_VALUE(s_sim_uart_cfg.uart_rx_pin) == 1)
        {
            rx_byte |= (1 << i);
        }
    }
    return rx_byte;
}

static void bk_sim_uart_rx_main( beken_thread_arg_t data )
{
    while(1)
    {
        GLOBAL_INT_DECLARATION();
        rtos_get_semaphore(&s_sim_uart_rx_sema, BEKEN_NEVER_TIMEOUT);

        GLOBAL_INT_DISABLE();

        // stop timeout
        bk_timer_stop(UART_TIMER_ID);

        // pepare to sample at 1.5 bit-time for mid-bit sampling
        //timer_delay_us(s_sim_uart_cfg.bit_hold_us / 2);

        uint8_t rx_byte = bk_sim_uart_rx();

        uint32_t unused = kfifo_unused(s_sim_uart_rx_kfifo);
        if (unused > 0)
        {
            // bk_printf("kfifo_put:%02x\r\n", s_uart_rx_byte);
            kfifo_put(s_sim_uart_rx_kfifo, (uint8_t *)&rx_byte, 1);
        }
        else
        {
            bk_printf("uart rx fifo full\r\n");
        }
        // delay stop bit
        timer_delay_us(s_sim_uart_cfg.bit_hold_us);

        BkGpioEnableIRQ(s_sim_uart_cfg.uart_rx_pin, IRQ_TRIGGER_FALLING_EDGE, gpio_falling_edge_callback, NULL);

        GLOBAL_INT_RESTORE();

        uint32_t used = kfifo_data_size(s_sim_uart_rx_kfifo);
        if(used >= RX_RB_LENGTH/2)
        {
            if (sim_uart_receive_callback.callback != 0)
            {
                void *param = sim_uart_receive_callback.param;
                sim_uart_receive_callback.callback(s_sim_uart_cfg.uart_port, param);
            }
        }
        // start timer to detect uart rx end
        bk_timer_initialize_us(UART_TIMER_ID, 20*s_sim_uart_cfg.bit_hold_us, rx_timerout_callback);
    }

    rtos_delete_thread(NULL);
}

int bk_sim_uart_get_rx_kfio_count(bk_uart_t uart)
{
    KFIFO_PTR uart_kfifo = s_sim_uart_rx_kfifo;
    return kfifo_data_size(uart_kfifo);
}

int bk_sim_uart_read(bk_uart_t uart, void *data, uint32_t size)
{
    uint32_t kfifo_data_len = 0;
    KFIFO_PTR uart_kfifo = s_sim_uart_rx_kfifo;

    if ((kfifo_data_len = kfifo_data_size(uart_kfifo)) > 0)
    {
        if (kfifo_data_len > size)
        {
            kfifo_data_len = size;
        }
        // os_printf("sim uart kfifo_data_size:%d\r\n", kfifo_data_len);
        return kfifo_get(uart_kfifo, (uint8_t *)data, kfifo_data_len);
    }
    return 0;
}
#endif // SIM_UART_EN_RX

#if SIM_UART_EN_TX
void bk_sim_uart_send_byte(bk_uart_t uart_port, uint8_t data)
{
    uint8_t i, tmp;
    uint32_t hold_us;
    bk_gpio_t tx_pin;

    if(s_sim_uart_cfg.init_flag == 0)
    {
        return;
    }

    GLOBAL_INT_DECLARATION();
    GLOBAL_INT_DISABLE();

    // volatile uint8_t *load_ptr = (uint8_t *)timer_delay_us;
    // volatile uint8_t load;
    // for(i=0; i<0x60; i++)
    // {
    //     load = load_ptr[i];
    // }
    timer_delay_us(1);
    hold_us = s_sim_uart_cfg.bit_hold_us;
    tx_pin = s_sim_uart_cfg.uart_tx_pin;

    // start bit
    GPIO_DOWN(tx_pin);
    timer_delay_us(hold_us);

    // data bits
    for (i = 0; i < 8; i++)
    {
        tmp = (data >> i) & 0x01; // LSB

        if (tmp == 0)
        {
            GPIO_DOWN(tx_pin);
            timer_delay_us(hold_us);
        }
        else
        {
            GPIO_UP(tx_pin);
            timer_delay_us(hold_us);
        }
    }

    // stop bit
    GPIO_UP(tx_pin);
    timer_delay_us(hold_us);
    GLOBAL_INT_RESTORE();
}
#else
void bk_sim_uart_send_byte(bk_uart_t uart_port, uint8_t data)
{

}
#endif

OSStatus bk_sim_uart_initialize(bk_uart_t uart, const bk_uart_config_t *config)
{
    if (((uart <= BK_UART_2) || (uart >= BK_UART_MAX)) || (config == NULL))
    {
        return kParamErr;
    }

    sim_uart_tx_pin = config->tx_pin;
    sim_uart_rx_pin = config->rx_pin;

    #if SIM_UART_EN_RX
    if(sim_uart_rx_pin >= GPIONUM)
    {
        return kParamErr;
    }
    #endif

    #if SIM_UART_EN_TX
    if(sim_uart_tx_pin >= GPIONUM)
    {
        return kParamErr;
    }
    #endif
    
    if(s_sim_uart_cfg.init_flag)
    {
        return kNoErr;
    }

    // actually bit_hold_us = 1000000 / config->baud_rate
    int hold_us_temp = ((int)(1000000 * 1000 / config->baud_rate) + 500 - (TIME_COMPENSATION));
    if(hold_us_temp <= 0)
    {
        return kParamErr;
    }

    os_memset(&s_sim_uart_cfg, 0, sizeof(sim_uart_config_t));

    s_sim_uart_cfg.uart_port = uart;
    s_sim_uart_cfg.baud_rate = config->baud_rate;
    s_sim_uart_cfg.bit_hold_us = 26 * (hold_us_temp / 1000);  // to 26M timer count
    
    //bk_printf("%d,%d- %d,%d\r\n",s_sim_uart_cfg.baud_rate, 10000000UL / config->baud_rate, hold_us_temp, s_sim_uart_cfg.bit_hold_us );
    #if SIM_UART_EN_TX
    timer_us_init(UART_TX_TIMER_ID);
    GPIO_UP(sim_uart_tx_pin);
    s_sim_uart_cfg.uart_tx_pin = sim_uart_tx_pin;
    #endif

    #if SIM_UART_EN_RX
    GPIO_INPUT_PULL_UP(sim_uart_rx_pin);
    s_sim_uart_cfg.uart_rx_pin = sim_uart_rx_pin;
    BkGpioEnableIRQ(sim_uart_rx_pin, IRQ_TRIGGER_FALLING_EDGE, gpio_falling_edge_callback, NULL);

    if((s_sim_uart_rx_thread == NULL) && (s_sim_uart_rx_sema == NULL))
    {
        if (s_sim_uart_rx_kfifo == NULL)
        {
            s_sim_uart_rx_kfifo = kfifo_alloc(RX_RB_LENGTH);
        }

        rtos_init_semaphore(&s_sim_uart_rx_sema, 5);
        rtos_create_thread(&s_sim_uart_rx_thread,
                           2,
                           "s_sim_uart_rx",
                           (beken_thread_function_t)bk_sim_uart_rx_main,
                           1024,
                           (beken_thread_arg_t)NULL);
    }
    #endif
    s_sim_uart_cfg.init_flag = 1;

    return kNoErr;
}

OSStatus bk_sim_uart_finalize(bk_uart_t uart)
{
    if(s_sim_uart_cfg.init_flag == 0)
        return kNoErr;

    s_sim_uart_cfg.init_flag = 0;

    #if SIM_UART_EN_TX
    GPIO_UP(s_sim_uart_cfg.uart_tx_pin);
    #endif

    #if SIM_UART_EN_RX
    if((s_sim_uart_rx_thread) && (s_sim_uart_rx_sema))
    {
        BkGpioDisableIRQ(s_sim_uart_cfg.uart_rx_pin);
        GPIO_INPUT_PULL_UP(s_sim_uart_cfg.uart_rx_pin);

        if (s_sim_uart_rx_kfifo)
        {
            kfifo_free(s_sim_uart_rx_kfifo);
            s_sim_uart_rx_kfifo = NULL;
        }

        rtos_delete_thread(&s_sim_uart_rx_thread);
        s_sim_uart_rx_thread = NULL;

        rtos_deinit_semaphore(&s_sim_uart_rx_sema);
        s_sim_uart_rx_sema = NULL;
    }
    #endif

    os_memset(&s_sim_uart_cfg, 0, sizeof(sim_uart_config_t));

    return kNoErr;
}

OSStatus bk_sim_log_uart_enable(void)
{
    OSStatus ret;
    bk_uart_config_t config;

    os_memset(&config, 0, sizeof(config));
    config.baud_rate = 120000;
    config.tx_pin = sim_uart_tx_pin;
    config.rx_pin = sim_uart_rx_pin;

    ret = bk_sim_uart_initialize(BK_UART_3, &config);
    if (kNoErr != ret) {
        return kGeneralErr;
    }

    return kNoErr;
}
#endif // CFG_USE_SIM_UART