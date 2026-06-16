/**
 * @file app_alarm_clock_wake.h
 * @brief app_alarm_clock_wake module is used to
 * @version 0.1
 * @date 2022-09-27
 */

#ifndef __APP_ALARM_CLOCK_WAKE_H__
#define __APP_ALARM_CLOCK_WAKE_H__

#include "tuya_cloud_types.h"
#include "tfm_basic_timer.h"
#include "tbl_light_storage.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
************************macro define************************
***********************************************************/
#ifndef LIG_KEY_TM_WAKE
#define LIG_KEY_TM_WAKE              "tm_wake"//唤醒存储
#endif

#define LIG_TM_WAKE_POINT_NUM_MAX               4u

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef UCHAR_T LIG_TM_WAKE_STATE_E;
#define LIG_TM_WAKE_STATE_IDEL                 0
#define LIG_TM_WAKE_STATE_START                1
#define LIG_TM_WAKE_STATE_GRADUAL              2 //逐渐变化
#define LIG_TM_WAKE_STATE_KEEP                 3 //保持
#define LIG_TM_WAKE_STATE_RECOVER              4 //恢复关灯状态

typedef struct{
    BASIC_TM_CFG_BIT_T        cfg_bit;
    UCHAR_T                   week;           // 00-单次 / 01-周日 / 02-周一 / 04-周二 / 08-周三 / 10-周四 / 20-周五 / 40-周六
    USHORT_T                  start_time;     // 开始时间  minutes   
    UCHAR_T                   gradual_time;   // 渐变时长
    UCHAR_T                   keep_time;      // 渐变完成后保持开灯时长 0：表示一直开灯
    LIGHT_PAINT_T             paint;
}LIG_TM_WAKE_POINT_CFG_T;

typedef struct{
    UCHAR_T                   point_cnt;
    LIG_TM_WAKE_POINT_CFG_T   point_arr[LIG_TM_WAKE_POINT_NUM_MAX];
}LIG_TM_WAKE_CFG_T;

typedef struct {
    BOOL_T                    switch_state;
    LIGHT_PAINT_T             paint;
}TM_WAKE_INFORM_T;

typedef BOOL_T (*TM_WAKE_INFORM_CB)(IN TM_WAKE_INFORM_T *p_info, LIG_TM_WAKE_STATE_E tm_state);
/***********************************************************
********************function declaration********************
***********************************************************/
/**
 * @brief       唤醒功能初始化
 *
 * @param[in]   cb  唤醒功能回调函数
 *
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_wake_init(TM_WAKE_INFORM_CB cb);

/**
 * @brief       设置唤醒
 *
 * @param[in]   p_cfg  唤醒功能配置参数
 *
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_wake_timer(LIG_TM_WAKE_CFG_T *p_cfg);

/**
 * @brief    停止正在定时的入睡定时 单次定时则永远停止，循环定时等待下一个周期
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_stop_timing_wake_timer(VOID_T);

/**
 * @brief       同步唤醒定时数据
 *
 * @param[in]   none
 *
 * @return none
 */
VOID_T app_light_tm_wake_syn(VOID);

/**
 * @brief       清除唤醒定时数据
 *
 * @param[in]   none
 *
 * @return none
 */
VOID_T app_light_tm_wake_reset_data(VOID_T);

/**
 * @brief        唤醒数据解析
 *
 * @param[in] : p_dp            data point DP 数据
 * @param[in] : dp_len          DP 数据长度
 * @param[out] : p_cycle_cfg    入睡定时的配置参数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_wake_dp_analysis(IN UCHAR_T *p_dp, IN UINT_T dp_len, OUT LIG_TM_WAKE_CFG_T **p_wake_cfg);

/**
 * @brief        唤醒数据反解析为dp数据
 *
 * @param[in] : p_cycle_cfg      入睡定时的配置参数
 * @param[out] : p_dp            data point DP 数据
 * @param[out] : p_dp_len        DP 数据长度
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_wake_dp_compose(IN LIG_TM_WAKE_CFG_T *p_cfg, UCHAR_T **p_dp, UINT_T *p_dp_len);

/**
 * @brief       检查唤醒定时器是否处于运行状态
 *
 * @param[in]   BOOL_T 返回唤醒定时器当前运行状态
 *     - TRUE: 唤醒定时器正在运行
 *     - FALSE: 唤醒定时器未运行
 *
 * @return none
 */
BOOL_T app_light_tm_wake_is_timing(VOID_T);

#ifdef __cplusplus
}
#endif

#endif /* __APP_ALARM_CLOCK_WAKE_H__ */
