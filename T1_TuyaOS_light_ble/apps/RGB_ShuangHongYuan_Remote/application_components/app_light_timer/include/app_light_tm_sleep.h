/**
 * @file app_alarm_clock_sleep.h
 * @brief app_alarm_clock_sleep module is used to
 * @version 0.1
 * @date 2022-09-27
 */

#ifndef __APP_ALARM_CLOCK_SLEEP_H__
#define __APP_ALARM_CLOCK_SLEEP_H__

#include "tuya_cloud_types.h"
#include "tfm_basic_timer.h"
#include "tbl_light_storage.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
************************macro define************************
***********************************************************/
#ifndef LIG_KEY_TM_SLEEP
#define LIG_KEY_TM_SLEEP              "tm_sleep"//入睡存储
#endif

#define LIG_TM_SLEEP_POINT_NUM_MAX               4u

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef UCHAR_T LIG_TM_SLEEP_STATE_E;
#define LIG_TM_SLEEP_STATE_IDEL                  0
#define LIG_TM_SLEEP_STATE_START                 1
#define LIG_TM_SLEEP_STATE_RUNNING               2
#define LIG_TM_SLEEP_STATE_END                   3

typedef struct{
    BASIC_TM_CFG_BIT_T       cfg_bit;
    UCHAR_T                  week;           // 00-单次 / 01-周日 / 02-周一 / 04-周二 / 08-周三 / 10-周四 / 20-周五 / 40-周六
    USHORT_T                 start_time;     // 开始时间  minutes   
    UCHAR_T                  gradual_time;   // 渐变时长  minutes
    LIGHT_PAINT_T            paint;
}LIG_TM_SLEEP_POINT_CFG_T;

typedef struct{
    UCHAR_T                   point_cnt;
    LIG_TM_SLEEP_POINT_CFG_T  point_arr[LIG_TM_SLEEP_POINT_NUM_MAX];
}LIG_TM_SLEEP_CFG_T;

typedef struct {
    BOOL_T                    switch_state;
    LIGHT_PAINT_T             paint;
}TM_SLEEP_INFORM_T;

typedef BOOL_T (*TM_SLEEP_INFORM_CB)(IN TM_SLEEP_INFORM_T *p_info, LIG_TM_SLEEP_STATE_E tm_state);
/***********************************************************
********************function declaration********************
***********************************************************/
/**
 * @brief       入睡功能初始化
 *
 * @param[in]   cb  入睡功能回调函数
 *
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_sleep_init(TM_SLEEP_INFORM_CB cb);

/**
 * @brief       设置入睡
 *
 * @param[in]   p_cfg  入睡功能配置参数
 *
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_sleep_timer(LIG_TM_SLEEP_CFG_T *p_cfg);

/**
 * @brief    停止正在定时的入睡定时 单次定时则永远停止，循环定时等待下一个周期
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T app_light_stop_timing_sleep_timer(VOID_T);

/**
 * @brief       同步入睡定时数据
 *
 * @param[in]   none
 *
 * @return none
 */
VOID_T app_light_tm_sleep_syn(VOID);

/**
 * @brief       清除入睡定时数据
 *
 * @param[in]   none
 *
 * @return  none
 */
VOID app_light_tm_sleep_reset_data(VOID);

/**
 * @brief        入睡数据解析
 *
 * @param[in] : p_dp            data point DP 数据
 * @param[in] : dp_len          DP 数据长度
 * @param[out] : p_cycle_cfg    入睡定时的配置参数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_sleep_dp_analysis(IN UCHAR_T *p_dp_buf, IN UINT_T dp_len, OUT LIG_TM_SLEEP_CFG_T **p_sleep_cfg);

/**
 * @brief        入睡数据反解析为dp数据
 *
 * @param[in] : p_cfg            入睡定时的配置参数
 * @param[out] : p_dp            data point DP 数据
 * @param[out] : p_dp_len        DP 数据长度
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_sleep_dp_compose(IN LIG_TM_SLEEP_CFG_T *p_cfg, OUT UCHAR_T **p_dp, OUT UINT_T *p_dp_len);

/**
 * @brief       获取系统睡眠定时器当前运行状态
 *
 * @param[in]   none
 *
 * @return  BOOL_T - 布尔类型，表示睡眠定时器运行状态
 *                     TRUE: 睡眠定时器正在运行
 *                     FALSE: 睡眠定时器未运行
 */
BOOL_T app_light_tm_sleep_is_timing(VOID);

#ifdef __cplusplus
}
#endif

#endif /* __APP_ALARM_CLOCK_SLEEP_H__ */
