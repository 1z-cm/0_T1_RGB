/**
 * @file tbl_dimmer_scene_mode.h
 * @author www.tuya.com
 * @brief tbl_dimmer_scene_mode module is used to 
 * @version 0.1
 * @date 2022-03-15
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#ifndef __TBL_DIMMER_SCENE_MODE_H__
#define __TBL_DIMMER_SCENE_MODE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "tdu_light_types.h"
#include "tdl_dimmer_manage.h"

#include "tbs_light_color_converter.h"

/***********************************************************
*************************micro define***********************
***********************************************************/
#define MODE_RESERVE_BUF_LEN 32

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef UCHAR_T DIMMER_MODE_STATE_E;
#define DIMMER_MODE_STATE_INIT   0x00
#define DIMMER_MODE_STATE_RUNING 0x01
#define DIMMER_MODE_STATE_RESET  0x02
#define DIMMER_MODE_STATE_PAUSE  0x03
#define DIMMER_MODE_STATE_DEINT  0x04

typedef UCHAR_T MODE_UPDATE_RET_E;
#define MODE_RET_DEFAULT      0x00 //默认返回

typedef union {
    struct {
        UINT_T is_once : 1; //是否单次
        UINT_T rfu : 31;
    } ty;
    UINT_T custom; //自定义参数格式
} UNIT_MODE_OPT_U;

typedef struct {
    UNIT_MODE_OPT_U option;
    LIGHT_HSVBT_T hsvbt;
} DIMMER_MODE_CFG_T;

typedef struct {
    LIGHT_CTRL_HANDLE light_ctrl_hdl;
    DIMMER_MODE_CFG_T cfg;
    USHORT_T speed_ms;
    LIGHT_CTRL_TYPE_E ctrl_type;
    UINT_T reserve[MODE_RESERVE_BUF_LEN]; //用来存储模式的运行参数 由各个模式自定义
} DIMMER_MODE_INFOR_T;

/***********************************************************
***********************variable define**********************
***********************************************************/

/***********************************************************
***********************function define**********************
***********************************************************/
/**
 * @brief          静态模式
 *
 * @param[in]      dimmer_hdl            设备句柄
 * @param[in]      infor                 模式信息
 * @param[in]      state                 模式状态,输入输出参数
 * 
 * @return        MODE_RET_DEFUALT       无需额外操作
 */
MODE_UPDATE_RET_E tbl_dimmer_scene_static(IN TDL_DIMMER_HANDLE dimmer_hdl, IN DIMMER_MODE_INFOR_T *infor, \
                                            IN DIMMER_MODE_STATE_E state);


/**
 * @brief          渐变模式
 *
 * @param[in]      dimmer_hdl             设备句柄
 * @param[in]      infor                 模式信息
 * @param[in]      state                 模式状态
 *
 * @return        MODE_RET_DEFUALT       无需额外操作
 */
MODE_UPDATE_RET_E tbl_dimmer_scene_shade(IN TDL_DIMMER_HANDLE dimmer_hdl, IN DIMMER_MODE_INFOR_T *infor, \
                                            IN DIMMER_MODE_STATE_E state);

/**
 * @brief          烛光模式
 *
 * @param[in]      dimmer_hdl            设备句柄
 * @param[in]      infor                 模式信息
 * @param[in]      state                 模式状态
 *
 * @return        MODE_RET_DEFUALT       无需额外操作
 */
MODE_UPDATE_RET_E tbl_dimmer_scene_candle(IN TDL_DIMMER_HANDLE dimmer_hdl, IN DIMMER_MODE_INFOR_T *infor, \
                                            IN DIMMER_MODE_STATE_E state);

/**
 * @brief          火焰模式
 *
 * @param[in]      dimmer_hdl            设备句柄
 * @param[in]      infor                 模式信息
 * @param[in]      state                 模式状态
 *
 * @return        MODE_RET_DEFUALT       无需额外操作
 */
MODE_UPDATE_RET_E tbl_dimmer_scene_fire(IN TDL_DIMMER_HANDLE dimmer_hdl, IN DIMMER_MODE_INFOR_T *infor, \
                                            IN DIMMER_MODE_STATE_E state);

/**
 * @brief          彩光呼吸模式
 *
 * @param[in]      dimmer_hdl            设备句柄
 * @param[in]      infor                 模式信息
 * @param[in]      state                 模式状态
 *
 * @return        MODE_RET_DEFUALT       无需额外操作
 */
MODE_UPDATE_RET_E tbl_dimmer_scene_color_breath(IN TDL_DIMMER_HANDLE dimmer_hdl, IN DIMMER_MODE_INFOR_T *infor, \
                                                IN DIMMER_MODE_STATE_E state);


/**
 * @brief          白光呼吸模式
 *
 * @param[in]      dimmer_hdl            设备句柄
 * @param[in]      infor                 模式信息
 * @param[in]      state                 模式状态
 *
 * @return        MODE_RET_DEFUALT       无需额外操作
 */
MODE_UPDATE_RET_E tbl_dimmer_scene_white_breath(IN TDL_DIMMER_HANDLE dimmer_hdl, IN DIMMER_MODE_INFOR_T *infor, \
                                                IN DIMMER_MODE_STATE_E state);


/**
 * @brief          跳变模式
 *
 * @param[in]      dimmer_hdl            设备句柄
 * @param[in]      infor                 模式信息
 * @param[in]      state                 模式状态
 *
 * @return        MODE_RET_DEFUALT       无需额外操作
 */
MODE_UPDATE_RET_E tbl_dimmer_scene_jump(IN TDL_DIMMER_HANDLE dimmer_hdl, IN DIMMER_MODE_INFOR_T *infor, \
                                        IN DIMMER_MODE_STATE_E state);


/**
 * @brief          闪烁模式
 *
 * @param[in]      dimmer_hdl            设备句柄
 * @param[in]      infor                 模式信息
 * @param[in]      state                 模式状态
 *
 * @return        MODE_RET_DEFUALT       无需额外操作
 */
MODE_UPDATE_RET_E tbl_dimmer_scene_blink(IN TDL_DIMMER_HANDLE dimmer_hdl, IN DIMMER_MODE_INFOR_T *infor, \
                                        IN DIMMER_MODE_STATE_E state);

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /*__TBL_DIMMER_SCENE_MODE_H__*/