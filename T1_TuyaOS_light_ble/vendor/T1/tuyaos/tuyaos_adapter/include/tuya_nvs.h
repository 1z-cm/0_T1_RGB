/**
* @file tuya_nvs_.h
* @brief Common process - adapter uf-partition
* @version 0.1
* @date 2022-08-06
*
* @copyright Copyright 2021-2022 Tuya Inc. All Rights Reserved.
*
*/
#ifndef __TUYA_NVS_H__
#define __TUYA_NVS_H__

#include "tuya_cloud_types.h"

#ifdef __cplusplus
extern "C" {
#endif


//初始化存储区
int tuya_nvs_init(void);

//KV写入接口
OPERATE_RET tuya_nvs_write(CHAR_T *key, UCHAR_T *value, USHORT_T len);

//KV读取接口
int tuya_nvs_read(CHAR_T *key, UCHAR_T *value, USHORT_T len);

//KV擦除接口
OPERATE_RET tuya_nvs_erase(CHAR_T *key);

//只读区-读取接口
OPERATE_RET tuya_nvs_write_once(CHAR_T *key, UCHAR_T *value, USHORT_T len);

//只读区-读取接口
OPERATE_RET tuya_nvs_read_once(CHAR_T *key, UCHAR_T *value, USHORT_T *len);



//test
VOID tuya_nvs_print_block_info(VOID);
VOID tuya_nvs_print_block_content(UCHAR_T block_idx);
VOID tuya_nvs_erase_all(VOID);
VOID tuya_nvs_defrag_enable_test(void);
#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif