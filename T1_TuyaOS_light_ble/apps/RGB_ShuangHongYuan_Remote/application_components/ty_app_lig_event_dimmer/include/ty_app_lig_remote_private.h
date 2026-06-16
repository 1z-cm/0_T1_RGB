/**
 * @file ty_app_lig_remote_private.h
 * @author www.tuya.com
 * @version 0.1
 * @date 2025-06-04
 *
 * @copyright Copyright (c) tuya.inc 2025
 *
 */

#ifndef __TY_APP_LIG_REMOTE_PRIVATE_H__
#define __TY_APP_LIG_REMOTE_PRIVATE_H__

#include "tuya_cloud_types.h"
#include "ty_app_lig_module.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*********************** macro define ***********************
***********************************************************/
#define REMOTE_FAVORITE_FILE            "remote_favt"   //遥控器收藏文件名
#define REMOTE_FAVORITE_NUM             4

#define REMOTE_PERCENT_MAX_LIMIT(prct)  (prct > 100)?(100):(prct)
#define REMOTE_PERCENT_MIN_LIMIT(prct)  (prct < 1)?(1):(prct)

/***********************************************************
********************** typedef define **********************
***********************************************************/
typedef UCHAR_T REMOTE_PAINT_STYLE_E;
#define PAINT_STYLE_ADD             PAINT_STEP_DIR_ADD//step add
#define PAINT_STYLE_SUB             PAINT_STEP_DIR_SUB//step sub
#define PAINT_STYLE_FIXED_VALUE     0x02 //fix value
#define PAINT_STYLE_STOP            0x03 //stop
#define PAINT_STYLE_INVALID         0xFF //无效值

typedef UCHAR_T REMOTE_STEP_TYPE_E;
#define REMOTE_HUE_STEP_TYPE        0x00 //彩光色度步进
#define REMOTE_SAT_STEP_TYPE        0x01 //彩光饱和度步进
#define REMOTE_VAL_STEP_TYPE        0x02 //彩光亮度步进
#define REMOTE_BRIGHT_STEP_TYPE     0x03 //白光亮度步进
#define REMOTE_TEMPR_STEP_TYPE      0x04 //白光色温步进
#define REMOTE_HSV_STEP_TYPE        0x05 //彩光步进  
#define REMOTE_INVALID_STEP_TYPE    0xFF //无效步进

typedef UCHAR_T REMOTE_FAVORITE_TYPE_E;
#define REMOTE_FAVORITE_SAVE        0x00 //遥控器收藏保存
#define REMOTE_FAVORITE_CHANGE      0x01 //遥控器收藏切换
#define REMOTE_FAVORITE_DELETE      0x02 //遥控器收藏删除
#define REMOTE_FAVORITE_INVALID     0xFF //遥控器收藏无效


/***********************************************************
******************* function declaration *******************
***********************************************************/

/**
 * @brief       遥控器控制前准备
 *
 * @param[in]   new_mode: 模式
 * 
 * @return none
 */
VOID_T ty_app_remote_prepare(LIGHT_MODE_E new_mode);


/**
 * @brief         擦除uf数据
 *
 * @param[in]     key          存储索引
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_remote_favorite_erase_data(CHAR_T *key);

/**
 * @brief         遥控器提示
 *
 * @param[in] :   cnt 提示次数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_indicate(UCHAR_T cnt);


/**
 * @brief       遥控器暂停/继续场景
 *
 * @param[in]   none
 * 
 * @return none
 */
VOID_T ty_app_remote_pause_continue_scene(VOID_T);

/**
 * @brief       遥控器暂停/继续场景标志释放
 *
 * @param[in]   none
 * 
 * @return none
 */
VOID ty_app_remote_pause_continue_scene_flag_release(VOID);

/**
 * @brief       遥控器锁定
 *
 * @param[in]   none
 * 
 * @return none
 */
VOID_T ty_app_remote_set_lock(VOID_T);

/**
 * @brief       遥控器解锁
 *
 * @param[in]   none
 * 
 * @return none
 */
VOID_T ty_app_remote_set_unlock(VOID_T);

/**
 * @brief       遥控器锁定/解锁
 *
 * @param[in]   none
 * 
 * @return none
 */
VOID_T ty_app_remote_set_lock_unlock(VOID_T);

/**
 * @brief       获取遥控器锁定标志
 *
 * @param[in]   none
 * 
 * @return TRUE: 锁定   FALSE: 未锁定
 */
BOOL_T ty_app_remote_get_lock(VOID_T);

/**
 * @brief       遥控器hsvbt步进/无极调节
 *
 * @param[in]   p_name:       名称
 * @param[in]   method_type:  调光类型
 * @param[in]   style:        调光方式
 * @param[in]   p_cfg:        调光参数
 * 
 * @return none
 */
VOID_T ty_app_remote_hsvbt_step(CHAR_T *p_name, PAINT_METHOD_TP_E method_type, REMOTE_PAINT_STYLE_E style, PAINT_METHOD_CFG_T *p_cfg);

/**
 * @brief       遥控器倒计时
 *
 * @param[in]   time_s:     倒计时时间(s)
 * 
 * @return none
 */
VOID_T ty_app_remote_count_down(UINT_T time_s);

/**
 * @brief       遥控器喜好收藏/执行
 *
 * @param[in]   type: 保存/执行
 * @param[in]   idx:  位置(0~1)
 * 
 * @return none
 */
VOID_T ty_app_remote_favorite(REMOTE_FAVORITE_TYPE_E type, UCHAR_T idx);


/**
 * @brief       遥控器亮度百分比设置
 *
 * @param[in]   pct:   亮度百分比(0~100)
 * 
 * @return none
 */
VOID_T ty_app_remote_bright_set(UCHAR_T pct);

/**
 * @brief       遥控器色温百分比设置
 *
 * @param[in]   pct:   色温百分比(0~100)
 * 
 * @return none
 */
VOID_T ty_app_remote_tempr_set(UCHAR_T pct);

/**
 * @brief       白彩光模式切换
 *
 * @param[in]   none
 * 
 * @return none
 */
VOID_T ty_app_remote_white_color_mode_change(VOID_T);

/**
 * @brief       夜灯功能
 *
 * @param[in]   none
 * 
 * @return none
 */
VOID_T ty_app_remote_night(UCHAR_T type);

/**
 * @brief       停止夜灯定时器
 *
 * @param[in]   none
 * 
 * @return none
 */
VOID_T ty_app_night_off_timer_stop(VOID_T);

// /**
//  * @brief       R/G/B步进调节
//  *
//  * @param[in]   color: 颜色类型
//  * @param[in]   style: 调节方式
//  * 
//  * @return none
//  */
// VOID_T ty_app_remote_rgb_step(LIG_STEP_COLOR_ORDER_E color, REMOTE_PAINT_STYLE_E style);

/**
 * @brief      本地场景/音乐速度调节
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_remote_dynamic_music_speed_ctrl(BOOL_T is_up);

/**
 * @brief      静态颜色/本地场景/音乐速度调节
 *
 * @param[in]   is_up: TRUE: 增加速度  FALSE: 减少速度
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_remote_paint_val_dynamic_music_speed_ctrl(BOOL_T is_up);

#ifdef __cplusplus
}
#endif

#endif /* __TY_APP_LIG_REMOTE_PRIVATE_H__ */
