/**
 * @file app_light_startup_status.h
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-05-08
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __APP_LIGHT_STARTUP_STATUS_H__
#define __APP_LIGHT_STARTUP_STATUS_H__

#include "tuya_cloud_types.h"
#include "tuya_app_config.h"
#include "tdu_light_types.h"

#include "tbl_light_storage.h"
#ifndef LIG_KEY_POR_STATE
#define LIG_KEY_POR_STATE           "por_state"//上电后的灯光状态
#endif


#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*********************** macro define ***********************
***********************************************************/
#if defined(ENABLE_LIGHT_SEGMENT_DIMMING_SHOW) && (ENABLE_LIGHT_SEGMENT_DIMMING_SHOW)
#define SEGMENT_COLOR_NUM_MAX  5
#endif

/***********************************************************
********************** typedef define **********************
***********************************************************/
typedef UCHAR_T LIG_STARTUP_SHOW_TP;
#define LIG_STARTUP_SHOW_DEFAULT           0x00// use default data
#define LIG_STARTUP_SHOW_MEMORY            0x01// use memory data before power-off
#define LIG_STARTUP_SHOW_USER              0x02// use user-defined data
#define LIG_STARTUP_SHOW_SEGMENT           0x03// use segment dimming data
#define LIG_STARTUP_SHOW_TP_MAX            LIG_STARTUP_SHOW_SEGMENT

typedef struct {
    LIG_STARTUP_SHOW_TP    tp;
    LIGHT_PAINT_T          show;  
}LIG_STARTUP_SHOW_T;

#if defined(ENABLE_LIGHT_SEGMENT_DIMMING_SHOW) && (ENABLE_LIGHT_SEGMENT_DIMMING_SHOW)
typedef struct{
    UCHAR_T version;
    UCHAR_T state;
    UCHAR_T segment_num;
    LIGHT_HSVBT_T hsvbt[SEGMENT_COLOR_NUM_MAX];
}SEGMENT_DIMMING_SHOW_T;
#endif

/***********************************************************
******************* function declaration *******************
***********************************************************/
#if defined(ENABLE_LIGHT_POR_DND) && (ENABLE_LIGHT_POR_DND) 

/**
 * @brief  set default state 
 *
 * @param  enable   TRUE: enable  FALSE: disable
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_default_por_dnd_state(BOOL_T enable);

/**
 * @brief  enable/disable do not disturb function when power on reset device
 *
 * @param  enable   TRUE: enable  FALSE: disable
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_por_dnd(BOOL_T enable);

/**
 * @brief  upload do not disturb state
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T app_light_por_dnd_syn(VOID_T);

/**
 * @brief  get enable/disable do not disturb function
 *
 * @param  none
 *
 * @return TRUE:enable  FALSE:disable
 */
BOOL_T app_light_get_por_dnd(VOID_T);

#endif

/**
 * @brief        设置默认启动状态 (需要在初始化前调用)
 *               当动态设置启动状态功能（固件运行后通过可通过 dp 等方式设置启动状态）未开或者未启用时，则会选择该默认状态
 *               内置的默认启动状态为 LIG_STARTUP_SHOW_MEMORY
 *
 * @param[in]   tp     : 启动类型
 * @param[in]   p_show : 当 tp 为 LIG_STARTUP_SHOW_USER 时，该参数是用户定义参数
 *                       当 tp 为其他值时，该参数无效不会处理,可填 NULL
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
  
OPERATE_RET app_light_set_default_startup_show(LIG_STARTUP_SHOW_TP tp,  LIGHT_PAINT_T *p_show);


/**
 * @brief  device starts-up status function init
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 * 
 */
OPERATE_RET app_light_startsup_status_init(VOID_T);

/**
 * @brief  get switch state when device start-up
 *
 * @param  memory_switch:  device memory switch state before device power off
 *
 * @return  device start-up switch state
 * 
 */
BOOL_T app_light_get_startsup_switch_state(BOOL_T memory_switch);


/**
 * @brief       获取启动状态
 * 
 * @param[out]  p_startup_show  启动状态  tp: 启动类型
 *                                     show: 当 tp 为 LIG_STARTUP_SHOW_DEFAULT 时，该参数为默认参数
                                             当 tp 为 LIG_STARTUP_SHOW_USER 时，该参数是用户定义参数,
                                             当 tp 为 LIG_STARTUP_SHOW_MEMORY 时，该参数无效。需要使用对应功能模块里记忆的参数。
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_get_startup_show(OUT LIG_STARTUP_SHOW_T *p_startup_show);

/**
 * @brief 重置启动状态数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_light_reset_startup_show(VOID_T);


#if defined(ENABLE_LIGHT_DYNAMICALLY_CFG_STARTUP_SHOW) && (ENABLE_LIGHT_DYNAMICALLY_CFG_STARTUP_SHOW) 
/**
 * @brief        配置启动状态
 *
 * @param[in]  p_startup_show 启动状态       tp: 启动类型
 *                                         show: 当 tp 为 LIG_STARTUP_SHOW_USER 时，该参数是用户定义参数
 *                                               当 tp 为其他值时，该参数无效不会处理
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_dynamically_cfg_startup_show(LIG_STARTUP_SHOW_T *p_startup_show);

/**
 * @brief       解析设置启动状态的 dp
 *
 * @param[in] : p_startup_show   启动状态
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_dynamically_cfg_startup_show_dp_anlysis(IN UCHAR_T *p_dp, IN USHORT_T dp_len, OUT LIG_STARTUP_SHOW_T *p_startup_show);

/**
 * @brief  同步启动状态
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_dynamically_cfg_startup_show_syn(VOID_T);

#endif

/**
 * @brief  设置上电显示状态
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_set_startup_show_type(LIG_STARTUP_SHOW_TP show_type);

/**
 * @brief  保存启动状态
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_save_startup_show(VOID_T);


#if defined(ENABLE_LIGHT_SEGMENT_DIMMING_SHOW) && (ENABLE_LIGHT_SEGMENT_DIMMING_SHOW)
/**
 * @brief        设置默认分段调光数据 (需要在初始化前调用)
 *               内置的默认分段调光功能为关闭
 *
 * @param[in]   state   : 0:关闭  1:开启
 * @param[in]   num     : 分段数量
 * @param[in]   p_hsvbt : 分段数据
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_default_segment_dimming_data(UCHAR_T state, UCHAR_T num, LIGHT_HSVBT_T *p_hsvbt);


/**
 * @brief     获取分段调光是否开启
 *
 * @param[in] none
 *
 * @return TRUE:开启  FALSE:关闭
 */
BOOL_T app_light_get_segment_dimming_state(VOID_T);


/**
 * @brief     获取分段总段数
 *
 * @param[in] none
 *
 * @return segment num
 */
UCHAR_T app_light_get_segment_dimming_num(VOID_T);


/**
 * @brief     获取分段颜色
 *
 * @param[in] num       : 分段编号
 * @param[out] p_hsvbt  : 分段颜色
 *
 * @return TRUE:开启  FALSE:关闭
 */
VOID_T app_light_get_segment_dimming_color(UCHAR_T num, LIGHT_HSVBT_T *p_hsvbt);


/**
 * @brief       解析分段调光的 dp
 *
 * @param[in] : p_segment_show   分段显示数据
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_segment_dimming_show_dp_anlysis(IN UCHAR_T *p_dp, IN USHORT_T dp_len, \
                                                      OUT SEGMENT_DIMMING_SHOW_T *p_segment_show);


/**
 * @brief        配置分段调光
 *
 * @param[in]  p_segment 分段数据
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_cfg_segment_dimming_show(SEGMENT_DIMMING_SHOW_T *p_segment);


/**
 * @brief  同步分段调光显示
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_segment_dimming_show_syn(VOID_T);
#endif


#ifdef __cplusplus
}
#endif

#endif /* __APP_LIGHT_STARTUP_STATUS_H__ */
