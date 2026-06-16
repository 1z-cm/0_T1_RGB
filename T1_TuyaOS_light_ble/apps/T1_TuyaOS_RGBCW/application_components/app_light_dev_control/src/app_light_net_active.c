/**
 * @file app_light_net_indicate.c
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-02-03
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */
#include "tuya_app_config.h"
#include "ty_sys.h"

#if defined(ENABLE_LIGHT_NET_ACTIVE_RECORD) && (ENABLE_LIGHT_NET_ACTIVE_RECORD)    

#include "app_light_net_active.h"
/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/

/***********************************************************
***********************variable define**********************
***********************************************************/

/***********************************************************
***********************function define**********************
***********************************************************/
/**
 * @brief      应用端获取设备激活状态
 *
 * @param[in]  none
 *
 * @return True：is active  False: is not active
 */
BOOL_T app_read_dev_active_status(VOID_T)
{
    BOOL_T is_active = FALSE;

    tbl_light_read_data(LIG_KEY_ACTIVE, (UCHAR_T *)&is_active, SIZEOF(BOOL_T));

    return is_active;
}


/**
 * @brief      应用端保存设备激活状态
 *
 * @param[in]  active_status
 *
 * @return none
 */
VOID_T app_save_dev_active_status(BOOL_T active_status)
{
    OPERATE_RET rt = OPRT_OK;
    BOOL_T save_active = FALSE;

    save_active = active_status;

    rt = tbl_light_write_data(LIG_KEY_ACTIVE, (UCHAR_T *)&save_active, SIZEOF(BOOL_T));
    if (OPRT_OK != rt) {
        TAL_PR_ERR("active status save err: %d!", rt);
    }

    return;
}


/**
 * @brief      应用端清除设备激活状态
 *
 * @param[in]  none
 *
 * @return none
 */
VOID_T app_clear_dev_active_status(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    BOOL_T save_active = FALSE;

    rt = tbl_light_write_data(LIG_KEY_ACTIVE, (UCHAR_T *)&save_active, SIZEOF(BOOL_T));
    if (OPRT_OK != rt) {
        TAL_PR_ERR("active status save err: %d!", rt);
    }

    return;
}

#endif


