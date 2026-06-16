/**
 * @file app_light_scene.h
 * @author www.tuya.com
 * @brief app_light_scene module is used to
 * @version 0.1
 * @date 2022-08-31
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#ifndef __APP_LIGHT_SCENE_H__
#define __APP_LIGHT_SCENE_H__


#include "tdu_light_types.h"
#include "tbl_dimmer_scene.h"

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)  
#ifndef LIG_KEY_DIMMER_SCENE
#define LIG_KEY_DIMMER_SCENE               "dimmer_scene"
#endif

#ifndef LIG_KEY_DIMMER_MIXED_SCENE
#define LIG_KEY_DIMMER_MIXED_SCENE         "mixed_scene"
#endif

#ifndef LIG_KEY_DIMMER_CANDLE_SCENE
#define LIG_KEY_DIMMER_CANDLE_SCENE        "candle_scene"
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*************************micro define***********************
***********************************************************/
#define SCENE_UNIT_MAX     8            //场景内部单元最大个数

#define SCNE_HEAD_BYTE  1
#define SCENE_UNIT_BYTE 13

#define SCNE_STR_HRAD_LENGTH 2
#define SCENE_STR_UNIT_LENGTH 26

/// scene data min length, formu -> 2+ 26 = 28
#define SCENE_STR_MIN_LENGTH (SCNE_STR_HRAD_LENGTH + SCENE_STR_UNIT_LENGTH * 1)
/// scene data max length, formu -> 2 + 26*8  = 210
#define SCENE_STR_MAX_LENGTH (SCNE_STR_HRAD_LENGTH + SCENE_STR_UNIT_LENGTH * SCENE_UNIT_MAX)

#if defined(ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
#define MIXED_SCENE_GROUP_MAX       2 //场景组最大个数

#define MIXED_SCNE_HEAD_BYTE        2 //byte: version  id
#define MIXED_SCENE_INFO_BYTE       3 //byte: sw  unit_num  color_type
#define MIXED_SCENE_HSV_UNIT_BYTE   9 //byte: time  speed  mode_id  h  s  v
#define MIXED_SCENE_BT_UNIT_BYTE    7 //byte: time  speed  mode_id  b  t
#define MIXED_SCENE_B_UNIT_BYTE     5 //byte: time  speed  mode_id  b


#define MIXED_SCENE_MIN_LENGTH (MIXED_SCNE_HEAD_BYTE + (MIXED_SCENE_INFO_BYTE - 1))
#define MIXED_SCENE_MAX_LENGTH (MIXED_SCNE_HEAD_BYTE + (MIXED_SCENE_INFO_BYTE + SCENE_UNIT_BYTE * SCENE_UNIT_MAX) * 2)
#endif

#if defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
/// candle scene data min length
#define CANDLE_SCENE_MIN_LENGTH     (10)
/// candlescene data max length
#define CANDLE_SCENE_MAX_LENGTH     (106)

#endif

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef UCHAR_T APP_DIMMER_SCENE_MODE_E;
#define DIMMER_SCENE_STATIC 0
#define DIMMER_SCENE_JUMP   1
#define DIMMER_SCENE_SHADE  2
#if defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
#define DIMMER_SCENE_CANDLE 3
#elif defined(ENABLE_DIMMER_FIRE_SCENE) && (ENABLE_DIMMER_FIRE_SCENE)
#define DIMMER_SCENE_FIRE   3
#endif

typedef struct {
    UCHAR_T val_pct;            //百分比
    USHORT_T val_step;          //变化步进值
    BOOL_T  dirflag;            //变化方向， 0--增加， 1--减少
    BOOL_T  cycle_en;           //循环使能， FALSE--到最大最小停止， TRUE--到最大最小反向循环
    UCHAR_T scene_ratio;        //场景比例
    USHORT_T val_max;           //最大值
    USHORT_T val_min;           //最小值
    USHORT_T val_cur;           //当前值
    UCHAR_T step_index;         //速度索引
    UCHAR_T scene_type;         //情景类型  0--本地固定情景 1--DIY情景 2--APP情景
} SCENE_METHOD_CTRL_T;

typedef struct {
    UCHAR_T id;  //场景编号
    UCHAR_T unit_num; //单元个数
    UNIT_MODE_CFG_T unit[SCENE_UNIT_MAX];//单元配置
} APP_DIMMER_SCENE_CFG_T;

#if defined(ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)

typedef UCHAR_T APP_DIMMER_CTRL_SCENE_COLOR_E;
#define DIMMER_CTRL_SCENE_WHITE_B   1 //bright
#define DIMMER_CTRL_SCENE_WHITE_BT  2 //bright tempr
#define DIMMER_CTRL_SCENE_COLOR_HSV 3 //hsv

typedef struct {
    UCHAR_T sw;  //场景开关
    UCHAR_T unit_num; //单元个数
    APP_DIMMER_CTRL_SCENE_COLOR_E color_type; //场景颜色
    UNIT_MODE_CFG_T unit[SCENE_UNIT_MAX];//单元配置
} APP_DIMMER_SCENE_GROUP_T;
typedef struct {
    UCHAR_T version;  //版本号
    UCHAR_T id;  //场景编号
    APP_DIMMER_SCENE_GROUP_T group[MIXED_SCENE_GROUP_MAX];//场景组配置
} APP_DIMMER_MIXED_SCENE_CFG_T;
#endif

#if defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)

typedef struct
{
    UCHAR_T mode;       //0:close 1:color 2:white 3:new
    USHORT_T max_bright;
    USHORT_T min_bright;
    UCHAR_T speed;
    UCHAR_T random_h;
    USHORT_T random_st;
    UCHAR_T src_data[CANDLE_SCENE_MAX_LENGTH];//new mode:1+1+8*13  ole mode:10
    USHORT_T src_data_len;
} APP_DIMMER_CANDLE_SCENE_CFG_T;

typedef struct {
    APP_DIMMER_SCENE_CFG_T scene_cfg;
    APP_DIMMER_CANDLE_SCENE_CFG_T candle_cfg;
} APP_DIMMER_CANDLE_SCENE_CTRL_T;

#endif

typedef UCHAR_T DIMMER_LOCAL_SCENE_DIR_CMD;
#define DIMMER_LOCAL_SCENE_DIR_POS    0
#define DIMMER_LOCAL_SCENE_DIR_NAG    1
#define DIMMER_LOCAL_SCENE_DIR_DEF    2

typedef struct {
    UCHAR_T scene_idx;
    DIMMER_LOCAL_SCENE_DIR_CMD cmd;
}TY_DIMMER_LOCAL_SCENE_CTRL_T;

/***********************************************************
***********************variable define**********************
***********************************************************/

/***********************************************************
***********************function define**********************
***********************************************************/
#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
/**
 * @brief      recover memory data 
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_scene_recover_memory_data(VOID_T);
#endif

#if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
/**
 * @brief       解析场景dp数据
 *
 * @param[in]   p_scene_str
 * @param[in]   str_len
 * @param[out]  p_scene_cfg
 * 
 * @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_scene_dp_anlysis(IN CHAR_T *p_scene_str, IN USHORT_T str_len, OUT APP_DIMMER_SCENE_CFG_T *p_scene_cfg);

/**
 * @brief       反解场景数据为dp内容
 *
 * @param[in]   p_scene_cfg
 * @param[out]  str_dp
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_scene_dp_compose(IN APP_DIMMER_SCENE_CFG_T *p_scene_cfg, OUT CHAR_T **str_dp, OUT USHORT_T *dp_str_len);

/**
 * @brief       进入场景
 *
 * @param[in]   p_cfg      场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_scene(IN APP_DIMMER_SCENE_CFG_T *p_cfg);

/**
 * @brief       退出标准场景
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_standard_exit_scene(VOID);

/**
 * @brief       设置场景变换参数
 *
 * @param[in]   cfg      场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_scene_method_set_param(SCENE_METHOD_CTRL_T *cfg);

/**
 * @brief            红外校验是否支持速度调节
 *
 * @param[in] : null
 *
 * @return TRUE: support    FALSE: unsupport
 */
BOOL_T app_dimmer_scene_support_speed_change_check(VOID_T);

/**
 * @brief          进入本地预设场景
 *
 * @param[in] :    p_ctrl      进入本地场景参数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_def_local_scene(TY_DIMMER_LOCAL_SCENE_CTRL_T *p_ctrl);

/**
 * @brief          获取本地预设场景是否循环结束
 * 
 * @param[in] :    none
 * 
 * @return TRUE: 循环结束   FALSE: 未结束
 */
BOOL_T app_dimmer_scene_check_cycle_finished(VOID);

/**
 * @brief          重置本地预设场景切换序列
 * 
 * @param[in] :    none
 * 
 * @return none
 */
VOID app_dimmer_set_scene_index_cnt_reset(VOID);

/**
 * @brief          切换本地预设场景
 *
 * @param[in] :    is_add     TRUE:  每切换一次，场景序列递增 
 *                            FALSE: 每切换一次，场景序列递减 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_change_default_scene(BOOL_T is_add);

/**
 * @brief          切换本地预设场景
 *
 * @param[in] :    id:  场景id(0 ~ max-1)
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_change_default_scene_id(UCHAR_T id);

/**
 * @brief       场景数据同步
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_scene_syn(VOID);

/**
 * @brief       设置场景数据 (不会启动场景)
 *
 * @param[in]   p_cfg      场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_cfg_scene_data(IN APP_DIMMER_SCENE_CFG_T *p_cfg);

/**
 * @brief       获取场景数据
 *
 * @param[in]   p_cfg      场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_get_scene_data(IN APP_DIMMER_SCENE_CFG_T *p_cfg);

/**
 * @brief          获取默认本地场景
 * 
 * @param[in] :    idx:  场景id(0 ~ max-1)
 * @param[in] :    p_data: 场景数据
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_get_local_scene_default(UCHAR_T idx, APP_DIMMER_SCENE_CFG_T *p_data);
#endif

#if defined(ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
/**
 * @brief       解析混光场景dp数据
 *
 * @param[in]   p_data
 * @param[in]   len
 * @param[out]  p_scene_cfg
 * 
 * @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_mixed_scene_dp_anlysis(IN UCHAR_T *p_data, IN USHORT_T len, OUT APP_DIMMER_MIXED_SCENE_CFG_T *p_scene_cfg);

/**
 * @brief       反解混光场景数据为dp内容
 *
 * @param[in]   p_scene_cfg
 * @param[out]  dp_data
 * @param[out]  dp_len
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_mixed_scene_dp_compose(IN APP_DIMMER_MIXED_SCENE_CFG_T *p_scene_cfg, OUT UCHAR_T **dp_data, OUT USHORT_T *dp_len);

/**
 * @brief       混光场景数据同步
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_mixed_scene_syn(VOID);

/**
 * @brief       进入混光场景
 *
 * @param[in]   p_cfg      场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_mixed_scene(IN APP_DIMMER_MIXED_SCENE_CFG_T *p_cfg);

/**
 * @brief       退出混光场景
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_exit_mixed_scene(VOID);

/**
 * @brief       设置混光场景数据 (不会启动场景)
 *
 * @param[in]   p_cfg      混光场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_cfg_mixed_scene_data(IN APP_DIMMER_MIXED_SCENE_CFG_T *p_cfg);


/**
 * @brief       获取混光场景数据
 *
 * @param[in]   p_cfg      混光场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_get_mixed_scene_data(IN APP_DIMMER_MIXED_SCENE_CFG_T *p_cfg);


/**
 * @brief       获取混光场景运行单元号
 *
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
UCHAR_T app_dimmer_get_scene_runing_idx(VOID_T);

/**
 * @brief          设置默认本地混光场景
 * 
 * @param[in] :    none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_set_local_mixed_scene_default(VOID);

/**
 * @brief          获取默认本地混光场景
 * 
 * @param[in] :    idx          场景id(0 ~ max-1)
 * @param[in] :    p_data       场景数据指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_get_local_mixed_scene_default(UCHAR_T idx, APP_DIMMER_MIXED_SCENE_CFG_T *p_data);

/**
 * @brief          进入本地预设混光场景
 *
 * @param[in] :    p_ctrl      
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_def_local_mixed_scene(TY_DIMMER_LOCAL_SCENE_CTRL_T *p_ctrl);

/**
 * @brief          切换本地预设混光场景
 *
 * @param[in] :    is_add     TRUE:  每切换一次，场景序列递增 
 *                            FALSE: 每切换一次，场景序列递减 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_change_default_mixed_scene(BOOL_T is_add);

/**
 * @brief          切换本地预设混光场景
 *
 * @param[in] :    id:  场景id(0 ~ max-1)
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_change_default_mixed_scene_id(UCHAR_T id);

#endif

#if defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)

/**
 * @brief       烛光场景数据同步
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_candle_scene_syn(VOID);

/**
 * @brief       进入烛光场景
 *
 * @param[in]   p_cfg      烛光场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_candle_scene(IN APP_DIMMER_CANDLE_SCENE_CTRL_T *p_cfg);

/**
 * @brief       设置烛光场景数据 (不会启动场景)
 *
 * @param[in]   p_cfg      场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_cfg_candle_scene_data(IN APP_DIMMER_CANDLE_SCENE_CTRL_T *p_cfg);

/**
 * @brief       获取烛光场景数据
 *
 * @param[in]   p_cfg      场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_get_candle_scene_data(IN APP_DIMMER_CANDLE_SCENE_CFG_T *p_cfg);

/**
 * @brief       解析烛光场景dp数据
 *
 * @param[in]   p_dp
 * @param[in]   dp_len
 * @param[out]  p_scene_cfg
 * 
 * @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_candle_scene_dp_anlysis(IN UCHAR_T *p_dp, IN UINT_T dp_len, OUT APP_DIMMER_CANDLE_SCENE_CTRL_T *p_scene_cfg);

#endif

 /**
 * @berief: 场景白光彩光互斥参数设置
 * 
 * @param is_coexist   是否共存
 * 
 * @retval: none
 */
VOID_T app_dimmer_scene_set_white_color_coexist_param(BOOL_T is_coexist);

 /**
 * @berief: 获取场景白光彩光是否共存
 * 
 * @param none   
 * 
 * @retval: TRUE: 共存   FALSE: 不共存
 */
BOOL_T app_dimmer_scene_get_white_color_coexist(VOID_T);

/**
 * @brief       场景初始化
 *
 * @param[in]   VOID
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_scene_init(VOID);

/**
 * @brief 恢复默认场景数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_scene_recover_default_data(VOID_T);

/**
 * @brief       恢复场景
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_recover_scene(VOID);

/**
 * @brief       暂停场景运行
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_pause_scene(VOID_T);

/**
 * @brief       继续场景运行
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_continue_scene(VOID_T);

/**
 * @brief       退出场景
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_exit_scene(VOID);

/**
 * @brief 清除场景数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_scene_reset_data(VOID_T);

/**
 * @brief       当前场景是否正在运行
 *
 * @param[in]   none
 *
 * @return  TRUE: 正在运行   FALSE: 不在运行状态
 */
BOOL_T app_dimmer_scene_is_running(VOID);


#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /*__APP_LIGHT_SCENE_H__*/