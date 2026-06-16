/**
 * @file app_light_net_indicate.h
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-02-03
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __APP_LIGHT_NET_INDICATE_H__
#define __APP_LIGHT_NET_INDICATE_H__

#include "tuya_cloud_types.h"
#include "tdu_light_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/
#if defined(ENABLE_LIGHT_NET_INDICATE) && (ENABLE_LIGHT_NET_INDICATE)
typedef UCHAR_T LIG_NET_INDICATE_E;
#define NET_INDICATE_SLOW_BLINK_MODE            0x00
#define NET_INDICATE_SLOW_BREATH_MODE           0x01
#define NET_INDICATE_FAST_BLINK_MODE            0x02
#define NET_INDICATE_FAST_BREATH_MODE           0x03
#define NET_INDICATE_BLINK_BREATH_CHANGE_MODE   0x04
#define NET_INDICATE_BLINK_BREATH_MODE_MAX      NET_INDICATE_BLINK_BREATH_CHANGE_MODE
#endif

typedef UCHAR_T LIG_INDICATE_FREQ_E;
#define INDICATE_FREQ_FAST            0x00
#define INDICATE_FREQ_SLOW            0x01
#define INDICATE_FREQ_MODE_MAX        INDICATE_FREQ_SLOW
//提醒方式
typedef UCHAR_T LIG_INDICATE_MODE_E;
#define INDICATE_MODE_BLINK           0x00
#define INDICATE_MODE_BREATH          0x01
#define NET_INDICATE_MODE_MAX         INDICATE_MODE_BREATH

typedef UCHAR_T LIG_INDICATE_STOP_SHOW_E;
#define INDICATE_STOP_SHOW_RST_COLOR  0x00
#define INDICATE_STOP_SHOW_DEF_COLOR  0x01

typedef struct {
    LIG_INDICATE_MODE_E mode;
    UINT_T              indicate_time_s;
    CHAR_T              bright;
    LIGHT_COLOR_E       color;
}INDICATE_CFG_T;

/***********************************************************
********************function declaration********************
***********************************************************/
/**
 * @brief           配网指示配置
 *
 * @param[in] : indicate_mode      配网提醒方式
 * @param[in] : indicate_time_s    指示时长
 * @param[in] : bright             指示亮度
 * @param[in] : color              指示颜色
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_net_indicate_cfg(LIG_NET_INDICATE_E indicate_mode, UINT_T indicate_time_s, \
                                        USHORT_T bright, USHORT_T temper, LIGHT_COLOR_E color, USHORT_T min_bright);

/**
 * @brief  配网指示初始化
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_net_indicate_init(VOID_T);

/**
 * @brief             开始指示
 *
 * @param[in] :    freq_mode            灯光变化频率
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_net_indicate_start(LIG_INDICATE_FREQ_E freq_mode);

/**
 * @brief               停止指示
 *
 * @param        none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_net_indicate_stop(VOID_T);

/**
 * @brief     当前是否正在指示配网状态
 *
 * @param      none
 *
 * @return  TRUE:正在运行      FALSE:不在运行状态
 */
BOOL_T app_light_net_indicate_is_running(VOID_T);

/**
 * @brief          获取灯光指示频率
 *
 * @param[in] :    none
 *
 * @return LIG_INDICATE_FREQ_E: 灯光指示频率
 */
LIG_INDICATE_FREQ_E app_light_get_net_indicate_freq(VOID_T);

#ifdef __cplusplus
}
#endif

#endif /* __APP_LIGHT_NET_INDICATE_H__ */
