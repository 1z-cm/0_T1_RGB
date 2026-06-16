/**
 * @file tbl_dimmer_scene.h
 * @author tuya
 * @brief
 * @version 0.1
 * @date 2022-06-08
 *
 * @copyright Copyright (c) 2022
 *
 */


#ifndef __TBL_DIMMER_SCENE_H__
#define __TBL_DIMMER_SCENE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "tdu_light_types.h"
#include "tbl_dimmer_scene_mode.h"

/***********************************************************
*************************micro define***********************
***********************************************************/
#define DIMMER_SCENE_UPDATE_TICK_MIN 20 //场景线程运行最小时间, 单位：ms
/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef MODE_UPDATE_RET_E (*DIMMER_SCENE_MODE_FUNCTION)(TDL_DIMMER_HANDLE dimmer_hdl, DIMMER_MODE_INFOR_T *infor, \
                                                        DIMMER_MODE_STATE_E state);

typedef struct {
    USHORT_T unit_times; //本单元持续时间
    USHORT_T speed_ms;   //本单元颜色变化时间
    UCHAR_T mode_id;     //单元模式id号
    LIGHT_HSVBT_T hsvbt; //单元颜色
} UNIT_MODE_CFG_T;

typedef PVOID_T TBL_SCENE_HANDLE_T;
typedef struct
{
    UCHAR_T mode;       //0:close 1:color 2:white 3:new
    USHORT_T max_bright;
    USHORT_T min_bright;
    UCHAR_T speed;
    UCHAR_T random_h;
    USHORT_T random_st;
} CANDLE_SCENE_CFG_T;

/***********************************************************
***********************variable define**********************
***********************************************************/

/***********************************************************
***********************function define**********************
***********************************************************/
/**
 * @brief           全彩场景模块初始化
 *
 * @param[in]       dev_name           设备名字
 * @param[in]       converter_name     数据转化设备名字
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_dimmer_scene_init(IN CHAR_T *dev_name, IN CHAR_T *converter_name);


/**
 * @brief           全彩场景创建
 *
 * @param[in]       unit_max           场景内部单元最大数量
 * @param[out]      handle             场景句柄
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_dimmer_scene_create(IN UCHAR_T unit_max, IN LIGHT_CTRL_TYPE_E ctrl_type ,OUT TBL_SCENE_HANDLE_T *handle);


/**
 * @brief        添加模式方法
 *
 * @param[in]    mode_id              模式ID，用户自定义传入
 * @param[in]    mode_fun             模式方式
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_dimmer_scene_add_mode(IN UCHAR_T mode_id, IN DIMMER_SCENE_MODE_FUNCTION mode_fun);


/**
 * @brief        场景配置
 * 
 * @param[in]    handle             场景句柄
 * @param[in]    unit_num           场景内部单元个数
 * @param[in]    unit_cfg_arr       场景内部单元配置参数
 * @param[in]    enter_times        进入场景时间
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_dimmer_scene_cfg(TBL_SCENE_HANDLE_T handle, IN UCHAR_T unit_num, IN UNIT_MODE_CFG_T *unit_cfg_arr, IN USHORT_T enter_times);

/**
 * @brief        烛光场景配置
 * 
 * @param[in]    handle             场景句柄
 * @param[in]    p_candle_cfg_t     场景内部单元配置参数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_dimmer_candle_scene_cfg(TBL_SCENE_HANDLE_T handle, IN CANDLE_SCENE_CFG_T *p_candle_cfg_t);

/**
 * @brief      启动场景
 *
 * @param[in]  handle  场景句柄
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_dimmer_scene_start(TBL_SCENE_HANDLE_T handle);

/**
 * @brief      获取场景正在运行的单元号 
 *
 * @param[in]  handle  场景句柄
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
UCHAR_T tbl_dimmer_scene_get_running_idx();

/**
 * @brief        停止场景
 *
 * @param[in]     handle  场景句柄
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_dimmer_scene_stop(TBL_SCENE_HANDLE_T handle);


/**
 * @brief        停止所有场景
 *
 * @param[in]     VOID_T
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_dimmer_scene_stop_all(VOID_T);


/**
 * @brief        暂停场景
 *
 * @param[in]    handle  场景句柄
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_dimmer_scene_pause(TBL_SCENE_HANDLE_T handle);


/**
 * @brief        继续场景
 *
 * @param[in]    handle  场景句柄
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_dimmer_scene_continue(TBL_SCENE_HANDLE_T handle);


/**
 * @brief        场景模块去初始化
 * 
 * @param[in]    VOID_T
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_dimmer_scene_deinit(VOID_T);

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /*__TBL_DIMMER_SCENE_H__*/