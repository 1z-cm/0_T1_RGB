/**
 * @file ty_app_lig_evt_dev_ctrl.h
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-09-04
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __TY_APP_LIG_EVT_DEV_CTRL_H__
#define __TY_APP_LIG_EVT_DEV_CTRL_H__

#include "tuya_cloud_types.h"
#include "ty_app_lig_module.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*********************** macro define ***********************
***********************************************************/


/***********************************************************
********************** typedef define **********************
***********************************************************/


/***********************************************************
******************* function declaration *******************
***********************************************************/
/**
 * @brief        停止模式显示
 *
 * @param   none
 *
 * @return none
 */
VOID_T ty_app_lig_stop_dev_show(VOID_T);

/**
 * @brief        设备开关控制
 *
 * @param[in] :   state 开关状态 TRUE-开 FALSE-关
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_ctrl_switch(BOOL_T state);

/**
 * @brief        选择模式恢复显示
 *
 * @param   mode                 工作模式
 * @param   paint_shade_tm_ms    调光调色渐变时间 
 *                               APP_PAINT_SHADE_DEF_TIME 使用默认的调光调色渐变时间
 *
 * @return none
 */
VOID_T ty_app_lig_recover_mode_show(LIGHT_MODE_E mode, UINT_T shade_time_ms);

#ifdef __cplusplus
}
#endif

#endif /* __TY_APP_LIG_EVT_DEV_CTRL_H__ */
