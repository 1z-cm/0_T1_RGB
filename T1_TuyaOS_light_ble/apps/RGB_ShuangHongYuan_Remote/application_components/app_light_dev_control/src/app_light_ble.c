/**
* @file app_light_ble.c
* @author www.tuya.com
* @brief app_light_ble module is used to 
* @version 0.1
* @date 2024-12-09
*
* @copyright Copyright (c) tuya.inc 2024
*
*/

#include "tuya_app_config.h"
#include "ty_sys.h" 

#include "app_light_ble.h"


/***********************************************************
*************************micro define***********************
***********************************************************/
#if defined (ENABLE_LIGHT_BLE_DATA_HANDLE) && (ENABLE_LIGHT_BLE_DATA_HANDLE)
#define BLE_MAC_LEN 6
#define BLE_RECV_LEN 128
#endif
/***********************************************************
***********************typedef define***********************
***********************************************************/
#if defined (ENABLE_LIGHT_BLE_DATA_HANDLE) && (ENABLE_LIGHT_BLE_DATA_HANDLE)
typedef struct{
    UCHAR_T enable;
    THREAD_HANDLE thread;
    MUTEX_HANDLE mutex;
    SEM_HANDLE sem;
    UCHAR_T type;
    UCHAR_T mac[BLE_MAC_LEN];
    UCHAR_T recv[BLE_RECV_LEN];
    UCHAR_T len;
}LIGHT_BLE_CFG_T;
#endif

/***********************************************************
***********************variable define**********************
***********************************************************/
#if defined(ENABLE_LIGHT_BLE) && (ENABLE_LIGHT_BLE)
STATIC BOOL_T sg_ble_enable = TRUE;
#else
STATIC BOOL_T sg_ble_enable = FALSE;
#endif

#if ((defined (ENABLE_LIGHT_BLE_REMOTE) && (ENABLE_LIGHT_BLE_REMOTE)) || (defined (ENABLE_LIGHT_BLE_USER_REMOTE) && (ENABLE_LIGHT_BLE_USER_REMOTE)))
STATIC BOOL_T sg_ble_remote_enable = TRUE;
#else
STATIC BOOL_T sg_ble_remote_enable = FALSE;
#endif

#if defined (ENABLE_LIGHT_BLE_DATA_HANDLE) && (ENABLE_LIGHT_BLE_DATA_HANDLE)
#if (defined (ENABLE_LIGHT_BLE_USER_REMOTE) && (ENABLE_LIGHT_BLE_USER_REMOTE))
STATIC UINT_T sg_ble_scan_time_s = 0;
#else
STATIC UINT_T sg_ble_scan_time_s = LIGHT_BLE_SCAN_TIME;//unit:s
#endif
#if defined (ENABLE_LIGHT_BLE_BROADCAST) && (ENABLE_LIGHT_BLE_BROADCAST)
STATIC UINT_T sg_ble_adv_time_s = LIGHT_BLE_BROADCAST_TIME;//unit:s
#endif
APP_LIG_BLE_FUN_CB g_app_lig_ble_cb = NULL;
LIGHT_BLE_CFG_T sg_ble_cfg = {0};
#endif
/***********************************************************
***********************function define**********************
***********************************************************/
#if defined (ENABLE_LIGHT_BLE_DATA_HANDLE) && (ENABLE_LIGHT_BLE_DATA_HANDLE)

/**
* @brief ble scan data callback
*
* @param[in] data: ble data
* @param[in] len: ble data length
* @param[in] type: ble data type
* @param[in] mac: ble mac
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h 
*/
#if (defined (ENABLE_LIGHT_BLE_USER_REMOTE) && (ENABLE_LIGHT_BLE_USER_REMOTE))
STATIC VOID __user_remote_handler(UCHAR_T type, UCHAR_T *mac, UCHAR_T *data, UCHAR_T len);

STATIC VOID_T __ble_scan_data_cb(UCHAR_T *data, UCHAR_T len,  UCHAR_T type, UCHAR_T* mac){
    return;
}
STATIC VOID __ble_raw_scan_data_cb(TAL_BLE_ADV_REPORT_T *scan_info)
{
    UCHAR_T *data = scan_info->p_data;
    UCHAR_T len = scan_info->data_len;
    UCHAR_T type = BLE_DATA_REMOTE_TYPE;
    UCHAR_T* mac = scan_info->peer_addr.addr;
#else
STATIC VOID_T __ble_scan_data_cb(UCHAR_T *data, UCHAR_T len,  UCHAR_T type, UCHAR_T* mac)
{
#endif
    if((data == NULL) || (len == 0)){
        return;
    }

    tal_mutex_lock(sg_ble_cfg.mutex);

    memset(sg_ble_cfg.mac, 0, BLE_MAC_LEN);
    memset(sg_ble_cfg.recv, 0, BLE_RECV_LEN);
    
    sg_ble_cfg.type = type;
    memcpy(sg_ble_cfg.mac, mac, BLE_MAC_LEN);
    memcpy(sg_ble_cfg.recv, data, len);
    sg_ble_cfg.len = len;

    tal_mutex_unlock(sg_ble_cfg.mutex);
    tal_semaphore_post(sg_ble_cfg.sem);

    return;
}



/**
* @brief ble data handle thread
*
* @param[in] args: args
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h 
*/
VOID_T __ble_data_handle_thread(PVOID_T args)
{
    UCHAR_T temp_data[BLE_RECV_LEN] = {0};
    UCHAR_T temp_mac[BLE_MAC_LEN] = {0};
    UCHAR_T temp_len = 0;

#if (defined (ENABLE_LIGHT_BLE_USER_REMOTE) && (ENABLE_LIGHT_BLE_USER_REMOTE))
    tal_semaphore_wait_forever(sg_ble_cfg.sem);
    tal_system_sleep(500);
    TAL_BLE_SCAN_PARAMS_T scan_cfg;
    memset(&scan_cfg, 0, SIZEOF(TAL_BLE_SCAN_PARAMS_T));
    scan_cfg.type = TAL_BLE_SCAN_TYPE_PASSIVE;
    scan_cfg.scan_interval = 0x120;
    scan_cfg.scan_window = 0x10;
    scan_cfg.timeout = 0;
    scan_cfg.filter_dup = 1;
    OPERATE_RET ret = tal_ble_scan_start(&scan_cfg);
#endif

    while(1){
        tal_semaphore_wait_forever(sg_ble_cfg.sem);

        tal_mutex_lock(sg_ble_cfg.mutex);
        memset(sg_ble_cfg.mac, 0, BLE_MAC_LEN);
        memset(temp_data, 0, BLE_RECV_LEN);
        memcpy(temp_mac, sg_ble_cfg.mac, BLE_MAC_LEN);
        memcpy(temp_data, sg_ble_cfg.recv, sg_ble_cfg.len);
        temp_len = sg_ble_cfg.len;
        tal_mutex_unlock(sg_ble_cfg.mutex);

#if (defined (ENABLE_LIGHT_BLE_USER_REMOTE) && (ENABLE_LIGHT_BLE_USER_REMOTE))
        __user_remote_handler(sg_ble_cfg.type, temp_mac, temp_data, temp_len);
#else
        if(g_app_lig_ble_cb != NULL){
            g_app_lig_ble_cb(sg_ble_cfg.type, temp_mac, temp_data, temp_len);
        }
#endif
    }
}


/**
* @brief set ble scan time
*
* @param[in] time_s: scan time 
*
* @return none
*/
VOID_T app_light_ble_set_scan_time(UINT_T time_s)
{
    sg_ble_scan_time_s = time_s;
}


#if defined (ENABLE_LIGHT_BLE_BROADCAST) && (ENABLE_LIGHT_BLE_BROADCAST)
/**
* @brief set ble broadcast time
*
* @param[in] time_s: broadcast time 
*
* @return none
*/
VOID_T app_light_ble_set_adv_time(UINT_T time_s)
{
    sg_ble_adv_time_s = time_s;
}
#endif


/**
* @brief ble data init
*
* @param[in] cb: callback
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h 
*/
OPERATE_RET app_light_ble_data_init(APP_LIG_BLE_FUN_CB cb)
{
    OPERATE_RET rt;
    THREAD_CFG_T cfg = {0};

    if(cb == NULL){
        return OPRT_INVALID_PARM;
    }

    g_app_lig_ble_cb = cb;

    memset(&sg_ble_cfg, 0, SIZEOF(LIGHT_BLE_CFG_T));

    cfg.thrdname = "app_ble";
    cfg.stackDepth = 2048 + 512;
    cfg.priority = THREAD_PRIO_2;
    rt = tal_thread_create_and_start(&sg_ble_cfg.thread, NULL, NULL, __ble_data_handle_thread, NULL, &cfg);
    if(OPRT_OK != rt){
        return rt;
    }

    rt = tal_mutex_create_init(&sg_ble_cfg.mutex);
    if(OPRT_OK != rt){
        tal_thread_delete(sg_ble_cfg.thread);
        return rt;
    }

    rt = tal_semaphore_create_init(&sg_ble_cfg.sem, 0, 1);
    if(OPRT_OK != rt){
        tal_thread_delete(sg_ble_cfg.thread);
        tal_mutex_release(sg_ble_cfg.mutex);
        return rt;
    }

    tuya_ble_reg_app_scan_adv_cb(__ble_scan_data_cb);
#if (defined (ENABLE_LIGHT_BLE_USER_REMOTE) && (ENABLE_LIGHT_BLE_USER_REMOTE))
    tuya_ble_reg_raw_scan_adv_cb(__ble_raw_scan_data_cb);
#endif

    tuya_ble_set_bind_window(sg_ble_scan_time_s);

#if defined (ENABLE_LIGHT_BLE_BROADCAST) && (ENABLE_LIGHT_BLE_BROADCAST)
    UINT_T ble_adv_time_ms = sg_ble_adv_time_s * 1000;
    if(ble_adv_time_ms >= 600000){
        ble_adv_time_ms = 599999;
    }
    tuya_ble_set_alter_adv_window(ble_adv_time_ms);
#endif


    return OPRT_OK;
}

#endif

/**
 * @brief   设置 json 配置中本蓝牙遥控器是否使能
 *
 * @param  is_enable: TRUE->蓝牙遥控器使能, FALSE->蓝牙遥控器未使能
 *
 * @return none
 */
VOID_T app_light_set_ble_remote_enable(BOOL_T is_enable)
{
    sg_ble_remote_enable = is_enable;
}

/**
 * @brief   获取 json 配置中本蓝牙遥控器是否使能
 *
 * @param  none
 *
 * @return TRUE->蓝牙遥控器使能, FALSE->蓝牙遥控器未使能
 */
BOOL_T app_light_get_ble_remote_enable(VOID_T)
{
    return sg_ble_remote_enable;
}

/**
* @brief ble set enable
*
* @param[in] is_enable: TRUE: enable  FALSE: disable
*
* @return none
*/
VOID_T app_light_set_ble_enable(BOOL_T is_enable)
{
    sg_ble_enable = is_enable;
}

/**
* @brief ble function init
*
* @param[in] none
*
* @return none
*/
VOID_T app_light_ble_function_init(VOID_T)
{
#if defined(ENABLE_BT_SERVICE) && (ENABLE_BT_SERVICE) 
    tuya_ble_set_serv_switch(sg_ble_enable);
#endif
}


#if (defined (ENABLE_LIGHT_BLE_USER_REMOTE) && (ENABLE_LIGHT_BLE_USER_REMOTE))

#pragma pack(1)
typedef struct {
    uint16_t head;
    uint16_t id;
    uint8_t sn;
    uint8_t cmd;
    uint32_t _a;
    uint8_t tick;
    uint8_t _b[0]
}_ble_pack_t;
#pragma pack()

int __get_mfr(uint8_t *data, uint8_t len, uint8_t type, uint8_t **mfr_data, uint8_t *odm_len){

    if(len == 0 || data == NULL){
        return 0;
    }

    int i = 0;
    uint8_t list_mun = 0;
    uint16_t company = 0;

    uint8_t parse_len = 0; 
    uint8_t ad_len = 0;
    uint8_t *ad_data_p = NULL;

                            //Windows Apple   xiaomi  Huami
    uint16_t filter_list[] = {0x0006, 0x004C, 0x038F, 0x0157, 0xF460};

    while (parse_len < len)
    {
        ad_len = *(data+parse_len);
        ad_data_p = data+parse_len+1;

        if(ad_len == 0){
            break;
        }

        if(*ad_data_p == type){
            list_mun = sizeof(filter_list)/sizeof(filter_list[0]);
            company = (*(ad_data_p+2)<<8) | (*(ad_data_p+1));
            for (i = 0; i < list_mun; i++)
            {
                if(company == filter_list[i]){
                    return 0;
                }
            }

            *mfr_data = ad_data_p+1;
            *odm_len = ad_len - 1;
            return 1;
        }
        parse_len += ad_len+1;
    }
    return 0;
}


STATIC VOID __user_remote_handler(UCHAR_T type, UCHAR_T *mac, UCHAR_T *data, UCHAR_T len){
    uint8_t *mfr_data = NULL;
    uint8_t mfr_data_len = 0;
    // TAL_PR_HEXDUMP_NOTICE("ble", data, len);

    if(__get_mfr(data, len, 0x16, &mfr_data, &mfr_data_len)){
        void app_light_ble_user_remote_handler(uint8_t *data, uint8_t len);
        app_light_ble_user_remote_handler(mfr_data, mfr_data_len);
    }
}

void ble_enter_normal_app_mode_start(void){
    if(sg_ble_cfg.sem){
        tal_semaphore_post(sg_ble_cfg.sem);
    }
}

#endif