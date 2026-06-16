/**
 * @file tkl_security.h
 * @brief Common process - security
 * @version 1.0.0
 * @date 2021-04-21
 *
 * @copyright Copyright 2021-2022 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TKL_SECURITY_H__
#define __TKL_SECURITY_H__

#ifdef __cplusplus
	extern "C" {
#endif

#include "tuya_cloud_types.h"


BOOL_T tkl_mbedtls_sha256(const UCHAR_T *input, UINT32_T len, UCHAR_T output[32], INT_T is224);

#ifdef __cplusplus
}
#endif
#endif
