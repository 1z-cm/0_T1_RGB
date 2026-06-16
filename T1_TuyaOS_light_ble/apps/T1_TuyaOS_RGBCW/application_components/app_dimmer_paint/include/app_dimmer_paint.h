/**
 * @file app_dimmer_paint.h
 * @author www.tuya.com
 * @version 0.1
 * @date 2022-08-11
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#ifndef __APP_DIMMER_PAINT_H__
#define __APP_DIMMER_PAINT_H__

#include "tuya_app_config.h"
#include "tdu_light_types.h"

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
#include "tbl_light_storage.h"
#ifndef LIG_KEY_DIMMER_PAINT
#define LIG_KEY_DIMMER_PAINT                "dimmer_paint"//调光调色存储
#endif

#define LIG_KEY_DIMMER_MIXED                "dimmer_mixed"//混白彩光存储
#endif

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*************************micro define***********************
***********************************************************/
#define HSV_STR_LENGTH                 12

#define DPID_REAL_TIME_LEN             21

#define APP_DIMMER_COLOR_VAL_MASK      0xFFFF

#define APP_PAINT_SHADE_DEF_TIME      (0xFFFFFFFF)

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef struct {
    UCHAR_T white_on :1;//白光开关: 0-close 1-open
    UCHAR_T color_on :1;//彩光开关: 0-close 1-open
    UCHAR_T mixed_func_enable :1;//混光功能: 0-close 1-open
}MIXED_BIT_T;//混白彩光控制bit位

typedef struct{
    MIXED_BIT_T   bit;
    LIGHT_HSVBT_T hsvbt;
}DIMMER_MIXED_CFG_T;
/***********************************************************
***********************variable define**********************
***********************************************************/


/***********************************************************
***********************function define**********************
***********************************************************/
#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
/**
 * @berief: recover memory data 
 * 
 * @param none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_paint_recover_memory_data(VOID_T);
#endif

/**
 * @berief: 白光彩光共存参数设置
 * 
 * @param is_coexist   是否共存
 * 
 * @retval: none
 */
VOID_T app_dimmer_paint_set_white_color_coexist_param(BOOL_T is_coexist);

/**
 * @berief: 获取白光彩光是否共存
 * 
 * @param none   
 * 
 * @retval: TRUE: 共存   FALSE: 不共存
 */
BOOL_T app_dimmer_paint_get_white_color_coexist(VOID_T);

/**
 * @berief: dimmer paint init
 * 
 * @param none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_paint_init(VOID_T);

/**
 * @brief        设置彩光
 *
 * @param[in]  p_hsv    彩光参数
 *
 * @return none
 */
VOID_T app_dimmer_paint_color(COLOR_HSV_T *p_hsv);

/**
 * @brief        设置白光
 *
 * @param[in]  bright    亮度   APP_DIMMER_COLOR_VAL_MASK 该值不设置
 * @param[in]  temper    色温   APP_DIMMER_COLOR_VAL_MASK 该值不设置
 *
 * @return none
 */
VOID_T app_dimmer_paint_white(USHORT_T bright, USHORT_T temper);

/**
 * @brief        彩光实时控制
 *
 * @param[in]  p_hsv          彩光颜色参数
 * @param[in]  shade_time_ms  渐变时间
 *
 * @return none
 */
VOID_T app_dimmer_realtime_paint_color(COLOR_HSV_T *p_hsv, UINT_T shade_time_ms);

/**
 * @brief        白光实时控制
 *
 * @param[in]  p_bt           白光颜色参数
 * @param[in]  shade_time_ms  渐变时间
 *
 * @return none
 */
VOID_T app_dimmer_realtime_paint_white(WHITE_BT_T *p_bt, UINT_T shade_time_ms);

/**
 * @berief:    用于彩光 gamma 调试
 * 
 * @param[in]  p_hsv          彩光颜色参数
 * @param[in]  shade_time_ms  渐变时间
 *
 * @return none
 */
VOID_T app_dimmer_gamma_debug_color(COLOR_HSV_T *p_hsv, UINT_T shade_time_ms);

/**
 * @berief:    用于白光 gamma 调试
 * 
 * @param[in] : p_bt           白光颜色参数
 * @param[in] : shade_time_ms  渐变时间
 *
 * @return none
 */
VOID_T app_dimmer_gamma_debug_white(WHITE_BT_T *p_bt, UINT_T shade_time_ms);

/**
 * @brief        白彩光同时实时控制
 *
 * @param[in]  p_hsv          彩光颜色参数
 * @param[in]  p_bt           白光颜色参数
 * @param[in]  shade_time_ms  渐变时间
 *
 * @return none
 */
VOID_T app_dimmer_realtime_paint(COLOR_HSV_T *p_hsv, WHITE_BT_T *p_bt, UINT_T shade_time_ms);

/**
 * @brief      退出调光调色
 *
 * @param none
 *
 * @return TRUE : 正在运行  FALSE: 不在运行
 */
VOID_T app_dimmer_exit_paint(VOID_T);

/**
 * @brief        是否处于调光调色中
 *
 * @param  none
 *
 * @return TRUE : 正在运行  FALSE: 不在运行
 */
BOOL_T app_dimmer_paint_is_running(VOID_T);

/**
 * @brief       恢复调光调色的颜色
 *
 * @param[in]  paint_mode     白光/彩光模式
 * @param[in]  shade_time_ms  渐变调光的颜色
 *                            APP_PAINT_SHADE_DEF_TIME 使用默认的调光调色渐变时间
 * 
 * @return none
 */
VOID_T app_dimmer_recover_paint(LIGHT_PAINT_MODE_E paint_mode, UINT_T shade_time_ms);

/**
 * @brief   同步调光调色状态
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_paint_syn(VOID_T);

/**
 * @brief 清除调光调色数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_paint_reset_data(VOID_T);

/**
 * @brief 恢复默认调光调色数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_paint_recover_default_data(VOID_T);

/**
 * @brief       控制颜色显示
 *
 * @param[in]  p_paint         颜色参数
 * @param[in]  shade_time_ms   渐变调光的颜色
 *                             APP_PAINT_SHADE_DEF_TIME 使用默认的调光调色渐变时间
 * @param[in]  is_upload       是否需要上报
 * @param[in]  is_save         是否需要保存
 * 
 * @return none
 */
VOID_T app_dimmer_ctrl_paint_color(LIGHT_PAINT_T *p_paint, UINT_T shade_time_ms, BOOL_T is_upload, BOOL_T is_save);

/**
 * @brief       获取当前颜色参数
 *
 * @param[out]  p_paint         颜色参数
 * 
 * @return none
 */
VOID_T app_dimmer_get_paint_color(OUT LIGHT_PAINT_T *p_paint);

/**
 * @brief        设置缓存的色彩参数
 *
 * @param[in]  p_hsv         彩光参数
 * @param[in]  is_upload     是否需要上报
 * @param[in]  is_save       是否需要保存
 * 
 * @return none
 */
VOID_T app_dimmer_set_cache_paint(LIGHT_PAINT_T *p_paint, BOOL_T is_upload, BOOL_T is_save);

/**
 * @brief        设置混光参数
 *
 * @param[in]  p_mixed    混光参数
 * 
 * @return none
 */
VOID_T app_dimmer_set_mixed(DIMMER_MIXED_CFG_T *p_mixed);

/**
 * @brief        设置混光控制位(不上报)
 *
 * @param[in]  p_mixed_bit    混光控制位参数
 * @param[in]  is_save        是否需要保存
 * 
 * @return none
 */
VOID_T app_dimmer_set_mixed_bit(MIXED_BIT_T *p_mixed_bit, BOOL_T is_save);

/**
 * @brief        获取混光参数
 *
 * @param[in]  p_mixed_bit    混光控制位
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_get_mixed_bit(MIXED_BIT_T *p_mixed_bit);

/**
 * @brief       控制混光显示
 *
 * @param[in]  p_paint         颜色参数
 * @param[in]  shade_time_ms   渐变调光的颜色
 *                             APP_PAINT_SHADE_DEF_TIME 使用默认的调光调色渐变时间
 * @param[in]  close_mode      1-关闭白光 2-关闭彩光 3-关闭白光彩光 other-不处理
 * @param[in]  is_upload       是否需要上报
 * @param[in]  is_save         是否需要保存
 * 
 * @return none
 */
VOID_T app_dimmer_mixed_ctrl_paint(LIGHT_PAINT_T *p_paint, LIGHT_PAINT_MODE_E close_mode, UINT_T shade_time_ms, BOOL_T is_upload, BOOL_T is_save);

/**
 * @brief   同步混光数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_mixed_syn(VOID_T);


#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /*__APP_DIMMER_PAINT_H__*/