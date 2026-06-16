#ifndef _BLE_APP_CORE_H_
#define _BLE_APP_CORE_H_

#include "ble_config.h"
#include "ble_api_5_x.h"
#include "stdint.h"

#define CFG_LE_PORT_CLI    1
#define LE_WAIT_FOREVER    0xFFFFFFFFU
#define LE_NO_WAIT         0U
#define ACT_IDX_UNVAILD   0xFFU

typedef enum{
	LE_MSG_ADV_CREATE,
	LE_MSG_ADV_SET_DATA,
	LE_MSG_ADV_SET_SCAN_RSP,
	LE_MSG_ADV_START,
	LE_MSG_ADV_STOP,

	LE_MSG_SEND_SCAN_START,
	LE_MSG_SEND_SCAN_STOP,

	LE_MSG_SEND_NOTIFY_MSG,
	LE_MSG_SEND_INDICATE_MSG,
	LE_MSG_SEND_DISCONN_MSG,
	LE_MSG_SEND_CONN_UPDATE_PARAM_MSG,
	LE_MSG_SEND_MTU_EXCHANGE,

	LE_MSG_STACK_INIT_EVENT,
	LE_MSG_CONN_EVENT,
	LE_MSG_DISCONN_EVENT,
	LE_MSG_ADV_START_EVENT,
	LE_MSG_ADV_STOP_EVENT,
	LE_MSG_ADV_DELETE_EVENT,
	LE_MSG_SCAN_START_EVENT,
	LE_MSG_SCAN_STOP_EVENT,
	LE_MSG_SCAN_REPORT_EVENT,
	LE_MSG_CONN_NOTIFY_CMP_EVENT,
	LE_MSG_SEND_INDICATE_CMP_EVENT,
	LE_MSG_CONN_UPDATE_EVENT,
	LE_MSG_WRITE_EVENT,
	LE_MSG_READ_EVENT,
	LE_MSG_ERROR_EVENT,
}LE_MSG_TYPE;

typedef enum{
	LE_SS_ADV_IDLE,
	LE_SS_ADV_DELETE,
	LE_SS_ADV_CREATED,
	LE_SS_ADV_SET_DATA,
	LE_SS_ADV_SET_SCAN_RSP,
	LE_SS_ADV_STARTED,
	LE_SS_ADV_START,
	LE_SS_ADV_STOP,
}LE_STATE_SCHEDULER;  ///State scheduler

typedef struct{
	uint8_t type;
	uint8_t le_channel;
	uint16_t operation;
	uint16_t param1;
	uint16_t param2;
	void* msg;
}le_msg_t;

typedef enum{
	LE_EVT_READY,
	LE_EVT_ADV_STATED,
	LE_EVT_ADV_STOP,
	
	LE_EVT_ADV_UPDATA,

	LE_EVT_CONNECTED,
	LE_EVT_DISCONNECTED,
	LE_EVT_CONN_UPPARAM,
	LE_EVT_CONN_MTU_SIZE,
	LE_EVT_ATT_READ,
	LE_EVT_ATT_WRITE,
	LE_EVT_ATT_NOTIFY_CFM,
	LE_EVT_ATT_INDICATE_CFM,

	LE_EVT_ATT_NOTIFY_EN_NOTICE,
	LE_EVT_ATT_INDICATE_EN_NOTICE,

	LE_EVT_MAX
}le_evt_type;


typedef struct{
	uint8_t is_cb_le_free;
	uint16_t data_len;
	uint8_t data[1];
}le_con_ind_nty_t;

typedef struct{
	uint8_t is_cb_le_free;
	uint16_t data_len;
	uint8_t data[1];
}le_adv_data_t;

typedef struct{
	uint16_t intv_min;
	uint16_t intv_max;
	uint16_t latency;
	uint16_t sup_to;
}le_con_app_updata_param_t;

typedef struct
{
	/// Peer address type
	uint8_t peer_addr_type;
	/// Peer BT address
	uint8_t peer_addr[6];
	/// Connection interval
	uint16_t con_interval;
	/// Connection latency
	uint16_t con_latency;
	/// Link supervision timeout
	uint16_t sup_to;
}le_conn_ind_t;

extern int le_adv_start(int idx,adv_param_t g_adv_param);
extern int le_adv_set_data(int le_idx,adv_param_t g_adv_param);
extern int le_adv_stop(int le_idx);
extern int le_scan_start(scan_param_t g_scan);
extern int le_scan_stop(void);
extern int le_disconnect(uint8_t le_idx,uint8_t reason);
extern void le_gap_addr_set(const uint8_t*le_addr);
extern void le_gap_addr_get(uint8_t*le_addr);
extern int le_connect_update_param(uint8_t le_idx,uint16_t intv_min, uint16_t intv_max,
					uint16_t latency, uint16_t sup_to);
extern int le_svr_send_ind_value(uint16_t hdl,uint8_t *data,uint16_t data_len);
extern int le_svr_send_ntf_value(uint16_t hdl,uint8_t *data,uint16_t data_len);
extern int le_svr_att_val_set(uint16_t hdl,uint8_t *data,uint16_t data_len);
extern uint8 le_adv_find_le_idx_handle(uint8 act_idx);
extern uint8 le_adv_find_act_idx_handle(uint8 le_idx);
extern void ble_app_event_handler(le_msg_t *le_msg);
#endif

