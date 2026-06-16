#ifndef _BLE_CONFIG_H_
#define _BLE_CONFIG_H_


#include "sys_config.h"

#define CFG_BT_LE_ADV
#define CFG_BT_LE_SVR

#define BT_LE_ADV_NUM                CFG_BLE_ADV_NUM
#define BT_LE_CON_NUM                CFG_BLE_CONN_NUM

#define BT_LE_SVR_ATT_RD_BUF_NUM     1
#define BT_LE_SVR_ATT_RD_BUF_LEN     256

#define LE_IDX_ALL           0xFFU

///---------------------------------------------------------
#define BT_LE_OK                     ( 0 )
#define BT_LE_ERR                    ( -1)


#define BLE_SVR_ATT_READ_SYNC        1

extern void bk_printf(const char *fmt, ...);
#define LE_APP_LOG            bk_printf

#ifndef LE_APP_LOG
#define LE_APP_LOG(...)
#endif

#endif

