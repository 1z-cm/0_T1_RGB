/**
 * @file app_dimmer_local_music.h
 * @version 0.1
 * @date 2022-09-28
 */

#ifndef __LIGHT_DIMMER_REAL_MUSIC_H__
#define __LIGHT_DIMMER_REAL_MUSIC_H__

#include "app_dimmer_music.h"

#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
#include "tuya_cloud_types.h"
#include "tdu_light_types.h"

#ifdef __cplusplus
extern "C" {
#endif
/***********************************************************
*************************micro define***********************
***********************************************************/
#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)  
#ifndef LIG_KEY_DIMMER_LOCAL_MUSIC
#define LIG_KEY_DIMMER_LOCAL_MUSIC  "local_music"
#endif
#endif
/***********************************************************
***********************typedef define***********************
***********************************************************/

typedef UCHAR_T DIMMER_LOCAL_MUSIC_SENSITIVE_CMD_E;
#define PIXELS_LOCAL_MUSIC_SENSITIVE_ADD    0
#define PIXELS_LOCAL_MUSIC_SENSITIVE_SUB    1

typedef struct {
    UCHAR_T sensi_step;
} LOCAL_MUSIC_METHOD_CTRL_T;

/***********************************************************
***********************variable define**********************
***********************************************************/

/***********************************************************
***********************function define**********************
***********************************************************/
/**
 * @brief 全彩本地音乐初始化
 *
 * @param none
 *
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_local_music_init(VOID);

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
/**
 * @brief    recover memory data
 * 
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_local_music_recover_memory_data(VOID_T);
#endif

/**
 * @brief   进入本地音乐
 *
 * @param[in]   p_ctrl  本地音乐控制参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_local_music(DIMMER_LOCAL_MUSIC_CTRL_T *p_ctrl);

/**
 * @brief   退出本地音乐
 *
 * @param[in]   none      
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_exit_local_music(VOID_T);

/**
 * @brief   暂停本地音乐
 *
 * @param[in]   none      
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_pause_local_music(VOID_T);

/**
 * @brief   本地音乐上报同步
 *
 * @param[in]   none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_local_music_syn(VOID);

/**
 * @brief 清除本地音乐数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_local_music_reset_data(VOID_T);

/**
 * @brief 恢复本地音乐默认数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_local_music_recover_default_data(VOID_T);

/**
 * @brief          记录麦克风电压日志（外部调用接口）
 * 
 * @param[in]   none
 * 
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_log_mic_voltage(VOID_T);

#endif

#ifdef __cplusplus
}

#endif /* __cplusplus */
#endif /*__LIGHT_DIMMER_REAL_MUSIC_H__*/