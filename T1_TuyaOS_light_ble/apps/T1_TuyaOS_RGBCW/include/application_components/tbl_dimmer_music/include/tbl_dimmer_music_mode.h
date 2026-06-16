/**
 * @file tbl_dimmer_music_mode.h
 * @brief tbl_dimmer_music_mode module is used to 
 * @version 0.1
 * @date 2022-10-13
 */

#ifndef __TBL_DIMMER_MUSIC_MODE_H__
#define __TBL_DIMMER_MUSIC_MODE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "tdl_dimmer_manage.h"
#include "tbl_dimmer_music.h"

/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/

/***********************************************************
***********************function define**********************
***********************************************************/
/**
 * @brief          摇滚模式
 *
 * @param[in] : led_dev:         设备控制句柄
 * @param[in] : sound_percent:   音频百分比
 * @param[in] : infor:           音乐律动运行参数
 * @param[in] : state:           当前状态
 *
 * @return none
 */
VOID_T tbl_dimmer_music_mode_rock(TDL_DIMMER_HANDLE led_dev, UINT_T sound_percent, \
                                  DIMMER_MUSIC_INFOR_T *infor, DIMMER_MUSIC_STATE_E state);

/**
 * @brief          爵士模式
 *
 * @param[in] : led_dev:         设备控制句柄
 * @param[in] : sound_percent:   音频百分比
 * @param[in] : infor:           音乐律动运行参数
 * @param[in] : state:           当前状态
 *
 * @return none
 */                                  
VOID_T tbl_dimmer_music_mode_jazz(TDL_DIMMER_HANDLE led_dev, UINT_T sound_percent, \
                                  DIMMER_MUSIC_INFOR_T *infor, DIMMER_MUSIC_STATE_E state);

/**
 * @brief          经典模式
 *
 * @param[in] : led_dev:         设备控制句柄
 * @param[in] : sound_percent:   音频百分比
 * @param[in] : infor:           音乐律动运行参数
 * @param[in] : state:           当前状态
 *
 * @return none
 */ 
VOID_T tbl_dimmer_music_mode_classic(TDL_DIMMER_HANDLE led_dev, UINT_T sound_percent,\
                                     DIMMER_MUSIC_INFOR_T *infor, DIMMER_MUSIC_STATE_E state);

/**
 * @brief          球赛模式
 *
 * @param[in] : led_dev:         设备控制句柄
 * @param[in] : sound_percent:   音频百分比
 * @param[in] : infor:           音乐律动运行参数
 * @param[in] : state:           当前状态
 *
 * @return none
 */ 
VOID_T tbl_dimmer_music_mode_ballgame(TDL_DIMMER_HANDLE led_dev, UINT_T sound_percent,\
                                      DIMMER_MUSIC_INFOR_T *infor, DIMMER_MUSIC_STATE_E state);

/**
 * @brief           游戏模式
 *
 * @param[in] : led_dev:         设备控制句柄
 * @param[in] : sound_percent:   音频百分比
 * @param[in] : infor:           音乐律动运行参数
 * @param[in] : state:           当前状态
 *
 * @return none
 */ 
VOID_T tbl_dimmer_music_mode_game(TDL_DIMMER_HANDLE led_dev, UINT_T sound_percent,\
                                  DIMMER_MUSIC_INFOR_T *infor, DIMMER_MUSIC_STATE_E state);

/**
 * @brief          模式
 *
 * @param[in] : led_dev:         设备控制句柄
 * @param[in] : sound_percent:   音频百分比
 * @param[in] : infor:           音乐律动运行参数
 * @param[in] : state:           当前状态
 *
 * @return none
 */ 
VOID_T tbl_dimmer_music_mode_prod(TDL_DIMMER_HANDLE led_dev, UINT_T sound_percent,\
                                  DIMMER_MUSIC_INFOR_T *infor, DIMMER_MUSIC_STATE_E state);

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /*__TBL_DIMMER_MUSIC_MODE_H__*/