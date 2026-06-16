#ifndef _BK7011_CAL_H_
#define _BK7011_CAL_H_

#if (CFG_SOC_NAME == SOC_BK7231)
#include "bk7231_cal.h"
#elif (CFG_SOC_NAME == SOC_BK7231U)
#include "bk7231U_cal.h"
#elif (CFG_SOC_NAME == SOC_BK7231N)
#include "bk7231N_cal.h"
#elif (CFG_SOC_NAME == SOC_BK7238)
#include "bk7238_cal.h"
#elif (CFG_SOC_NAME == SOC_BK7221U)
#include "bk7221U_cal.h"
#endif

typedef UINT16 heap_t;
size_t MinHeapInsert(heap_t *heap, size_t heap_size, heap_t x);
heap_t MinHeapReplace(heap_t *heap, size_t heap_size, heap_t x);

#endif // _BK7011_CAL_H_
