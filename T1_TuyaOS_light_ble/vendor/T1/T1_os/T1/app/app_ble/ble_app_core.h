#ifndef _BLE_PORT_H_
#define _BLE_PORT_H_

#include "ble_config.h"
#include "ble_port.h"
#include "ble_app_core.h"
#include "stdint.h"

typedef enum
{
	LE_SVC,
	LE_ATT_WRITE_CHAR,
	LE_ATT_WRITE_VALUE,

	LE_ATT_NTF_CHAR,
	LE_ATT_NTF_VALUE,
	LE_ATT_NTF_CFG ,

	LE_ATT_NB_MAX,

}le_svr_att_desc;

#define LESVR_ATT_DECL_PRIMARY_SERVICE_128       {0x00,0x28,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
#define LESVR_ATT_DECL_CHARACTERISTIC_128        {0x03,0x28,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
#define LESVR_ATT_DESC_CLIENT_CHAR_CFG_128       {0x02,0x29,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
#define LESVR_ATT_DESC_CHAR_USER_DESCRIPTION_128 {0x01,0x29,0,0,0,0,0,0,0,0,0,0,0,0,0,0}

extern ble_err_t le_stack_init(void);
extern int le_event_send(int idx,int event,void *param);
extern uint32_t le_get_sys_tick(void);
extern void le_sys_delay_milliseconds(uint32_t ms);
extern void ble_hal_cmd_cb(ble_cmd_t cmd, ble_cmd_param_t *param);
extern void le_free(void *ptr);
extern void* le_malloc(uint32_t size);
#endif
