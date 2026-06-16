TUYA_PLATFORM_DIR := $(dir $(lastword $(MAKEFILE_LIST)))

# tuya os adapter includes
TUYA_PLATFORM_CFLAGS := -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/hostapd
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/utilities/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/init/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/adc
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/gpio
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/hci
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/i2c
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/pinmux
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/pwm
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/rtc
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/wifi
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/security
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/spi
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/flash
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/system
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/timer
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/uart
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/watchdog
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/network
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/bluetooth
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/pinmux/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/pm/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/system/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/security/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/network/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/wifi/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/rtc/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/watchdog/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/flash/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/hci/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/bluetooth/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/adc/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/gpio/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/uart/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/i2c/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/pwm/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/spi/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/timer/include
TUYA_PLATFORM_CFLAGS += -I$(TUYA_PLATFORM_DIR)tuyaos_adapter/include/wakeup/include

TUYA_PLATFORM_CFLAGS += -g -mthumb -mcpu=arm968e-s -march=armv5te -mthumb-interwork -mlittle-endian -Os -std=c99 -ffunction-sections -Wall -fsigned-char -fdata-sections -Wunknown-pragmas -nostdlib -Wno-unused-function -Wno-unused-but-set-variable
