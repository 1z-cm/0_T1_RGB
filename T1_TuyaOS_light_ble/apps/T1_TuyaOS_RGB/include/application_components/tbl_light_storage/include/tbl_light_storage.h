/**
 * @file tbl_light_storage.h
 * @author www.tuya.com
 * @brief tbl_light_storage module is used to storage light app data
 * @version 0.1
 * @date 2023-02-09
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __TBL_LIGHT_STORAGE_H__
#define __TBL_LIGHT_STORAGE_H__

#include "tuya_cloud_types.h" 
#include "tfm_timing_storage.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*********************** macro define ***********************
***********************************************************/
/*这些key涉及到新老存储方式转换，如果是全新的数据key不涉及兼容问题，建议定义到功能模块内部*/
#define LIG_KEY_SWITCH                          "switch"
#define LIG_KEY_SWITCH_GRADUAL                  "sw_gradual"
#define LIG_KEY_MODE                            "mode"
#define LIG_KEY_DIMMER_SCENE                    "dimmer_scene"
#define LIG_KEY_DIMMER_CANDLE_SCENE             "candle_scene"
#define LIG_KEY_POR_STATE                       "por_state"  //POR: power on reset   上电重启后的状态
#define LIG_KEY_PROD_TEST                       "prod_test"
#define LIG_KEY_TM_RHYTHM                       "tm_rhythm"
#define LIG_KEY_TM_SLEEP                        "tm_sleep"
#define LIG_KEY_TM_WAKE                         "tm_wake"
#define LIG_KEY_TM_RANDOM                       "tm_random"
#define LIG_KEY_TM_CYCLE                        "tm_cycle"
#define LIG_KEY_DO_NOT_DISTURB                  "tm_do_not_disturb" //勿扰
#define LIG_KEY_POWER_ACTIVE_STATE              "active_mode" //上电激活        //其他组件有相同定义，不要修改
#define LIG_KEY_FFC_ENABLE_STATE                "ffc_enable" //ffc使能

//幻彩
#define LIG_KEY_PIXELS_MUSIC_TYPE               "pixels_music_type"
#define LIG_KEY_PIXELS_LOCAL_MUSIC              "pixels_local_music"
#define LIG_KEY_PIXELS_SMEAR                    "pixels_smear"
#define LIG_KEY_PIXEL_NUM                       "pixel_num"

//全彩
#define LIG_KEY_DIMMER_PAINT                    "dimmer_paint"
#define LIG_KEY_DIMMER_LOCAL_MUSIC              "dimmer_local_music"

/*save max len*/
#define SAVE_PIXELS_SCENE_LENGTH                 71
#define SAVE_PIXELS_LOCAL_MUSIC_LENGTH           211
#define SAVE_ID_STRING_LEN                       4

#define SAVE_DIMMER_PAINT_LENGTH                 30
#define SAVE_DIMMER_SCENE_LENGTH                (210+1) //str:210 + \0

#define SAVE_POWER_ON_DND_LENGTH                 2
#define SAVE_POWER_ON_STATE_LENGTH               13

/***********************************************************
********************** typedef define **********************
***********************************************************/
/****旧的存储索引****/
typedef UCHAR_T MODULE_SAVE_ID_E;
#define SAVE_ID_UNDEFINE                          0
#define SAVE_ID_APP_CTRL_DATA                     1    //照明综合应用控制数据

//幻彩
#define SAVE_ID_PIXELS_LED_NUM                    10   //灯珠数目
#define SAVE_ID_PIXELS_SMEAR                      11   //涂抹

//全彩
#define SAVE_ID_DIMMER_LOCAL_MUSIC                11   //本地音乐

/****旧的存储索引结束****/

typedef UCHAR_T SUB_DATA_TYPE_E;
#define SUB_TP_UNDEFINE                           0
#define APP_TP_SWICH_STATE                        1  //开关状态
#define APP_TP_MODE                               2  //模式
#define APP_TP_MUSIC_TYPE                         3  //音乐类型
#define APP_TP_SCENE                              4  //场景
#define APP_TP_LOCAL_MUSIC                        5  //本地音乐
#define APP_TP_PAINT                              6  //调色
#define APP_TP_PRODUCT_TEST                       7  //产测
#define APP_TP_RHYTHM                             8  //生物节律
#define APP_TP_SLEEP                              9  //入睡
#define APP_TP_WAKE                               10 //唤醒
#define APP_TP_RANDOM                             11 //随机定时
#define APP_TP_CYCLE                              12 //循环定时
#define APP_TP_POR_STATE                          13 //上电重启后的状态
#define APP_TP_BLE_REMOTE                         14 //蓝牙遥控器
#define APP_TP_SWITCH_GRADUAL                     15 //开关渐变
#define APP_TP_DO_NOT_DISTURB                     16 //勿扰
#define APP_TP_POWER_ACTIVE_STATE                 17 //上电激活
#define APP_TP_CANDLE_SCENE                       18 //模拟烛光
#define APP_TP_FFC_ENABLE_STATE                   19 //ffc使能


typedef TFM_STORAGE_DATA_CB TBL_LIG_SAVE_DATA_CB;

/***********************************************************
******************* function declaration *******************
***********************************************************/
/**
 * @brief          照明幻彩数据存储模块初始化
 *
 * @param          times_s      定时存储时间（单位：秒）
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_pixels_storage_init(UINT_T times_s);

/**
 * @brief          照明全彩数据存储模块初始化
 *
 * @param          times_s      定时存储时间（单位：秒）
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_dimmer_storage_init(UINT_T times_s);


/**
 * @brief        读取照明数据
 *
 * @param[in]     key          存储索引
 * @param[out]    p_buf        数据缓存地址 
 * @param[in]     buf_len      缓存大小        
 * 
 * @return read_len  读取数据长度
 */
UINT_T tbl_light_read_data(CHAR_T *key, UCHAR_T *p_buf, UINT_T buf_len);

/**
 * @brief         存储照明数据
 *
 * @param[in]     key          存储索引
 * @param[in]     p_value      数据指针
 * @param[in]     len          数据长度 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_light_write_data(CHAR_T *key, IN UCHAR_T *p_value, UINT_T len);

/**
 * @brief         擦除照明数据
 *
 * @param[in]     key          存储索引
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_light_erase_data(CHAR_T *key);

/**
 * @brief         创建存储定时器
 *
 * @param[in]     key          存储索引
 * @param[in]     p_value      数据指针
 * @param[in]     len          数据长度 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_light_create_write_timer(CHAR_T *key, TBL_LIG_SAVE_DATA_CB cb, VOID_T *arg);

/**
 * @brief           启动存储定时器
 *
 * @param[in] :   p_key        存储索引地址
 *  
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_light_start_write_timer(CHAR_T *p_key);

/**
 * @brief         取消存储定时器
 *
 * @param[in] :   p_key        存储索引地址
 *  
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_light_cancel_write_timer(CHAR_T *p_key);

/**
 * @brief         停止存储定时器
 *
 * @param  none
 *  
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_light_stop_write_timer(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LIGHT_STORAGE_H__ */
