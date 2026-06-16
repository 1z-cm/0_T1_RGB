/**
 * @file app_light_buzzer.h
 * @author www.tuya.com
 * @brief app_light_buzzer module is used to control device buzzer 
 * @version 0.1
 * @date 2025-03-28
 *
 * @copyright Copyright (c) tuya.inc 2025
 *
 */

#ifndef __APP_LIGHT_BUZZER_H__
#define __APP_LIGHT_BUZZER_H__

#include "tuya_cloud_types.h"
#include "tuya_app_config.h"

#ifdef __cplusplus
extern "C" {
#endif

#if defined(ENABLE_LIGHT_BUZZER) && (ENABLE_LIGHT_BUZZER)

/***********************************************************
************************macro define************************
***********************************************************/
typedef UCHAR_T VOICE_TYPE_E;
#define   VOICE_TYPE_SHORT    0  //短滴
#define   VOICE_TYPE_LONG     1  //长滴

/***********************************************************
***********************typedef define***********************
***********************************************************/


/***********************************************************
********************function declaration********************
***********************************************************/
/**
 * @brief      蜂鸣器功能配置
 *
 * @param[in]  enable       是否使能蜂鸣器
 * @param[in]  pin          蜂鸣器引脚
 * @param[in]  pwm_freq     pwm频率
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_buzzer_cfg(BOOL_T enable, UCHAR_T pin, INT_T pwm_freq);


/**
 * @brief      蜂鸣器初始化
 * 
 * @param[in]  none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_buzzer_init(VOID_T);


/**
 * @brief       设置蜂鸣器短滴声音
 *
 * @param[in]   ms  声音持续时间与间隔时间
 * @param[in]   cnt 声音发出次数
 * 
 * @return
 */
VOID_T app_light_set_buzzer_short(TIME_MS ms, UCHAR_T cnt);


/**
 * @brief       设置蜂鸣器长滴声音
 *
 * @param[in]   ms  声音持续时间
 * 
 * @return
 */
VOID_T app_light_set_buzzer_long(TIME_MS ms);


/**
 * @brief  获取蜂鸣器是否使能
 *
 * @param   none
 *
 * @return  TRUE:enable  FALSE:disable
 */
BOOL_T app_light_get_buzzer_enable(VOID_T);


#endif


#ifdef __cplusplus
}
#endif

#endif /* __APP_LIGHT_BUZZER_H__ */
