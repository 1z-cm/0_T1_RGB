#include "ble_app_core.h"
#include "ble_port.h"
#include "comm.h"
#include "string.h"
#include "stdlib.h"
#include "stdio.h"
#include "tkl_bluetooth_def.h"

typedef enum{
	LE_UNKNOW,
	LE_ADV_CREATE,
	LE_ADV_SET_DATA,
	LE_ADV_SET_SCAN_RSP,
	LE_ADV_START,
	LE_ADV_STOP,
}le_adv_fsm;

typedef struct{
	le_adv_fsm state;
	uint8_t le_idx;
	uint8_t act_idx;
	void* env;
}le_adv_ctx_t;

le_adv_ctx_t le_adv_ctx[BT_LE_ADV_NUM];

struct{
	unsigned char adv_idx;
	unsigned char connidx;
	unsigned char discflag;
	unsigned char channel_map;
	unsigned char adv_type;
	unsigned char  advDataLen;
	unsigned char  respDataLen;
	unsigned char  advData[MAX_ADV_DATA_LEN];
	unsigned char  respData[MAX_ADV_DATA_LEN];
	unsigned short adv_interval_min;
	unsigned short adv_interval_max;

	unsigned char scan_idx;
	unsigned short scan_intvl;
	unsigned short scan_wd;
}__attribute__((packed)) ble_port_env = {
	.adv_idx = 0xFF,
	.connidx = 0xFF,
	.discflag = 0,
	.channel_map = 7,
	.adv_type = 0,
	.adv_interval_min = 166,
	.adv_interval_max = 176,
	.advDataLen = 0,
	.respDataLen = 0,
	.scan_idx = 0xff,
	.scan_intvl = 100,
	.scan_wd = 30,
};

//refactoring----------------------------------------------------------------------
volatile uint8_t g_flag_stack_ok = 0;
volatile uint8_t g_flag_adv_ok = 0;
volatile uint8_t g_flag_connect_ok = 0;
volatile uint8_t g_flag_scan_ok = 0;

static int le_init(void)
{
	uint8 index;

	for(index =0 ; index < BT_LE_ADV_NUM; index++) {
		le_adv_ctx[index].act_idx = ACT_IDX_UNVAILD;
		le_adv_ctx[index].le_idx  = ACT_IDX_UNVAILD;
		le_adv_ctx[index].env     = NULL;
		le_adv_ctx[index].state   = LE_UNKNOW;
	}

	return BT_LE_OK;
}

uint8 le_adv_find_le_idx_handle(uint8 act_idx)
{
	uint8 index;

	for(index = 0;index < BT_LE_ADV_NUM; index++){
		if(le_adv_ctx[index].act_idx == act_idx) {
			break;
		}
	}

	if( index >= BT_LE_ADV_NUM){
		return ACT_IDX_UNVAILD;
	}

	return le_adv_ctx[index].le_idx;
}

uint8 le_adv_find_act_idx_handle(uint8 le_idx)
{
	uint8 index;

	for(index = 0;index < BT_LE_ADV_NUM; index++){
		if(le_adv_ctx[index].le_idx == le_idx) {
			break;
		}
	}

	if( index >= BT_LE_ADV_NUM){
		return ACT_IDX_UNVAILD;
	}

	return le_adv_ctx[index].act_idx;
}

int ble_port_init(void)
{
	if( g_flag_stack_ok ) {
		return BT_LE_ERR;
	}
	le_init();
	le_stack_init();

	return BT_LE_OK;
}

int le_adv_start(int le_idx,adv_param_t g_adv_param)
{
	int ret = BT_LE_OK;
	LE_APP_LOG("le_adv_start\r\n");

	if( le_idx >= BT_LE_ADV_NUM ) {
		return BT_LE_ERR;
	}

	ble_port_env.channel_map = g_adv_param.channel_map;
	ble_port_env.adv_interval_min = g_adv_param.interval_min;
	ble_port_env.adv_interval_max = g_adv_param.interval_max;
	ble_port_env.adv_type = g_adv_param.advType;

	if (le_adv_ctx[le_idx].act_idx == ACT_IDX_UNVAILD) {
		ret = le_event_send(le_idx,LE_MSG_ADV_CREATE,NULL);
	} else {
		ret = le_event_send(le_idx,LE_MSG_ADV_START,NULL);
	}

	return ret;
}

int le_adv_set_data(int le_idx,adv_param_t g_adv_param)
{
	int ret = BT_LE_OK;

	if( le_idx >= BT_LE_ADV_NUM ) {
		return BT_LE_ERR;
	}

	if( g_adv_param.advDataLen || g_adv_param.respDataLen) {
		if( g_adv_param.advDataLen ) {
			ble_port_env.advDataLen = g_adv_param.advDataLen;
			memcpy(ble_port_env.advData,g_adv_param.advData,ble_port_env.advDataLen);
		}

		if( g_adv_param.respDataLen ) {
			ble_port_env.respDataLen = g_adv_param.respDataLen;
			memcpy(ble_port_env.respData,g_adv_param.respData,ble_port_env.respDataLen);
		}

		if (le_adv_ctx[le_idx].act_idx ==  ACT_IDX_UNVAILD) {
			LE_APP_LOG("[%s]le_idx:%d,act_idx:%d\r\n",__func__,le_idx,le_adv_ctx[le_idx].act_idx);
			return ret;
		}
		ret = le_event_send(le_idx,LE_MSG_ADV_SET_DATA,NULL);
	}
	return ret;
}

int le_adv_stop(int le_idx)
{
	int ret;

	if( le_idx >= BT_LE_ADV_NUM || (g_flag_adv_ok == 0)) {
		return BT_LE_ERR;
	}
	ret = le_event_send(le_idx,LE_MSG_ADV_STOP,NULL);

	return ret;
}

int le_scan_start(scan_param_t g_scan)
{
	int ret;

	if( g_flag_scan_ok ) {
		return BT_LE_ERR;
	}

	ble_port_env.scan_intvl = g_scan.interval;
	ble_port_env.scan_wd = g_scan.window;
	ret = le_event_send(LE_IDX_ALL,LE_MSG_SEND_SCAN_START,NULL);
	return ret;
}

int le_scan_stop(void)
{
	int ret;

	if( g_flag_scan_ok == 0) {
		return BT_LE_ERR;
	}

	ret = le_event_send(LE_IDX_ALL,LE_MSG_SEND_SCAN_STOP,NULL);
	return ret;
}

int le_disconnect(uint8_t le_idx,uint8_t reason)
{
	int ret;

	if( le_idx >= BT_LE_CON_NUM || (g_flag_connect_ok == 0)) {
		return BT_LE_ERR;
	}

	discon_ind_t *g_discon = le_malloc(sizeof(discon_ind_t));
	g_discon->conn_idx = le_idx;
	g_discon->reason = reason;
	ret = le_event_send(le_idx,LE_MSG_SEND_DISCONN_MSG,g_discon);

	return ret;
}

void le_gap_addr_set(const uint8_t*le_addr)
{
	memcpy(&common_default_bdaddr.addr[0],le_addr,BD_ADDR_LEN);
}

void le_gap_addr_get(uint8_t*le_addr)
{
	memcpy(le_addr, &common_default_bdaddr.addr[0],BD_ADDR_LEN);
}

/*
 *sup_to:Supervision timeout (unit:10mS)
*/
int le_connect_update_param(uint8_t le_idx,uint16_t intv_min, uint16_t intv_max,
					uint16_t latency, uint16_t sup_to)
{
	int ret;

	if( le_idx >= BT_LE_CON_NUM || (g_flag_connect_ok == 0)) {
		return BT_LE_ERR;
	}

	conn_update_param_t *g_conn_update = le_malloc(sizeof(conn_update_param_t));
	g_conn_update->conn_idx = le_idx;
	g_conn_update->intv_min = intv_min;
	g_conn_update->intv_max = intv_max;
	g_conn_update->latency = latency;
	g_conn_update->time_out = sup_to;
	ret = le_event_send(le_idx,LE_MSG_SEND_CONN_UPDATE_PARAM_MSG,g_conn_update);

	return BT_LE_OK;
}

int le_svr_send_ind_value(uint16_t hdl,uint8_t *data,uint16_t data_len)
{
	struct bk_ble_env_tag *ble_env = NULL;
	prf_data_t *prf_data = NULL;
	ble_err_t status;

	if(g_flag_connect_ok == 0) {
		return BT_LE_ERR;
	}

	// retrieve handle information
	prf_data = prf_data_get_by_prf_handler(hdl);

	if( prf_data ) {
		ble_env = (struct bk_ble_env_tag*)(prf_data->p_env);
		status = bk_ble_send_ind_value(data_len, data,(ble_env->id), (hdl - ble_env->start_hdl));
	}

	if ( status != ERR_SUCCESS || prf_data == NULL) {
		LE_APP_LOG("le_svr_send_ind_value_port ntf send failed[%d].", status);
		return BT_LE_ERR;
	}

	return BT_LE_OK;
}

int le_svr_send_ntf_value(uint16_t hdl,uint8_t *data,uint16_t data_len)
{
	struct bk_ble_env_tag *ble_env = NULL;
	prf_data_t *prf_data = NULL;
	ble_err_t status;

	if(g_flag_connect_ok == 0) {
		return BT_LE_ERR;
	}

	// retrieve handle information
	prf_data = prf_data_get_by_prf_handler(hdl);

	if( prf_data ) {
		ble_env = (struct bk_ble_env_tag*)(prf_data->p_env);
		status = bk_ble_send_ntf_value(data_len, data,(ble_env->id), (hdl - ble_env->start_hdl));
	}

	if ( status != ERR_SUCCESS || prf_data == NULL) {
		LE_APP_LOG("le_svr_send_ind_value_port ntf send failed[%d].", status);
		return BT_LE_ERR;
	}

	return BT_LE_OK;
}

int le_svr_att_val_set(uint16_t hdl,uint8_t *data,uint16_t data_len)
{
	bk_printf("[%s]hdl:0x%x\r\n",__func__,hdl);

	if( hdl == 0x03) {
		//set device name
		ble_appm_set_dev_name(data_len,data);
	} else if( hdl == 0x05) {
		//set Appearance
		uint16_t appearance = data[0] | data[1] << 8;
		ble_appm_set_appearance(appearance);
	} else {
		return BT_LE_ERR;
	}
	return BT_LE_OK;
}

/*
 * upper layer BLE callback func
 */
extern TKL_BLE_GAP_EVT_FUNC_CB tuya_gap_evt_cb;
extern TKL_BLE_GATT_EVT_FUNC_CB tuya_gatt_evt_cb;
static int le_adv_state_scheduler(uint8_t le_idx,LE_STATE_SCHEDULER ss);

void ble_app_event_handler(le_msg_t *le_msg)
{
	if (le_msg == NULL) {
		return;
	}

	bool g_cb = true;

	if( tuya_gap_evt_cb == NULL || tuya_gatt_evt_cb == NULL) {
		g_cb = false;
	}

	switch(le_msg->type){
	case LE_MSG_STACK_INIT_EVENT:
		{
			g_flag_stack_ok = 1;
			g_flag_connect_ok = 0;
			g_flag_adv_ok = 0;
			g_flag_scan_ok = 0;
			if( g_cb ) {
				TKL_BLE_GAP_PARAMS_EVT_T cb_evt;

				cb_evt.type = TKL_BLE_EVT_STACK_INIT;
				cb_evt.conn_handle = 0x00;
				cb_evt.result = 0x00;

				tuya_gap_evt_cb(&cb_evt);
			}
			LE_APP_LOG("LE_MSG_STACK_INIT_EVENT\r\n");
		}
		break;
	case LE_MSG_ADV_STOP_EVENT:
		{
			g_flag_adv_ok = 0;
			LE_APP_LOG("LE_MSG_ADV_STOP_EVENT\r\n");
			le_adv_state_scheduler(0,LE_SS_ADV_DELETE);
		}break;

	case LE_MSG_ADV_START_EVENT:
		{
			g_flag_adv_ok = 1;
			LE_APP_LOG("LE_MSG_ADV_START_EVENT\r\n");
		}break;
	case LE_MSG_ADV_DELETE_EVENT:
		{
			g_flag_adv_ok = 0;
			LE_APP_LOG("LE_MSG_ADV_DELETE_EVENT\r\n");
			le_adv_state_scheduler(0,LE_SS_ADV_IDLE);
		}break;
	case LE_MSG_CONN_EVENT:
		{
			conn_ind_t * g_conn =(conn_ind_t *)le_msg->msg;
			LE_APP_LOG("LE_MSG_CONN_EVENT,conn_idx:%d,con_interval:%d,sup_to:%d\r\n",g_conn->conn_idx,g_conn->con_interval,g_conn->sup_to);
			g_flag_connect_ok = 1;
			if( g_cb ) {

				TKL_BLE_GAP_PARAMS_EVT_T cb_evt;

				cb_evt.type = TKL_BLE_GAP_EVT_CONNECT;
				cb_evt.conn_handle = g_conn->conn_idx;
				cb_evt.result = 0x00;

				cb_evt.gap_event.connect.role = TKL_BLE_ROLE_SERVER;
				cb_evt.gap_event.connect.peer_addr.type = g_conn->peer_addr_type;
				memcpy(&cb_evt.gap_event.connect.peer_addr.addr[0],&g_conn->peer_addr[0],6);

				cb_evt.gap_event.connect.conn_params.conn_interval_min = g_conn->con_interval;
				cb_evt.gap_event.connect.conn_params.conn_interval_max = g_conn->con_interval;
				cb_evt.gap_event.connect.conn_params.conn_latency = g_conn->con_latency;
				cb_evt.gap_event.connect.conn_params.conn_sup_timeout = g_conn->sup_to;
				cb_evt.gap_event.connect.conn_params.connection_timeout = g_conn->sup_to;

				tuya_gap_evt_cb(&cb_evt);
			}

			le_free(g_conn);
			g_flag_connect_ok = 1;
			le_adv_state_scheduler(0,LE_SS_ADV_DELETE);
		}break;
	case LE_MSG_SCAN_REPORT_EVENT:
		{
			recv_adv_t * g_adv =(recv_adv_t *)le_msg->msg;

			if( g_cb ) {
				TKL_BLE_GAP_PARAMS_EVT_T cb_evt;

				cb_evt.type = TKL_BLE_GAP_EVT_ADV_REPORT;
				cb_evt.conn_handle = 0x00;
				cb_evt.result = 0x00;

				if ((g_adv->evt_type & 0x07) == 3) { //scan rsp
					cb_evt.gap_event.adv_report.adv_type = TKL_BLE_RSP_DATA;
				} else if((g_adv->evt_type & 0x07) == 1){ //ADV
					cb_evt.gap_event.adv_report.adv_type = TKL_BLE_ADV_DATA;
				} else {
					LE_APP_LOG("recv other adv type %x.\r\n", g_adv->evt_type);
				}
				
				cb_evt.gap_event.adv_report.peer_addr.type = g_adv->adv_addr_type;
				memcpy(&cb_evt.gap_event.adv_report.peer_addr.addr[0],&g_adv->adv_addr[0],6);
				cb_evt.gap_event.adv_report.rssi = g_adv->rssi;
				cb_evt.gap_event.adv_report.data.length = g_adv->data_len;
				cb_evt.gap_event.adv_report.data.p_data = g_adv->data;

				tuya_gap_evt_cb(&cb_evt);
			}
			if( g_adv->data_len ) {
				le_free(g_adv->data);
			}
			le_free(g_adv);
			LE_APP_LOG("%x:%x:%x:%x:%x:%x rssi:%d\r\n",g_adv->adv_addr[0],
													  g_adv->adv_addr[1],
													  g_adv->adv_addr[2],
													  g_adv->adv_addr[3],
													  g_adv->adv_addr[4],
													  g_adv->adv_addr[5],(int8_t)(g_adv->rssi));
		}break;
	case LE_MSG_WRITE_EVENT:
		{
			write_req_t * g_data =(write_req_t *)le_msg->msg;
			LE_APP_LOG("LE_MSG_WRITE_EVENT,att_idx:%d,len:%d\r\n",g_data->att_idx,g_data->len);
			for(uint8_t i=0; i<g_data->len;i++)
			{
				LE_APP_LOG("%x ",g_data->value[i]);
			}
			LE_APP_LOG("\r\n");
			if( g_cb ) {
				TKL_BLE_GATT_PARAMS_EVT_T gatt_evt;

				gatt_evt.conn_handle = g_data->conn_idx;

				if( g_data->att_idx == LE_ATT_NTF_CFG) {
					gatt_evt.type = TKL_BLE_GATT_EVT_NOTIFY_TX;
					gatt_evt.result = 0x00;
					gatt_evt.gatt_event.notify_result.result = g_data->value[0] | g_data->value[1] << 8;
					gatt_evt.gatt_event.notify_result.char_handle = 0x0B;
				} else if( g_data->att_idx == LE_ATT_WRITE_VALUE) {
					gatt_evt.type = TKL_BLE_GATT_EVT_WRITE_REQ;
					gatt_evt.result = 0x00;
					gatt_evt.gatt_event.write_report.char_handle = 0x08;
					gatt_evt.gatt_event.write_report.report.length = g_data->len;
					gatt_evt.gatt_event.write_report.report.p_data = g_data->value;
				} else {
					LE_APP_LOG("LE_MSG_WRITE_EVENT recv type %d.\r\n", g_data->att_idx);
				}
				tuya_gatt_evt_cb(&gatt_evt);
			}
			if( g_data->len ) {
				le_free(g_data->value);
			}
			le_free(g_data);
		}break;
	case LE_MSG_DISCONN_EVENT:
		{
			g_flag_connect_ok = 0;
			discon_ind_t * dis_info =(discon_ind_t *)le_msg->msg;
			LE_APP_LOG("LE_MSG_DISCONN_EVENT,conn_idx:%d,reason:%d\r\n",dis_info->conn_idx,dis_info->reason);
			if( g_cb ) {
				TKL_BLE_GAP_PARAMS_EVT_T cb_evt;

				cb_evt.type = TKL_BLE_GAP_EVT_DISCONNECT;
				cb_evt.conn_handle = dis_info->conn_idx;
				cb_evt.result = 0x00;
				cb_evt.gap_event.disconnect.reason = dis_info->reason;
				cb_evt.gap_event.disconnect.role = TKL_BLE_ROLE_SERVER;

				tuya_gap_evt_cb(&cb_evt);
			}
			le_free(dis_info);
		}break;
	case LE_MSG_CONN_NOTIFY_CMP_EVENT:
		{
			LE_APP_LOG("LE_MSG_CONN_NOTIFY_CMP_EVENT\r\n");
		}break;
	case LE_MSG_SEND_INDICATE_CMP_EVENT:
		{
			LE_APP_LOG("LE_MSG_SEND_INDICATE_CMP_EVENT\r\n");
		}break;
	case LE_MSG_CONN_UPDATE_EVENT:
		{
			conn_update_param_t * g_param =(conn_update_param_t *)le_msg->msg;
			LE_APP_LOG("LE_MSG_CONN_UPDATE_EVENT,interval:%d,latency:%d,time_out:%d\r\n",g_param->intv_min,g_param->latency,g_param->time_out);
			if( g_cb ) {
				TKL_BLE_GAP_PARAMS_EVT_T cb_evt;

				cb_evt.type = TKL_BLE_GAP_EVT_CONN_PARAM_UPDATE;
				cb_evt.conn_handle = g_param->conn_idx;
				cb_evt.result = 0x00;

				cb_evt.gap_event.conn_param.connection_timeout = g_param->time_out;
				cb_evt.gap_event.conn_param.conn_sup_timeout = g_param->time_out;
				cb_evt.gap_event.conn_param.conn_latency = g_param->latency;
				cb_evt.gap_event.conn_param.conn_interval_min = g_param->intv_min;
				cb_evt.gap_event.conn_param.conn_interval_max = g_param->intv_min;

				tuya_gap_evt_cb(&cb_evt);
			}
			le_free(g_param);
		}break;
	case LE_MSG_ADV_CREATE:
		{
			LE_APP_LOG("LE_MSG_ADV_CREATE\r\n");
			if (le_adv_ctx[le_msg->le_channel].act_idx == ACT_IDX_UNVAILD ) {
				le_adv_state_scheduler(le_msg->le_channel,LE_SS_ADV_CREATED);
			} else {
				le_adv_state_scheduler(le_msg->le_channel,LE_SS_ADV_START);
			}
		}
		break;
	case LE_MSG_ADV_SET_DATA:
		{
			LE_APP_LOG("LE_MSG_ADV_SET_DATA\r\n");
			le_adv_state_scheduler(le_msg->le_channel,LE_SS_ADV_SET_DATA);
		}break;
	case LE_MSG_ADV_SET_SCAN_RSP:
		{
			LE_APP_LOG("LE_MSG_ADV_SET_SCAN_RSP\r\n");
			le_adv_state_scheduler(le_msg->le_channel,LE_SS_ADV_SET_SCAN_RSP);
		}
		break;
	case LE_MSG_ADV_START:
		{
			LE_APP_LOG("LE_MSG_ADV_START\r\n");
			le_adv_state_scheduler(le_msg->le_channel,LE_SS_ADV_START);
		}break;

	case LE_MSG_ADV_STOP:
		{
			LE_APP_LOG("LE_MSG_ADV_STOP\r\n");
			le_adv_state_scheduler(le_msg->le_channel,LE_SS_ADV_STOP);
		}
		break;
	case LE_MSG_SEND_NOTIFY_MSG:
		{
		}
		break;
	case LE_MSG_SEND_INDICATE_MSG:
		{
		}
		break;
	case LE_MSG_SEND_CONN_UPDATE_PARAM_MSG:
		{
			conn_update_param_t * g_conn =(conn_update_param_t *)le_msg->msg;
			LE_APP_LOG("LE_MSG_SEND_CONN_UPDATE_PARAM_MSG:%d %d %d %d %d\r\n",g_conn->conn_idx,g_conn->intv_min,g_conn->intv_max,g_conn->latency,g_conn->time_out);
			bk_ble_update_param(g_conn->conn_idx,g_conn->intv_min,g_conn->intv_max,g_conn->latency,g_conn->time_out,ble_hal_cmd_cb);
			le_free(g_conn);
		}
		break;
	case LE_MSG_SEND_DISCONN_MSG:
		{
			if( g_flag_connect_ok ) {
                discon_ind_t * g_conn =(discon_ind_t *)le_msg->msg;
                LE_APP_LOG("LE_MSG_SEND_DISCONN_MSG,conn_idx:%d,reason:%d\r\n",g_conn->conn_idx,g_conn->reason);
                bk_ble_disconnect(g_conn->conn_idx,ble_hal_cmd_cb);
            }
            le_free(le_msg->msg);
		}
		break;
	case LE_MSG_SEND_SCAN_START:
		{
			uint8_t actv_idx = app_ble_get_idle_actv_idx_handle();
			ble_port_env.scan_idx = actv_idx;
			scan_param_t g_scan;
			g_scan.channel_map = 7;
			g_scan.filter_en = 0;
			g_scan.interval = ble_port_env.scan_intvl;
			g_scan.window = ble_port_env.scan_wd;
			bk_ble_scan_start(actv_idx,&g_scan,ble_hal_cmd_cb);
			le_free(le_msg->msg);
			g_flag_scan_ok = 1;
		}break;
	case LE_MSG_SEND_SCAN_STOP:
		{
			bk_ble_scan_stop(ble_port_env.scan_idx,ble_hal_cmd_cb);
			g_flag_scan_ok = 0;
		}break;
	default:
		break;
	}
}

static int le_adv_state_scheduler(uint8_t le_idx,LE_STATE_SCHEDULER ss)
{
	int ret = BT_LE_ERR;
	LE_APP_LOG("[%s]ss:%d\r\n",__func__,ss);
	switch ( ss ) {
	case LE_SS_ADV_IDLE:
	{
		le_adv_ctx[le_idx].act_idx = ACT_IDX_UNVAILD;
		le_adv_ctx[le_idx].le_idx  = ACT_IDX_UNVAILD;
		le_adv_ctx[le_idx].env     = NULL;
		le_adv_ctx[le_idx].state   = LE_UNKNOW;
	}
	break;
	case LE_SS_ADV_CREATED:
	{
		uint8_t actv_idx = app_ble_get_idle_actv_idx_handle();
		
		if ( actv_idx >= BLE_ACTIVITY_MAX ) {
			return BT_LE_ERR;
		}
		le_adv_ctx[le_idx].le_idx = le_idx;
		le_adv_ctx[le_idx].state = LE_ADV_CREATE;
		le_adv_ctx[le_idx].act_idx = actv_idx;
		ble_port_env.adv_idx = actv_idx;
		ret = bk_ble_create_advertising(actv_idx, ble_port_env.channel_map, ble_port_env.adv_interval_min, ble_port_env.adv_interval_max, ble_hal_cmd_cb);
	}
	break;
	case LE_SS_ADV_SET_DATA:
	{		
		if (le_adv_ctx[le_idx].state < LE_ADV_CREATE ) {
			return BT_LE_ERR;
		}

		if (!ble_port_env.advDataLen) {
			return BT_LE_OK;
		}

		le_adv_ctx[le_idx].state = LE_ADV_SET_DATA;
		ret = bk_ble_set_adv_data(le_adv_ctx[le_idx].act_idx, ble_port_env.advData, ble_port_env.advDataLen, ble_hal_cmd_cb);
	}
	break;
	case LE_SS_ADV_SET_SCAN_RSP:
	{
		if (le_adv_ctx[le_idx].state <LE_ADV_SET_DATA) {
			return BT_LE_ERR;
		}
		le_adv_ctx[le_idx].state = LE_ADV_SET_SCAN_RSP;
		ret = bk_ble_set_scan_rsp_data(le_adv_ctx[le_idx].act_idx, ble_port_env.respData, ble_port_env.respDataLen, ble_hal_cmd_cb);
	}
	break;
	case LE_SS_ADV_START:
	{
		if (le_adv_ctx[le_idx].state <LE_ADV_SET_SCAN_RSP || le_adv_ctx[le_idx].state == LE_ADV_START) {
			return BT_LE_ERR;
		}
		le_adv_ctx[le_idx].state = LE_ADV_START;

		ret = bk_ble_start_advertising(le_adv_ctx[le_idx].act_idx,0, ble_hal_cmd_cb);
	}break;
	case LE_SS_ADV_STOP:
	{
		if (le_adv_ctx[le_idx].state == LE_ADV_START) {
			le_adv_ctx[le_idx].state = LE_ADV_STOP;
			ret = bk_ble_stop_advertising(le_adv_ctx[le_idx].act_idx, ble_hal_cmd_cb);
		}
	}break;

	case LE_SS_ADV_DELETE:
	{
		if(le_adv_ctx[le_idx].act_idx < ACT_IDX_UNVAILD) {
			 bk_ble_delete_advertising(le_adv_ctx[le_idx].act_idx,ble_hal_cmd_cb);
		}
	}
	break;
	default:
		break;
	}

	return ret;
}

#if defined(CFG_LE_PORT_CLI) && (CFG_LE_PORT_CLI == 1)
void le_port_cli(const char **argv)
{
	const char *cmd = argv[1];
	if (os_strcmp(cmd, "init") == 0) {
		ble_port_init();
	}else if (os_strcmp(cmd, "set_addr") == 0) {
		uint8_t addr[6];
		hexstr2bin(argv[2],addr, 6);
		bk_printf("addr:");
		for(uint8_t i = 0; i< 6 ;i++){
			bk_printf("%x ",addr[i]);
		}
		bk_printf("\r\n");
		le_gap_addr_set(addr);
	}else if (os_strcmp(cmd, "get_addr") == 0) {
		uint8_t addr[6];
		le_gap_addr_get(addr);
		for(uint8_t i = 0; i< 6 ;i++){
			bk_printf("%x ",addr[i]);
		}
		bk_printf("\r\n");
	}else if (os_strcmp(cmd, "adv_start") == 0) {
		adv_param_t g_adv_param;
		g_adv_param.channel_map = 7;
		g_adv_param.interval_min = 160;
		g_adv_param.interval_max = 160;
		le_adv_start(0,g_adv_param);
	}else if (os_strcmp(cmd, "set_data") == 0) {
		adv_param_t g_adv_param;
		g_adv_param.advData[0] = 9;
		g_adv_param.advData[1] = 0x09;
		memcpy(&g_adv_param.advData[2],"7238_ble",8);
		g_adv_param.advDataLen = 10;
		
		g_adv_param.respData[0] = 9;
		g_adv_param.respData[1] = 0x08;
		memcpy(&g_adv_param.respData[2],"7238_ble",8);
		g_adv_param.respDataLen = 10;
		
		le_adv_set_data(0,g_adv_param);
	}else if (os_strcmp(cmd, "adv_stop") == 0) {
		le_adv_stop(0);
	}else if (os_strcmp(cmd, "conn_dis") == 0) {
		le_disconnect(0,0x16);
	}else if (os_strcmp(cmd, "conn_param") == 0) {
		le_connect_update_param(0,50,50,0,200);
	}else if (os_strcmp(cmd, "start_scan") == 0) {
		scan_param_t g_scan;
		g_scan.channel_map = 7;
		g_scan.filter_en = 0;
		g_scan.interval = 100;
		g_scan.window = 30;
		le_scan_start(g_scan);
	}else if (os_strcmp(cmd, "stop_scan") == 0){
		le_scan_stop();
	}else if (os_strcmp(cmd, "ntf") == 0){

		uint8_t data[20];
		uint8_t i;
		static uint8_t changevalue;
		changevalue++;

		for(i=0;i<20;i++) {
			data[i] = changevalue;
		}
		bk_ble_send_ntf_value(20,data,0,LE_ATT_NTF_VALUE);
	}

	if(os_strcmp(cmd, "start_adv") == 0) {
		adv_param_t g_adv_param;
		g_adv_param.advData[0] = 9;
		g_adv_param.advData[1] = 0x09;
		memcpy(&g_adv_param.advData[2],"7238_ble",8);
		g_adv_param.advDataLen = 10;
		g_adv_param.respData[0] = 9;
		g_adv_param.respData[1] = 0x08;
		memcpy(&g_adv_param.respData[2],"7238_ble",8);
		g_adv_param.respDataLen = 10;
		g_adv_param.channel_map = 7;
		g_adv_param.interval_min = 160;
		g_adv_param.interval_max = 160;
		g_adv_param.duration = 0;
		bk_ble_adv_start(0,&g_adv_param,NULL);
	}
}
#endif

