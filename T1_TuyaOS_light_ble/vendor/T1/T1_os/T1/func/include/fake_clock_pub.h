#ifndef _FAKE_CLOCK_PUB_H_
#define _FAKE_CLOCK_PUB_H_

#include "include.h"

//#define FCLK_PWM_ID           PWM0
#define FCLK_TIMER_ID           BKTIMER3
#define CAL_TIMER_ID           BKTIMER2
#if CFG_SUPPORT_RTT
#define FCLK_DURATION_MS      (1000 / RT_TICK_PER_SECOND)

#define FCLK_SECOND           (RT_TICK_PER_SECOND)
#else
#define FCLK_DURATION_MS      2

#define FCLK_SECOND           (1000/FCLK_DURATION_MS)
#define TICK_PER_SECOND       FCLK_SECOND
#endif

#define BK_MS_TO_TICKS(x)     ((x) / (FCLK_DURATION_MS))
#define BK_TICKS_TO_MS(x)     ((x) * (FCLK_DURATION_MS))

#define         ONE_CAL_TIME        15000
#if (0 == CFG_LOW_VOLTAGE_PS)
typedef struct
{
    UINT32 fclk_tick;
    UINT32 tmp1;
} CAL_TICK_T;
#else
typedef struct
{
    UINT64 fclk_tick;
    UINT64 time_us;
} CAL_TICK_T;
void fclk_cal_tick(void);
#endif

extern UINT64 fclk_get_tick(void);
extern UINT32 fclk_get_second(void);
extern void fclk_reset_count(void);
extern void fclk_init(void);
extern UINT32 fclk_from_sec_to_tick(UINT32 sec);
extern UINT32 fclk_cal_endvalue(UINT32 mode);

#endif // _FAKE_CLOCK_PUB_H_
// eof

