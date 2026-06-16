#include "tkl_flash.h"

#include "drv_model_pub.h"
#include "flash_pub.h"

typedef struct 
{
    bool            is_start;
    unsigned long   set_ms;
    unsigned long   start;
    unsigned long   current;
} TUYA_OS_STORAGE_TIMER;
//flash 最大持续处理时间
#define FLASH_MAX_HANDLE_KEEP_TIME 10000    //10s

/* TODO: need to consider whether to use locks at the TKL layer*/
extern int hal_flash_lock(void);
extern int hal_flash_unlock(void);
extern int ty_app_firmware_sz;

#define PARTITION_SIZE         (1 << 12) /* 4KB */
#define FLH_BLOCK_SZ            PARTITION_SIZE

#define APPLICATION_START  0x10000
#define APPLICATION_SIZE  0x1D0000 + 0x2000  // app + left + ota management

#define OTA_START 0x1E1000
#define OTA_SIZE 0x2000

#define FACTORY_RF_DATA_START 0x1E3000
#define FACTORY_RF_DATA_SIZE 0x1000

#define SIMPLE_FLASH_START 0x1E4000

#define PROTECTED_DATA_ADDR SIMPLE_FLASH_START
#define PROTECTED_FLASH_KV_PROTECT_SIZE 0x1000

#define UF_PARTITION_START  (SIMPLE_FLASH_START + PROTECTED_FLASH_KV_PROTECT_SIZE)
#define UF_PARTITION_SIZE      0xA000

#define TUYA_RESERVED_PARTITION_START (UF_PARTITION_START + UF_PARTITION_SIZE)
#define TUYA_RESERVED_PARTITION_SIZE 0x5000

#define TUYA_APP_PARTITION_START (TUYA_RESERVED_PARTITION_START + TUYA_RESERVED_PARTITION_SIZE)
#define TUYA_APP_PARTITION_SIZE 0x1000

#define SIMPLE_FLASH_KEY_ADDR  (TUYA_APP_PARTITION_START + TUYA_APP_PARTITION_SIZE)
#define SIMPLE_FLASH_KEY_SIZE  0X1000

#define SIMPLE_FLASH_KV_DATA_ADDR (SIMPLE_FLASH_KEY_ADDR + SIMPLE_FLASH_KEY_SIZE)
#define SIMPLE_FLASH_KV_DATA_SIZE 0xA000

#define NVS_PARTITION_START (0x200000 - 0xA000 - 0x1000) - 0x1000 - 0x1000 - 0x3000 - 0xE000
#define NVS_PARTITION_SIZE 0xE000                 //56k

/**
 * @brief flash 设置保护,enable 设置ture为全保护，false为半保护
 *
 * @return OPRT_OK
 */
int tkl_flash_set_protect(const bool enable)
{
    DD_HANDLE flash_handle;
    unsigned int  param;
    unsigned int status;

    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
    if (enable) {
        param = FLASH_PROTECT_ALL;
        ddev_control(flash_handle, CMD_FLASH_SET_PROTECT, (void *)&param);
    } else {
        param = FLASH_PROTECT_HALF;
        ddev_control(flash_handle, CMD_FLASH_SET_PROTECT, (void *)&param);
    }

    ddev_close(flash_handle);
    return OPRT_OK;
}


/**
* @brief read flash
*
* @param[in] addr: flash address
* @param[out] dst: pointer of buffer
* @param[in] size: size of buffer
*
* @note This API is used for reading flash.
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET tkl_flash_read(UINT_T addr, UCHAR_T *dst, UINT_T size)
{
    unsigned int status;

    if (NULL == dst) {
        return OPRT_INVALID_PARM;
    }

    /* TODO: need to consider whether to use locks at the TKL layer*/
    hal_flash_lock();

    DD_HANDLE flash_handle;
    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
    ddev_read(flash_handle, (char *)dst, size, addr);
    ddev_close(flash_handle);

    /* TODO: need to consider whether to use locks at the TKL layer*/
    hal_flash_unlock();

    return OPRT_OK;
}

/**
* @brief write flash
*
* @param[in] addr: flash address
* @param[in] src: pointer of buffer
* @param[in] size: size of buffer
*
* @note This API is used for writing flash.
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET tkl_flash_write(UINT_T addr, CONST UCHAR_T *src, UINT_T size)
{
    DD_HANDLE flash_handle;
    unsigned int protect_flag;
    unsigned int status;
    unsigned int param;
    UINT_T flash_size = 0, need_unprotect_all = 0;

    if (NULL == src) {
        return OPRT_INVALID_PARM;
    }

    /* TODO: need to consider whether to use locks at the TKL layer*/
    hal_flash_lock();

    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);

    ddev_control(flash_handle, CMD_FLASH_GET_SIZE, (void *)&flash_size);
    if(flash_size == 0)
    {
        flash_size = 0x200000;
    }
    if(addr < (flash_size / 2))
    {
        need_unprotect_all = 1;
    }

    // bakup protect words
    ddev_control(flash_handle, CMD_FLASH_GET_PROTECT, (void *)&protect_flag);
    //解保护
    if (need_unprotect_all == 1) 
    {
        if (protect_flag != FLASH_PROTECT_NONE)
        {
            param = FLASH_PROTECT_NONE;
            ddev_control(flash_handle, CMD_FLASH_SET_PROTECT, (void *)&param);
        }
    }
    else
    {
        //if (protect_flag == FLASH_PROTECT_ALL)
        {
            param = FLASH_PROTECT_HALF;
            ddev_control(flash_handle, CMD_FLASH_SET_PROTECT, (void *)&param);
        }
    }

    ddev_write(flash_handle, (char *)src, size, addr);

    // recover protect words
    param = protect_flag;
    ddev_control(flash_handle, CMD_FLASH_SET_PROTECT, (void *)&param);

    ddev_close(flash_handle);

    /* TODO: need to consider whether to use locks at the TKL layer*/
    hal_flash_unlock();
    return OPRT_OK;
}

/**
* @brief erase flash
*
* @param[in] addr: flash address
* @param[in] size: size of flash block
*
* @note This API is used for erasing flash.
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET tkl_flash_erase(UINT_T addr, UINT_T size)
{
    unsigned short start_sec = (addr / PARTITION_SIZE);
    unsigned short end_sec = ((addr + size - 1) / PARTITION_SIZE);
    unsigned int status;
    unsigned int i = 0;
    unsigned int sector_addr;
    DD_HANDLE flash_handle;
    unsigned int  param;
    unsigned int protect_flag;
    UINT_T flash_size = 0, need_unprotect_all = 0;

    if(addr % PARTITION_SIZE)
    {
        bk_printf("erase warning1: %x, %d, %d\r\n", addr, size, addr % PARTITION_SIZE);
    }

    if((addr + size) % PARTITION_SIZE)
    {
        bk_printf("erase warning2: %x, %d, %d\r\n", addr, size, ((addr + size) % PARTITION_SIZE));
    }

    /* TODO: need to consider whether to use locks at the TKL layer*/
    hal_flash_lock();

    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);

    ddev_control(flash_handle, CMD_FLASH_GET_SIZE, (void *)&flash_size);
    if(flash_size == 0)
    {
        flash_size = 0x200000;
    }
    if(start_sec < (flash_size / 2))
    {
        need_unprotect_all = 1;
    }

    // bakup protect words
    ddev_control(flash_handle, CMD_FLASH_GET_PROTECT, (void *)&protect_flag);
    //解保护
    if (need_unprotect_all == 1) 
    {
        if (protect_flag != FLASH_PROTECT_NONE)
        {
            param = FLASH_PROTECT_NONE;
            ddev_control(flash_handle, CMD_FLASH_SET_PROTECT, (void *)&param);
        }
    }
    else
    {
        //if (protect_flag == FLASH_PROTECT_ALL)
        {
            param = FLASH_PROTECT_HALF;
            ddev_control(flash_handle, CMD_FLASH_SET_PROTECT, (void *)&param);
        }
    }

    for (i = start_sec; i <= end_sec; i++) {
        sector_addr = PARTITION_SIZE * i;
        ddev_control(flash_handle, CMD_FLASH_ERASE_SECTOR, (void *)(&sector_addr));
    }
    // recover protect words
    param = protect_flag;
    ddev_control(flash_handle, CMD_FLASH_SET_PROTECT, (void *)&param);

    ddev_close(flash_handle);

    /* TODO: need to consider whether to use locks at the TKL layer*/
    hal_flash_unlock();

    return OPRT_OK;
}

/**
* @brief lock flash
*
* @param[in] addr: lock begin addr
* @param[in] size: lock area size
*
* @note This API is used for lock flash.
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET tkl_flash_lock(UINT_T addr, UINT_T size)
{
    return OPRT_NOT_SUPPORTED;
}

/**
* @brief unlock flash
*
* @param[in] addr: unlock begin addr
* @param[in] size: unlock area size
*
* @note This API is used for unlock flash.
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET tkl_flash_unlock(UINT_T addr, UINT_T size)
{
    return OPRT_NOT_SUPPORTED;
}

/**
* @brief get flash information
*
* @param[out] info: the description of the flash
*
* @note This API is used to get description of storage.
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET tkl_flash_get_one_type_info(TUYA_FLASH_TYPE_E type, TUYA_FLASH_BASE_INFO_T* info)
{
    if ((type > TUYA_FLASH_TYPE_MAX) || (info == NULL)) {
        return OPRT_INVALID_PARM;
    }
    switch (type) {
        case TUYA_FLASH_TYPE_UF:
            info->partition_num = 1;
            info->partition[0].block_size =  FLH_BLOCK_SZ;
            info->partition[0].start_addr = UF_PARTITION_START;
            info->partition[0].size = UF_PARTITION_SIZE;
            break;
       case TUYA_FLASH_TYPE_KV_DATA:
            info->partition_num = 1;
            info->partition[0].block_size = FLH_BLOCK_SZ;
            info->partition[0].start_addr = SIMPLE_FLASH_KV_DATA_ADDR;
            info->partition[0].size = SIMPLE_FLASH_KV_DATA_SIZE;
            break;
       case TUYA_FLASH_TYPE_KV_KEY:
            info->partition_num = 1;
            info->partition[0].block_size = FLH_BLOCK_SZ;
            info->partition[0].start_addr = SIMPLE_FLASH_KEY_ADDR;
            info->partition[0].size = SIMPLE_FLASH_KEY_SIZE;
            break;
#if defined(KV_PROTECTED_ENABLE) && (KV_PROTECTED_ENABLE==1)
        case TUYA_FLASH_TYPE_KV_PROTECT:
            info->partition_num = 1;
            info->partition[0].block_size = FLH_BLOCK_SZ;
            info->partition[0].start_addr = PROTECTED_DATA_ADDR;
            info->partition[0].size = PROTECTED_FLASH_KV_PROTECT_SIZE;
            break;
#endif
        case TUYA_FLASH_TYPE_APP_BIN:
            info->partition_num = 1;
            info->partition[0].block_size =  FLH_BLOCK_SZ;
            info->partition[0].start_addr = APPLICATION_START;
            info->partition[0].size = &ty_app_firmware_sz;
            break;
        case TUYA_FLASH_TYPE_APP:
            info->partition_num = 1;
            info->partition[0].block_size =  FLH_BLOCK_SZ;
            info->partition[0].start_addr = APPLICATION_START;
            info->partition[0].size = APPLICATION_SIZE;
            break;
        case TUYA_FLASH_TYPE_OTA:
            info->partition_num = 1;
            info->partition[0].block_size =  FLH_BLOCK_SZ;
            info->partition[0].start_addr = OTA_START;
            info->partition[0].size = OTA_SIZE;
            break;
        case TUYA_FLASH_TYPE_USER0:
            info->partition_num = 1;
            info->partition[0].block_size =  FLH_BLOCK_SZ;
            info->partition[0].start_addr = FACTORY_RF_DATA_START;
            info->partition[0].size = FACTORY_RF_DATA_SIZE;
            break;

        default:
            return OPRT_INVALID_PARM;
            break;
    }

    return OPRT_OK;
}

/**
* @brief get nvs address
*
* @param[out] start: start addr
*
* @param[out] end: end addr
*
* @note
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET tkl_flash_get_nvs_partition(UINT32_T *start, UINT32_T *end)
{
    if(!start || !end){
        return OPRT_INVALID_PARM;
    }
    *start = NVS_PARTITION_START;
    *end   = NVS_PARTITION_START + NVS_PARTITION_SIZE;
    return OPRT_OK;
}


