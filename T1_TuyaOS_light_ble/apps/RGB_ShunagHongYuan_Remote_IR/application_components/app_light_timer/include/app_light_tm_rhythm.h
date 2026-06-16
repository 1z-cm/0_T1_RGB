/**
 * @file app_light_tm_rhythm.h
 * @version 0.1
 * @date 2022-09-29
 */

#ifndef __APP_LIGHT_TM_RHYTHM_H__
#define __APP_LIGHT_TM_RHYTHM_H__

#include "tuya_cloud_types.h"
#include "tdu_light_types.h"
#include "tbl_light_rhythm.h"
#include "tbl_light_storage.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
************************macro define************************
***********************************************************/
#ifndef LIG_KEY_TM_RHYTHM
#define LIG_KEY_TM_RHYTHM              "tm_rhythm"//生物节律存储
#endif

#define LIG_TM_RHYTHM_POINT_NUM_MAX         8u

#define RHYTHM_BRIGHT_MIN_PERCENT           1u      //1%
#define RHYTHM_BRIGHT_MAX_PERCENT           100u    //100%
#define RHYTHM_TEMPER_MAX_PERCENT           100u    //100%
#define RHYTHM_BRIGHT_MIN_VAL               LIG_PERCENT_TO_INT(RHYTHM_BRIGHT_MIN_PERCENT, LIGHT_COLOR_RESOLUTION)
#define RHYTHM_BRIGHT_MAX_VAL               LIG_PERCENT_TO_INT(RHYTHM_BRIGHT_MAX_PERCENT, LIGHT_COLOR_RESOLUTION)
#define RHYTHM_TEMPER_MAX_VAL               LIG_PERCENT_TO_INT(RHYTHM_TEMPER_MAX_PERCENT, LIGHT_COLOR_RESOLUTION)

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef UCHAR_T LIG_TM_RHYTHM_STATE_E;
#define TM_RHYTHM_STATE_START          0x00
#define TM_RHYTHM_STATE_RUNNING        0x01

typedef struct {
    UCHAR_T                 valid;
    USHORT_T                time_min; // (0~ 23*60+59)
    LIGHT_HSVBT_T           hsvbt;
}LIG_RHYTHM_POINT_CFG_T;

typedef struct {
    BOOL_T                  enable;
    UCHAR_T                 shade_time_min;   //渐变时间 0：表示一直渐变到下一个单元 非0：表示达到单元时间后开始渐变，该值为渐变时长。
    TBL_RHYTHM_W_DAY_U      wday;
    BOOL_T                  only_once;        //单次执行标志
    UCHAR_T                 point_cnt;
    LIG_RHYTHM_POINT_CFG_T  point_arr[LIG_TM_RHYTHM_POINT_NUM_MAX];
}LIG_TM_RHYTHM_CFG_T;

typedef struct {
    BOOL_T                  switch_state;
    USHORT_T                bright;
    USHORT_T                temper;
    BOOL_T                  is_upload;        //是否上报
}TM_RHYTHM_INFORM_T;

typedef VOID_T (*TM_RHYTHM_INFORM_CB)(IN TM_RHYTHM_INFORM_T *p_info, LIG_TM_RHYTHM_STATE_E tm_state);

/***********************************************************
********************function declaration********************
***********************************************************/
/**
 * @brief           照明生物节律定时初始化
 *
 * @param[in] :  inform_cb    时间到达时的回调通知
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_rhythm_init(TM_RHYTHM_INFORM_CB inform_cb);

/**
 * @brief        设置照明生物节律定时
 *
 * @param[in] : p_cfg    设置参数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T app_light_set_rhythm_timer(LIG_TM_RHYTHM_CFG_T *p_cfg);

/**
 * @brief        第一次启动单次生物节律定时
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_light_rhythm_single_run(VOID_T);

/**
 * @brief  关闭生物节律定时
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_disable_rhythm_timer(VOID_T);

/**
 * @brief  停止今天的生物节律定时
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T app_light_stop_today_rhythm_timer(VOID_T);

/**
 * @brief   当前是否处于生物节律定时时间段内
 *
 * @param  none
 *
 * @return  TRUE:在    FALSE: 不在
 */
BOOL_T app_light_rhythm_is_in_time(VOID_T);

/**
 * @brief   同步生物节律定时
 *
 * @param   none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T app_light_tm_rhythm_syn(VOID_T);

/**
 * @brief   清除生物节律定时
 *
 * @param   none
 *
 * @return none
 */
VOID_T app_light_tm_rhythm_reset_data(VOID_T);

/**
 * @brief    解析生物节律 DP 数据
 *
 * @param[in] : p_dp        data point DP 数据
 * @param[in] : dp_len      DP 数据长度
 * @param[out] : p_cfg      生物节律定时的配置参数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_tm_rhythm_dp_analysis(IN UCHAR_T *p_dp, IN UINT_T dp_len, OUT LIG_TM_RHYTHM_CFG_T **p_rhythm_cfg);

#ifdef __cplusplus
}
#endif

#endif /* __APP_LIGHT_TM_RHYTHM_H__ */
