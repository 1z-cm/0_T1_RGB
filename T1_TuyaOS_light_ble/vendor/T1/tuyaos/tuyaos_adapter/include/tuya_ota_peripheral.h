/****************************************************************************
 * @file tuya_boot_perip_handle.h
 * @brief header file of tuya_boot_perip_handle
 * @version <0.0.1>
 * @date 2022-06-24
 *
 * @copyright Copyright(C) 2021-2022 Tuya Inc. All Rights Reserved.
 ****************************************************************************/

#ifndef __TUYA_OTA_PERIPHERAL_H__
#define __TUYA_OTA_PERIPHERAL_H__


/****************************************************************************
 * Included Files
 ****************************************************************************/
#include "tuya_cloud_types.h"


/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/
#define TUYA_PERIPHERAL_CONFIG_MAGIC 		0x5459424C
#define PERIPHERAL_MAX_SIZE  4096   //4K
#define PERIPHERAL_ADRRESS   0x1F4000


/****************************************************************************
 * Public Type Declarations
 ****************************************************************************/
#pragma pack(push)
#pragma pack(4)

/* PWM */
enum pwm_mode {
    PWM_MODE_NORMAL = 0,
    PWM_MODE_MUTEX
};

struct pwm_normal {
    UCHAR_T io;
    UCHAR_T duty;
    UINT_T freq;
};

struct pwm_mutex {
    UCHAR_T  io;
    UCHAR_T  duty;
    UINT_T freq;
    UINT_T dead_band;
};

struct pwm_ongoing {
    enum pwm_mode mode;
    union {
        struct pwm_normal normal;
        struct pwm_mutex mut;
    };
};

/* GPIO */
enum gpio_output_mode {
    BL_GPIO_OUTPUT,
    BL_GPIO_OUTPUT_PP,
    BL_GPIO_OUTPUT_OD,
};

/* Should be output mode */
struct gpio_ongoing {
    UCHAR_T io;
    UCHAR_T level;
    UCHAR_T output_mode;    /* @ref: enum gpio_output_mode */
    UCHAR_T padding;
};

struct perip_header {
    UINT_T magic;         /* Magic: "TYBL" */
    UINT_T pwm_data_len;
    UINT_T gpio_data_len;
};

#pragma pack(pop)


/****************************************************************************
 * Public Data
 ****************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

/****************************************************************************
 * Public Function Prototypes
 ****************************************************************************/

int tuya_ota_peripheral_status_keep(void);

void tuya_ota_peripheral_status_release(void);

#ifdef __cplusplus
}
#endif

#endif /* !__TUYA_BOOT_PERIP_HANDLE_H__ */
