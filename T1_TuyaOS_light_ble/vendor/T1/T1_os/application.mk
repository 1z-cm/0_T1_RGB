TOP_DIR = ../../..

# Initialize tool chain  /usr/bin/gcc-arm-none-eabi-4_9-2015q1/bin
# -------------------------------------------------------------------
#ARM_GCC_TOOLCHAIN = ../toolchain/gcc-arm-none-eabi-4_9-2015q1/bin

CROSS_COMPILE = $(TUYA_TOOLCHAIN_PRE)

CFG_BLE_5X_VERSION ?= 1
CFG_BLE_5X_RW ?= 5_2
CFG_BLE_5X_USE_RWIP_LIB ?= 1
CFG_GIT_VERSION ?= ""
CFG_WRAP_LIBC  ?= 1
# refrence to BUILD_MODE_xxx in sys_config.h
# 2: FULL-BINARAY-MODE(FULLBIN MODE LIKE BK7231N)
# 3: FULL-ATE-BINARAY-MODE(ATE MODE WITHOUT APP)
# 4: CALI-ATE-BINARAY-MODE(ATE MODE WITHOUT APP AND LWIP AND BLE AND SUPPLICANT)
# 5: THIN-BINARAY-MODE(FULLBIN MODE LIKE BK7231N, WITHOUT ATE) as default
CFG_BUILD_MODE ?= 5

# Compilation tools
AR = $(CROSS_COMPILE)ar
CC = $(CROSS_COMPILE)gcc
AS = $(CROSS_COMPILE)as
NM = $(CROSS_COMPILE)nm
LD = $(CROSS_COMPILE)gcc
GDB = $(CROSS_COMPILE)gdb
OBJCOPY = $(CROSS_COMPILE)objcopy
OBJDUMP = $(CROSS_COMPILE)objdump

Q := @
ifeq ($(V),1)
Q := 
endif
OS := $(shell uname)

ifeq ($(findstring CYGWIN, $(OS)), CYGWIN) 
PICK = $(AMEBA_TOOLDIR)pick.exe
PAD  = $(AMEBA_TOOLDIR)padding.exe
CHKSUM = $(AMEBA_TOOLDIR)checksum.exe
OTA = $(AMEBA_TOOLDIR)ota.exe
else
PICK = $(AMEBA_TOOLDIR)pick
PAD  = $(AMEBA_TOOLDIR)padding
CHKSUM = $(AMEBA_TOOLDIR)checksum
OTA = $(AMEBA_TOOLDIR)ota
endif

ifeq ($(ECHO),)
ECHO=echo
endif

-include .config

# -------------------------------------------------------------------
# Initialize target name and target object files
# -------------------------------------------------------------------

WPA_VERSION := hostapd-2.5
ifeq ($(CFG_USE_WPA_29),1)
WPA_VERSION := wpa_supplicant-2.9
endif

all: application 

TARGET=Debug

OBJ_DIR=$(TARGET)
BIN_DIR=$(TARGET)

# -------------------------------------------------------------------
# Include folder list
# -------------------------------------------------------------------
INCLUDES =

INCLUDES += -I./T1/common
INCLUDES += -I./T1/demo
INCLUDES += -I./T1/app
INCLUDES += -I./T1/app/config
INCLUDES += -I./T1/app/standalone-station
INCLUDES += -I./T1/app/standalone-ap
INCLUDES += -I./T1/ip/common
INCLUDES += -I./T1/ip/ke/
INCLUDES += -I./T1/ip/mac/
INCLUDES += -I./T1/ip/lmac/src/hal
INCLUDES += -I./T1/ip/lmac/src/mm
INCLUDES += -I./T1/ip/lmac/src/ps
INCLUDES += -I./T1/ip/lmac/src/rd
INCLUDES += -I./T1/ip/lmac/src/rwnx
INCLUDES += -I./T1/ip/lmac/src/rx
INCLUDES += -I./T1/ip/lmac/src/scan
INCLUDES += -I./T1/ip/lmac/src/sta
INCLUDES += -I./T1/ip/lmac/src/tx
INCLUDES += -I./T1/ip/lmac/src/vif
INCLUDES += -I./T1/ip/lmac/src/rx/rxl
INCLUDES += -I./T1/ip/lmac/src/tx/txl
INCLUDES += -I./T1/ip/lmac/src/p2p
INCLUDES += -I./T1/ip/lmac/src/chan
INCLUDES += -I./T1/ip/lmac/src/td
INCLUDES += -I./T1/ip/lmac/src/tpc
INCLUDES += -I./T1/ip/lmac/src/tdls
INCLUDES += -I./T1/ip/umac/src/mesh
INCLUDES += -I./T1/ip/umac/src/mfp
INCLUDES += -I./T1/ip/umac/src/rc
INCLUDES += -I./T1/ip/umac/src/apm
INCLUDES += -I./T1/ip/umac/src/bam
INCLUDES += -I./T1/ip/umac/src/llc
INCLUDES += -I./T1/ip/umac/src/me
INCLUDES += -I./T1/ip/umac/src/rxu
INCLUDES += -I./T1/ip/umac/src/scanu
INCLUDES += -I./T1/ip/umac/src/sm
INCLUDES += -I./T1/ip/umac/src/txu
INCLUDES += -I./T1/driver/include
INCLUDES += -I./T1/driver/common/reg
INCLUDES += -I./T1/driver/entry
INCLUDES += -I./T1/driver/dma
INCLUDES += -I./T1/driver/intc
INCLUDES += -I./T1/driver/phy
INCLUDES += -I./T1/driver/pwm
INCLUDES += -I./T1/driver/rc_beken
INCLUDES += -I./T1/driver/flash
INCLUDES += -I./T1/driver/rw_pub
INCLUDES += -I./T1/driver/common/reg
INCLUDES += -I./T1/driver/common
INCLUDES += -I./T1/driver/uart
INCLUDES += -I./T1/driver/sys_ctrl
INCLUDES += -I./T1/driver/gpio
INCLUDES += -I./T1/driver/general_dma
INCLUDES += -I./T1/driver/spidma
INCLUDES += -I./T1/driver/icu
INCLUDES += -I./T1/driver/spi
INCLUDES += -I./T1/driver/timer
#INCLUDES += -I./T1/driver/ble 
#INCLUDES += -I./T1/driver/ble/ble_pub/ip/ble/hl/inc 
#INCLUDES += -I./T1/driver/ble/ble_pub/ip/ble/profiles/sdp/api 
#INCLUDES += -I./T1/driver/ble/ble_pub/ip/ble/profiles/comm/api 
#INCLUDES += -I./T1/driver/ble/ble_pub/modules/rwip/api 
#INCLUDES += -I./T1/driver/ble/ble_pub/modules/app/api 
#INCLUDES += -I./T1/driver/ble/ble_pub/modules/common/api 
#INCLUDES += -I./T1/driver/ble/ble_pub/modules/dbg/api 
#INCLUDES += -I./T1/driver/ble/ble_pub/modules/rwip/api 
#INCLUDES += -I./T1/driver/ble/ble_pub/modules/rf/api 
#INCLUDES += -I./T1/driver/ble/ble_pub/modules/ecc_p256/api 
#INCLUDES += -I./T1/driver/ble/ble_pub/plf/refip/src/arch 
#INCLUDES += -I./T1/driver/ble/ble_pub/plf/refip/src/arch/boot 
#INCLUDES += -I./T1/driver/ble/ble_pub/plf/refip/src/arch/compiler 
#INCLUDES += -I./T1/driver/ble/ble_pub/plf/refip/src/arch/ll 
#INCLUDES += -I./T1/driver/ble/ble_pub/plf/refip/src/arch                                                     
#INCLUDES += -I./T1/driver/ble/ble_pub/plf/refip/src/build/ble_full/reg/fw                                    
#INCLUDES += -I./T1/driver/ble/ble_pub/plf/refip/src/driver/reg                                               
#INCLUDES += -I./T1/driver/ble/ble_pub/plf/refip/src/driver/ble_icu                                           
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/hl/inc                                                          
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/hl/api                                                          
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/hl/src/gap/gapc 
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/hl/src/gap/gapm 
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/hl/src/gap/smpc 
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/hl/src/gap/smpm 
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/hl/src/gap 
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/hl/src/gatt/attc 
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/hl/src/gatt/attm 
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/hl/src/gatt/atts 
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/hl/src/gatt 
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/hl/src/gatt/gattc 
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/hl/src/gatt/gattm 
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/hl/src/l2c/l2cc 
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/hl/src/l2c/l2cm 
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/ll/src/rwble                                                    
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/ll/src/lld                                                      
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/ll/src/em                                                       
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/ll/src/llm                                                      
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ble/ll/src/llc                                                      
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/em/api                                                              
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ea/api                                                              
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/hci/api 
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/hci/src                                                             
#INCLUDES += -I./T1/driver/ble/ble_lib/ip/ahi/api                                                             
#INCLUDES += -I./T1/driver/ble/ble_lib/modules/ke/api                                                         
#INCLUDES += -I./T1/driver/ble/ble_lib/modules/ke/src                                                         
#INCLUDES += -I./T1/driver/ble/ble_lib/modules/h4tl/api  
INCLUDES += -I./T1/func/include
INCLUDES += -I./T1/func/misc
INCLUDES += -I./T1/func/rf_test
INCLUDES += -I./T1/func/bk7011_cal
INCLUDES += -I./T1/func/user_driver
INCLUDES += -I./T1/func/power_save
INCLUDES += -I./T1/func/uart_debug
INCLUDES += -I./T1/func/ethernet_intf
INCLUDES += -I./T1/func/$(WPA_VERSION)/hostapd
INCLUDES += -I./T1/func/$(WPA_VERSION)/bk_patch
INCLUDES += -I./T1/func/$(WPA_VERSION)/src/utils
INCLUDES += -I./T1/func/$(WPA_VERSION)/src/ap
INCLUDES += -I./T1/func/$(WPA_VERSION)/src/common
INCLUDES += -I./T1/func/$(WPA_VERSION)/src/drivers
INCLUDES += -I./T1/func/$(WPA_VERSION)/src
INCLUDES += -I./T1/func/$(WPA_VERSION)/wpa_supplicant
INCLUDES += -I./T1/func/$(WPA_VERSION)/bk_patch
#INCLUDES += -I./T1/func/lwip_intf/lwip-2.0.2
#INCLUDES += -I./T1/func/lwip_intf/lwip-2.0.2/src
#INCLUDES += -I./T1/func/lwip_intf/lwip-2.0.2/port
#INCLUDES += -I./T1/func/lwip_intf/lwip-2.0.2/src/include
#INCLUDES += -I./T1/func/lwip_intf/lwip-2.0.2/src/include/netif
#INCLUDES += -I./T1/func/lwip_intf/lwip-2.0.2/src/include/lwip
INCLUDES += -I../tuyaos/tuyaos_adapter/include
INCLUDES += -I../tuyaos/tuyaos_adapter/include/lwip
INCLUDES += -I./T1/func/temp_detect
INCLUDES += -I./T1/func/spidma_intf
INCLUDES += -I./T1/func/rwnx_intf
INCLUDES += -I./T1/func/joint_up
#INCLUDES += -I./T1/func/top_task
INCLUDES += -I./T1/os/include
INCLUDES += -I./T1/os/FreeRTOSv9.0.0/FreeRTOS/Source/portable/Keil/ARM968es
INCLUDES += -I./T1/os/FreeRTOSv9.0.0/FreeRTOS/Source/include
INCLUDES += -I./T1/os/FreeRTOSv9.0.0

ifeq ($(CFG_WRAP_LIBC),1)
INCLUDES += -I./T1/func/libc
endif

# For WPA3
ifeq ($(CFG_WPA3),1)
INCLUDES += -I./T1/func/wolfssl
endif

OS_LIB   = $(BIN_DIR)/libos.a
DRV_LIB  = $(BIN_DIR)/libdriver.a
BLE_PUB  = $(BIN_DIR)/libble_pub.a
APP_LIB  = $(BIN_DIR)/libapp.a
WPA_LIB  = $(BIN_DIR)/libwpa.a
LWIP_LIB = $(BIN_DIR)/liblwip.a
FUNC_LIB = $(BIN_DIR)/libfunc.a
TUYA_LIB = $(BIN_DIR)/libtuya.a

# -------------------------------------------------------------------
# Source file list
# -------------------------------------------------------------------
SRC_APP_C =
SRC_DRV_C =
SRC_BLE_C =
SRC_FUNC_C =
SRC_WPA_C =
SRC_LWIP_C =
SRC_OS_MARM =
SRC_OS_THUMB =
SRC_TUYA_C =

SRC_DRV_TS2_C =
SRC_DRV_ATE_C =

#application layer
SRC_APP_C += ./T1/app/app_bk.c
SRC_APP_C += ./T1/app/ate_app.c
SRC_APP_C += ./T1/app/config/param_config.c
SRC_APP_C += ./T1/app/standalone-ap/sa_ap.c
SRC_APP_C += ./T1/app/standalone-station/sa_station.c

#demo module
SRC_APP_C += ./T1/demo/ieee802_11_demo.c

#driver layer
SRC_DRV_C += ./T1/driver/common/dd.c
SRC_DRV_C += ./T1/driver/common/drv_model.c
SRC_DRV_C += ./T1/driver/dma/dma.c
SRC_DRV_C += ./T1/driver/driver.c
SRC_DRV_C += ./T1/driver/entry/arch_main.c
#SRC_DRV_C += ./T1/driver/fft/fft.c
SRC_DRV_C += ./T1/driver/flash/flash.c
SRC_DRV_C += ./T1/driver/general_dma/general_dma.c
SRC_DRV_C += ./T1/driver/gpio/gpio.c
#SRC_DRV_C += ./T1/driver/i2s/i2s.c
SRC_DRV_C += ./T1/driver/icu/icu.c
SRC_DRV_C += ./T1/driver/intc/intc.c
SRC_DRV_C += ./T1/driver/irda/irda.c
SRC_DRV_C += ./T1/driver/macphy_bypass/mac_phy_bypass.c
SRC_DRV_C += ./T1/driver/phy/phy_trident.c
SRC_DRV_C += ./T1/driver/pwm/pwm.c
SRC_DRV_C += ./T1/driver/pwm/pwm_new.c
SRC_DRV_C += ./T1/driver/pwm/mcu_ps_timer.c
SRC_DRV_C += ./T1/driver/pwm/bk_timer.c
#SRC_DRV_C += ./T1/driver/pwm/bk_timer_extense.c
SRC_DRV_C += ./T1/driver/rw_pub/rw_platf_pub.c
#SRC_DRV_C += ./T1/driver/saradc/saradc.c
SRC_DRV_C += ./T1/driver/saradc/saradc_bk7238.c
SRC_DRV_C += ./T1/driver/spi/spi_bk7231n.c
SRC_DRV_C += ./T1/driver/spi/spi_master_bk7231n.c
SRC_DRV_C += ./T1/driver/spi/spi_master_dma_bk7231n.c
SRC_DRV_C += ./T1/driver/spi/spi_slave_bk7231n.c
SRC_DRV_C += ./T1/driver/spi/spi_slave_dma_bk7231n.c
SRC_DRV_C += ./T1/driver/spidma/spidma.c
SRC_DRV_C += ./T1/driver/sys_ctrl/sys_ctrl.c
SRC_DRV_C += ./T1/driver/uart/Retarget.c
SRC_DRV_C += ./T1/driver/uart/uart_bk.c
SRC_DRV_C += ./T1/driver/uart/sim_uart.c
SRC_DRV_C += ./T1/driver/timer/timer_delay.c
SRC_DRV_C += ./T1/driver/uart/printf.c
SRC_DRV_C += ./T1/driver/wdt/wdt.c
SRC_DRV_C += ./T1/driver/calendar/calendar.c

####################################################
#rw head start
#ifeq (${CFG_BLE_5X_VERSION}${CFG_BLE_5X_RW},11)
ifeq ("${CFG_BLE_5X_VERSION}", "1")
ifeq ("${CFG_BLE_5X_RW}", "5_1")
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/api
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/inc
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapc
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapm
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gatt
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gatt/attc
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gatt/attm
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gatt/atts
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gatt/gattc
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gatt/gattm
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/l2c/l2cc
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/l2c/l2cm
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/api
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/import/reg
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llc
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/lld
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llm
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/em/api
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/hci/api
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/hci/src
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/sch/api
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/ip/sch/import
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/modules/aes/api
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/modules/aes/src
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/modules/common/api
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/modules/dbg/api
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/modules/dbg/src
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/modules/ecc_p256/api
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/modules/h4tl/api
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/modules/ke/api
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_lib/modules/ke/src
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_pub/prf
INCLUDES += -I./T1/driver/ble_5_x_rw/platform/7231n/rwip/api
INCLUDES += -I./T1/driver/ble_5_x_rw/platform/7231n/rwip/import/reg
INCLUDES += -I./T1/driver/ble_5_x_rw/platform/7231n/nvds/api
INCLUDES += -I./T1/driver/ble_5_x_rw/platform/7231n/config
INCLUDES += -I./T1/driver/ble_5_x_rw/platform/7231n/driver/reg
INCLUDES += -I./T1/driver/ble_5_x_rw/platform/7231n/driver/rf
INCLUDES += -I./T1/driver/ble_5_x_rw/platform/7231n/driver/uart
INCLUDES += -I./T1/driver/ble_5_x_rw/platform/7231n/entry
INCLUDES += -I./T1/driver/ble_5_x_rw/arch/armv5
INCLUDES += -I./T1/driver/ble_5_x_rw/arch/armv5/ll
INCLUDES += -I./T1/driver/ble_5_x_rw/arch/armv5/compiler
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_pub/profiles/comm/api
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_pub/app/api
INCLUDES += -I./T1/driver/ble_5_x_rw/ble_pub/ui
#rw head end

####################################################
ifeq ("${CFG_BLE_5X_USE_RWIP_LIB}", "0")
#rw source start
#ble lib
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapc/gapc.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapc/gapc_cte.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapc/gapc_hci.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapc/gapc_past.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapc/gapc_sig.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapc/gapc_smp.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapc/gapc_task.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapm/gapm.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapm/gapm_actv.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapm/gapm_addr.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapm/gapm_adv.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapm/gapm_cfg.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapm/gapm_init.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapm/gapm_list.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapm/gapm_per_sync.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapm/gapm_scan.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapm/gapm_smp.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gap/gapm/gapm_task.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gatt/attc/attc.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gatt/attm/attm.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gatt/attm/attm_db.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gatt/atts/atts.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gatt/gattc/gattc.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gatt/gattc/gattc_rc.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gatt/gattc/gattc_sdp.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gatt/gattc/gattc_svc.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gatt/gattc/gattc_task.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gatt/gattm/gattm.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/gatt/gattm/gattm_task.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/l2c/l2cc/l2cc.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/l2c/l2cc/l2cc_lecb.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/l2c/l2cc/l2cc_pdu.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/l2c/l2cc/l2cc_sig.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/l2c/l2cc/l2cc_task.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/l2c/l2cm/l2cm.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/hl/src/rwble_hl/rwble_hl.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/co/ble_util_buf.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llc/llc.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llc/llc_chmap_upd.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llc/llc_clk_acc.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llc/llc_con_upd.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llc/llc_cte.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llc/llc_dbg.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llc/llc_disconnect.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llc/llc_dl_upd.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llc/llc_encrypt.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llc/llc_feat_exch.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llc/llc_hci.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llc/llc_le_ping.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llc/llc_llcp.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llc/llc_past.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llc/llc_phy_upd.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llc/llc_task.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llc/llc_ver_exch.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/lld/lld.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/lld/lld_adv.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/lld/lld_con.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/lld/lld_init.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/lld/lld_per_adv.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/lld/lld_scan.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/lld/lld_sync.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/lld/lld_test.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llm/llm.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llm/llm_adv.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llm/llm_hci.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llm/llm_init.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llm/llm_scan.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llm/llm_task.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/ble/ll/src/llm/llm_test.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/hci/src/hci.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/hci/src/hci_fc.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/hci/src/hci_msg.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/hci/src/hci_tl.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/sch/src/sch_alarm.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/sch/src/sch_arb.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/sch/src/sch_plan.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/sch/src/sch_prog.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/ip/sch/src/sch_slice.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/aes/src/ble_aes.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/aes/src/ble_aes_c1.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/aes/src/ble_aes_ccm.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/aes/src/ble_aes_cmac.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/aes/src/ble_aes_f4.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/aes/src/ble_aes_f5.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/aes/src/ble_aes_f6.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/aes/src/ble_aes_g2.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/aes/src/ble_aes_k1.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/aes/src/ble_aes_k2.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/aes/src/ble_aes_k3.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/aes/src/ble_aes_k4.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/aes/src/ble_aes_rpa.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/aes/src/ble_aes_s1.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/common/src/common_list.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/common/src/common_utils.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/dbg/src/dbg.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/dbg/src/dbg_iqgen.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/dbg/src/dbg_mwsgen.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/dbg/src/dbg_swdiag.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/dbg/src/dbg_task.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/dbg/src/dbg_trc.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/dbg/src/dbg_trc_mem.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/dbg/src/dbg_trc_tl.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/ecc_p256/src/ecc_p256.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/h4tl/src/h4tl.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/ke/src/kernel.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/ke/src/kernel_event.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/ke/src/kernel_mem.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/ke/src/kernel_msg.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/ke/src/kernel_queue.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/ke/src/kernel_task.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/ke/src/kernel_timer.c
SRC_C += ./T1/driver/ble_5_x_rw/ble_lib/modules/rwip/rwip_driver.c
####################################################
endif  ###ifeq ("${CFG_BLE_5X_USE_RWIP_LIB}", "0")

#ble pub
SRC_BLE_C += ./T1/driver/ble_5_x_rw/ble_pub/prf/prf.c
SRC_BLE_C += ./T1/driver/ble_5_x_rw/ble_pub/prf/prf_utils.c
SRC_BLE_C += ./T1/driver/ble_5_x_rw/ble_pub/profiles/comm/src/comm.c
SRC_BLE_C += ./T1/driver/ble_5_x_rw/ble_pub/profiles/comm/src/comm_task.c
SRC_BLE_C += ./T1/driver/ble_5_x_rw/ble_pub/app/src/app_comm.c
SRC_BLE_C += ./T1/driver/ble_5_x_rw/ble_pub/app/src/app_ble.c
SRC_BLE_C += ./T1/driver/ble_5_x_rw/ble_pub/app/src/app_task.c
SRC_BLE_C += ./T1/driver/ble_5_x_rw/ble_pub/ui/ble_ui.c
SRC_BLE_C += ./T1/driver/ble_5_x_rw/platform/7231n/rwip/src/rwip.c
SRC_BLE_C += ./T1/driver/ble_5_x_rw/platform/7231n/rwip/src/rwble.c
SRC_BLE_C += ./T1/driver/ble_5_x_rw/platform/7231n/entry/ble_main.c
SRC_BLE_C += ./T1/driver/ble_5_x_rw/platform/7231n/driver/rf/rf_xvr.c
SRC_BLE_C += ./T1/driver/ble_5_x_rw/platform/7231n/driver/uart/uart_ble.c
SRC_BLE_C += ./T1/driver/ble_5_x_rw/platform/7231n/driver/rf/ble_rf_port.c
SRC_BLE_C += ./T1/driver/ble_5_x_rw/ble_pub/app/src/app_ble_task.c

#rw source end
endif
################################################################
#else
################################################################
ifeq ("${CFG_BLE_5X_RW}", "5_2")
INCLUDES += -I./T1/driver/ble_5_2/arch/armv5
INCLUDES += -I./T1/driver/ble_5_2/arch/armv5/compiler
INCLUDES += -I./T1/driver/ble_5_2/arch/armv5/ll
ifeq ("${CFG_USE_BK_HOST}", "1")
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ahi/api
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/hl/api
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/hl/inc
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/hl/src/gap/gapc
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/hl/src/gap/gapm
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/hl/src/gap
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/hl/src/gatt
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/hl/src/inc
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/hl/src/l2cap
INCLUDES += -I./T1/driver/ble_5_2/ble_pub/app/api
INCLUDES += -I./T1/driver/ble_5_2/ble_pub/profiles/bk_comm/api
INCLUDES += -I./T1/driver/ble_5_2/ble_pub/ui
INCLUDES += -I./T1/app/app_ble
endif
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/iso/data_path
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/iso/data_path/isogen/src
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/iso/data_path/isoohci/api
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/iso/data_path/isoohci/src
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/ll/api
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/ll/import/reg
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/ll/src
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/ll/src/llc
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/ll/src/lld
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/ll/src/lli
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/ll/src/llm
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/hl/api
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/ble/hl/inc/
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/em/api
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/hci/api
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/hci/src
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/sch/api
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/ip/sch/import
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/modules/aes/api
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/modules/aes/src
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/modules/common/api
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/modules/dbg/api
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/modules/ecc_p256/api
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/modules/h4tl/api
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/modules/ke/api
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/modules/ke/src
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/modules/rwip/api
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/modules/rwip/import/reg
INCLUDES += -I./T1/driver/ble_5_2/ble_lib/modules/rwip/src
INCLUDES += -I./T1/driver/ble_5_2/platform/7238/config
INCLUDES += -I./T1/driver/ble_5_2/platform/7238/driver/reg
INCLUDES += -I./T1/driver/ble_5_2/platform/7238/driver/rf
INCLUDES += -I./T1/driver/ble_5_2/platform/7238/driver/uart
INCLUDES += -I./T1/driver/ble_5_2/platform/7238/entry
INCLUDES += -I./T1/driver/ble_5_2/platform/7238/nvds/api

ifeq ("${CFG_USE_BK_HOST}", "1")
SRC_BLE_C += ./T1/app/app_ble/ble_app_core.c
SRC_BLE_C += ./T1/app/app_ble/ble_port.c
SRC_BLE_C += ./T1/driver/ble_5_2/ble_pub/app/src/app_ble.c
SRC_BLE_C += ./T1/driver/ble_5_2/ble_pub/app/src/app_task.c
SRC_BLE_C += ./T1/driver/ble_5_2/ble_pub/app/src/app_comm.c
SRC_BLE_C += ./T1/driver/ble_5_2/ble_pub/ui/ble_ui.c
#SRC_BLE_C += ./T1/driver/ble_5_2/platform/7238/nvds/src/nvds.c
SRC_BLE_C += ./T1/driver/ble_5_2/ble_pub/profiles/bk_comm/src/comm.c
SRC_BLE_C += ./T1/driver/ble_5_2/ble_pub/profiles/bk_comm/src/comm_task.c
SRC_BLE_C += ./T1/driver/ble_5_2/ble_lib/ip/hci/src/hci_fc.c
SRC_BLE_C += ./T1/driver/ble_5_2/ble_lib/ip/hci/src/hci_msg.c
SRC_BLE_C += ./T1/driver/ble_5_2/ble_lib/ip/hci/src/hci_tl.c
endif
SRC_BLE_C += ./T1/driver/ble_5_2/ble_lib/ip/hci/src/hci.c
SRC_BLE_C += ./T1/driver/ble_5_2/ble_lib/modules/rwip/src/rwip.c
SRC_BLE_C += ./T1/driver/ble_5_2/platform/7238/entry/ble_main.c
SRC_BLE_C += ./T1/driver/ble_5_2/platform/7238/driver/uart/uart_ble.c
SRC_BLE_C += ./T1/driver/ble_5_2/platform/7238/driver/rf/ble_rf_port.c
SRC_BLE_C += ./T1/driver/ble_5_2/platform/7238/driver/rf/rf_xvr.c

endif
endif ##ifeq ("${CFG_BLE_5X_VERSION}", "1")
####################################################

#function layer
SRC_FUNC_C += ./T1/func/func.c
SRC_FUNC_C += ./T1/func/bk7011_cal/bk_cal_pub.c
SRC_FUNC_C += ./T1/func/bk7011_cal/bk7011_cal.c
SRC_FUNC_C += ./T1/func/bk7011_cal/bk7231U_cal.c
SRC_FUNC_C += ./T1/func/bk7011_cal/bk7231N_cal.c
SRC_FUNC_C += ./T1/func/bk7011_cal/bk7238_cal.c
SRC_FUNC_C += ./T1/func/bk7011_cal/chip_support.c
SRC_FUNC_C += ./T1/func/bk7011_cal/manual_cal_bk7238.c
SRC_FUNC_C += ./T1/func/joint_up/role_launch.c
SRC_WPA_C += ./T1/func/hostapd_intf/hostapd_intf.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/bk_patch/ddrv.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/bk_patch/signal.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/bk_patch/sk_intf.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/bk_patch/fake_socket.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/hostapd/main_none.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/aes-unwrap.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/aes-wrap.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/rc4.c
ifeq ($(CFG_WPA_CRYPTO_MBEDTLS),1)
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/crypto_mbedtls.c
else
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/aes-internal.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/aes-internal-dec.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/aes-internal-enc.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/md5.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/md5-internal.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/sha1.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/sha1-internal.c
endif
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/sha1-pbkdf2.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/sha1-prf.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/tls_none.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/ap_config.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/ap_drv_ops.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/ap_list.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/ap_mlme.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/beacon.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/drv_callbacks.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/hostapd.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/hw_features.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/ieee802_11_auth.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/ieee802_11.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/ieee802_11_ht.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/ieee802_11_shared.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/ieee802_1x.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/sta_info.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/tkip_countermeasures.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/utils.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/wmm.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/wpa_auth.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/wpa_auth_glue.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/wpa_auth_ie.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/common/hw_features_common.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/common/ieee802_11_common.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/common/wpa_common.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/drivers/driver_beken.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/drivers/driver_common.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/drivers/drivers.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/l2_packet/l2_packet_none.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/rsn_supp/wpa.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/rsn_supp/wpa_ie.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/utils/common.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/utils/eloop.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/utils/os_none.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/utils/wpabuf.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/wpa_supplicant/blacklist.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/wpa_supplicant/bss.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/wpa_supplicant/config.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/wpa_supplicant/config_none.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/wpa_supplicant/events.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/wpa_supplicant/main_supplicant.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/wpa_supplicant/notify.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/wpa_supplicant/wmm_ac.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/wpa_supplicant/wpa_scan.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/wpa_supplicant/wpas_glue.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/wpa_supplicant/wpa_supplicant.c

ifeq ($(CFG_USE_WPA_29),1)
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/wpa_supplicant/op_classes.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/rsn_supp/pmksa_cache.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/ap/pmksa_cache_auth.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/common/notifier.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/common/wpa_psk_cache.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/utils/wpa_debug.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/wpa_supplicant/ctrl_iface.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/wpa_supplicant/wlan.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/wpa_supplicant/sme.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/wpa_supplicant/cmd_wlan.c
endif

# for WPA3
ifeq ($(CFG_WPA3),1)
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/common/sae.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/common/dragonfly.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/aes-ctr.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/aes-omac1.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/aes-siv.c
#SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/crypto_wolfssl.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/crypto_mbedtls-bignum.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/crypto_mbedtls-ec.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/dh_group5.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/dh_groups.c
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/sha256.c
ifneq ($(CFG_WPA_CRYPTO_MBEDTLS),1)
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/sha256-internal.c
endif
SRC_WPA_C += ./T1/func/$(WPA_VERSION)/src/crypto/sha256-prf.c
endif # CFG_WPA3

ifeq ($(CFG_WRAP_LIBC),1)
SRC_FUNC_C += ./T1/func/libc/errno/lib_errno.c
SRC_FUNC_C += ./T1/func/libc/math/lib_exp.c
SRC_FUNC_C += ./T1/func/libc/math/lib_libexpi.c
SRC_FUNC_C += ./T1/func/libc/math/lib_log.c
SRC_FUNC_C += ./T1/func/libc/math/lib_pow.c
SRC_FUNC_C += ./T1/func/libc/stdio/lib_libvscanf.c
SRC_FUNC_C += ./T1/func/libc/stdio/lib_memsistream.c
SRC_FUNC_C += ./T1/func/libc/stdio/lib_meminstream.c
SRC_FUNC_C += ./T1/func/libc/stdio/lib_sscanf.c
SRC_FUNC_C += ./T1/func/libc/stdio/lib_vsscanf.c
SRC_FUNC_C += ./T1/func/libc/stdlib/lib_checkbase.c
SRC_FUNC_C += ./T1/func/libc/stdlib/lib_strtod.c
SRC_FUNC_C += ./T1/func/libc/stdlib/lib_qsort.c
SRC_FUNC_C += ./T1/func/libc/stdlib/lib_srand.c
SRC_FUNC_C += ./T1/func/libc/stdlib/lib_strtol.c
SRC_FUNC_C += ./T1/func/libc/stdlib/lib_strtoll.c
SRC_FUNC_C += ./T1/func/libc/stdlib/lib_strtoul.c
SRC_FUNC_C += ./T1/func/libc/stdlib/lib_strtoull.c
SRC_FUNC_C += ./T1/func/libc/string/lib_isbasedigit.c
endif

SRC_LWIP_C += ./T1/func/lwip_intf/dhcpd/dhcp-server.c
SRC_LWIP_C += ./T1/func/lwip_intf/dhcpd/dhcp-server-main.c
SRC_FUNC_C += ./T1/func/misc/fake_clock.c
SRC_FUNC_C += ./T1/func/misc/target_util.c
SRC_FUNC_C += ./T1/func/misc/start_type.c
SRC_FUNC_C += ./T1/func/misc/soft_encrypt.c
SRC_FUNC_C += ./T1/func/power_save/power_save.c
SRC_FUNC_C += ./T1/func/power_save/manual_ps.c
SRC_FUNC_C += ./T1/func/power_save/mcu_ps.c
#SRC_FUNC_C += ./T1/func/rf_test/rx_sensitivity.c
#SRC_FUNC_C += ./T1/func/rf_test/tx_evm.c
SRC_FUNC_C += ./T1/func/rwnx_intf/rw_ieee80211.c
SRC_FUNC_C += ./T1/func/rwnx_intf/rw_msdu.c
SRC_FUNC_C += ./T1/func/rwnx_intf/rw_msg_rx.c
SRC_FUNC_C += ./T1/func/rwnx_intf/rw_msg_tx.c
SRC_FUNC_C += ./T1/func/sim_uart/gpio_uart.c
SRC_FUNC_C += ./T1/func/sim_uart/pwm_uart.c
SRC_FUNC_C += ./T1/func/spidma_intf/spidma_intf.c
SRC_FUNC_C += ./T1/func/temp_detect/temp_detect.c
#SRC_FUNC_C += ./T1/func/uart_debug/cmd_evm.c
#SRC_FUNC_C += ./T1/func/uart_debug/cmd_help.c
#SRC_FUNC_C += ./T1/func/uart_debug/cmd_reg.c
#SRC_FUNC_C += ./T1/func/uart_debug/cmd_rx_sensitivity.c
#SRC_FUNC_C += ./T1/func/uart_debug/command_line.c
#SRC_FUNC_C += ./T1/func/uart_debug/command_table.c
#SRC_FUNC_C += ./T1/func/uart_debug/udebug.c
SRC_FUNC_C += ./T1/func/user_driver/BkDriverFlash.c
SRC_FUNC_C += ./T1/func/user_driver/BkDriverRng.c
SRC_FUNC_C += ./T1/func/user_driver/BkDriverGpio.c
SRC_FUNC_C += ./T1/func/user_driver/BkDriverPwm.c
SRC_FUNC_C += ./T1/func/user_driver/BkDriverUart.c
SRC_FUNC_C += ./T1/func/user_driver/BkDriverWdg.c
SRC_FUNC_C += ./T1/func/user_driver/BkDriverTimer.c
#SRC_FUNC_C += ./T1/func/wlan_ui/wlan_cli.c
SRC_FUNC_C += ./T1/func/wlan_ui/wlan_ui.c
SRC_FUNC_C += ./T1/func/net_param_intf/net_param.c
#SRC_FUNC_C += ./T1/func/top_task/force_mcu_ps.c
#SRC_FUNC_C += ./T1/func/top_task/force_mac_ps.c
SRC_FUNC_C += ./T1/func/misc/flash_bypass.c

ifeq ($(CFG_LOW_VOLTAGE_PS), 1)
SRC_FUNC_C += ./T1/func/power_save/low_voltage_ps.c
SRC_FUNC_C += ./T1/func/power_save/low_voltage_compensation.c
endif

# For WPA3: wolfssl
ifeq ($(CFG_WPA3),1)
#SRC_WPA_C += ./T1/func/wolfssl/wolfcrypt/src/wolfmath.c
#SRC_WPA_C += ./T1/func/wolfssl/wolfcrypt/src/memory.c
#SRC_WPA_C += ./T1/func/wolfssl/wolfcrypt/src/tfm.c
#SRC_WPA_C += ./T1/func/wolfssl/wolfcrypt/src/ecc.c

# wpa_supplicant 2.9 needs random generator
#SRC_WPA_C += ./T1/func/wolfssl/wolfcrypt/src/random.c
#SRC_WPA_C += ./T1/func/wolfssl/wolfcrypt/src/sha256.c
endif

#rwnx ip module
# SRC_C += ./T1/ip/common/co_dlist.c
# SRC_C += ./T1/ip/common/co_list.c
# SRC_C += ./T1/ip/common/co_math.c
# SRC_C += ./T1/ip/common/co_pool.c
# SRC_C += ./T1/ip/common/co_ring.c
# SRC_C += ./T1/ip/ke/ke_env.c
# SRC_C += ./T1/ip/ke/ke_event.c
# SRC_C += ./T1/ip/ke/ke_msg.c
# SRC_C += ./T1/ip/ke/ke_queue.c
# SRC_C += ./T1/ip/ke/ke_task.c
# SRC_C += ./T1/ip/ke/ke_timer.c
# SRC_C += ./T1/ip/lmac/src/chan/chan.c
# SRC_C += ./T1/ip/lmac/src/hal/hal_desc.c
# SRC_C += ./T1/ip/lmac/src/hal/hal_dma.c
# SRC_C += ./T1/ip/lmac/src/hal/hal_machw.c
# SRC_C += ./T1/ip/lmac/src/hal/hal_mib.c
# SRC_C += ./T1/ip/lmac/src/mm/mm.c
# SRC_C += ./T1/ip/lmac/src/mm/mm_bcn.c
# SRC_C += ./T1/ip/lmac/src/mm/mm_task.c
# SRC_C += ./T1/ip/lmac/src/mm/mm_timer.c
# SRC_C += ./T1/ip/lmac/src/p2p/p2p.c
# SRC_C += ./T1/ip/lmac/src/ps/ps.c
# SRC_C += ./T1/ip/lmac/src/rd/rd.c
# SRC_C += ./T1/ip/lmac/src/rwnx/rwnx.c
# SRC_C += ./T1/ip/lmac/src/rx/rx_swdesc.c
# SRC_C += ./T1/ip/lmac/src/rx/rxl/rxl_cntrl.c
# SRC_C += ./T1/ip/lmac/src/rx/rxl/rxl_hwdesc.c
# SRC_C += ./T1/ip/lmac/src/scan/scan.c
# SRC_C += ./T1/ip/lmac/src/scan/scan_shared.c
# SRC_C += ./T1/ip/lmac/src/scan/scan_task.c
# SRC_C += ./T1/ip/lmac/src/sta/sta_mgmt.c
# SRC_C += ./T1/ip/lmac/src/td/td.c
# SRC_C += ./T1/ip/lmac/src/tdls/tdls.c
# SRC_C += ./T1/ip/lmac/src/tdls/tdls_task.c
# SRC_C += ./T1/ip/lmac/src/tpc/tpc.c
# SRC_C += ./T1/ip/lmac/src/tx/tx_swdesc.c
# SRC_C += ./T1/ip/lmac/src/tx/txl/txl_buffer.c
# SRC_C += ./T1/ip/lmac/src/tx/txl/txl_buffer_shared.c
# SRC_C += ./T1/ip/lmac/src/tx/txl/txl_cfm.c
# SRC_C += ./T1/ip/lmac/src/tx/txl/txl_cntrl.c
# SRC_C += ./T1/ip/lmac/src/tx/txl/txl_frame.c
# SRC_C += ./T1/ip/lmac/src/tx/txl/txl_frame_shared.c
# SRC_C += ./T1/ip/lmac/src/tx/txl/txl_hwdesc.c
# SRC_C += ./T1/ip/lmac/src/vif/vif_mgmt.c
# SRC_C += ./T1/ip/mac/mac.c
# SRC_C += ./T1/ip/mac/mac_ie.c
# SRC_C += ./T1/ip/umac/src/apm/apm.c
# SRC_C += ./T1/ip/umac/src/apm/apm_task.c
# SRC_C += ./T1/ip/umac/src/bam/bam.c
# SRC_C += ./T1/ip/umac/src/bam/bam_task.c
# SRC_C += ./T1/ip/umac/src/me/me.c
# SRC_C += ./T1/ip/umac/src/me/me_mgmtframe.c
# SRC_C += ./T1/ip/umac/src/me/me_mic.c
# SRC_C += ./T1/ip/umac/src/me/me_task.c
# SRC_C += ./T1/ip/umac/src/me/me_utils.c
# SRC_C += ./T1/ip/umac/src/rc/rc.c
# SRC_C += ./T1/ip/umac/src/rc/rc_basic.c
# SRC_C += ./T1/ip/umac/src/rxu/rxu_cntrl.c
# SRC_C += ./T1/ip/umac/src/scanu/scanu.c
# SRC_C += ./T1/ip/umac/src/scanu/scanu_shared.c
# SRC_C += ./T1/ip/umac/src/scanu/scanu_task.c
# SRC_C += ./T1/ip/umac/src/sm/sm.c
# SRC_C += ./T1/ip/umac/src/sm/sm_task.c
# SRC_C += ./T1/ip/umac/src/txu/txu_cntrl.c 

ifeq ($(CFG_WPA3),1)
# SRC_C += ./T1/ip/umac/src/mfp/mfp.c
# SRC_C += ./T1/ip/umac/src/mfp/mfp_bip.c
endif

#ble lib
#SRC_C += ./T1/driver/ble/ble_lib/ip/ahi/src/ahi.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ahi/src/ahi_task.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gap/gapc/gapc.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gap/gapc/gapc_hci.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gap/gapc/gapc_sig.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gap/gapc/gapc_task.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gap/gapm/gapm.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gap/gapm/gapm_hci.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gap/gapm/gapm_task.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gap/gapm/gapm_util.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gap/smpc/smpc.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gap/smpc/smpc_api.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gap/smpc/smpc_crypto.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gap/smpc/smpc_util.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gap/smpm/smpm_api.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gatt/attc/attc.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gatt/attm/attm.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gatt/attm/attm_db.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gatt/atts/atts.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gatt/gattc/gattc.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gatt/gattc/gattc_task.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gatt/gattm/gattm.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/gatt/gattm/gattm_task.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/l2c/l2cc/l2cc.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/l2c/l2cc/l2cc_lecb.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/l2c/l2cc/l2cc_pdu.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/l2c/l2cc/l2cc_sig.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/l2c/l2cc/l2cc_task.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/l2c/l2cm/l2cm.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/prf/prf_utils.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/hl/src/rwble_hl/rwble_hl.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/ll/src/em/em_buf.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/ll/src/llc/llc.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/ll/src/llc/llc_ch_asses.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/ll/src/llc/llc_hci.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/ll/src/llc/llc_llcp.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/ll/src/llc/llc_task.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/ll/src/llc/llc_util.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/ll/src/lld/lld.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/ll/src/lld/lld_evt.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/ll/src/lld/lld_pdu.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/ll/src/lld/lld_sleep.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/ll/src/lld/lld_util.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/ll/src/lld/lld_wlcoex.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/ll/src/llm/llm.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/ll/src/llm/llm_hci.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/ll/src/llm/llm_task.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/ll/src/llm/llm_util.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ble/ll/src/rwble/rwble.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/ea/src/ea.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/hci/src/hci.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/hci/src/hci_fc.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/hci/src/hci_msg.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/hci/src/hci_tl.c 
#SRC_C += ./T1/driver/ble/ble_lib/ip/hci/src/hci_util.c 
#SRC_C += ./T1/driver/ble/ble_lib/modules/h4tl/src/h4tl.c 
#SRC_C += ./T1/driver/ble/ble_lib/modules/ke/src/kernel.c 
#SRC_C += ./T1/driver/ble/ble_lib/modules/ke/src/kernel_event.c 
#SRC_C += ./T1/driver/ble/ble_lib/modules/ke/src/kernel_mem.c 
#SRC_C += ./T1/driver/ble/ble_lib/modules/ke/src/kernel_msg.c 
#SRC_C += ./T1/driver/ble/ble_lib/modules/ke/src/kernel_queue.c 
#SRC_C += ./T1/driver/ble/ble_lib/modules/ke/src/kernel_task.c 
#SRC_C += ./T1/driver/ble/ble_lib/modules/ke/src/kernel_timer.c 
#SRC_C += ./T1/driver/ble/ble_lib/plf/refip/src/arch/main/ble_arch_main.c

#operation system module
SRC_OS_THUMB += ./T1/os/FreeRTOSv9.0.0/FreeRTOS/Source/croutine.c
SRC_OS_THUMB += ./T1/os/FreeRTOSv9.0.0/FreeRTOS/Source/event_groups.c
SRC_OS_THUMB += ./T1/os/FreeRTOSv9.0.0/FreeRTOS/Source/list.c
SRC_OS_MARM  += ./T1/os/FreeRTOSv9.0.0/FreeRTOS/Source/portable/Keil/ARM968es/port.c
SRC_OS_THUMB += ./T1/os/FreeRTOSv9.0.0/FreeRTOS/Source/portable/MemMang/heap_6.c
#SRC_OS_THUMB += ./T1/os/FreeRTOSv9.0.0/FreeRTOS/Source/portable/MemMang/heap_4.c
SRC_OS_THUMB += ./T1/os/FreeRTOSv9.0.0/FreeRTOS/Source/queue.c
SRC_OS_THUMB += ./T1/os/FreeRTOSv9.0.0/FreeRTOS/Source/tasks.c
SRC_OS_THUMB += ./T1/os/FreeRTOSv9.0.0/FreeRTOS/Source/timers.c
SRC_OS_THUMB += ./T1/os/FreeRTOSv9.0.0/rtos_pub.c
SRC_OS_THUMB += ./T1/os/mem_arch.c
SRC_OS_THUMB += ./T1/os/platform_stub.c
SRC_OS_THUMB += ./T1/os/str_arch.c

SRC_DRV_TS2_C += ./T1/func/uart_debug/udebug.c
SRC_DRV_TS2_C += ./T1/func/uart_debug/cmd_evm.c
SRC_DRV_TS2_C += ./T1/func/uart_debug/cmd_help.c
SRC_DRV_TS2_C += ./T1/func/uart_debug/cmd_reg.c
SRC_DRV_TS2_C += ./T1/func/uart_debug/cmd_rx_sensitivity.c
SRC_DRV_TS2_C += ./T1/func/uart_debug/command_line.c
SRC_DRV_TS2_C += ./T1/func/uart_debug/command_table.c
SRC_DRV_TS2_C += ./T1/func/rf_test/rx_sensitivity.c
SRC_DRV_TS2_C += ./T1/func/rf_test/tx_evm.c

SRC_DRV_ATE_C += ./T1/func/wlan_ui/wlan_cli.c

INCLUDES += -I ../tuyaos/tuyaos_adapter/include/network/include/

TY_SRC_DIRS += $(shell find ../tuyaos/tuyaos_adapter/src/system/ -type d)
TY_SRC_DIRS += $(shell find ../tuyaos/tuyaos_adapter/include/init/src -type d)
TY_SRC_DIRS += $(shell find ../tuyaos/tuyaos_adapter/include/utilities/src -type d)

SRC_TUYA_C += $(foreach dir, $(TY_SRC_DIRS), $(wildcard $(dir)/*.c)) # need export
SRC_TUYA_C += $(foreach dir, $(TY_SRC_DIRS), $(wildcard $(dir)/*.cpp)) 
SRC_TUYA_C += $(foreach dir, $(TY_SRC_DIRS), $(wildcard $(dir)/*.s)) 
SRC_TUYA_C += $(foreach dir, $(TY_SRC_DIRS), $(wildcard $(dir)/*.S)) 

SRC_TUYA_C += ../tuyaos/tuyaos_adapter/src/driver/encrypt.c
SRC_TUYA_C += ../tuyaos/tuyaos_adapter/src/driver/net.c
SRC_TUYA_C += ../tuyaos/tuyaos_adapter/src/driver/tkl_flash.c
SRC_TUYA_C += ../tuyaos/tuyaos_adapter/src/driver/tkl_lwip.c
SRC_TUYA_C += ../tuyaos/tuyaos_adapter/src/driver/tkl_uart.c
SRC_TUYA_C += ../tuyaos/tuyaos_adapter/src/driver/tkl_watchdog.c
SRC_TUYA_C += ../tuyaos/tuyaos_adapter/src/driver/tkl_wifi.c
#SRC_TUYA_C += ../tuyaos/tuyaos_adapter/src/driver/tuya_nvs.c
SRC_TUYA_C += ../tuyaos/tuyaos_adapter/src/driver/tkl_gpio.c
SRC_TUYA_C += ../tuyaos/tuyaos_adapter/src/driver/tkl_pinmux.c
SRC_TUYA_C += ../tuyaos/tuyaos_adapter/src/driver/tkl_pwm.c
SRC_TUYA_C += ../tuyaos/tuyaos_adapter/src/driver/tkl_timer.c

SRC_TUYA_TS2_C =
SRC_TUYA_TS2_C += ../tuyaos/tuyaos_adapter/src/driver/tkl_adc.c
SRC_TUYA_TS2_C += ../tuyaos/tuyaos_adapter/src/driver/tkl_bluetooth.c
SRC_TUYA_TS2_C += ../tuyaos/tuyaos_adapter/src/driver/tkl_spi.c
SRC_TUYA_TS2_C += ../tuyaos/tuyaos_adapter/src/driver/tkl_hci.c
SRC_TUYA_TS2_C += ../tuyaos/tuyaos_adapter/src/driver/tkl_rtc.c
SRC_TUYA_TS2_C += ../tuyaos/tuyaos_adapter/src/driver/tkl_wakeup.c

TY_APP_SRC_DIRS += $(shell find ${TUYA_APP_PATH} -type d)
SRC_TUYA_TS2_C += $(foreach dir, $(TY_APP_SRC_DIRS), $(wildcard $(dir)/*.c)) # need export

#assembling files
SRC_S = 
SRC_S +=  ./T1/driver/entry/boot_handlers.S
SRC_S +=  ./T1/driver/entry/boot_vectors.S

# Generate obj list
# -------------------------------------------------------------------
OBJ_DRV_LIST = $(SRC_DRV_C:%.c=$(OBJ_DIR)/%.o)
DEPENDENCY_LIST += $(SRC_DRV_C:%.c=$(OBJ_DIR)/%.d)

OBJ_BLE_LIST = $(SRC_BLE_C:%.c=$(OBJ_DIR)/%.o)
DEPENDENCY_LIST += $(SRC_BLE_C:%.c=$(OBJ_DIR)/%.d)

OBJ_APP_LIST = $(SRC_APP_C:%.c=$(OBJ_DIR)/%.o)
DEPENDENCY_LIST += $(SRC_APP_C:%.c=$(OBJ_DIR)/%.d)

OBJ_WPA_LIST = $(SRC_WPA_C:%.c=$(OBJ_DIR)/%.o)
DEPENDENCY_LIST += $(SRC_WPA_C:%.c=$(OBJ_DIR)/%.d)

OBJ_LWIP_LIST = $(SRC_LWIP_C:%.c=$(OBJ_DIR)/%.o)
DEPENDENCY_LIST += $(SRC_LWIP_C:%.c=$(OBJ_DIR)/%.d)

OBJ_FUNC_LIST = $(SRC_FUNC_C:%.c=$(OBJ_DIR)/%.o)
DEPENDENCY_LIST += $(SRC_FUNC_C:%.c=$(OBJ_DIR)/%.d)

OBJ_S_LIST = $(SRC_S:%.S=$(OBJ_DIR)/%.O)
DEPENDENCY_S_LIST = $(SRC_S:%.S=$(OBJ_DIR)/%.d)


OBJ_OS_LIST = $(SRC_OS_MARM:%.c=$(OBJ_DIR)/%.marm.o)
DEPENDENCY_OS_LIST = $(SRC_OS_MARM:%.c=$(OBJ_DIR)/%.d)
OBJ_OS_LIST += $(SRC_OS_THUMB:%.c=$(OBJ_DIR)/%.o)
DEPENDENCY_OS_LIST += $(SRC_OS_THUMB:%.c=$(OBJ_DIR)/%.d)

OBJ_DRV_LIST_TS2 = $(SRC_DRV_TS2_C:%.c=$(OBJ_DIR)/%.c.o)
DEPENDENCY_LIST += $(SRC_DRV_TS2_C:%.c=$(OBJ_DIR)/%.d)

OBJ_DRV_LIST_ATE = $(SRC_DRV_ATE_C:%.c=$(OBJ_DIR)/%.ate.o)
DEPENDENCY_LIST += $(SRC_DRV_ATE_C:%.c=$(OBJ_DIR)/%.d)

OBJ_TY_LIST_TS2 = $(SRC_TUYA_TS2_C:%.c=$(OBJ_DIR)/t1/t2/t3/%.c.o)
DEPENDENCY_LIST += $(SRC_TUYA_TS2_C:%.c=$(OBJ_DIR)/t1/t2/t3/%.d)

# Compile options
# -------------------------------------------------------------------
CFLAGS =
CFLAGS += -g -mthumb -mcpu=arm968e-s -march=armv5te -mthumb-interwork -mlittle-endian -Os -std=c99 -ffunction-sections -Wall -fsigned-char -fdata-sections -Wunknown-pragmas -nostdlib -Wno-unused-function -Wno-unused-but-set-variable

OSFLAGS =
OSFLAGS += -g -marm -mcpu=arm968e-s -march=armv5te -mthumb-interwork -mlittle-endian -Os -std=c99 -ffunction-sections -Wall -fsigned-char -fdata-sections -Wunknown-pragmas

ASMFLAGS = 
ASMFLAGS += -g -marm -mthumb-interwork -mcpu=arm968e-s -march=armv5te -x assembler-with-cpp

LFLAGS = 
LFLAGS += -g -Wl,--gc-sections -marm -mcpu=arm968e-s -mthumb-interwork -nostdlib
WRAPFLAGS += -Wl,-wrap,malloc -Wl,-wrap,_malloc_r -Wl,-wrap,free -Wl,-wrap,_free_r -Wl,-wrap,zalloc -Wl,-wrap,calloc -Wl,-wrap,realloc  -Wl,-wrap,_realloc_r
WRAPFLAGS += -Wl,-wrap,printf -Wl,-wrap,vsnprintf -Wl,-wrap,snprintf -Wl,-wrap,sprintf -Wl,-wrap,puts

# stdlib wrapper
ifeq ($(CFG_WRAP_LIBC),1)
WRAPFLAGS += -Wl,-wrap,strtod -Wl,-wrap,qsort
WRAPFLAGS += -Wl,-wrap,sscanf
WRAPFLAGS += -Wl,-wrap,__errno
WRAPFLAGS += -Wl,-wrap,rand -Wl,-wrap,srand
WRAPFLAGS += -Wl,-wrap,strtol -Wl,-wrap,strtoul
WRAPFLAGS += -Wl,-wrap,strtoll -Wl,-wrap,strtoull
WRAPFLAGS += -Wl,-wrap,exp -Wl,-wrap,log
endif

ifeq ($(CFG_LOW_VOLTAGE_PS),1)
LIBFLAGS_SDK = -L$(BIN_DIR) -L./T1/lib -L$(TOP_DIR)/libs/ -Wl,-start-group -los -lble_pub -lapp -lfunc -lrwnx_lvps -lble -ldriver -lg -Wl,-end-group
else
LIBFLAGS_SDK = -L$(BIN_DIR) -L./T1/lib -L$(TOP_DIR)/libs/ -Wl,-start-group -los -lble_pub -lapp -lfunc -lrwnx -lble -ldriver -lg -Wl,-end-group
endif

LIBFLAGS_APP = -L$(BIN_DIR) -L./T1/lib -L$(TOP_DIR)/libs/ -Wl,-start-group -lwpa -llwip -ltuya -ltuyaapp_components -ltuyaapp_drivers -ltuyaos -lg -Wl,-end-group
ifeq ("${CFG_USE_BK_HOST}", "1")
LIBFLAGS_MOD = -L$(BIN_DIR) -L./T1/lib -L$(TOP_DIR)/libs/ -Wl,-start-group -los -lble_pub -lapp -lwpa -llwip -lfunc -ltuya -lrwnx -lble -ltuyaos -ldriver -lg -Wl,-end-group
else
ifeq ("${CFG_BLE_SIMPLIFY_RAM}", "1")
LIBFLAGS_MOD = -L$(BIN_DIR) -L./T1/lib -L$(TOP_DIR)/libs/ -Wl,-start-group -los -lble_pub -lapp -lwpa -llwip -lfunc -ltuya -lrwnx -lblenohost_matter -ltuyaos -ldriver -lg -Wl,-end-group
else
LIBFLAGS_MOD = -L$(BIN_DIR) -L./T1/lib -L$(TOP_DIR)/libs/ -Wl,-start-group -los -lble_pub -lapp -lwpa -llwip -lfunc -ltuya -lrwnx -lblenohost -ltuyaos -ldriver -lg -Wl,-end-group
endif
endif

# For WPA3
ifeq ($(CFG_WPA3),1)
WOLFSSL_CFLAGS += -DWOLFSSL_BEKEN
CFLAGS += $(WOLFSSL_CFLAGS)
endif

LIBFLAGS =
ifeq ($(CFG_LOW_VOLTAGE_PS),1)
LIBFLAGS += -L./T1/lib/ -lrwnx_lvps
else
LIBFLAGS += -L./T1/lib/ -lrwnx
endif

ifeq ("${CFG_BLE_5X_USE_RWIP_LIB}", "1")
ifeq ("${CFG_USE_BK_HOST}", "1")
LIBFLAGS += -L./T1/lib/ -lble
else
ifeq ("${CFG_BLE_SIMPLIFY_RAM}", "1")
LIBFLAGS += -L./T1/lib/ -lblenohost_matter
else
LIBFLAGS += -L./T1/lib/ -lblenohost
endif
endif
endif

ifeq ("${CFG_GIT_VERSION}", "")

else
CFLAGS += -DVCS_RELEASE_VERSION=\"$(CFG_GIT_VERSION)\"
endif

# Compile
# -------------------------------------------------------------------
# add tuya iot lib compile support
# -------------------------------------------------------------------

LIBFLAGS += -L $(TOP_DIR)/libs/ -ltuyaapp_components -ltuyaapp_drivers -ltuyaos
CFLAGS += -DUSER_SW_VER=\"$(USER_SW_VER)\" -DAPP_BIN_NAME=\"$(APP_BIN_NAME)\" -DLWIP_DONT_PROVIDE_BYTEORDER_FUNCTIONS=1

#BEKEN_BUILD_MODE
CFLAGS += -DCFG_BUILD_MODE=$(CFG_BUILD_MODE)
OSFLAGS += -DCFG_BUILD_MODE=$(CFG_BUILD_MODE)
ASMFLAGS += -DCFG_BUILD_MODE=$(CFG_BUILD_MODE)

# -------------------------------------------------------------------
# add tuya application components.mk
# -------------------------------------------------------------------

APP_MK_NAME := $(TOP_DIR)/apps/$(APP_BIN_NAME)/components.mk
ifeq ($(APP_MK_NAME), $(wildcard $(APP_MK_NAME)))
sinclude $(APP_MK_NAME)
#TY_SRC_DIRS += $(foreach n, $(COMPONENTS), $(shell find $(TOP_DIR)/application_components/$(n)/src -type d))
#TY_INC_DIRS += $(foreach n, $(COMPONENTS), $(shell find $(TOP_DIR)/application_components/$(n)/include -type d))
endif

# -------------------------------------------------------------------
# add tuya iot application compile support
# -------------------------------------------------------------------
TY_OUTPUT = ${TUYA_APP_PATH}/output/$(APP_VERSION)

#TY_INC_DIRS += $(shell find $(TOP_DIR)/sdk/include -type d)
#SDK_INCLUDE_DIRS := $(shell find $(TOP_DIR)/sdk -name include -type d)
#TY_INC_DIRS += $(foreach dir,$(SDK_INCLUDE_DIRS),$(shell find $(dir) -type d))

ifeq ($(CFG_BUILD_MODE),3)
SRC_TUYA_C = 
else ifeq ($(CFG_BUILD_MODE),4)
SRC_TUYA_C = 
endif

#SDK_INCLUDE_DIRS := $(shell find $(TOP_DIR)/adapter -name include -type d)
SDK_INCLUDE_DIRS := $(shell find ../tuyaos/tuyaos_adapter -name include -type d)

application_components_exists := $(shell test -d $(TOP_DIR)/application_components && echo 1 || echo 0)
application_drivers_exists := $(shell test -d $(TOP_DIR)/application_drivers && echo 1 || echo 0)

TY_INC_DIRS += $(foreach dir,$(SDK_INCLUDE_DIRS),$(shell find $(dir) -type d))
TY_INC_DIRS += $(shell find $(TOP_DIR)/include -type d)
#TY_INC_DIRS += $(shell find $(TOP_DIR)/adapter/init/include -type d)
#TY_INC_DIRS += $(shell find $(TOP_DIR)/adapter/system/include -type d)
#TY_INC_DIRS += $(shell find $(TOP_DIR)/adapter/system/include -type d)
#TY_INC_DIRS += $(shell find $(TOP_DIR)/adapter/timer/include -type d)
#TY_INC_DIRS += $(shell find $(TOP_DIR)/adapter/flash/include -type d)
#TY_INC_DIRS += $(shell find $(TOP_DIR)/adapter/uart/include -type d)
#TY_INC_DIRS += $(shell find $(TOP_DIR)/adapter/gpio/include -type d)
#TY_INC_DIRS += $(shell find $(TOP_DIR)/adapter/pwm/include -type d)
#TY_INC_DIRS += $(shell find $(TOP_DIR)/adapter/wifi/include -type d)
#TY_INC_DIRS += $(shell find $(TOP_DIR)/adapter/network/include -type d)
#TY_INC_DIRS += $(shell find $(TOP_DIR)/adapter/rtc/include -type d)
#TY_INC_DIRS += $(shell find $(TOP_DIR)/adapter/utilities/include -type d)
TY_INC_DIRS += $(shell find $(TOP_DIR)/${APP_DIR}/$(APP_BIN_NAME)/include -type d)
TY_INC_DIRS += $(shell find ${TUYA_APP_PATH}/src -type d)
ifeq ($(application_components_exists), 1)
TY_INC_DIRS += $(shell find $(TOP_DIR)/application_components -name include -type d)
endif
ifeq ($(application_drivers_exists), 1)
TY_INC_DIRS += $(shell find $(TOP_DIR)/application_drivers -name include -type d)
endif

app_application_components_exists := $(shell test -d $(TOP_DIR)/${APP_DIR}/$(APP_BIN_NAME)/application_components && echo 1 || echo 0)
app_application_drivers_exists := $(shell test -d $(TOP_DIR)/${APP_DIR}/$(APP_BIN_NAME)/application_drivers && echo 1 || echo 0)
ifeq ($(app_application_components_exists), 1)
TY_INC_DIRS += $(shell find $(TOP_DIR)/${APP_DIR}/$(APP_BIN_NAME)/application_components -name include -type d)
endif
ifeq ($(app_application_drivers_exists), 1)
TY_INC_DIRS += $(shell find $(TOP_DIR)/${APP_DIR}/$(APP_BIN_NAME)/application_drivers -name include -type d)
endif

#TY_INC_DIRS += $(shell find $(TOP_DIR)/adapter/hci/include -type d)
#TY_INC_DIRS += $(shell find $(TOP_DIR)/adapter/bluetooth/include -type d)

#TY_INC_DIRS += $(shell find ../tuyaos/tuyaos_adapter/include -type d)
# TY_INC_DIRS += $(shell find $(TOP_DIR)/samples/$(APP_BIN_NAME)/include -type d)
#TY_INC_DIRS += $(shell find $(TOP_DIR)/samples/$(APP_BIN_NAME) -type d)

INCLUDES += $(foreach base_dir, $(TY_INC_DIRS), $(addprefix -I , $(base_dir))) 
INCLUDES_ALL_SUB_DIRS := $(foreach sub_dir,$(TY_INC_DIRS),$(shell find $(sub_dir) -type d))
INCLUDES += $(addprefix -I,$(INCLUDES_ALL_SUB_DIRS))

OBJ_TUYA_LIST = $(SRC_TUYA_C:%.c=$(OBJ_DIR)/t1/t2/t3/%.o)
DEPENDENCY_LIST += $(SRC_TUYA_C:%.c=$(OBJ_DIR)/t1/t2/t3/%.d)

sinclude $(TY_DEPENDENCY_LIST)

$(OS_LIB): $(OBJ_OS_LIST)
	@echo "AR   $@"
	@$(AR) -rcs $@ $^

$(DRV_LIB): $(OBJ_DRV_LIST) ${OBJ_DRV_LIST_TS2} ${OBJ_DRV_LIST_ATE}
	@echo "AR   $@"
	@$(AR) -rcs $@ $^

$(BLE_PUB): $(OBJ_BLE_LIST)
	@echo "AR   $@"
	@$(AR) -rcs $@ $^

$(APP_LIB): $(OBJ_APP_LIST)
	@echo "AR   $@"
	@$(AR) -rcs $@ $^

$(WPA_LIB): $(OBJ_WPA_LIST)
	@echo "AR   $@"
	@$(AR) -rcs $@ $^

$(LWIP_LIB): $(OBJ_LWIP_LIST)
	@echo "AR   $@"
	@$(AR) -rcs $@ $^

$(FUNC_LIB): $(OBJ_FUNC_LIST)
	@echo "AR   $@"
	@$(AR) -rcs $@ $^

$(TUYA_LIB): $(OBJ_TUYA_LIST) ${OBJ_TY_LIST_TS2}
	@echo "AR   $@"
	@$(AR) -rcs $@ $^

.PHONY: application
application: prerequirement $(OS_LIB) $(DRV_LIB) $(BLE_PUB) $(APP_LIB) $(WPA_LIB) $(LWIP_LIB) $(FUNC_LIB) $(TUYA_LIB) $(OBJ_S_LIST)

	$(LD) $(LFLAGS) $(WRAPFLAGS) -o $(TY_OUTPUT)/$(APP_BIN_NAME)_$(APP_VERSION).axf $(OBJ_OS_LIST) $(OBJ_DRV_LIST) $(OBJ_DRV_LIST_TS2) $(OBJ_DRV_LIST_ATE) $(OBJ_S_LIST) $(OBJ_BLE_LIST) $(OBJ_APP_LIST) $(OBJ_WPA_LIST) $(OBJ_LWIP_LIST) $(OBJ_FUNC_LIST) $(OBJ_TUYA_LIST) $(OBJ_TY_LIST_TS2)  $(LIBFLAGS) -T./T1/build/bk7238_ota.ld -Xlinker -Map=$(TY_OUTPUT)/$(APP_BIN_NAME)_$(APP_VERSION).map
	#$(NM) $(TY_OUTPUT)/$(APP_BIN_NAME)_$(APP_VERSION).axf | sort > $(TY_OUTPUT)/$(APP_BIN_NAME)_$(APP_VERSION).map
	$(OBJDUMP) -d $(TY_OUTPUT)/$(APP_BIN_NAME)_$(APP_VERSION).axf > $(TY_OUTPUT)/$(APP_BIN_NAME)_$(APP_VERSION).asm
	$(OBJCOPY) -O binary $(TY_OUTPUT)/$(APP_BIN_NAME)_$(APP_VERSION).axf $(TY_OUTPUT)/$(APP_BIN_NAME)_$(APP_VERSION).bin
# Generate build info
# -------------------------------------------------------------------	

vpath % ..:../..:../../..

.PHONY: prerequirement
prerequirement:
	echo prerequirement0
	@echo ===========================================================
	@echo Build $(APP_BIN_NAME)
	@echo ===========================================================
	echo prerequirement1
	mkdir -p $(OBJ_DIR)
#mkdir -p $(BIN_DIR)
#@echo $(OBJ_LIST)
#@echo $(OBJ_S_LIST)
#@echo $(OBJ_OS_LIST)
#@echo $(DEPENDENCY_LIST)
	echo prerequirement2
	#-rm -rf $(OBJ_S_LIST) $(OBJ_OS_LIST) $(TUYA_LIB)
	
	@# add tuya bin output
	@mkdir -p $(TY_OUTPUT)

$(OBJ_DIR)/t1/t2/t3/%.o : %.c
	@if [ ! -d $(dir $@) ]; then mkdir -p $(dir $@); fi
	@echo "CC $<"
	@$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@$(CC) $(CFLAGS) $(INCLUDES) -c $< -MM -MT $@ -MF $(patsubst %.o,%.d,$@)
	
$(OBJ_DIR)/t1/t2/t3/%.c.o : %.c
	@if [ ! -d $(dir $@) ]; then mkdir -p $(dir $@); fi
	@echo "CC $<"
	@$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@$(CC) $(CFLAGS) $(INCLUDES) -c $< -MM -MT $@ -MF $(patsubst %.o,%.d,$@)
	@$(OBJCOPY) --prefix-alloc-sections .ts2 $@

$(OBJ_DIR)/%.o : %.c
	@if [ ! -d $(dir $@) ]; then mkdir -p $(dir $@); fi
	@echo "CC $<"
	@$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@$(CC) $(CFLAGS) $(INCLUDES) -c $< -MM -MT $@ -MF $(patsubst %.o,%.d,$@)

$(OBJ_DIR)/%.O : %.S
	@if [ ! -d $(dir $@) ]; then mkdir -p $(dir $@); fi
	@echo "CC $<"
	@$(CC) $(ASMFLAGS) $(INCLUDES) -c $< -o $@
	@$(CC) $(ASMFLAGS) $(INCLUDES) -c $< -MM -MT $@ -MF $(patsubst %.O,%.d,$@)

$(OBJ_DIR)/%.marm.o : %.c
	@if [ ! -d $(dir $@) ]; then mkdir -p $(dir $@); fi
	@echo "CC $<"
	@$(CC) $(OSFLAGS) $(INCLUDES) -c $< -o $@
	@$(CC) $(OSFLAGS) $(INCLUDES) -c $< -MM -MT $@ -MF $(patsubst %.marm.o,%.d,$@)
	
$(OBJ_DIR)/%.c.o : %.c
	@if [ ! -d $(dir $@) ]; then mkdir -p $(dir $@); fi
	@echo "CC $<"
	@$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@$(CC) $(CFLAGS) $(INCLUDES) -c $< -MM -MT $@ -MF $(patsubst %.c.o,%.d,$@)
	@$(OBJCOPY) --prefix-alloc-sections .ts2 $@
	
$(OBJ_DIR)/%.ate.o : %.c
	@if [ ! -d $(dir $@) ]; then mkdir -p $(dir $@); fi
	@echo "CC $<"
	@$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@
	@$(CC) $(CFLAGS) $(INCLUDES) -c $< -MM -MT $@ -MF $(patsubst %.ate.o,%.d,$@)
	@$(OBJCOPY) --prefix-alloc-sections .ate $@

-include $(DEPENDENCY_LIST)
-include $(DEPENDENCY_S_LIST)
-include $(DEPENDENCY_OS_LIST)

# -------------------------------------------------------------------	
# Generate build info
# -------------------------------------------------------------------	
.PHONY: setup
setup:
	@echo "----------------"
	@echo Setup $(GDB_SERVER)
	@echo "----------------"
	
.PHONY: debug
debug:
	@if [ ! -f $(FLASH_TOOLDIR)/rtl_gdb_debug.txt ] ; then echo Please do \"make setup GDB_SERVER=[jlink or openocd]\" first; echo && false ; fi
ifeq ($(findstring CYGWIN, $(OS)), CYGWIN) 
	$(FLASH_TOOLDIR)/Check_Jtag.sh
	cmd /c start $(GDB) -x $(FLASH_TOOLDIR)/rtl_gdb_debug.txt 
else
	$(GDB) -x $(FLASH_TOOLDIR)/rtl_gdb_debug.txt
endif

.PHONY: clean
clean:
	-rm -rf $(TARGET)
	-rm -rf $(SRC_TUYA_O)
	-rm -rf $(OBJ_DIR)
	-rm -rf $(TY_OUTPUT)
	
