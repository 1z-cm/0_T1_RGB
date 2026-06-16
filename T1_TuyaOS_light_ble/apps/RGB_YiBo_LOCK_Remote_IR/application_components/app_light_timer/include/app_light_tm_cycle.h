/**
 * @file app_light_tm_cycle.h
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-04-04
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __APP_LIGHT_TM_CYCLE_H__
#define __APP_LIGHT_TM_CYCLE_H__

#include "tuya_cloud_types.h"
#include "tdu_light_types.h"
#include "tbl_senior_timer_cycle.h"
#include "tbl_light_storage.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*********************** macro define ***********************
***********************************************************/
#ifndef LIG_KEY_TM_CYCLE
#define LIG_KEY_TM_CYCLE              "tm_cycle"//循环定时存储
#endif

#define LIG_TM_CYCLE_POINT_NUM_MAX              4u

/***********************************************************
********************** typedef define **********************
***********************************************************/
typedef UCHAR_T LIG_TM_CYCLE_STATE_E;
#define LIG_TM_CYCLE_STATE_IDEL                 0
#define LIG_TM_CYCLE_STATE_START                1
#define LIG_TM_CYCLE_STATE_RUNNING              2
#define LIG_TM_CYCLE_STATE_END                  3

typedef struct {
    TBL_TM_CYCLE_POINT_CFG_T  basic_cfg;
    LIGHT_PAINT_T             paint;
}LIG_TM_CYCLE_POINT_CFG_T;

typedef struct {
    UCHAR_T                   point_cnt;
    LIG_TM_CYCLE_POINT_CFG_T  point_arr[LIG_TM_CYCLE_POINT_NUM_MAX];
}LIG_TM_CYCLE_CFG_T;

typedef struct {
    BOOL_T                    switch_state;
    LIGHT_PAINT_T             paint;
}TM_CYCLE_INFORM_T;

typedef VOID_T (*TM_CYCLE_INFORM_CB)(IN TM_CYCLE_INFORM_T *p_infor, LIG_TM_CYCLE_STATE_E tm_state);

/***********************************************************
******************* function declaration *******************
***********************************************************/
/**
 * @brief           照明循环定时初始化
 *
 * @param[in] :  inform_cb    时间到达时的回调通知
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_cycle_init(TM_CYCLE_INFORM_CB inform_cb);

/**
 * @brief        设置循环定时
 *
 * @param[in] : p_cfg    设置参数
 *
 * @return none
 */
VOID_T app_light_set_cycle_timer(LIG_TM_CYCLE_CFG_T *p_cfg);

/**
 * @brief  当时是否处于循环定时中
 *
 * @param  none
 *
 * @return TRUE: in time FALSE: not in time
 */
BOOL_T app_light_is_cycle_timer_timing(VOID_T);

/**
 * @brief    停止正在定时的循环定时 单次定时则永远停止，循环定时等待下一个周期
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_stop_timing_cycle_timer(VOID_T);

/**
 * @brief   同步循环定时数据
 *
 * @param   none
 *
 * @return none
 */
VOID_T app_light_tm_cycle_syn(VOID_T);

/**
 * @brief   清除循环定时
 *
 * @param   none
 *
 * @return none
 */
VOID_T app_light_tm_cycle_reset_data(VOID_T);

/**
 * @brief    解析循环定时 DP 数据
 *
 * @param[in] : p_dp            data point DP 数据
 * @param[in] : dp_len          DP 数据长度
 * @param[out] : p_cycle_cfg    循环定时的配置参数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_cycle_dp_analysis(IN UCHAR_T *p_dp, IN UINT_T dp_len, OUT LIG_TM_CYCLE_CFG_T **p_cycle_cfg);

#ifdef __cplusplus
}
#endif

#endif /* __APP_LIGHT_TM_CYCLE_H__ */
