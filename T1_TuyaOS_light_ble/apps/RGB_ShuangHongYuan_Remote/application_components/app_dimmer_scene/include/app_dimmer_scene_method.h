/**
 * @file app_dimmer_scene_method.h
 * @author www.tuya.com
 * @brief app_dimmer_scene_method module is used to 管理在灯带的各种值计算
 * @version 0.1
 * @date 2023-02-01
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __APP_DIMMER_SCENE_METHOD_H__
#define __APP_DIMMER_SCENE_METHOD_H__

#include "tuya_cloud_types.h"
#include "tdu_light_types.h"
#include "tuya_app_config.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef union{
    USHORT_T SceneSpeed;
    UCHAR_T  SceneByte[2];
} LIGHT_SCENE_SPEED_SAVE_T;

typedef unsigned int DIMMER_SCENE_SPEED_CMD;
#define DIMMER_SCENE_SPEED_ADD      0
#define DIMMER_SCENE_SPEED_SUB      1
#define DIMMER_SCENE_SPEED_SET      2
#define DIMMER_SCENE_SPEED_LOOP     3

/**
 * @brief: scene speed data write
 * @param {none}
 * @attention: this function write scene speed data.
 * @retval: none
 */
OPERATE_RET app_dimmer_scene_write_speed_data(IN USHORT_T data);

/**
 * @brief: ir get scene speed
 * @param {none}
 * @attention: this function read cycle time data.
 * @retval: none
 */
OPERATE_RET app_dimmer_scene_method_get_current_speed(OUT USHORT_T *speed);

/**
* @brief 场景速度转换
*
* @param[in] mode
* @param[in] speed 
* @return 场景速度百分比
*/
VOID_T app_dimmer_scene_method_param_init(VOID_T);

/**
 * @brief        获取下一个步进速度
 *             1. 速度范围：1.5s ~ 10s
 * 
 * @param[in]    cmd: DIMMER_SCENE_SPEED_ADD: 加速
 * @param[in]    cmd: DIMMER_SCENE_SPEED_SET: 设置
 * 
 * @return       下一个步进速度
 */
USHORT_T app_dimmer_scene_method_get_next_step_speed(DIMMER_SCENE_SPEED_CMD cmd);

/**
 * @brief        获取当前速度百分比
 * 
 * @param[in]    null
 * 
 * @return       当前速度百分比
 */
UCHAR_T app_dimmer_scene_method_get_current_speed_precent(VOID_T);

/**
 * @brief            设置场景模式运行速度
 *
 * @param[in] : cmd      设置命令字
 * @param[in] : para    refer to cmd type
 *                      cmd:DIMMER_SCENE_SPEED_ADD/ DIMMER_SCENE_SPEED_SUB
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_scene_single_step_change_speed(DIMMER_SCENE_SPEED_CMD cmd);

/**
 * @brief            红外本地场景运行速度循环调节
 *
 * @param[in] : cmd      设置命令字
 * @param[in] : para    refer to cmd type
 *                      cmd:DIMMER_SCENE_SPEED_ADD/ DIMMER_SCENE_SPEED_SUB
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_scene_single_step_change_speed_loop(VOID_T);

/**
 * @brief: scene speed data earse
 * @param {none}
 * @attention: this function earse scene data.
 * @retval: none
 */
OPERATE_RET app_dimmer_scene_speed_data_erase(VOID);

#ifdef __cplusplus
}
#endif

#endif /* __APP_DIMMER_SCENE_METHOD_H__ */
