/**
 * @file app_light_classic_product_test.h
 * @author www.tuya.com
 * @brief app_light_classic_product_test module is used to display classic product function
 * @version 0.1
 * @date 2023-02-21
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __APP_LIGHT_PRODUCT_CLASSIC_TEST_H__
#define __APP_LIGHT_PRODUCT_CLASSIC_TEST_H__

#include "tuya_cloud_types.h"
#include "tuya_app_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*********************** macro define ***********************
***********************************************************/
#ifndef LIG_KEY_PROD_TEST
#define LIG_KEY_PROD_TEST           "prod_test"
#endif

#define CLASSIC_REPEAT_ENTER_TEST_CNT                 3 //  如果连续进入产测次数超过三次，则可重新进入经典产测

/***********************************************************
********************** typedef define **********************
***********************************************************/
typedef struct {
    USHORT_T          cold_time;
    USHORT_T          warm_time;
    USHORT_T          rgb_time;
}AGING_TEST_CFG_T;

/***********************************************************
******************* function declaration *******************
***********************************************************/
#if defined(ENABLE_LIGHT_AGING_TEST) && (ENABLE_LIGHT_AGING_TEST) 
/**
 * @brief       去使能老化测试 (在启动经典成品产测前调用)
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_prod_disable_aging_test(VOID_T);

/**
 * @brief        老化测试配置
 *
 * @param[in] :   p_cfg     老化测试配置
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_prod_cfg_aging_test_param(AGING_TEST_CFG_T *p_cfg);
#endif

/**
 * @brief   经典成品产测是否已经完成
 *
 * @param   none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
BOOL_T app_light_is_prod_classic_test_finish(VOID_T);

/**
 * @brief              经典成品产测
 *          检测灯的基本功能-准备老化-开始老化-产测结束(常亮)
 *          如果老化过程中设备断电，下次上电后再次进入产测会从准备老化开始，不过老化时间会存储，存储间隔1min
 *          该产测结束后，理论上不会重复，如果用户想要重复进入，需额外调用接口清除状态。
 * @param   none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_prod_start_classic_test(VOID_T);

/**
 * @brief      清除成品产测状态
 * @param   none
 *
 * @return none
 */
VOID_T app_light_prod_reset_classic_test(VOID_T);

#if defined(ENABLE_LIGHT_REPEAT_CLASSIC_TEST) && (ENABLE_LIGHT_REPEAT_CLASSIC_TEST) 

/**
 * @brief  关闭可重复进入经典产测的入口
 *
 * @param  none
 *
 * @return none 
 */
VOID_T app_light_close_classic_test_repeat(VOID_T);

/**
 * @brief  累计进入产测的次数，如果进入产测次数超过 CLASSIC_REPEAT_ENTER_TEST_CNT
 *         则可重新进入经典产测。
 *
 * @param  none
 *
 * @return TRUE: 重新进入经典成品产测  FALSE: 不能重新进入经典成品产测
 */
BOOL_T app_light_is_repeat_prod_classic_test(VOID_T);

#endif

#ifdef __cplusplus
}
#endif

#endif /* __APP_LIGHT_PRODUCT_CLASSIC_TEST_H__ */