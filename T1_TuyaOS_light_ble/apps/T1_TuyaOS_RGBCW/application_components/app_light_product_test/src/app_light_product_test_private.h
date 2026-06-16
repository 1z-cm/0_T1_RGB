/**
 * @file app_light_product_test_private.h
 * @author www.tuya.com
 * @brief app_light_product_test_private module is used to dispaly product test private functions and structs
 * @version 0.1
 * @date 2023-02-17
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __APP_LIGHT_PRODUCT_TEST_PRIVATE_H__
#define __APP_LIGHT_PRODUCT_TEST_PRIVATE_H__

#include "tuya_cloud_types.h"
#include "app_light_product_test.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*********************** macro define ***********************
***********************************************************/


/***********************************************************
********************** typedef define **********************
***********************************************************/
typedef UINT_T LIG_PROD_TEST_STATUS_E;
#define PROD_TEST_IDLE                 0x00
#define PROD_TEST_READY                0x01
#define PROD_TEST_UNAUTHOR             0x02
#define PROD_TEST_WEAK_SIGNAL          0x03
#define PROD_TEST_CLASSIC_START        0x04
#define PROD_TEST_AGING_TESTING        0x05
#define PROD_TEST_CLASSIC_END          0x06
#define PROD_TEST_CYCLE_BREATH         0x07

#define VAL_BRIGHT_PCT_MIN                     0.01f   // minimum percentage: 1%
/***********************************************************
******************* function declaration *******************
***********************************************************/
/**
 * @brief   获取驱动支持的颜色通道
 *
 * @param   none
 *
 * @return LIGHT_DRV_COLOR_CH_E
 */
LIGHT_DRV_COLOR_CH_E app_get_drv_color_ways(VOID_T);

/**
 * @brief        设置显示的颜色
 *
 * @param[in] :   颜色通道
 * @param[in] :   颜色数值
 *
 * @return none
 */
VOID_T app_prod_test_set_color(UCHAR_T color_way, USHORT_T val);

/**
 * @brief       获取下一个通道的颜色最值
 *              通道顺序: off->r->g->b->c->w->r... 
 *              如果仅一个通道 则 on -> off
 *
 * @param[in] :  curr_way         当前颜色通道 (0 表示未初始化，下个通道则为起始通道) 
 * @param[out] : p_max            颜色最大值
 * @param[out] : p_min            颜色最小值
 *
 * @return  下一个颜色通道
 */
UCHAR_T app_get_next_color_way_val(UCHAR_T curr_way, OUT USHORT_T *p_max, OUT USHORT_T *p_min);

/**
 * @brief           设置成品产测状态
 *
 * @param   none
 *
 * @return LIG_PROD_TEST_STATUS_E   成品产测状态
 */
VOID_T app_light_set_product_test_state(LIG_PROD_TEST_STATUS_E state);

/**
 * @brief      获取成品产测状态
 *
 * @param   none
 *
 * @return LIG_PROD_TEST_STATUS_E   成品产测状态
 */
LIG_PROD_TEST_STATUS_E app_light_get_prod_test_state(VOID_T);

/**
 * @brief   前是否处于响应外部触发阶段
 *
 * @param   none
 *
 * @return  TRUE: 正响应外部触发   FALSE: 不处于响应外部触发
 */
BOOL_T app_is_response_ext_trigger(VOID_T);

/**
 * @brief   完成经典成品产测
 *
 * @param   none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_complete_classic_test(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __APP_LIGHT_PRODUCT_TEST_PRIVATE_H__ */
