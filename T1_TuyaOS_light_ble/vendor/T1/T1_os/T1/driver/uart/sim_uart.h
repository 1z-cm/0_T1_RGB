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

#ifndef _SIM_UART_H_
#define _SIM_UART_H_

#include "BkDriverUart.h"

OSStatus bk_sim_uart_initialize(bk_uart_t uart, const bk_uart_config_t *config);

OSStatus bk_sim_uart_finalize(bk_uart_t uart);

OSStatus bk_sim_uart_set_pin(bk_uart_t uart, bk_gpio_t uart_tx_pin, bk_gpio_t uart_rx_pin);

void bk_sim_uart_send_byte(bk_uart_t uart_port, uint8_t data);

int bk_sim_uart_get_rx_kfio_count(bk_uart_t uart);

int bk_sim_uart_read(bk_uart_t uart, void *data, uint32_t size);

OSStatus bk_sim_log_uart_enable(void);

#endif