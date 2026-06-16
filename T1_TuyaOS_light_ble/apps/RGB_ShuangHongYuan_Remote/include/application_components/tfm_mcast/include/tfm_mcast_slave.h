/**
 * @file tfm_mcast_slave.h
 * @brief TUYA multicast slave include
 * @version 0.1
 * @date 2022-03-07
 *
 * @copyright Copyright 2019-2021 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TFM_MCAST_SLAVE_H__
#define __TFM_MCAST_SLAVE_H__

#include "tuya_cloud_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
*********************** macro define ***********************
***********************************************************/

/***********************************************************
********************** typedef define **********************
***********************************************************/
/**
 * @brief control command callback
 *
 * @param[in] data handle data
 * @param[in] date_len handle data length
 *
 */
typedef OPERATE_RET(*MCAST_SLAVE_CMD_HANDLE_CB)(BYTE_T *data, UINT_T date_len);

/***********************************************************
******************* function declaration *******************
***********************************************************/
/**
 * @brief multicast slave init
 *
 * @param[in] cb ctrl command callback
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tfm_mcast_slave_init(MCAST_SLAVE_CMD_HANDLE_CB cb);

/**
 * @brief reg multicast control command callback
 *
 * @param[in] cb callback
 *
 */
VOID tfm_slave_reg_ctrl_cb(MCAST_SLAVE_CMD_HANDLE_CB cb);


/**
 * @brief multicast slave deinit
 *
 */
VOID tfm_mcast_slave_deinit(void *args);

/**
 * @brief dump slave ctrl info
 *
 */
VOID tfm_mcast_dump_slave_info(VOID);

/**
 * @brief clear slave group data
 *
 */
VOID tfm_mcast_slave_clear_group_data(VOID);


#ifdef __cplusplus
}
#endif
#endif //__TFM_MCAST_SLAVE_H__

