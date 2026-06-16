#include "chip_support.h"
#include "rtos_error.h"
#include "uart_pub.h"
#include "sys_ctrl.h"
#include "sys_ctrl_pub.h"

/* If we don't want to check chip ID, the application can extern s_chip_id_check,
 * and set flag CHIP_ID_CHECK_SKIP. Generally speaking, we should NOT use it.
 * */
uint8_t s_chip_id_check = 0;

#define CHIP_ID_CHECK_SKIP      (1)
#define ALREADY_CHECKED_CHIP_ID (1<<1)

int bk_get_chip_info(chip_info_t *chip_info)
{
	chip_info->chip_id = sctrl_ctrl(CMD_GET_CHIP_ID, NULL);
	chip_info->dev_id = sctrl_ctrl(CMD_GET_DEVICE_ID, NULL);
	return kNoErr;
}

bool bk_is_chip_supported(void)
{
	chip_info_t supported_chips[] = SUPPORTED_CHIPS;
	chip_info_t chip_info;
	uint32_t chip_id_mask;
	uint32_t dev_id_mask;

	if (bk_get_chip_info(&chip_info) != kNoErr) {
		os_printf("Failed to read device id info, abort!!\n");
		return false;
	}

	for (int i = 0; i < sizeof(supported_chips)/sizeof(chip_info_t); i++) {
		chip_id_mask = supported_chips[i].chip_id_mask;
		dev_id_mask = supported_chips[i].dev_id_mask;

		if ( (supported_chips[i].chip_id & chip_id_mask) !=
			(chip_info.chip_id & chip_id_mask) ) {
			continue;
		}

		if ( (supported_chips[i].dev_id & dev_id_mask) !=
			(chip_info.dev_id & dev_id_mask) ) {
			continue;
		}

		os_printf("chip id=%x device id=%x\n", chip_info.chip_id, chip_info.dev_id);
		return true;
	}

	os_printf("Unsupported chip or dev (%x.%x)\n",chip_info.chip_id, chip_info.dev_id);
	return false;
}

static inline bool skip_chip_id_check(void)
{
	return !!(s_chip_id_check & CHIP_ID_CHECK_SKIP);
}

static inline bool already_check_chip_id(void)
{
	return !!(s_chip_id_check & ALREADY_CHECKED_CHIP_ID);
}

void bk_check_chip_id(void)
{
	if (skip_chip_id_check()) {
		return;
	}

	if (already_check_chip_id()) {
		return;
	}

	ASSERT(bk_is_chip_supported() == true);
	s_chip_id_check |= ALREADY_CHECKED_CHIP_ID;
}
