/**
 * @file ty_app_lig_evt_paint.h
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-04-03
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __TY_APP_LIG_EVT_PAINT_H__
#define __TY_APP_LIG_EVT_PAINT_H__

#include "tuya_cloud_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*********************** macro define ***********************
***********************************************************/


/***********************************************************
********************** typedef define **********************
***********************************************************/


/***********************************************************
******************* function declaration *******************
***********************************************************/
/**
 * @brief  进入调光调色模式前期处理
 *
 *
 * @return none
 */
VOID_T ty_app_lig_enter_paint_mode_prepare(VOID_T);

#ifdef __cplusplus
}
#endif

#endif /* __TY_APP_LIG_EVT_PAINT_H__ */
