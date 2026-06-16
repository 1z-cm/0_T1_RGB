#include "ble_api_5_x.h"
#include "ble_port.h"
#include "ble_app_core.h"
#include "string.h"
#include "stdio.h"
#include "stdint.h"
#include "stdlib.h"
#include "rtos_pub.h"
#include "mem_pub.h"
#include "wlan_cli_pub.h"
#include "tuya_iot_config.h"

#if defined(TUYA_BLE_VER) && (TUYA_BLE_VER == 3)
#define WRITE_REQ_CHARACTERISTIC_128        {0x11,0x2b,0,0,0x34,0x56,0,0,0,0,0x28,0x37,0,0,0,0}
#define NOTIFY_CHARACTERISTIC_128           {0x10,0x2b,0,0,0x34,0x56,0,0,0,0,0x28,0x37,0,0,0,0}
static const uint8_t tuya_svc_uuid[16] =    {0x10,0x19,0,0,0x34,0x56,0,0,0,0,0x28,0x37,0,0,0,0};
#define ATT_UUID_SIZE ATT_UUID(16)
#define ATT_MAX 128
#else
#define WRITE_REQ_CHARACTERISTIC_128        {0xD0,0x07,0x9B,0x5F,0x80,0x00,0x01,0x80,0x01,0x10,0,0,0x01,0,0,0}
#define NOTIFY_CHARACTERISTIC_128           {0xD0,0x07,0x9B,0x5F,0x80,0x00,0x01,0x80,0x01,0x10,0,0,0x02,0,0,0}
static const uint8_t tuya_svc_uuid[16] =    {0x50,0xFD,0,0,0x34,0x56,0,0,0,0,0x28,0x37,0,0,0,0};
#define ATT_UUID_SIZE ATT_UUID(128)
#define ATT_MAX 256
#endif

const bk_attm_desc_t le_att_server[LE_ATT_NB_MAX] =
{
	//  Service Declaration
	[LE_SVC]              = {LESVR_ATT_DECL_PRIMARY_SERVICE_128, PROP(RD), 0},

	//  Level Characteristic Declaration
	[LE_ATT_WRITE_CHAR]    = {LESVR_ATT_DECL_CHARACTERISTIC_128, PROP(RD), 0},
	//  Level Characteristic Value
	[LE_ATT_WRITE_VALUE]   = {WRITE_REQ_CHARACTERISTIC_128,      PROP(WR)|PROP(WC)|ATT_UUID_SIZE, ATT_MAX|OPT(NO_OFFSET)},

	//  Level Characteristic Declaration
	[LE_ATT_NTF_CHAR]     = {LESVR_ATT_DECL_CHARACTERISTIC_128,  PROP(RD), 0,},
	//  Level Characteristic Value
	[LE_ATT_NTF_VALUE]    = {NOTIFY_CHARACTERISTIC_128,          PROP(N)|ATT_UUID_SIZE, ATT_MAX|OPT(NO_OFFSET)},

	//  Level Characteristic - Client Characteristic Configuration Descriptor
	[LE_ATT_NTF_CFG]      = {LESVR_ATT_DESC_CLIENT_CHAR_CFG_128, PROP(WR)|PROP(RD), OPT(NO_OFFSET)},
};

void ble_hal_cmd_cb(ble_cmd_t cmd, ble_cmd_param_t *param)
{
	bk_printf("[ble_hal_cmd_cb]cmd:%d idx:%d status:%d\r\n", cmd, param->cmd_idx, param->status);
	switch(cmd ) {
		case BLE_CREATE_ADV:
		{
			uint8_t le_idx = le_adv_find_le_idx_handle(param->cmd_idx);
			if( le_idx < ACT_IDX_UNVAILD ) {
				le_event_send(le_idx,LE_MSG_ADV_SET_DATA,NULL);
			}
		}
		break;
		case BLE_SET_ADV_DATA:
		{
			uint8_t le_idx = le_adv_find_le_idx_handle(param->cmd_idx);
			if( le_idx < ACT_IDX_UNVAILD ) {
				le_event_send(le_idx,LE_MSG_ADV_SET_SCAN_RSP,NULL);
			}
		}
		break;
		case BLE_SET_RSP_DATA:
		{
			uint8_t le_idx = le_adv_find_le_idx_handle(param->cmd_idx);
			if( le_idx < ACT_IDX_UNVAILD ) {
				le_event_send(le_idx,LE_MSG_ADV_START,NULL);
			}
		}
		break;
		case BLE_START_ADV:
		{
			uint8_t le_idx = le_adv_find_le_idx_handle(param->cmd_idx);
			if( le_idx < ACT_IDX_UNVAILD ) {
				le_event_send(le_idx,LE_MSG_ADV_START_EVENT,NULL);
			}
		}
		break;
		case BLE_STOP_ADV:
		{
			uint8_t le_idx = le_adv_find_le_idx_handle(param->cmd_idx);
			if( le_idx < ACT_IDX_UNVAILD ) {
				le_event_send(le_idx, LE_MSG_ADV_STOP_EVENT,NULL);
			}
		}
		break;
		case BLE_DELETE_ADV:
		{
			uint8_t le_idx = le_adv_find_le_idx_handle(param->cmd_idx);
			if( le_idx < ACT_IDX_UNVAILD ) {
				le_event_send(le_idx, LE_MSG_ADV_DELETE_EVENT,NULL);
			}
		}
		break;
		case BLE_CONN_DIS_CONN:
			break;
		case BLE_CONN_UPDATE_PARAM:
			break;
		case BLE_INIT_CREATE:
			break;
		case BLE_INIT_START_CONN:
			break;

		default:
			break;
	}
}

static int le_create_profile_svr(void)
{
	int status;
	struct bk_ble_db_cfg ble_db_cfg;

	ble_db_cfg.att_db = (bk_attm_desc_t*)le_att_server;
	ble_db_cfg.att_db_nb = LE_ATT_NB_MAX;
	ble_db_cfg.prf_task_id = 0;
	ble_db_cfg.start_hdl = 0;
	ble_db_cfg.svc_perm = BK_PERM_SET(SVC_UUID_LEN, UUID_16);
	memcpy(&(ble_db_cfg.uuid[0]), &tuya_svc_uuid[0], 16);

	status = bk_ble_create_db(&ble_db_cfg);

	return (status == ERR_SUCCESS) ? 0 : 1;
}

static void ble_evt_notice(ble_notice_t notice, void *param)
{
	switch (notice) {
	case BLE_5_STACK_OK:
	{
		le_create_profile_svr();
	}break;
	case BLE_5_CREATE_DB:
	{
		create_db_t *cd_ind = (create_db_t *)param;
		le_event_send(LE_IDX_ALL,LE_MSG_STACK_INIT_EVENT,NULL);
	}break;

	case BLE_5_WRITE_EVENT:
	{
		write_req_t *w_req = (write_req_t *)param;
		write_req_t *up_w = le_malloc(sizeof(write_req_t));
		if( up_w ) {
			uint8_t * data = NULL;
			if( w_req->len ) {
				data = le_malloc(sizeof(uint8_t) * w_req->len);
				if(!data) {
					le_free(up_w);
					bk_printf("BLE_5_WRITE_EVENT le_malloc  data failed\r\n");
					return;
				}
				memcpy(data,w_req->value,w_req->len);
			}
			memcpy(up_w,w_req,sizeof(write_req_t));
			up_w->value = data;
			if(le_event_send(LE_IDX_ALL,LE_MSG_WRITE_EVENT,up_w) != BT_LE_OK) {
				if( up_w->len ){
					le_free(up_w->value);
				}
				le_free(up_w);
			}
		} else {
			bk_printf("BLE_5_WRITE_EVENT le_malloc failed\r\n");
		}
	}
	break;
	case BLE_5_READ_EVENT:
	{
		read_req_t *r_req = (read_req_t *)param;

		r_req->length = 2;
		r_req->value[0] = 0x00;
		r_req->value[1] = 0x00;
	}
	break;
	case BLE_5_TX_DONE:
	{
	}
	break;
	case BLE_5_REPORT_ADV:
	{
		recv_adv_t *g_adv = (recv_adv_t *)param;
		recv_adv_t *up_adv = le_malloc(sizeof(recv_adv_t));
		if( up_adv ) {
			uint8_t *adv_data = NULL;
			if( g_adv->data_len ) {
				adv_data = le_malloc(sizeof(uint8_t) * g_adv->data_len);
				if(!adv_data ) {
					le_free(up_adv);
					return;
				}
				memcpy(adv_data,g_adv->data,g_adv->data_len);
			}
			memcpy((uint8_t *)up_adv,(uint8_t *)g_adv,sizeof(recv_adv_t));
			up_adv->data = adv_data;
			if(le_event_send(LE_IDX_ALL,LE_MSG_SCAN_REPORT_EVENT,up_adv) != BT_LE_OK) {
				if( up_adv->data_len ){
					le_free(up_adv->data);
				}
				le_free(up_adv);
			}
		} else {
			bk_printf("BLE_5_REPORT_ADV le_malloc failed\r\n");
		}
		
	}break;
	case BLE_5_MTU_CHANGE:
	{
		mtu_change_t *m_ind = (mtu_change_t *)param;
		LE_APP_LOG("[LEA]m_ind:conn_idx:%d, mtu_size:%d\r\n", m_ind->conn_idx, m_ind->mtu_size);
		break;
	}
	case BLE_5_CONNECT_EVENT:
	{
		conn_ind_t * up_conn = le_malloc(sizeof(conn_ind_t));
		if(!up_conn) {
			LE_APP_LOG("BLE_5_CONNECT_EVENT le_malloc failed\r\n");
			return;
		}
		memcpy(up_conn,param,sizeof(conn_ind_t));
		le_event_send(LE_IDX_ALL,LE_MSG_CONN_EVENT,up_conn);
	}break;
	case BLE_5_DISCONNECT_EVENT:
	{
		discon_ind_t * up_discon = le_malloc(sizeof(discon_ind_t));
		if(!up_discon) {
			LE_APP_LOG("BLE_5_DISCONNECT_EVENT le_malloc failed\r\n");
			return;
		}
		memcpy(up_discon,param,sizeof(discon_ind_t));
		le_event_send(LE_IDX_ALL,LE_MSG_DISCONN_EVENT,up_discon);
	}break;
	case BLE_5_CONN_UPDATE_IND_EVENT:
	{
		conn_update_param_t * up_param = le_malloc(sizeof(conn_update_param_t));

		if(!up_param) {
			LE_APP_LOG("BLE_5_CONN_UPDATE_IND_EVENT le_malloc failed\r\n");
			return;
		}
		memcpy(up_param,param,sizeof(conn_update_param_t));
		le_event_send(LE_IDX_ALL,LE_MSG_CONN_UPDATE_EVENT,up_param);
	}break;
	case BLE_5_ATT_INFO_REQ:
	{
		break;
	}
	case BLE_5_INIT_CONNECT_EVENT:
	{
		break;
	}
	case BLE_5_INIT_DISCONNECT_EVENT:
	{
		break;
	}
	case BLE_5_SDP_REGISTER_FAILED:
		break;
	default:
		break;
	}
}

uint32_t le_get_sys_tick(void)
{
	return rtos_get_time();
}

void le_sys_delay_milliseconds(uint32_t ms)
{
	rtos_delay_milliseconds(ms);
}

void le_free(void *ptr)
{
	os_free(ptr);
}

void* le_malloc(uint32_t size)
{
	return os_malloc(size);
}

static beken_thread_t le_core_thd = NULL;
static beken_queue_t le_msg_que = NULL;
#define LE_MSG_QUEUE_COUNT          (20)

static int le_get_msg(le_msg_t *msg,uint32_t timeout)
{
	OSStatus err;
	uint32_t timeout_ms;

	if ( msg == NULL || le_msg_que == NULL ) {
		return -1;
	}

	if ( timeout == LE_WAIT_FOREVER ) {
		timeout_ms = BEKEN_WAIT_FOREVER;
	} else {
		timeout_ms = timeout;
	}

	err = rtos_pop_from_queue(&le_msg_que, msg, timeout_ms);
	if (kNoErr == err) {
		return 0;
	}
	return -1;
}

static int le_send_msg(le_msg_t *msg,uint32_t timeout)
{
	if ( msg == NULL || le_msg_que == NULL ) {
		return -1;
	}
	uint32_t timeout_ms;
	if ( timeout == LE_WAIT_FOREVER ) {
		timeout_ms = BEKEN_WAIT_FOREVER;
	} else {
		timeout_ms = timeout;
	}

	OSStatus err = rtos_push_to_queue(&le_msg_que, msg, timeout_ms);
	if (kNoErr == err) {
		return 0;
	}
	return -1;
}

int le_event_send(int idx,int event,void *param)
{
	le_msg_t msg;
	int ret;

	msg.type = event;
	msg.le_channel = idx&0xFFU;
	msg.operation = 0;
	msg.msg = param;
	msg.param1 = 0;
	msg.param2 = 0;
	ret = le_send_msg(&msg, LE_NO_WAIT);
	if(ret != 0){
		LE_APP_LOG("[le]error event:%d\r\n",event);
		return BT_LE_ERR;
	}

	return BT_LE_OK;
}

static void ble_app_core_main(void)
{
	le_msg_t le_msg;
	while( 1 ) {
		int ret;
		ret = le_get_msg(&le_msg,LE_WAIT_FOREVER);
		if ( !ret ) {
			ble_app_event_handler( &le_msg );
		}
	}
}

static void le_core_thd_main( uint32_t data )
{
	ble_app_core_main();

	rtos_delete_thread(NULL);
}

ble_err_t le_stack_init(void)
{
	LE_APP_LOG("%s\r\n",__FUNCTION__);
	int ret;
	if ((le_msg_que == NULL) && (le_core_thd == NULL)) {

		ret = rtos_init_queue(&le_msg_que, 
						"lecq",
						sizeof(le_msg_t),
						LE_MSG_QUEUE_COUNT);
		if(ret){
			LE_APP_LOG("[LEA]le_msg_que create failed\r\n");
			return BT_LE_ERR;
		}
		LE_APP_LOG("[LEA]le_msg_que create succeed\r\n");

		ret = rtos_create_thread(&le_core_thd,
							 BEKEN_DEFAULT_WORKER_PRIORITY,
							 "lec",
							 (beken_thread_function_t)le_core_thd_main,
							 3076,
							 0);
		if(ret){
			LE_APP_LOG("[LEA]le_core_thd create failed\r\n");
			return BT_LE_ERR;
		}
		LE_APP_LOG("[LEA]le_core_thd create succeed\r\n");
	}

	ble_set_notice_cb(ble_evt_notice);
	extern void ble_entry(void);
	ble_entry();

	return BT_LE_OK;
}

