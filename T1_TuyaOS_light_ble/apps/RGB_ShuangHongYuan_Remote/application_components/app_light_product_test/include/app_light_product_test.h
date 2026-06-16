/**
 * @file app_light_product_test.h
 * @author www.tuya.com
 * @brief app_light_product_test module is used to process light products test
 * @version 0.1
 * @date 2023-02-14
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __APP_LIGHT_PRODUCT_TEST_H__
#define __APP_LIGHT_PRODUCT_TEST_H__

#include "tuya_cloud_types.h"
#include "app_light_product_classic_test.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*********************** macro define ***********************
***********************************************************/
/// Production detected signal weak judge value
#define AUZ_TEST_WEAK_SIGNAL -60


/***********************************************************
********************** typedef define **********************
***********************************************************/

/***********************************************************
******************* function declaration *******************
***********************************************************/
/**
 * @brief           进入产测模式
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_enter_prod_test(VOID_T);

/**
 * @brief           产测时未授权显示 （闪烁）
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_prod_test_unauthorized(VOID_T);

/**
 * @brief            产测时信号弱显示  (呼吸+闪烁)
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_prod_test_weak_signal(VOID_T);

/**
 * @brief             成品产测 - 灯光无限循环呼吸
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_prod_start_cycle_breath_test(VOID_T);

/**
 * @brief         响应外部触发(按键，遥控器)，做出常亮 3S 的动作
 *                如果3S内接收到多次触发，颜色会以一定顺序做循环，并重新计时
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_prod_test_response_ext_trigger(VOID_T);

/**
 * @brief         响应外部触发(红外遥控器)，按照产测需求进行颜色循环
 *                
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_prod_test_response_ir_trigger(VOID_T);

/**
 * @brief           当前是否处于产测模式
 *
 * @param  none
 *
 * @return  TRUE: 正处于产测模式  FALSE:非产测模式
 */
BOOL_T app_light_is_prod_test_running(VOID_T);

#if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
/**
 * @brief        夜灯测试配置
 *
 * @param[in] :   enable  TRUE: enable  FALSE: disable
 * @param[in] :   pin     GPIO pin
 * @param[in] :   lv      GPIO level
 *
 * @return none
 */
VOID_T app_light_prod_cfg_night_test_param(BOOL_T enable, UCHAR_T pin, BOOL_T lv);


/**
 * @brief        产测设置夜灯使能状态
 *
 * @param[in] :   en     TRUE: enable  FALSE: disable
 *
 * @return none
 */
VOID_T app_light_prod_set_night_enable(BOOL_T en);

/**
 * @brief        产测控制夜灯
 *
 * @param[in] :  state     TRUE: open  FALSE: close
 *
 * @return none
 */
VOID_T app_light_prod_ctrl_night(BOOL_T state);
#endif

#if defined (ENABLE_COLOR_TEMPER_MIX) && (ENABLE_COLOR_TEMPER_MIX)
/**
 * @brief        产测设置混光类型
 *
 * @param[in] type： 混光类型
 *
 * @return none
 */
VOID_T app_light_prod_set_mix_type(LIGHT_MIX_TYPE_E type);


/**
 * @brief     获取产测混光类型
 *
 * @param[in] none
 *
 * @return LIGHT_MIX_TYPE_E
 */
LIGHT_MIX_TYPE_E app_light_prod_get_mix_type(VOID_T);

#endif

#ifdef __cplusplus
}
#endif

#endif /* __APP_LIGHT_PRODUCT_TEST_H__ */
