/**
* @file app_light_ffc.h
* @author www.tuya.com
* @brief app_light_ffc module is used to 
* @version 0.1
* @date 2025-5-26
*
* @copyright Copyright (c) tuya.inc 2024
*
*/
#ifndef __APP_LIGHT_FFC_H__
#define __APP_LIGHT_FFC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "tuya_cloud_types.h"
#include "ffc_app.h"

#if defined(ENABLE_LIGHT_FFC_REMOTE) && ENABLE_LIGHT_FFC_REMOTE == 1


#define WIFI_LIGHT_CONTROL_NEW FALSE   //新版遥控器打开此宏
typedef UCHAR_T FFC_REMOTE_T;
//wifi遥控器命令码
//请查看《涂鸦wifi遥控器协议文档_V1.0.4》
#define FFC_REMOTE_MODE_LIGHT                 0x01      //照明专用指令
#define FFC_REMOTE_MODE_NORMAL                0xff      //通用指令 

#define FFC_REMOTE_FAVORITES                  0x21      //喜好收藏
#define FFC_REMOTE_SCHEDULED_CLOSE            0x22      //定时关断
//#define WIFI_LIGHT_ONOFF                0x23    //白光、彩光开关
#define FFC_REMOTE_BRIGHT_STEP                0x24      //亮度步进
#define FFC_REMOTE_BRIGHT_STEPLESS            0x25      //亮度无级
#define FFC_REMOTE_TEMP_STEP                  0x26      //色温步进
#define FFC_REMOTE_TEMP_STEPLESS              0x27      //色温无级
#define FFC_REMOTE_COLOR_CHANGE               0x28      //颜色切换
#define FFC_REMOTE_H_STEP                     0x29      //H值步进
#define FFC_REMOTE_H_STEPLESS                 0x2a      //H值无级
#define FFC_REMOTE_S_STEP                     0x2b      //S值步进
#define FFC_REMOTE_S_STEPLESS                 0x2c      //S值无级
#define FFC_REMOTE_V_STEP                     0x2d      //V值步进
#define FFC_REMOTE_V_STEPLESS                 0x2e      //V值无级
#define FFC_REMOTE_HSV                        0x2f      //HSV值
#define FFC_REMOTE_SWITCH_SCENES              0x30      //场景切换
#define FFC_REMOTE_SPECIAL_MODE               0x31      //夜灯等模式eg：一体式夜灯
//wifi遥控器命令码
#define FFC_REMOTE_MESH_ONOFF                 0x01       //ffc遥控器开关
#define FFC_REMOTE_MESH_BTIGHT_INCREMENT      0x09       //亮度增减--白光 or 彩光
#define FFC_REMOTE_LOCAL_RESET                0x10       ////设备本地重置


typedef VOID_T (*APP_LIG_FFC_FUN_CB)(UCHAR_T *data, UCHAR_T len);
typedef VOID_T (*APP_LIG_FFC_STATUS_CB)(IN ffc_cb_state_t state);

/**
* @brief ffc data init
*
* @param[in] cb: callback
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h 
*/
OPERATE_RET app_light_ffc_data_init(APP_LIG_FFC_STATUS_CB status_cb, APP_LIG_FFC_FUN_CB date_cb);

/**
 * @brief   ffc使能开关命令
 * @details 该函数用于改变FFC模式开关指令，并更新内部状态。
 * 
 * @param[in] ffc_enable - FFC模式开关状态：
 *              - TRUE:  开启FFC模式
 *              - FALSE: 关闭FFC模式
 * @return VOID
 * 
 */
VOID app_ffc_enable_proc(IN BOOL_T ffc_enable);

/**
 * @brief 获取当前FFC遥控器的启用状态
 * @details 用于查询FFC遥控器是否被远程（云端/App）启用。
 * 
 * @return BOOL_T - FFC模式状态：
 *              - TRUE:  FFC模式已启用
 *              - FALSE: FFC模式未启用
 */
BOOL_T app_ffc_lig_enable_state_get(VOID);

/* ffc开关数据上报 */
VOID app_light_ffc_dpupload(VOID);


/**
* @brief ffc set enable
*
* @param[in] is_enable: TRUE: enable  FALSE: disable
*
* @return none
*/ 
VOID_T app_ffc_lig_enable_state_set(BOOL_T is_enable);

/**
 * @brief      应用端清除ffc使能状态
 *
 * @param[in]  active_status
 *
 * @return none
 */
VOID_T app_clear_ffc_enable_status(VOID_T);

#endif

#ifdef __cplusplus
}
#endif

#endif /* __APP_LIGHT_FFC_H__ */