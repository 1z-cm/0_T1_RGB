
#include <string.h>
#include "tkl_ota.h"
#include "tuya_error_code.h"
#include "tkl_output.h"
#include "tkl_memory.h"
#include "tkl_flash.h"
#include "tkl_system.h"

#define FLASH_SECTOR_SIZE 4096
#define BLOCK_SZ FLASH_SECTOR_SIZE
#define OTA_IMAGE_MAX_SIZE 1500 * 1024

#define FIRMWARE_AREA           1
#define PATCH_AREA              2
#define BACKUP_AREA             3
#define MANAGER_AREA            4
#define LAST_WRITE_FIRMWARE     5
#define INVALID_ARG             255

#define ENCRYPT_ENBLE  0

#define TO_PHYSICS   1
#define TO_VIRTUAL   0
#define BK_ADDR_CHANGE(_TYPE_,_ADDR_)  ((((_TYPE_) == TO_PHYSICS) ? ((_ADDR_) / 32) * 34 : ((_ADDR_) / 34) * 32))
#define v_to_p(a) ((a / 32) * 34 + a % 32)
#define VIRTUAL_TO_AB_PHYSICS(addr) (v_to_p(addr) - v_to_p(addr) % BLOCK_SZ)

#define len_v_to_p(a) ((a / 32) * 34 + ((a % 32) ? 34 : 0))



typedef enum {
    UGS_RECV_HEADER = 0,
    UGS_RECV_IMG_DATA,
    UGS_RECV_IMG_DATA_B,
    UGS_FINISH
}UG_STAT_E;

typedef enum {
    TYPE_DIFF = 0,
    TYPE_SEG_A,
    TYPE_SEG_B
}OTA_TYPE_E;


typedef struct {
    UINT_T start_addr;
    UINT_T cur_addr;
    UINT_T recv_data_cnt;
    UINT_T bin_len;
    UINT_T bin_type;
    UINT_T offset;
    UCHAR_T firmware_is_crc;  //0- 固件区不需要加crc校验， 1- 固件区需要加crc校验（bk平台）
    UG_STAT_E stat;
    OTA_TYPE_E ota_type;//0-diff; 1-seg_A; 2-seg_B
}UG_PROC_S;


/***********************************************************
*************************variable define********************
***********************************************************/
#define SEC_B_UNIT (1024)

static UINT_T flash_area = INVALID_ARG;
static UG_PROC_S *ug_proc = NULL;
static UCHAR_T tkl_fist_flag = 0;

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
OPERATE_RET tkl_ota_flash_erase(UINT_T addr, UINT_T size, void* arg)
{
    UINT_T param = *((UINT_T*)arg);
    UINT_T real_size = size;
    UINT_T address = addr;

    if(param == FIRMWARE_AREA) {
        UINT_T phy_size =  (size % 32) ? (size / 32 * 34 + 34) : (size / 32 * 34);
        UINT_T off_size = BK_ADDR_CHANGE(TO_PHYSICS, addr) % FLASH_SECTOR_SIZE;
        real_size = ((off_size+phy_size)%FLASH_SECTOR_SIZE) ? ((((off_size+phy_size)/FLASH_SECTOR_SIZE)+1)*FLASH_SECTOR_SIZE) : (off_size+phy_size);
        address = BK_ADDR_CHANGE(TO_PHYSICS, addr) - off_size;
    } else {
        real_size = (size%FLASH_SECTOR_SIZE) ? ((size/FLASH_SECTOR_SIZE) + 1)*FLASH_SECTOR_SIZE : size;
    }
    //bk_printf("tkl_ota_flash_erase:%x %d, %d\r\n",address, param, real_size);

    tkl_flash_set_protect(FALSE);
    tkl_flash_erase(address, real_size);//这里的擦除的size 是否需要改为：off_size+len_v_to_p(size)
    tkl_flash_set_protect(TRUE);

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
OPERATE_RET tkl_ota_flash_read(UINT_T addr, UCHAR_T *dst, UINT_T size)
{
    return tkl_flash_read(addr, dst, size);
}

extern VOID ty_calc_crc(UINT_T *buf, UINT_T packet_num);
#if defined(ENCRYPT_ENBLE) && (ENCRYPT_ENBLE == 1)
extern VOID ty_encrypt(UINT_T *rx, UCHAR_T *tx, UINT_T num, UINT_T addr0);
#else 
extern VOID ty_get_calc_buf(UCHAR_T *rx, UCHAR_T *tx, UINT_T num);
#endif

static UCHAR_T *bbuf = NULL;
static UCHAR_T tbuf[32];
OPERATE_RET tkl_ota_flash_write(UINT_T addr, UCHAR_T *buf, UINT_T len, void* arg)
{
    UINT_T param = *((UINT_T*)arg);
    static UCHAR_T last_data_cnt = 0;
    //bk_printf("tkl_ota_flash_write:%x, %d, %d\r\n",addr,len, param);

    if (NULL == bbuf) {
        bbuf = (UCHAR_T *)os_malloc(1024 / 32 * 34 + 34);
        if (NULL == bbuf) {
            return OPRT_MALLOC_FAILED;
        }
    }

    if(param == FIRMWARE_AREA || param == LAST_WRITE_FIRMWARE) {//write firmware
        UINT_T off = 0;
        UINT_T encrypt_num = 0;
        UINT_T lcnt = len;
        UINT_T address = addr;
        //bk_printf("last cnt:%d, len:%d\r\n",last_data_cnt, len);
        if(last_data_cnt) {
            if((lcnt + last_data_cnt) >= 32) {
                memcpy(tbuf+last_data_cnt, buf, 32-last_data_cnt);
                
#if defined(ENCRYPT_ENBLE) && (ENCRYPT_ENBLE == 1)
                ty_encrypt((UINT_T *)tbuf, bbuf, 1, BK_ADDR_CHANGE(TO_PHYSICS, address-last_data_cnt));
#else
                ty_get_calc_buf(tbuf, bbuf, 1);
#endif
                ty_calc_crc((UINT_T *)(bbuf), 1);
                lcnt -= 32-last_data_cnt;
                off += 32-last_data_cnt;
                address -= last_data_cnt;
                last_data_cnt = 0;

                tkl_flash_set_protect(FALSE);
                if(tkl_flash_write(BK_ADDR_CHANGE(TO_PHYSICS, address), bbuf, 34)) {
                    tkl_flash_set_protect(TRUE);
                    bk_printf("Write sector failed\r\n");
                    return OPRT_OS_ADAPTER_OTA_PROCESS_FAILED;
                }
                tkl_flash_set_protect(TRUE);

                address += 32;
            } 
        }
        while(lcnt >= 32) {
            encrypt_num = (lcnt > SEC_B_UNIT) ? (SEC_B_UNIT / 32) : lcnt / 32;
            
#if defined(ENCRYPT_ENBLE) && (ENCRYPT_ENBLE == 1)
            ty_encrypt((UINT_T *)(buf+off), bbuf, encrypt_num, BK_ADDR_CHANGE(TO_PHYSICS, address));
#else
            ty_get_calc_buf((buf+off), bbuf, encrypt_num);
#endif
            ty_calc_crc((UINT_T *)bbuf, encrypt_num);

            tkl_flash_set_protect(FALSE);
            if(tkl_flash_write(BK_ADDR_CHANGE(TO_PHYSICS, address), bbuf, encrypt_num*34)) {
                tkl_flash_set_protect(TRUE);
                bk_printf("Write sector failed\r\n");
                return OPRT_OS_ADAPTER_OTA_PROCESS_FAILED;
            }
            tkl_flash_set_protect(TRUE);

            lcnt -= encrypt_num * 32;
            off += encrypt_num * 32;
            address += encrypt_num * 32;
        }  
        //bk_printf("lcnt:%d, last_data_cnt:%d,encrypt_num:%d\r\n", lcnt, last_data_cnt, encrypt_num);
        if(lcnt && param != LAST_WRITE_FIRMWARE) {  
            memcpy(tbuf + last_data_cnt, (buf+off), lcnt);
            last_data_cnt += lcnt;
        } else if(lcnt && param == LAST_WRITE_FIRMWARE) {
            bk_printf("last_data_cnt:%d\r\n", last_data_cnt);
            UCHAR_T restbuf[32];
            memset(restbuf, 0xff, 32);
            memcpy(restbuf, tbuf, last_data_cnt);
            memcpy(restbuf + last_data_cnt, buf+off, lcnt);

            
#if defined(ENCRYPT_ENBLE) && (ENCRYPT_ENBLE == 1)
            ty_encrypt((UINT_T *)restbuf, bbuf, 1, BK_ADDR_CHANGE(TO_PHYSICS, address - last_data_cnt));
#else 
            ty_get_calc_buf(restbuf, bbuf, 1);
#endif
            ty_calc_crc((UINT_T *)bbuf, 1);

            tkl_flash_set_protect(FALSE);
            if(tkl_flash_write(BK_ADDR_CHANGE(TO_PHYSICS, address - last_data_cnt), bbuf, 34)) {
                tkl_flash_set_protect(TRUE);
                bk_printf("Write sector failed\r\n");
                return OPRT_OS_ADAPTER_OTA_PROCESS_FAILED;
            }
            tkl_flash_set_protect(TRUE);
        }
        
    }else {
        tkl_flash_set_protect(FALSE);
        tkl_flash_write(addr, buf, len);
        tkl_flash_set_protect(TRUE);
    }

    return OPRT_OK;
}

/**
* @brief ota start notify
*
* @param[in] image_size:  image size
* @param[in] type:        ota type
* @param[in] path:        ota path
*
* @note This API is used for ota start notify
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET tkl_ota_start_notify(UINT_T image_size, TUYA_OTA_TYPE_E type, TUYA_OTA_PATH_E path)
{
    if(image_size == 0) {
        return OPRT_OS_ADAPTER_INVALID_PARM;
    }

    if(ug_proc == NULL) {
        ug_proc = tkl_system_malloc(sizeof(UG_PROC_S));
        if(NULL == ug_proc) {
            return OPRT_MALLOC_FAILED;
        }
    }
    memset(ug_proc, 0,sizeof(UG_PROC_S));
    ug_proc->bin_len = image_size;

    ug_proc->ota_type = TYPE_DIFF;
    if(path == TUYA_OTA_PATH_SEC_A) {
        ug_proc->ota_type = TYPE_SEG_A;
    } else if(path == TUYA_OTA_PATH_SEC_B) {
        ug_proc->ota_type = TYPE_SEG_B; 
        ug_proc->stat = UGS_RECV_IMG_DATA_B;
    }

    //bk_printf("_ota_start_notify:%d, %d, %d, %d\r\n",type, ug_proc->bin_len, ug_proc->ota_type,ug_proc->stat);
    return 0;
}

/**
* @brief ota start notify with data
*
* @param[in] image_size:  image size
* @param[in] type:        ota type
* @param[in] path:        ota path
* @param[in] data:        ota header data
* @param[in] len:         ota header data len
*
* @note This API is used for ota start notify
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET tkl_ota_start_notify_with_data(UINT_T image_size, TUYA_OTA_TYPE_E type, TUYA_OTA_PATH_E path, BYTE_T *data, UINT_T len)
{
    if(image_size == 0) {
        return OPRT_OS_ADAPTER_INVALID_PARM;
    }

    if(ug_proc == NULL) {
        ug_proc = tkl_system_malloc(sizeof(UG_PROC_S));
        if(NULL == ug_proc) {
            return OPRT_MALLOC_FAILED;
        }
    }
    memset(ug_proc, 0,sizeof(UG_PROC_S));
    ug_proc->bin_len = image_size;

    ug_proc->ota_type = TYPE_DIFF;
    if(path == TUYA_OTA_PATH_SEC_A) {
        ug_proc->ota_type = TYPE_SEG_A;
    } else if(path == TUYA_OTA_PATH_SEC_B) {
        ug_proc->ota_type = TYPE_SEG_B; 
        ug_proc->stat = UGS_RECV_IMG_DATA_B;
    }

    //bk_printf("_ota_start_notify:%d, %d, %d, %d\r\n",type, ug_proc->bin_len, ug_proc->ota_type,ug_proc->stat);
    return 0;
}


/**
* @brief ota data process
*
* @param[in] pack:       point to ota pack
* @param[in] remain_len: ota pack remain len
*
* @note This API is used for ota data process
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET tkl_ota_data_process(TUYA_OTA_DATA_T *pack, UINT_T* remain_len)
{
    if(ug_proc == NULL) {
        bk_printf("ota don't start or start err,process error!\r\n");
        return OPRT_COM_ERROR;
    }

    if(ug_proc->ota_type == TYPE_SEG_A)
        return -1;

    //bk_printf("ug_proc->stat:%d\r\n",ug_proc->stat);
    if(ug_proc->stat == UGS_RECV_IMG_DATA_B) {
        if(!tkl_fist_flag) {
            tkl_fist_flag = 1;
            UINT_T off_size = BK_ADDR_CHANGE(TO_PHYSICS, pack->start_addr) % FLASH_SECTOR_SIZE;
            //bk_printf("off_size:%d,%d,addr:%x,%x, %x\r\n",off_size, off, BK_ADDR_CHANGE(TO_PHYSICS, pack->start_addr), VIRTUAL_TO_AB_PHYSICS(pack->start_addr), pack->start_addr);
            if(off_size != 0) {
                UCHAR_T *temp_buf = NULL;
                temp_buf = (UCHAR_T *) tkl_system_malloc(off_size);
                if(NULL == temp_buf) {
                    return OPRT_MALLOC_FAILED;
                }
                memset(temp_buf, 0, off_size);

                tkl_flash_read(VIRTUAL_TO_AB_PHYSICS(pack->start_addr), temp_buf, off_size);
                flash_area = FIRMWARE_AREA;
                tkl_ota_flash_erase(pack->start_addr, ug_proc->bin_len, (VOID *)&flash_area);

                tkl_flash_set_protect(FALSE);
                tkl_flash_write(VIRTUAL_TO_AB_PHYSICS(pack->start_addr), temp_buf, off_size);
                tkl_flash_set_protect(TRUE);

                tkl_system_free(temp_buf);
                temp_buf = NULL;
            }
        }

        flash_area = FIRMWARE_AREA;
        if(ug_proc->recv_data_cnt + pack->len >= ug_proc->bin_len) {
            pack->len = ug_proc->bin_len - ug_proc->recv_data_cnt;
            bk_printf("recv finish222222\r\n");
            flash_area = LAST_WRITE_FIRMWARE;
        }

        tkl_ota_flash_write(pack->start_addr, pack->data, pack->len, (VOID *)&flash_area);
        ug_proc->recv_data_cnt += pack->len;

        *remain_len = 0;
    } else {
        if(!tkl_fist_flag) {
            tkl_fist_flag = 1;
            flash_area = PATCH_AREA;
            tkl_ota_flash_erase(pack->start_addr, ug_proc->bin_len, (VOID *)&flash_area);
        }
        flash_area = PATCH_AREA;
        tkl_ota_flash_write(pack->start_addr, pack->data, pack->len, (VOID *)&flash_area);
    }
    
    return OPRT_OK;
}

/**
 * @brief firmware ota packet transform success inform, can do verify in this funcion
 * 
 * @param[in]        reset       need reset or not
 * 
 * @return OPRT_OK on success, others on failed
 */
OPERATE_RET tkl_ota_end_notify(BOOL_T reset)
{
    if (bbuf) {
        os_free(bbuf);
        bbuf = NULL;
    }
    tkl_fist_flag = 0;
    return OPRT_OK;
}


/**
* @brief get ota ability
*
* @param[out] image_size:  max image size
* @param[out] type:        bit0, 1 - support full package upgrade
                                 0 - dont support full package upgrade
*                          bit1, 1 - support compress package upgrade
                                 0 - dont support compress package upgrade
*                          bit2, 1 - support difference package upgrade
                                 0 - dont support difference package upgrade
* @note This API is used for get chip ota ability
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET tkl_ota_get_ability(UINT_T *image_size, TUYA_OTA_TYPE_E *type)
{
    *image_size = OTA_IMAGE_MAX_SIZE;

    *type = TUYA_OTA_FULL;  // only support diff ota for matter

    return OPRT_OK;
}



