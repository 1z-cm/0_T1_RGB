/**
 * @file app_dimmer_private.h
 * @author www.tuya.com
 * @brief app_dimmer_private module is used to 涂抹功能私有头文件
 * @version 0.1
 * @date 2022-07-08
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#ifndef __APP_DIMMER_PRIVATE_H__
#define __APP_DIMMER_PRIVATE_H__

#include "app_dimmer_paint.h"
#include "app_dimmer_paint_method.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/

/***********************************************************
********************function declaration********************
***********************************************************/
/**
 * @brief         退出调光调色
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_dimmer_exit_paint_method(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __APP_PIXELS_SMEAR_PRIVATE_H__ */
