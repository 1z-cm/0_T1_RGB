// Copyright 2022-2023 Beken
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
#include "timer_delay.h"
#include "bk_timer_pub.h"
#include "bk_timer.h"

#include "drv_model_pub.h"
#include "intc_pub.h"
#include "icu_pub.h"

#define SOC_TIMER0_REG_BASE    (0x00802A00)

#define REG_SET(r, l, h, v) do { \
	uint32_t reg_v = *(volatile uint32_t*)(r);\
	reg_v &= ~((( 1 << ((h) + 1)) - 1) & (~( (1 << (l)) - 1)));\
	reg_v |= ((v) << (l));\
	*(volatile uint32_t*)(r) = reg_v;\
} while(0)

#define TIMER_REG_SET(reg_id, l, h, v)    REG_SET((SOC_TIMER0_REG_BASE + ((reg_id) << 2)), (l), (h), (v))
#define TIMER_PERIOD                      (0xFFFFFFFF)

uint32_t time_us_id = 0;

static inline uint32_t timer_get_timer_cnt(void)
{
    uint32_t cnt = 0;
    GLOBAL_INT_DECLARATION();
    GLOBAL_INT_DISABLE();
    TIMER_REG_SET(4, 2, 3, time_us_id);
    TIMER_REG_SET(4, 0, 0, 1);
    while (REG_READ((SOC_TIMER0_REG_BASE + (4 << 2))) & BIT(0));

    cnt = REG_READ(SOC_TIMER0_REG_BASE + (5 << 2));
    GLOBAL_INT_RESTORE();
    return cnt;
}

static inline uint32_t timer_diff(uint32_t begin, uint32_t end)
{
    if (end > begin)
    {
        return end - begin;
    }
    else
    {
        return (TIMER_PERIOD - begin + end);
    }
}

int timer_us_init(uint32_t id)
{
    if(id >= BKTIMER3)
    {
        return -1;
    }
    uint32_t value = (PWD_TIMER_26M_CLK_BIT);
    icu_ctrl(CMD_CLK_PWR_UP, (void *)&value);


    REG_WRITE((SOC_TIMER0_REG_BASE + (id << 2)), TIMER_PERIOD);
    value = REG_READ(SOC_TIMER0_REG_BASE + (3 << 2));
    value |= BIT(id);
    REG_WRITE((SOC_TIMER0_REG_BASE + (3 << 2)), value);

    time_us_id = id;
    return 0;
}

void timer_delay_us(uint32_t us)
{
    uint32_t delay_cycle = us; //26 * us / 1000;

    uint32_t begin = timer_get_timer_cnt();
    uint32_t end;
    uint32_t diff;

    do
    {
        end = timer_get_timer_cnt();
        diff = timer_diff(begin, end);
    }
    while (diff < delay_cycle);
}
