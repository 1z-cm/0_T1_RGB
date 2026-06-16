/**
 * @file app_light_mode.c
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-01-28
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#include "tuya_app_config.h"
#include "ty_sys.h"

#include "tdu_light_types.h"

#include "tbs_light_color_converter.h"


#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
#include "tbl_light_matter.h"
#endif

#include "app_light_mode.h"

/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/


/***********************************************************
***********************variable define**********************
***********************************************************/
STATIC LIGHT_MODE_E sg_light_memory_mode;
STATIC LIGHT_MODE_E sg_light_running_mode;
/***********************************************************
***********************function define**********************
***********************************************************/
#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
/**
 * @brief  模式 flash 数据写入
 *
 * @param[in] args
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC VOID __app_light_mode_save_cb(CHAR_T *p_key, VOID_T *args)
{
    OPERATE_RET rt = OPRT_OK;
    UINT32_T save_mode = 0;

    save_mode = (UINT32_T)sg_light_memory_mode;

    rt = tbl_light_write_data(LIG_KEY_MODE, (UCHAR_T *)&save_mode, SIZEOF(UINT32_T));
    if (OPRT_OK != rt) {
        TAL_PR_ERR("light write mode err: %d!", rt);
    }

    return;
}

STATIC LIGHT_MODE_E __app_light_get_storage_mode(VOID_T)
{
    LIGHT_MODE_E tmp_mode = LIGHT_MODE_INVALID;
    UINT32_T read_mode = 0, read_len = 0;

    read_len = tbl_light_read_data(LIG_KEY_MODE, (UCHAR_T *)&read_mode, SIZEOF(UINT32_T));
    if(read_len > 0) {
        tmp_mode = (LIGHT_MODE_E)read_mode;
        
        if(tmp_mode >= LIGHT_MODE_NUM) {
            TAL_PR_WARN("read mode:%d over mode num:%d set default mode", tmp_mode, LIGHT_MODE_NUM);
            tmp_mode = LIGHT_MODE_INVALID;
        }
    }else {
        TAL_PR_DEBUG("read memory mode err");
    }

    return tmp_mode;
}
#endif

/**
 * @brief       照明模式初始化
 *
 * @param[in]   VOID
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_mode_init(VOID_T)
{   
    OPERATE_RET rt = OPRT_OK;

    sg_light_memory_mode  = app_light_get_default_mode();

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    LIGHT_MODE_E storage_mode = LIGHT_MODE_INVALID;

    TUYA_CALL_ERR_RETURN(tbl_light_create_write_timer(LIG_KEY_MODE, __app_light_mode_save_cb, NULL));

    storage_mode  = __app_light_get_storage_mode();
    if(LIGHT_MODE_INVALID == storage_mode) {
        TAL_PR_INFO("start write mode timer");
        /*update storage mode*/
        TUYA_CALL_ERR_RETURN(tbl_light_start_write_timer(LIG_KEY_MODE));
    }else {
        sg_light_memory_mode = storage_mode;
    }
#endif

    sg_light_running_mode = LIGHT_MODE_INVALID;

    TAL_PR_INFO("app light mode init OK");

    return rt;
}

/**
 * @brief          设置模式
 *
 * @param[in] : mode          设置的模式
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_mode(LIGHT_MODE_E mode)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    OPERATE_RET rt = OPRT_OK;

    TY_APP_PARAM_CHECK(mode < LIGHT_MODE_NUM);

    TUYA_CALL_ERR_LOG(tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp));

    if (LIGHT_MODE_WHITE == mode && !((tp & LIGHT_C_BIT)||(tp & LIGHT_W_BIT))) {
        TAL_PR_ERR("don't support white mode!");
        return OPRT_COM_ERROR;
    }

    if (LIGHT_MODE_COLOR == mode && !((tp & LIGHT_R_BIT)||(tp & LIGHT_G_BIT)||(tp & LIGHT_B_BIT))) {
        TAL_PR_ERR("don't support color mode!");
        return OPRT_COM_ERROR;
    }

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    if(sg_light_memory_mode != mode) {
        tbl_light_start_write_timer(LIG_KEY_MODE);
    }
#endif

    /* upload */
    TUYA_CALL_ERR_LOG(app_light_upload_mode(mode, FALSE)); 

    sg_light_running_mode = mode;
    sg_light_memory_mode  = mode;

    TAL_PR_DEBUG("set mode:%d", mode);

    return OPRT_OK;
}


/**
 * @brief          设置模式(强制上报)
 *
 * @param[in] : mode          设置的模式
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_mode_force(LIGHT_MODE_E mode)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    OPERATE_RET rt = OPRT_OK;
    TAL_PR_NOTICE("mode=%d", mode);
    TY_APP_PARAM_CHECK(mode < LIGHT_MODE_NUM);

    TUYA_CALL_ERR_LOG(tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp));

    if (LIGHT_MODE_WHITE == mode && !((tp & LIGHT_C_BIT)||(tp & LIGHT_W_BIT))) {
        TAL_PR_ERR("don't support white mode!");
        return OPRT_COM_ERROR;
    }

    if (LIGHT_MODE_COLOR == mode && !((tp & LIGHT_R_BIT)||(tp & LIGHT_G_BIT)||(tp & LIGHT_B_BIT))) {
        TAL_PR_ERR("don't support color mode!");
        return OPRT_COM_ERROR;
    }

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    if(sg_light_memory_mode != mode) {
        tbl_light_start_write_timer(LIG_KEY_MODE);
    }
#endif

    /* upload */
    TUYA_CALL_ERR_LOG(app_light_upload_mode(mode, TRUE)); 

    sg_light_running_mode = mode;
    sg_light_memory_mode  = mode;

    TAL_PR_NOTICE("set mode:%d", mode);

    return OPRT_OK;
}



/**
 * @brief          设置模式(临时的，不会记忆该状态)
 *
 * @param[in] : mode          设置的模式
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_temporary_mode(LIGHT_MODE_E mode, BOOL_T is_need_upload)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    OPERATE_RET rt = OPRT_OK;

    TUYA_CALL_ERR_LOG(tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp));

    if (LIGHT_MODE_WHITE == mode && !((tp & LIGHT_C_BIT)||(tp & LIGHT_W_BIT))) {
        TAL_PR_ERR("don't support white mode!");
        return OPRT_COM_ERROR;
    }

    if (LIGHT_MODE_COLOR == mode && !((tp & LIGHT_R_BIT)||(tp & LIGHT_G_BIT)||(tp & LIGHT_B_BIT))) {
        TAL_PR_ERR("don't support color mode!");
        return OPRT_COM_ERROR;
    }

    if(TRUE == is_need_upload) {
        /* upload */
        TUYA_CALL_ERR_LOG(app_light_upload_mode(mode, FALSE));
    } 

    sg_light_running_mode = mode;

    return OPRT_OK;
}

/** 
 * @brief          获取记忆的模式
 *
 * @param[in] :    none
 *
 * @return         记忆的模式
 */
LIGHT_MODE_E app_light_get_memory_mode(VOID_T)
{
    return sg_light_memory_mode;
}

/** 
 * @brief          获取当前模式
 *
 * @param[in] :    none
 *
 * @return         当前模式
 */
LIGHT_MODE_E app_light_get_running_mode(VOID_T)
{
    return sg_light_running_mode;
}

/** 
 * @brief          获取默认模式
 *
 * @param[in] :    none
 *
 * @return         默认模式
 */
LIGHT_MODE_E app_light_get_default_mode(VOID_T)
{
    LIGHT_CTRL_HANDLE handle = NULL;
    LIGHT_HSVBT_T hsvbt = {0,0,0,0,0};    

    /*get default color*/
    tbs_light_color_converter_find(LIGHT_DEV_NAME, &handle);
    tbs_light_default_color_convert_hsvbt(handle, &hsvbt);

    /*get default mode*/
    return ((hsvbt.val) ? LIGHT_MODE_COLOR : LIGHT_MODE_WHITE);
}

/**
 * @brief       上报模式数据
 *
 * @param[in]   mode    模式
 * @param[in]   is_force 是否强制上报
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_upload_mode(LIGHT_MODE_E mode, BOOL_T is_force)
{
    TY_APP_PARAM_CHECK(mode < LIGHT_MODE_NUM);

#if defined(LIGHT_MODE_DP) && (LIGHT_MODE_DP) 
    TY_OBJ_DP_S dp_obj_data = {0};

    dp_obj_data.dpid = LIGHT_MODE_DP;
    dp_obj_data.type = PROP_ENUM;
    dp_obj_data.value.dp_enum = mode;

    if(TRUE == is_force){
        dev_report_dp_json_async_force(NULL, &dp_obj_data, 1);
    }else{
        dev_report_dp_json_async(NULL, &dp_obj_data, 1);
    }
#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
    TBL_MATTER_ATTR_S attr_arry[3] = {0};
    UCHAR_T matter_upload_cnt = 0;
    MATTER_ENHANCDE_COLOR_MODE_E matter_color_mode = COLOR_MODE_EH_HS;
    
    attr_arry[0].cluster_id = ZCL_LIGHT_CUSTOM_CLUSTER_ID;
    attr_arry[0].attr_id = LIGHT_MODE_DP;
    attr_arry[0].p_data = &mode;
    attr_arry[0].data_size = SIZEOF(mode);
    matter_upload_cnt++;

    if (LIGHT_MODE_WHITE == mode || LIGHT_MODE_COLOR == mode) {
        if (LIGHT_MODE_WHITE == mode) {
            matter_color_mode = COLOR_MODE_EH_CT;
        }
        attr_arry[1].cluster_id = ZCL_COLOR_CONTROL_CLUSTER_ID;
        attr_arry[1].attr_id = ZCL_COLOR_CONTROL_COLOR_MODE_ATTRIBUTE_ID;
        attr_arry[1].p_data = &matter_color_mode;
        attr_arry[1].data_size = SIZEOF(matter_color_mode);
        matter_upload_cnt++;

        attr_arry[2].cluster_id = ZCL_COLOR_CONTROL_CLUSTER_ID;
        attr_arry[2].attr_id = ZCL_COLOR_CONTROL_ENHANCED_COLOR_MODE_ATTRIBUTE_ID;
        attr_arry[2].p_data = &matter_color_mode;
        attr_arry[2].data_size = SIZEOF(matter_color_mode);
        matter_upload_cnt++;
    }

    tbl_light_matter_report_attr(MATTER_ENDPOINT, attr_arry, matter_upload_cnt);
#endif
#endif
    return OPRT_OK;
}

#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
/**
 * @brief       matter 更新颜色模式
 *
 * @param[in]   mode    模式
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_matter_update_mode(MATTER_ENHANCDE_COLOR_MODE_E mode)
{
    TBL_MATTER_ATTR_S attr_arry[2] = {0};
    UCHAR_T matter_upload_cnt = 0;
    attr_arry[0].cluster_id = ZCL_COLOR_CONTROL_CLUSTER_ID;
    attr_arry[0].attr_id = ZCL_COLOR_CONTROL_COLOR_MODE_ATTRIBUTE_ID;
    attr_arry[0].p_data = &mode;
    attr_arry[0].data_size = SIZEOF(mode);
    matter_upload_cnt++;

    attr_arry[1].cluster_id = ZCL_COLOR_CONTROL_CLUSTER_ID;
    attr_arry[1].attr_id = ZCL_COLOR_CONTROL_ENHANCED_COLOR_MODE_ATTRIBUTE_ID;
    attr_arry[1].p_data = &mode;
    attr_arry[1].data_size = SIZEOF(mode);
    matter_upload_cnt++;
    tbl_light_matter_report_attr(MATTER_ENDPOINT, attr_arry, matter_upload_cnt);
    return OPRT_OK;
}

/**
 * @brief       获取matter颜色模式
 *
 * @param[in]   VOID_T
 * 
 * @return MATTER_ENHANCDE_COLOR_MODE_E
 */
MATTER_ENHANCDE_COLOR_MODE_E app_light_matter_get_mode(VOID_T) 
{
    OPERATE_RET rt;
    MATTER_ENHANCDE_COLOR_MODE_E mode;
    rt = tal_matter_attribute_read(MATTER_ENDPOINT, ZCL_COLOR_CONTROL_CLUSTER_ID, ZCL_COLOR_CONTROL_ENHANCED_COLOR_MODE_ATTRIBUTE_ID,(UINT8_T *)&mode, SIZEOF(mode));
    if (OPRT_OK != rt) {
        TAL_PR_ERR("get light matter mode fail");
    }
    return mode;
}
#endif

/**
 * @brief     同步当前模式数据
 *
 * @param  none
 * 
 * @return none
 */
VOID_T app_light_mode_syn(VOID)
{
    app_light_upload_mode(sg_light_running_mode, FALSE);
}

/**
 * @brief 清除模式数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_light_reset_mode(VOID_T)
{
    sg_light_memory_mode  = app_light_get_default_mode();
    sg_light_running_mode = app_light_get_default_mode();

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    tbl_light_cancel_write_timer(LIG_KEY_MODE);
    tbl_light_erase_data(LIG_KEY_MODE);
#endif

    return;
}