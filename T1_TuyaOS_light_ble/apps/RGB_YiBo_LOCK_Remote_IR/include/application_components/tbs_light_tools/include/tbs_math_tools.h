/**
 * @file tbs_math_tools.h
 * @author www.tuya.com
 * @brief tbs_math_tools module is used to provide common mathematical tools
 * @version 0.1
 * @date 2022-08-23
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#ifndef __TBS_MATH_TOOLS_H__
#define __TBS_MATH_TOOLS_H__

#include "tdu_light_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
************************macro define************************
***********************************************************/
#define SET_BIT(value, bit)         (value |= (1 << bit))
#define CLR_BIT(value, bit)         (value &= ~(1 << bit))
#define GET_BIT(value, bit)         (value & (1 << bit))

#define size_get(x)                 (sizeof(x) / sizeof(x[0]))

#define LIGHT_GET_BIT(value, bit)   (0x01 & (value >> bit))

/***********************************************************
***********************typedef define***********************
***********************************************************/
/**
 * @brief string format
 */
typedef UCHAR_T CHAR_MODE_E;
#define CHAR_MODE_DEC 0     // %d
#define CHAR_MODE_HEX 4     // %04x

/***********************************************************
********************function declaration********************
***********************************************************/
/**
 * @brief get the maximum of 5 numbers
 *
 * @param[in] a: number 1
 * @param[in] b: number 2
 * @param[in] c: number 3
 * @param[in] d: number 4
 * @param[in] e: number 5
 *
 * @return the maximum value
 */
UINT_T tbs_math_get_max_value(IN UINT_T a, IN UINT_T b, IN UINT_T c, IN UINT_T d, IN UINT_T e);

/**
 * @brief get absolute value (for INT_T)
 *
 * @param[in] value: source value
 *
 * @return absolute value
 */
UINT_T tbs_math_get_int_abs_value(IN INT_T value);

/**
 * @brief get absolute value (for FLOAT_T)
 *
 * @param[in] value: source value
 *
 * @return absolute value
 */
FLOAT_T tbs_math_get_float_abs_value(IN FLOAT_T value);

/**
 * @brief get the validity of the specified bit
 *
 * @param[in] val: processing object
 * @param[in] bit: specified bit
 *
 * @return 1-valid，0-invalid
 */
UCHAR_T tbs_math_get_bit_valid(IN UCHAR_T val, IN UCHAR_T bit);

/**
 * @brief clear specified bit
 *
 * @param[in] val: processing object
 * @param[in] bit: specified bit
 *
 * @return the value after clearing the specified bit
 */
UCHAR_T tbs_math_clear_bit(IN UCHAR_T val, IN UCHAR_T bit);

/**
 * @brief calculate 10 to the [p] power
 *
 * @param[in] p: exponent
 *
 * @return calculation results
 */
UINT_T tbs_math_pow10(IN UCHAR_T p);

/**
 * @brief convert decimal string to decimal integer
 *
 * @param[in] p_str: decimal integer string, such as ["123"]
 * @param[in] str_len: string length
 * @param[out] p_dec: conversion result, such as [123/0x7B]
 *
 * @return the number of bytes occupied by the conversion result (0 ~ 4)
 */
UCHAR_T tbs_math_str_to_dec(IN CHAR_T *p_str, IN UCHAR_T str_len, OUT UINT_T *p_dec);

/**
 * @brief convert hex string to integer
 *
 * @param[in] p_str: hex integer string, such as ["7B"]
 * @param[in] str_len: string length
 * @param[out] hex: conversion result, such as [123/0x7B]
 *
 * @return none
 */
VOID_T tbs_math_str_to_hex(IN CHAR_T *p_str, IN UCHAR_T str_len, OUT UINT_T *hex);

/**
 * @brief convert hex code to string
 *
 * @param[in] p_hex: hex code
 * @param[in] hex_len: hex length
 * @param[out] p_str: string
 *
 * @return converted result，succ/fail
 */
UCHAR_T tbs_math_hex_to_str(IN UCHAR_T *p_hex, IN UINT_T hex_len, OUT UCHAR_T *p_str);

/**
 * @brief convert ASSIC code to integer
 *
 * @param[in] ascii_code: ASSIC code (a character)
 *
 * @return converted result
 */
UCHAR_T tbs_math_ascii_to_hex(IN CHAR_T ascii_code);

/**
 * @brief merge 2-byte string into one unsigned char data
 *        usually used after tbs_math_ascii_to_hex, such as:
 *        ["1F"] -> [0x01, 0x0F] -> [0x1F]
 *
 * @param[in] h: merge into the high 4 bits
 * @param[in] l: merge into the low 4 bits
 *
 * @return merged result
 */
UCHAR_T tbs_math_str_to_uchar(IN UCHAR_T h, IN UCHAR_T l);

/**
 * @brief merge 4-byte string into one unsigned short data
 *        usually used after tbs_math_ascii_to_hex, such as:
 *        ["1F2A"] -> [0x01, 0x0F, 0x02, 0x0A] -> [0x1F2A]
 *
 * @param[in] hh: merge into the high 4 bits of the high byte
 * @param[in] hl: merge into the low 4 bits of the high byte
 * @param[in] lh: merge into the high 4 bits of the low byte
 * @param[in] ll: merge into the low 4 bits of the low byte
 *
 * @return merged result
 */
USHORT_T tbs_math_str_to_ushort(IN UCHAR_T hh, IN UCHAR_T hl, IN UCHAR_T lh, IN UCHAR_T ll);

/**
 * @brief convert number to string
 *
 * @param[in] char_mode: target format
 * @param[in] num: number to convert
 * @param[in] len: length in bytes
 * @param[out] p_str: converted string
 *
 * @return none
 */
VOID_T tbs_math_num_to_str(IN CHAR_MODE_E char_mode, IN UINT_T num, IN UCHAR_T len, OUT CHAR_T *p_str);

/**
 * @brief compare two string
 *
 * @param[in] str1: string 1
 * @param[in] str2: string 2
 *
 * @return 0-different, 1-same
 */
INT_T tbs_math_string_compare(IN CHAR_T *str1, IN CHAR_T *str2);

/**
 * @brief convert big endian raw data to USHORT_T data
 *
 * @param[in] src_data: data to convert (UCHAR_T, big endian)
 *
 * @return converted value (USHORT_T)
 */
USHORT_T tbs_math_big_endian_data_to_ushort(IN UCHAR_T *src_data);

/**
 * @brief convert USHORT_T data to big endian raw data
 *
 * @param[in] value: value to convert (USHORT_T)
 * @param[out] src_data: converted value (UCHAR_T, big endian)
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_math_ushort_to_big_endian_data(IN USHORT_T value, OUT UCHAR_T *src_data);

/**
 * @brief convert hex integer string to hex integer array
 *
 * @param[in] str: string to convert
 * @param[out] data_buf: converted result (convert two characters to one byte), such as, "1A2B"->1A,2B
 *
 * @return number of bytes
 */
UCHAR_T tbs_math_str_to_hex_buf(CHAR_T *str, UCHAR_T *data_buf);

#ifdef __cplusplus
}
#endif

#endif /* __TBS_MATH_TOOLS_H__ */
