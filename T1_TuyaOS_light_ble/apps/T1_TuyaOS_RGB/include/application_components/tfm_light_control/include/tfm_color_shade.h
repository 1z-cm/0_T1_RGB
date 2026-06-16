/**
* @file tfm_color_shade.h
* @author www.tuya.com
* @brief tfm_color_shade module is used to process light color shade
* @version 0.1
* @date 2022-03-23
*
* @copyright Copyright (c) tuya.inc 2022
*
*/
 
#ifndef __TFM_COLOR_SHADE_H__
#define __TFM_COLOR_SHADE_H__
 
#ifdef __cplusplus
extern "C" {
#endif
 
#include "tkl_timer.h"
#include "tdu_light_types.h"
/***********************************************************
*************************micro define***********************
***********************************************************/  
#define TFM_LIGHT_TIMER_PERIOD_MS                 (4u) 
#define TFM_LIGHT_TIMER_PERIOD_US                 (TFM_LIGHT_TIMER_PERIOD_MS*1000u) 
 
/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef UCHAR_T TFM_SHADE_TIME_TP_E;
#define TFM_MAXINUM_SHADE_TIME                     0 // 从 0 - 最大量程的渐变时间
#define TFM_TARGET_SHADE_TIME                      1 // 从源颜色 - 目标颜色渐变的时间
#define TFM_TARGET_SHADE_TP_MAX                    TFM_TARGET_SHADE_TIME  

typedef PVOID_T TFM_SHADE_HANDEL_T; 
typedef VOID_T (*COLOR_SHADE_STEP_CB)(TFM_SHADE_HANDEL_T handle,LIGHT_RGBCW_T *src_arr, LIGHT_RGBCW_T *curr_arr, \
                                      LIGHT_RGBCW_T *target_arr, UCHAR_T arr_num, UCHAR_T shade_color, VOID_T*arg);

/***********************************************************
***********************variable define**********************
***********************************************************/
 
 
/***********************************************************
***********************function define**********************
***********************************************************/
/**
* @brief        色彩渐变服务框架初始化
*
* @param[in]    timer_id           硬件定时器ID
* @param[in]    tm_period_us       定时周期
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET tfm_color_shade_service_init(TUYA_TIMER_NUM_E timer_id, UINT_T tm_period_us);

/**
* @brief         创建色彩渐变任务
*
* @param[in]     color_fifo_size          色彩同时渐变的最大数量
* @param[in]     step_cb                  色彩渐变步进通知
* @param[in]     arg                      通知时自定义参数
* @param[in]     maximum                  最大量程
* @param[out]    handle                   任务句柄
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET tfm_color_shade_task_create(UCHAR_T color_fifo_size, COLOR_SHADE_STEP_CB step_cb, VOID_T *arg,  UCHAR_T shade_color,\
                                        UINT_T maximum, TFM_SHADE_HANDEL_T *handle);

/**
 * @brief          启动色彩渐变任务
 *
 * @param[in]      handle                   任务句柄
 * @param[in]      src_arr                  源色数组
 * @param[in]      target_arr               目标色数组
 * @param[in]      arr_num                  数组数量
 * @param[in]      shade_time_ms            渐变时间 
 *                                          默认是指颜色从 0 - 最大量程的渐变时间。
 *                                          如果想要设置从源颜色 - 目标颜色渐变的时间，
 *                                          可在启动任务前调用 tfm_color_shade_set_shade_time_type 接口设置时间类型。
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tfm_color_shade_task_start(TFM_SHADE_HANDEL_T handle, LIGHT_RGBCW_T *src_arr, LIGHT_RGBCW_T *target_arr,
                                        UCHAR_T arr_num, USHORT_T shade_time_ms);

/**
* @brief          停止任务
*
* @param[in]      handle                 任务句柄
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET tfm_color_shade_task_stop(TFM_SHADE_HANDEL_T handle);

/**
* @brief          释放任务
*
* @param[in]      handle                 任务句柄
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET tfm_color_shade_task_release(TFM_SHADE_HANDEL_T handle);
 
/**
* @brief          任务是否正在运行  
*
* @param[in]      handle                 任务句柄
*
* @return        TRUE     正在运行
                 FALSE    不在运行
*/
BOOL_T tfm_is_color_shade_task_running(TFM_SHADE_HANDEL_T handle);

/**
* @brief          设置改变颜色的单位周期时间
*
* @param[in]      handle                 任务句柄
* @param[in]      time_us                时间 （硬件定时器周期的整数倍） 
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET tfm_color_shade_set_change_time(TFM_SHADE_HANDEL_T handle, UINT_T time_us);

/**
 * @brief          设置渐变时间的类型
 *
 * @param[in]      handle                 任务句柄
 * @param[in]      shade_time_tp          具体定义参考 TFM_SHADE_TIME_TP_E 定义
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tfm_color_shade_set_shade_time_type(TFM_SHADE_HANDEL_T handle, TFM_SHADE_TIME_TP_E shade_time_tp);

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /*__TFM_COLOR_SHADE_H__*/