/**
 * @file tuya_light_rhythm.h
 * @author www.tuya.com
 * @version 0.1
 * @date 2021-08-31
 *
 * @copyright Copyright (c) tuya.inc 2021
 *
 */

#ifndef __TBL_LIGHT_RHYTHM_H__
#define __TBL_LIGHT_RHYTHM_H__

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
typedef union {
    struct {
        UCHAR_T sun:         1;
        UCHAR_T mon:         1;
        UCHAR_T tue:         1;
        UCHAR_T wed:         1;
        UCHAR_T thu:         1;
        UCHAR_T fri:         1;
        UCHAR_T sat:         1;
        UCHAR_T res:         1;
    }w;

    UCHAR_T week;
}TBL_RHYTHM_W_DAY_U;

typedef struct {
    UCHAR_T               valid;
    USHORT_T              time_min; // (0~ 23*60+59)
    USHORT_T              bright;
    USHORT_T              temper;
}TBL_RHYTHM_POINT_T;

typedef struct {
    UCHAR_T                  shade_time_min;   //渐变时间 0：表示一直渐变到下一个单元 非0：表示达到单元时间后开始渐变，该值为渐变时长。
    TBL_RHYTHM_W_DAY_U       wday;
    BOOL_T                   only_once;        //单次执行标志
    UCHAR_T                  point_cnt;
}TBL_RHYTHM_CFG_T;

typedef PVOID_T TBL_RHYTHM_HANDLE;

typedef VOID_T (*TBL_RHYTHM_CB)(USHORT_T curr_bright, USHORT_T curr_temper, BOOL_T is_upload);

/***********************************************************
********************function declaration********************
***********************************************************/
/**
 * @brief          创建生物节律定时（模拟一天内的自然光）
 *
 * @param[in] :  max_point_cnt 最大时间节点个数 (将 1 天最多设为 max_point_cnt 个时刻)
 * @param[in] :  p_cb          单元定时到达时的回调函数 
 * @param[out] : handle        生物节律定时句柄 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_light_rhythm_creat(UCHAR_T max_point_cnt, TBL_RHYTHM_CB cb, OUT TBL_RHYTHM_HANDLE *handle);

/**
 * @brief           配置生物节律
 *
 * @param[in] : handle       生物节律定时句柄 
 * @param[in] : p_cfg        生物节律定时启动配置参数
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_light_rhythm_cfg(TBL_RHYTHM_HANDLE handle, TBL_RHYTHM_CFG_T *p_cfg);

/**
 * @brief           配置生物节律的定时节点
 *
 * @param[in] : handle             生物节律定时句柄 
 * @param[in] : idx                定时节点序列 (0 <= idx < max_point_cnt)  
 * @param[in] : p_point_cfg        定时配置参数
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_light_rhythm_cfg_point_time(TBL_RHYTHM_HANDLE handle, UCHAR_T idx, TBL_RHYTHM_POINT_T *p_point_cfg);

/**
 * @brief          启动生物节律定时
 *
 * @param[in] : handle       生物节律定时句柄 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_light_rhythm_start(TBL_RHYTHM_HANDLE handle);

/**
 * @brief          停止生物节律当天的定时
 *
 * @param[in] : handle       生物节律定时句柄 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_light_rhythm_stop_today_timer(TBL_RHYTHM_HANDLE handle);

/**
 * @brief          停止生物节律定时
 *
 * @param[in] : handle       生物节律定时句柄 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_light_rhythm_stop(TBL_RHYTHM_HANDLE handle);

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /*__TBL_LIGHT_RHYTHM_H__*/
