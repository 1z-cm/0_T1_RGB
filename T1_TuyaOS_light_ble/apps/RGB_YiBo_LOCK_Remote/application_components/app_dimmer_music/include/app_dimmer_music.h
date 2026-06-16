/**
 * @file app_dimmer_local_music.h
 * @brief app_dimmer_local_music module is used to 
 * @version 0.1
 * @date 2022-09-28
 */

#ifndef __LIGHT_DIMMER_MUSIC_H__
#define __LIGHT_DIMMER_MUSIC_H__

#include "tuya_app_config.h"


#include "tuya_cloud_types.h"
#include "tdl_dimmer_manage.h"
#include "tbs_light_color_converter.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
************************macro define************************
***********************************************************/
#define LOCAL_MUSIC_UNIT_MAX_SUM 8    //单个模式下支持的最大颜色单元
#define LOCAL_MUSIC_MAX_LENGTH   (6 + 4 * LOCAL_MUSIC_UNIT_MAX_SUM) //单条DP协议下支持最大长度
/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef UCHAR_T APP_MUSIC_TYPE_E;
#define REAL_MUSIC_TYPE             0x00
#define LOCAL_MUSIC_TYPE            0x01
#define MUSIC_TYPE_MAX              0x02
#define MUSIC_TYPE_INVALID          MUSIC_TYPE_MAX

typedef UCHAR_T DIMMER_LOCAL_MUSIC_SENSI_CMD;
#define DIMMER_LOCAL_MUSIC_SENSI_ADD 0
#define DIMMER_LOCAL_MUSIC_SENSI_SUB 1
#define DIMMER_LOCAL_MUSIC_SENSI_SET 2

typedef enum {
    DIMMER_LOCAL_MUSIC_MODE_ROCK = 0,    //摇滚
    DIMMER_LOCAL_MUSIC_MODE_JAZZ,        //爵士
    DIMMER_LOCAL_MUSIC_MODE_CLASSIC,     //经典
    DIMMER_LOCAL_MUSIC_MODE_BALLGAME,    //球赛
    DIMMER_LOCAL_MUSIC_MODE_GAME,        //游戏
    DIMMER_LOCAL_MUSIC_MODE_MAX,
} DIMMER_LOCAL_MUSIC_MODE_E;

typedef struct{
    USHORT_T mic_vth_max_percent;           //麦克风最大阈值电压(%)
    USHORT_T mic_vth_min_percent;           //麦克风最小阈值电压(%)
    USHORT_T mic_prod_voltage_percent;      //麦克风产测阈值电压(%)
}LOCAL_MUSIC_MIC_PARAM_T;

typedef struct {
    DIMMER_LOCAL_MUSIC_MODE_E music_mode;               //本地音乐模式编号
    UCHAR_T music_unit;                                 //颜色个数,也即段数
    LIGHT_HSVBT_T hsvbt_data[LOCAL_MUSIC_UNIT_MAX_SUM]; //当前的hsv数据.最多可设置8段，因此数组大小为8
    USHORT_T speed;                                     //当前变换速度
    USHORT_T sensitive;                                 //当前灵敏度
} DIMMER_LOCAL_MUSIC_CTRL_T;

typedef enum {
    JUMP_CHANGE = 0, //静态
    SHADE_CHANGE,    //渐变
    REAL_MUSIC_CHANGE_MAX,
} LIGHT_REAL_MUSIC_MODE_E;

typedef struct {
    LIGHT_REAL_MUSIC_MODE_E change_mode;    //变化模式
    LIGHT_HSVBT_T hsvbt_data;
} DIMMER_REAL_MUSIC_CTRL_T;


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
 * @brief   禁止本地音乐功能
 *
 * @param[in]   none
 *
 * @return  none
 */
VOID_T app_dimmer_disable_local_music(VOID_T);

/**
 * @brief   本地音乐功能是否使能
 *
 * @param[in]   none
 *
 * @return  TRUE 本地音乐功能使能  FALSE 本地音乐功能不使能
 */
BOOL_T app_dimmer_is_local_music_enable(VOID_T);

/**
 * @brief 全彩音乐节律初始化
 *
 * @param none
 *
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_music_init(VOID_T);

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
/**
 * @brief    recover memory data
 * 
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_music_recover_memory_data(VOID_T);
#endif

/**
 * @brief   进入音乐节律
 *
 * @param[in]   music_tp               音乐模式 本地音乐/在线音乐
 * @param[in]   p_local_music_cfg      本地音乐控制参数，如果选择在线音乐，该参数可传入NULL
 * @param[in]   p_real_music_cfg       在线音乐控制参数，如果选择本地音乐，该参数可传入NULL
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_music(APP_MUSIC_TYPE_E music_tp, \
                                   DIMMER_LOCAL_MUSIC_CTRL_T *p_local_music_cfg, \
                                   DIMMER_REAL_MUSIC_CTRL_T *p_real_music_cfg);

/**
 * @brief   退出本地音乐
 *
 * @param[in]   none      
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_exit_music(VOID_T);

/**
 * @brief   暂停本地音乐
 *
 * @param[in]   none      
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_pause_music(VOID_T);

/**
 * @brief   恢复本地音乐
 *
 * @param[in]   none      
 * 
 * @return none
 */
VOID_T app_dimmer_recover_music(VOID_T);

/**
 * @brief   当前本地音乐是否正在运行
 *
 * @param   none
 *
 * @return TRUE: 正在运行   FALSE: 不在运行状态
 */
BOOL_T app_dimmer_music_is_running(VOID_T);

/**
 * @brief   设置当前运行模式本地音乐或者APP音乐
 *
 * @param[in]   TRUE: 本地音乐打开   FALSE: 本地音乐关闭
 *
 * @return none
 */
VOID_T app_dimmer_set_local_music_state(BOOL_T state);

/**
 * @brief   恢复本地音乐
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_recover_local_music(VOID_T);

/**
 * @brief        当前本地音乐是否正在运行
 *
 * @param    none
 *
 * @return TRUE: 正在运行   FALSE: 不在运行状态
 */
BOOL_T app_dimmer_local_music_is_running(VOID_T);

/**
 * @brief          获取本地音乐模式是否循环结束
 * 
 * @param[in] :    none
 * 
 * @return TRUE: 循环结束   FALSE: 未结束
 */
BOOL_T app_dimmer_local_music_check_cycle_finished(VOID);

/**
 * @brief   本地音乐上报同步
 *
 * @param[in]   none
 *
 * @return none
 */
VOID_T app_dimmer_music_syn(VOID_T);

/**
 * @brief 清除音乐数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_music_reset_data(VOID_T);

/**
 * @brief 恢复音乐默认数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_music_recover_default_data(VOID_T);

/**
 * @brief   获取音乐类型
 *
 * @param[in]   none
 *
 * @return  APP_MUSIC_TYPE_E
 */
APP_MUSIC_TYPE_E app_dimmer_get_music_type(VOID_T);

#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
/**
 * @brief   进入指定本地音乐模式
 *
 * @param[in]   mode_idx    音乐模式id
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_selected_local_music_mode(DIMMER_LOCAL_MUSIC_MODE_E mode_idx);

/**
 * @brief   进入某一个音乐节律
 *
 * @param[in]   music_tp               音乐模式 本地音乐/在线音乐
 * @param[in]   music_mode             本地音乐模式
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_selected_music_mode(APP_MUSIC_TYPE_E music_tp, \
                                                DIMMER_LOCAL_MUSIC_MODE_E music_mode);

/**
 * @brief   顺序切换本地音乐模式
 *
 * @param[in]   music_tp               音乐模式 本地音乐/在线音乐
 * @param[in]   is_add                 TRUE:  每切换一次,本地音乐序列递增 FALSE: 每切换一次,本地音乐序列递减
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_change_music_mode(APP_MUSIC_TYPE_E music_tp, BOOL_T is_add);

/**
 * @brief   进入指定本地音乐速度
 *
 * @param[in]   speed    音乐模式速度
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_set_local_music_sensi(USHORT_T speed);

/**
 * @brief   顺序切换本地音乐模式
 *
 * @param[in]   is_add  TRUE:  每切换一次,本地音乐序列递增 
 *                      FALSE: 每切换一次,本地音乐序列递减 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_change_local_music_mode(BOOL_T is_add);

/**
 * @brief   设置麦克风参数
 *
 * @param[in]   p_cfg
 *
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_set_local_music_mic_param(LOCAL_MUSIC_MIC_PARAM_T *cfg);

/**
* @brief 设置本地音乐灵敏度调整步进值
*
* @param[in] sensitive_step
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET app_dimmer_local_music_method_param(UCHAR_T sensitive_step);

/**
 * @brief   进入麦克风产测
 * 
 * @param[in]   none
 * 
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_mic_prod_test(VOID_T);

/**
 * @brief          记录麦克风电压日志
 * 
 * @param[in]   none
 * 
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_log_mic_voltage(VOID_T);

/**
 * @brief          设置音乐类型
 *
 * @param[in] :    NONE
 *
 * @return APP_MUSIC_TYPE_E
 */
DIMMER_LOCAL_MUSIC_MODE_E app_dimmer_get_music_mode(VOID_T);

/**
 * @brief       重置本地音乐索引计数
 * 
 * @param[in]   none
 * 
 * @return none
 */
VOID app_dimmer_set_music_index_cnt_reset(VOID);

/**
 * @brief   获取本地音乐配置
 * 
 * @param[in]   p_cfg 本地音乐配置
 * 
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_get_local_music(DIMMER_LOCAL_MUSIC_CTRL_T *p_cfg);





/**
 * @brief            设置本地音乐模式运行速度
 *
 * @param[in] : cmd      设置命令字
 * @param[in] : para    refer to cmd type
 *                      cmd:DIMMER_LOCAL_MUSIC_SENSI_ADD/ DIMMER_LOCAL_MUSIC_SENSI_SUB
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_local_music_change_sensi(DIMMER_LOCAL_MUSIC_SENSI_CMD cmd);

/**
 * @brief   当前本地音乐是否打开
 *
 * @param[in]   none
 *
 * @return TRUE: 正在运行   FALSE: 不在运行状态
 */
BOOL_T app_dimmer_is_local_music_open(VOID_T);


/**
 * @brief   本地音乐dp数据解析
 *
 * @param[in]   music_data  music dp data
 * @param[in]   len         dp data str len
 * @param[out]  p_ctrl      music control data
 * @param[out]  p_switch    music switch status
 * 
 * @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_local_music_dp_data_ananlyse(IN UCHAR_T *music_data, IN USHORT_T len,
                                                    OUT DIMMER_LOCAL_MUSIC_CTRL_T *p_ctrl, OUT BOOL_T *p_switch);


/**
 * @brief   本地音乐dp数据组合
 * 
 * @param[in]   p_ctrl          music control data
 * @param[in]   music_switch    music switch status
 * @param[out]  p_str_out       music dp str data
 * @param[out]  p_str_len       dp data str len
 * 
 * @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_local_music_dp_data_compose(IN DIMMER_LOCAL_MUSIC_CTRL_T *p_ctrl, IN BOOL_T music_switch,
                                                   OUT UCHAR_T *p_str_out, OUT USHORT_T *p_str_len);

                                            
#endif

#if defined(ENABLE_DIMMER_REAL_MUSIC) && (ENABLE_DIMMER_REAL_MUSIC)
/**
 * @brief Real-time music data analysis
 *
 * @param[in]   music_data  dp data str
 * @param[out]  p_ctrl      music control data
 * 
 * @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_real_music_dp_analyse(IN UCHAR_T *music_data, OUT DIMMER_REAL_MUSIC_CTRL_T *real_music_param);


/**
 * @brief   获取音乐实时
 *
 * @param[in]   none
 *
 */
VOID app_dimmer_get_real_music_color(COLOR_HSV_T *music_color);


#endif

#ifdef __cplusplus
}
#endif/* __cplusplus */



#endif /*__LIGHT_DIMMER_MUSIC_H__*/