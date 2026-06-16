#include "rwip_config.h"

#if (BLE_COMM_SERVER)

#include "gap.h"
#include "common_utils.h"
#include "kernel_mem.h"
#include "comm.h"
#include "comm_task.h"
#include "kernel_msg.h"
#include "prf.h"
#include "ble.h"
#include "ble_pub.h"
#include "ble_ui.h"
#include "app_ble.h"
#include "ble_api_5_x.h"
#include "common_math.h"

static uint8_t bk_ble_ntf_val(struct bk_ble_env_tag* ble_env,struct bk_ble_ntf_upd_req const *param)
{
	common_buf_t *p_buf = NULL;
	uint8_t status = COMMON_BUF_ERR_NO_ERROR;

	status = common_buf_alloc(&p_buf,GATT_BUFFER_HEADER_LEN,param->length,GATT_BUFFER_TAIL_LEN);

	if (status == COMMON_BUF_ERR_NO_ERROR) {
		common_buf_copy_data_from_mem(p_buf,param->value,param->length);
		status = gatt_srv_event_send(param->conidx, ble_env->user_lid,GATT_NOTIFY, GATT_NOTIFY,
									(ble_env->start_hdl + param->att_id), p_buf);
		common_buf_release(p_buf);
	} else {
		status = GAP_ERR_INSUFF_RESOURCES;
	}
	return status;
}

static uint8_t bk_ble_ind_val(struct bk_ble_env_tag* ble_env,struct bk_ble_ind_upd_req const *param)
{
	common_buf_t *p_buf = NULL;
	uint8_t status = COMMON_BUF_ERR_NO_ERROR;

	status = common_buf_alloc(&p_buf,GATT_BUFFER_HEADER_LEN,param->length,GATT_BUFFER_TAIL_LEN);

	if (status == COMMON_BUF_ERR_NO_ERROR) {
		common_buf_copy_data_from_mem(p_buf,param->value,param->length);
		status = gatt_srv_event_send(param->conidx,ble_env->user_lid,GATT_INDICATE,GATT_INDICATE,
									(ble_env->start_hdl + param->att_id), p_buf);
		common_buf_release(p_buf);
	} else {
		status = GAP_ERR_INSUFF_RESOURCES;
	}
	return status;
}

static int bk_ble_ntf_upd_req_handler(kernel_msg_id_t const msgid,
										struct bk_ble_ntf_upd_req const *param,
										kernel_task_id_t const dest_id,
										kernel_task_id_t const src_id)
{
	int msg_status = KERNEL_MSG_CONSUMED;
	struct bk_ble_env_tag *ble_env = NULL;
	// retrieve handle information
	prf_data_t *ble_prf = prf_data_get_by_prf_task(dest_id);

	if (ble_prf) {
		ble_env = (struct bk_ble_env_tag*)ble_prf->p_env;

		bk_ble_ntf_val(ble_env, param);
		msg_status =  KERNEL_MSG_CONSUMED;
	}
	return msg_status;
}

static int bk_ble_ind_upd_req_handler(kernel_msg_id_t const msgid,
										struct bk_ble_ind_upd_req const *param,
										kernel_task_id_t const dest_id,
										kernel_task_id_t const src_id)
{
	int msg_status = KERNEL_MSG_CONSUMED;
	struct bk_ble_env_tag* ble_env = NULL;
	// retrieve handle information
	prf_data_t *ble_prf = prf_data_get_by_prf_task(dest_id);

	if (ble_prf) {
		ble_env = (struct bk_ble_env_tag*)ble_prf->p_env;

		bk_ble_ind_val(ble_env, param);
		msg_status =  KERNEL_MSG_CONSUMED;
	}
	return msg_status;
}

/// Default State handlers definition
const struct kernel_msg_handler bk_ble_default_handler[] =
{
	{BK_BLE_NTF_UPD_REQ,		(kernel_msg_func_t) bk_ble_ntf_upd_req_handler},
	{BK_BLE_IND_UPD_REQ,		(kernel_msg_func_t) bk_ble_ind_upd_req_handler},
};

void comm_task_init(struct kernel_task_desc *task_desc, kernel_state_t *state)
{
	// Get the address of the environment
	task_desc->msg_handler_tab = bk_ble_default_handler;
	task_desc->msg_cnt = ARRAY_LEN(bk_ble_default_handler);
#if (BLE_HL_MSG_API)
	task_desc->state = NULL;
	task_desc->idx_max = BLE_CONN_IDX_MAX;
#endif
}

#endif
