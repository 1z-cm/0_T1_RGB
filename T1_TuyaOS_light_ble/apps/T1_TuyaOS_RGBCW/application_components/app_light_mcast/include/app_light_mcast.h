/**
 * @file app_light_mcast.h
 * @author www.tuya.com
 * @brief hello module is used to 
 * @version 0.1
 * @date 2022-05-31
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#ifndef __APP_LIGHT_MCAST_H__
#define __APP_LIGHT_MCAST_H__

#include "tdu_light_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
************************macro define************************
***********************************************************/
#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
#define MCAST_SLAVE_SEGM_NUM 20 //最大分段
#endif

/***********************************************************
***********************typedef define***********************
***********************************************************/
#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
typedef struct {
    COLOR_HSV_T color_hsv; //全彩颜色
} APP_LIG_MCAST_CTRL_T;
#endif

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
typedef struct {
    LIGHT_RGBCW_T color_rgbcw[MCAST_SLAVE_SEGM_NUM]; //幻彩颜色
    UCHAR_T segment_num;
} APP_LIG_MCAST_CTRL_T;
#endif

typedef VOID_T (*APP_LIG_MCAST_FUN_CB)(APP_LIG_MCAST_CTRL_T* ctrl_data);

/***********************************************************
********************function declaration********************
***********************************************************/
/**
 * @brief light mcast slave init
 *
 * @param[NULL]
 * @return NULL
 */
OPERATE_RET app_light_mcast_slave_init(APP_LIG_MCAST_FUN_CB cb);

#ifdef __cplusplus
}
#endif

#endif /* __APP_LIGHT_MCAST_H__ */
