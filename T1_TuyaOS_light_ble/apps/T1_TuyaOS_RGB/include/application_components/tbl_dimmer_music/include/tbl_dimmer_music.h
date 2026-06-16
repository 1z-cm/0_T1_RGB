/**
 * @file tbl_dimmer_music.h
 * @brief tbl_dimmer_music module is used to 
 * @version 0.1
 * @date 2022-09-23
 */

#ifndef __TBL_DIMMER_MUSIC_H__
#define __TBL_DIMMER_MUSIC_H__


#ifdef __cplusplus
extern "C" {
#endif

#include "tuya_cloud_types.h"
#include "tdu_light_types.h"

/***********************************************************
************************macro define************************
***********************************************************/
#define DIMMER_MUSIC_MODE_COLOR_MAX                   8u
#define DIMMER_SOUND_MOVING_AVG_SAMPLE_SZ             10u       //最大平均值的样本容量

#define DIMMER_MUSIC_REFRESH_TM_MIN                   10u       //10ms 
#define DIMMER_MUSIC_SENSITIVE_MIN                    30u

#define TEMP_ADC_DATA_NUM 	                          5u        //每次采样的电压值数量

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef UCHAR_T  DIMMER_MUSIC_STATE_E;
#define DIMMER_MUSIC_STATE_INIT                        0x00
#define DIMMER_MUSIC_STATE_DEINIT                      0x01
#define DIMMER_MUSIC_STATE_DISPLAY                     0x02

typedef UCHAR_T DIMMER_MUSIC_MODE_CMD_E;
#define DIMMER_MUSIC_MODE_CMD_SET_REFRESH_TM           0x00
#define DIMMER_MUSIC_MODE_CMD_SET_COLOR                0x01
#define DIMMER_MUSIC_MODE_CMD_SET_SENSITIVE            0x02
#define DIMMER_MUSIC_MODE_CMD_AUTO_CHANGE_STATE_INFORM 0x03

typedef struct {
    UCHAR_T                  num;
    LIGHT_RGBCW_T            arr[DIMMER_MUSIC_MODE_COLOR_MAX];
}DIMMER_MUSIC_COLOR_T;

typedef struct {
    USHORT_T                 refresh_time; /*!< local music refresh timer */
    USHORT_T                 sensitive;    /*!< local music sensitive */
    DIMMER_MUSIC_COLOR_T     color;
}DIMMER_MUSIC_CFG_T;

typedef struct {
    DIMMER_MUSIC_CFG_T       cfg;
    UINT_T                   sound_moving_avg;
    VOID_T                  *arg;
}DIMMER_MUSIC_INFOR_T;

typedef VOID_T (*MUSIC_DIMMER_MODE_FUNCTION)(VOID_T *led_dev, UINT_T sound_percent,\
                                             DIMMER_MUSIC_INFOR_T *infor, DIMMER_MUSIC_STATE_E state);

/***********************************************************
********************function declaration********************
***********************************************************/


/***********************************************************
***********************variable define**********************
***********************************************************/


/***********************************************************
***********************function define**********************
***********************************************************/
/**
* @brief            本地音乐律动初始化
*
* @param[in]        sound_dev       音频采集设备名字
* @param[in]        dimmer_dev      全彩设备名字
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET tbl_dimmer_music_init(CHAR_T *sound_dev, CHAR_T *dimmer_dev);


/**
 * @brief            添加音乐律动模式
 *
 * @param[in]        mode_id          模式ID(用户自定义)
 * @param[in]        func             模式方法
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_dimmer_music_add_mode(UCHAR_T mode_id, MUSIC_DIMMER_MODE_FUNCTION func);


/**
* @brief             删除音乐律动模式
*
* @param[in]         mode_id          模式ID
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET tbl_dimmer_music_del_mode(UCHAR_T mode_id);


/**
 * @brief             音乐律动模式配置
 *
 * @param[in]         mode_id          模式ID
 * @param[in]         p_cfg            配置参数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_dimmer_music_mode_config(UCHAR_T mode_id, DIMMER_MUSIC_CFG_T *p_cfg);

/**
 * @brief           音乐律动关闭
 *
 * @param  none
 *
 * @return none
 */
OPERATE_RET tbl_dimmer_music_stop(VOID_T);

/**
 * @brief             音乐律动开启
 *
 * @param[in]         mode_id          模式ID
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_dimmer_music_start(UCHAR_T mode_id);

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /*__TBL_DIMMER_MUSIC_H__*/