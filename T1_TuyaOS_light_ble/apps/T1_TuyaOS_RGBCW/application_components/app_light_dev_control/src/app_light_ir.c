/**
* @file app_light_ir.c
* @author www.tuya.com
* @brief app_light_ir module is used to 
* @version 0.1
* @date 2023-12-28
*
* @copyright Copyright (c) tuya.inc 2023
*
*/
#include "tuya_app_config.h"
#include "ty_sys.h" 
#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
#include "tdl_ir_dev_manage.h"
#include "app_light_ir.h"

/***********************************************************
*************************micro define***********************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef struct {
  IR_DEV_CFG_T *dev;
  UINT16_T custom_code;
  LIGHT_IR_CMD_FUNC_T *cmd_func_table;
  UCHAR_T table_nums;
  USHORT_T count_down[IR_COUNT_DOWN_MAX_NUM];
} LIGHT_IR_CFG_T; 

/***********************************************************
***********************variable define**********************
***********************************************************/
LIGHT_IR_CFG_T g_cfg = {.custom_code = 0,
                      .dev = NULL,
                      .cmd_func_table = NULL,
                      .table_nums = 0,};
IR_HANDLE_T g_ir_handle = NULL;
APP_LIG_IR_FUN_CB g_app_lig_ir_fun_cb = NULL;
IR_USER_CFG_U g_ir_user_cfg = {0};

/***********************************************************
***********************function define**********************
***********************************************************/

/**
* @brief 根据红外命令码查找功能
*
* @param[in] cmd 红外命令码
* @return 功能函数id
*/
STATIC CHAR_T __find_func_id(UINT8_T cmd)
{
  if (g_cfg.cmd_func_table == NULL || g_cfg.table_nums == 0) {
    return -1;
  }

  LIGHT_IR_CMD_FUNC_T *p_finder = g_cfg.cmd_func_table;
  for (UCHAR_T i = 0; i < g_cfg.table_nums; i++) {
    if (p_finder->cmd == cmd) {
      return p_finder->func;
    }
    p_finder++;
  }
  return -1;
}

/**
* @brief 红外底层接收回调
*
* @param[in] is_frame_finish 
* @param[in] recv_data 
* @return 
*/
STATIC VOID __app_ir_recv_cb(UINT8_T is_frame_finish, IR_DATA_U *recv_data)
{
  if (is_frame_finish > 0 || recv_data->nec_data.repeat_cnt > 0) {
    return;
  }

  if (recv_data->nec_data.addr != g_cfg.custom_code) {
    TAL_PR_DEBUG("nec addr different %d %d", recv_data->nec_data.addr, g_cfg.custom_code);
    return;
  }

  CHAR_T result = __find_func_id((recv_data->nec_data.cmd >> 8));

  if (result != -1 && (NULL != g_app_lig_ir_fun_cb)) {
      g_app_lig_ir_fun_cb(LIG_IR_SHORT, result);
  } else {
      TAL_PR_ERR("not find func ir cmd %02x", (recv_data->nec_data.cmd >> 8));
  }
    TAL_PR_NOTICE("ir cmd %02x", (recv_data->nec_data.cmd >> 8));
}

/**
* @brief 获取红外倒计时功能时间
*
* @param[in] indx 0 - 3 
* @param[in] time_min 倒计时时间 分钟
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET app_light_ir_get_count_down_time(UCHAR_T indx, USHORT_T *time_min)
{
  if (indx >= IR_COUNT_DOWN_MAX_NUM) {
    return OPRT_INVALID_PARM;
  }
  memcpy(time_min, &g_cfg.count_down[indx], SIZEOF(USHORT_T));

  return OPRT_OK;
}

/**
* @brief 设置红外倒计时功能时间
*
* @param[in] indx 0 - 3 
* @param[in] time_min 倒计时时间 分钟
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET app_light_ir_set_count_down_time(UCHAR_T indx, USHORT_T time_min)
{
  if (indx >= IR_COUNT_DOWN_MAX_NUM) {
    return OPRT_INVALID_PARM;
  }
  g_cfg.count_down[indx] = time_min;
  return OPRT_OK;
}

UCHAR_T get_ir_light_key_type(VOID)
{
    return g_ir_user_cfg.key_type;
}


/**
 * @brief 红外用户设置注册
 * 
 * @param[in] ir_user_cfg 红外用户配置
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_ir_user_cfg_register(IN IR_USER_CFG_U ir_user_cfg)
{
    memcpy(&g_ir_user_cfg, &ir_user_cfg, SIZEOF(IR_USER_CFG_U));

    return OPRT_OK;
}

/**
 * @brief 获取红外用户设置
 * 
 * @param[out] ir_user_cfg 红外用户配置
 */
VOID app_light_ir_user_cfg_get(OUT IR_USER_CFG_U *ir_user_cfg)
{
    memcpy(ir_user_cfg, &g_ir_user_cfg, SIZEOF(IR_USER_CFG_U));
}

/**
* @brief 注册红外功能
*
* @param[in] table 红外命令码对应的功能表
* @param[in] nums 功能表数量
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET app_light_ir_cmd_func_register(LIGHT_IR_CMD_FUNC_T *table, UCHAR_T nums)
{
    TUYA_CHECK_NULL_RETURN(table, OPRT_INVALID_PARM);
    if (nums == 0) {
      return OPRT_INVALID_PARM;
    }

    g_cfg.cmd_func_table = table;
    g_cfg.table_nums = nums;

    return OPRT_OK;
}

/**
* @brief 红外参数注册
*
* @param[in] p_cfg 红外硬件参数
* @param[in] custom_code  用户码
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET app_light_ir_dev_cfg(IR_DEV_CFG_T *p_cfg, UINT16_T custom_code)
{
  TUYA_CHECK_NULL_RETURN(p_cfg, OPRT_INVALID_PARM);
  if (NULL == g_cfg.dev) {
    g_cfg.dev = tal_malloc(SIZEOF(IR_DEV_CFG_T));
    TUYA_CHECK_NULL_RETURN(g_cfg.dev, OPRT_MALLOC_FAILED);
  }
  memcpy(g_cfg.dev, p_cfg, SIZEOF(IR_DEV_CFG_T));

  g_cfg.custom_code = custom_code;
  return OPRT_OK;
}

/**
* @brief 红外初始化
*
* @param[in] fun_cb 红外触发功能处理回调
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET app_light_ir_init(APP_LIG_IR_FUN_CB fun_cb)
{
    OPERATE_RET rt;
#if defined(LIGHT_IR_TASK_SIZE)
    UINT32_T stack_size = LIGHT_IR_TASK_SIZE;
#else
    UINT32_T stack_size = 1024;
#endif

    if (NULL == g_cfg.dev) {
        TAL_PR_ERR("NULL dev cfg");
        return OPRT_COM_ERROR;
    }

    TUYA_CALL_ERR_RETURN(tdl_ir_dev_find(LIGHT_DEV_NAME, &g_ir_handle));

    tdl_ir_config(g_ir_handle, IR_CMD_RECV_TASK_STACK_SET, &stack_size);

    TUYA_CALL_ERR_RETURN(tdl_ir_dev_open(g_ir_handle, g_cfg.dev));

    tdl_ir_config(g_ir_handle, IR_CMD_RECV_CB_REGISTER, __app_ir_recv_cb);

    if (NULL != fun_cb) {
        g_app_lig_ir_fun_cb = fun_cb;
    }

    tal_free(g_cfg.dev); g_cfg.dev = NULL;

    return OPRT_OK;
}

#endif
