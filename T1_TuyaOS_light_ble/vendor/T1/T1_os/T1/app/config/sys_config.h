#ifndef _SYS_CONFIG_H_
#define _SYS_CONFIG_H_

#define CFG_SUPPORT_BOOTLOADER                     1

/*SUMMARY: macro--1: OPEN; --0:CLOSE*/

/* uart2 for debug, and generally, uart1 is used for communication.
   what is more, uart1 maybe is not bound out*/
#define CFG_USE_UART1                              1
#define CFG_USE_SIM_UART                           1
#define CFG_CLI_UART                               0 //0: no cli; 1: uart1 as cli; 2: uart2 as cli
#define CFG_JTAG_ENABLE                            0					//edit tuya_cheyisong 2020-2-28
#define OSMALLOC_STATISTICAL                       0

#if(CFG_CLI_UART != 0)
#define BEKEN_START_WDT                            1
#endif
/*section 0-----app macro config-----*/
#define CFG_IEEE80211N                             1

/*section 1-----OS macro config-----*/
#define CFG_OS_FREERTOS                            1
#define CFG_WIFI_TX_KEYDATA_USE_LOWEST_RATE        1

#if CFG_OS_FREERTOS
#define THD_APPLICATION_PRIORITY                   3
#define THD_CORE_PRIORITY                          2
#define THD_UMP3_PRIORITY                          4
#define THD_UBG_PRIORITY                           5
#define THD_LWIP_PRIORITY                          4
#define THD_INIT_PRIORITY                          4
#define THD_RECONNECT_PRIORITY                     4
#define THD_MEDIA_PRIORITY						   4
#define THD_WPAS_PRIORITY                          5
#define THD_EXTENDED_APP_PRIORITY                  5 //change extended priority lower for light-firmware
#define THD_HOSTAPD_PRIORITY                       5
#define THDD_KEY_SCAN_PRIORITY					   7
#endif // CFG_OS_FREERTOS

/*section 2-----function macro config-----*/
#define CFG_TX_EVM_TEST                            1
#define CFG_RX_SENSITIVITY_TEST                    0
#define CFG_ROLE_LAUNCH                            0
#define CFG_USE_WPA_29							   1
#define CFG_WPA_CTRL_IFACE						   1
#define CFG_WIFI_AUTO_COUNTRY_CODE                 1
#define CFG_WIFI_SCAN_COUNTRY_CODE                 1
#define CFG_WLAN_FAST_CONNECT                      1
#if CFG_WLAN_FAST_CONNECT
/* fast connect will connects to AP without any scan */
#define CFG_WLAN_FAST_CONNECT_WITHOUT_SCAN         1
#define CFG_WLAN_FAST_CONNECT_DEAUTH_FIRST         1
#define CFG_WLAN_FAST_CONNECT_WPA3                 1
#endif
/* PMF */
#define CFG_IEEE80211W							   0
#if CFG_WPA_CTRL_IFACE
#undef CFG_ROLE_LAUNCH
#define CFG_ROLE_LAUNCH							   0
#endif
#define CFG_WPA3								   1
#if CFG_WPA3
/* disable rl, enable ctrl iface, enable wpa29, pmf, sme */
#undef CFG_ROLE_LAUNCH
#define CFG_ROLE_LAUNCH                            0
#undef CFG_WPA_CTRL_IFACE
#define CFG_WPA_CTRL_IFACE						   1
#undef CFG_USE_WPA_29
#define CFG_USE_WPA_29							   1
#undef CFG_IEEE80211W
#define CFG_IEEE80211W							   1
//#define CFG_SME							       1
#endif /* CFG_WPA3 */
#define CFG_WPA_CRYPTO_MBEDTLS                     1
#define CFG_WRAP_LIBC                              1
//#define CFG_MESH								   0
#define CFG_WFA_CERT							   0
#define CFG_ENABLE_BUTTON                          0
#define CFG_UDISK_MP3                              0

#define ENC_METHOD_NULL                            1
#define ENC_METHOD_XOR                             2
#define ENC_METHOD_AES                             3

#define FAST_CONNECT_INFO_ENC_METHOD               ENC_METHOD_XOR

/*section 3-----driver macro config-----*/
#define CFG_MAC_PHY_BAPASS                         1
#define CFG_SUPPORT_SARADC                         1

#define CFG_SDIO                                   0
#define CFG_SDIO_TRANS                             0
#define CFG_REAL_SDIO                              0
#if CFG_REAL_SDIO
#define FOR_SDIO_BLK_512                           0
#endif

#define CFG_MSDU_RESV_HEAD_LEN                    96
#define CFG_MSDU_RESV_TAIL_LEN                    16

#define CFG_USE_USB_HOST                           0

#define CFG_USB                                    0
#if CFG_USB
#define CFG_SUPPORT_MSD                            1
#define CFG_SUPPORT_HID                            0
#define CFG_SUPPORT_CCD                            0
#define CFG_SUPPORT_UVC                            0
#endif

/*section 4-----DEBUG macro config-----*/
#define CFG_UART_DEBUG                             0
#define CFG_UART_DEBUG_COMMAND_LINE                1
#define CFG_SUPPORT_BKREG                          1
#define CFG_ENABLE_WPA_LOG                         0
#define CFG_IPERF_TEST                             0
#define CFG_ENABLE_DEMO_TEST                       0

/*section 5-----PRODUCT macro config-----*/
#define CFG_RELEASE_FIRMWARE                       1

/*section 6-----for platform*/
#define SOC_PLATFORM                               1
#define FPGA_PLATFORM                              0
#define CFG_RUNNING_PLATFORM                       SOC_PLATFORM

#define SOC_BK7231                                 1
#define SOC_BK7231U                                2
#define SOC_BK7221U                                3
#define SOC_BK7231N                                5
#define SOC_BK7238                                 7
#define CFG_SOC_NAME                               SOC_BK7238

/*section 7-----calibration*/
#if (CFG_RUNNING_PLATFORM == FPGA_PLATFORM)
#define CFG_SUPPORT_CALIBRATION                    0
#define CFG_SUPPORT_MANUAL_CALI                    0
#else
#define CFG_SUPPORT_CALIBRATION                    1
#define CFG_SUPPORT_MANUAL_CALI                    1
//tpc rf pa map power for bk7231u
#define CFG_SUPPORT_TPC_PA_MAP                     1
#endif
#define CFG_BLE_DIAGNOSTIC_PORT                    0

/*section 8-----for netstack*/
#define CFG_USE_LWIP_NETSTACK                      0

/*section 9-----for DHCP servicers and client*/
#define CFG_USE_DHCP                               0

/*section 10-----patch*/
#define CFG_BK7221_MDM_WATCHDOG_PATCH              0

/*section 11-----temperature detect*/
#define CFG_USE_TEMPERATURE_DETECT                 1

/*section 12-----for SPIDMA interface*/
#define CFG_USE_SPIDMA                             0
#define CFG_USE_CAMERA_INTF                        0

/*section 13-----for GENERRAL DMA */
#define CFG_GENERAL_DMA                            1

/*section 14-----for FTPD UPGRADE*/
#define CFG_USE_FTPD_UPGRADE                       0

/*section 15-----support customer macro*/
#define CFG_SUPPORT_TIANZHIHENG_DRONE              0

/*section 16-----support mcu & deep sleep*/
#define CFG_USE_MCU_PS                             1
#define CFG_USE_DEEP_PS                            1
#define CFG_LOW_VOLTAGE_PS                         0
#define CFG_LOW_VOLTAGE_PS_32K_DIV                 0
#define CFG_LOW_VOLTAGE_PS_TEST                    0

#if(CFG_LOW_VOLTAGE_PS == 1)
#define CFG_HW_PARSER_TIM_ELEMENT                  1
#else
#define CFG_HW_PARSER_TIM_ELEMENT                  0
#endif

#define CFG_LV_PS_WITH_IDLE_TICK                   0

/*section 17-----support sta power sleep*/
#define CFG_USE_STA_PS                             1
#define CFG_LOW_LATENCY_PS                         0

/*section 18-----AP support stas in power save*/
#define CFG_USE_AP_PS                              0

/*section 19-----for SDCARD HOST*/
#define CFG_USE_SDCARD_HOST                        0

/*section 20 ----- support mp3 decoder*/
#define CONFIG_APP_MP3PLAYER 			           0

/*section 21 ----- support ota*/
#define CFG_SUPPORT_OTA_HTTP                       0
#define CFG_SUPPORT_OTA_TFTP                       0

/*section 22 ----- support adc calibrate*/
#define CFG_SARADC_CALIBRATE                       1

/*section 23 ----- support reduce nomal power*/
#define CFG_SYS_REDUCE_NORMAL_POWER                0

/*section 24 ----- less memery in rwnx*/
#define CFG_LESS_MEMERY_IN_RWNX                    1
#define CFG_LESS_CODE_SIZE                         1

/*section 25 ----- use audio*/
#define CFG_USE_AUDIO                              0
#define CFG_USE_AUD_DAC                            0
#define CFG_USE_AUD_ADC                            0

/*section 25 ----- use tick time calibrate*/
#define CFG_USE_TICK_CAL                           1

#define CFG_PTA_SWITCH_RF_EN                       1

#define CFG_RF_USER_BLE                            1
#define CFG_RF_USER_WIFI                           2
#define CFG_DEFAULT_RF_USER                        CFG_RF_USER_WIFI

#define CFG_USE_TUYA_CCA_TEST                      0

#define CFG_AP_MONITOR_COEXIST                     1

#define CFG_SUPPORT_BLE                            1
#define BLE_VERSION_4_2                            1
#define BLE_VERSION_5_X                            2
#define BLE_VERSION_5_2                            3
#define CFG_BLE_VERSION                            BLE_VERSION_5_2

#define CFG_USE_BK_HOST                            0
#define CFG_USE_BLE_PS                             1

#if (CFG_USE_BK_HOST)
#define CFG_BLE_TEST_MODE                          1
#else
#define CFG_BLE_TEST_MODE                          0
#endif

#define CFG_BLE_USE_DYN_RAM                        1
#define CFG_ENABLE_ATE_FEATURE                     1
#define CFG_BLE_ADV_NUM                            2
#define CFG_BLE_SCAN_NUM                           1
#define CFG_BLE_INIT_NUM                           0
#define CFG_BLE_CONN_NUM                           2

#define CFG_BLE_SIMPLIFY_RAM                       0//Just for matter

#if CFG_BLE_SIMPLIFY_RAM
#undef CFG_BLE_ADV_NUM
#undef CFG_BLE_CONN_NUM

#define CFG_BLE_ADV_NUM                            1
#define CFG_BLE_CONN_NUM                           1
#endif //CFG_BLE_SIMPLIFY_RAM

#define CFG_XTAL_FREQUENCE_40M                     40000000 //40MHz
#define CFG_XTAL_FREQUENCE_26M                     26000000 //26MHz
#if (CFG_SOC_NAME == SOC_BK7231N)
#define CFG_XTAL_FREQUENCE                         CFG_XTAL_FREQUENCE_26M//CFG_XTAL_FREQUENCE_40M
#elif (CFG_SOC_NAME == SOC_BK7238)
#define CFG_XTAL_FREQUENCE                         CFG_XTAL_FREQUENCE_26M
#define CFG_XTAL_85DEGREE                          0
#else
#define CFG_XTAL_FREQUENCE                         CFG_XTAL_FREQUENCE_26M
#endif


#define CFG_RWNX_QOS_MSDU						   1

#define  CFG_USE_SPI                         1
#define  CFG_USE_SPI_DMA						   1
#define  CFG_USE_SPI_MASTER						   1
#define  CFG_USE_SPI_SLAVE						   1


#define CFG_NO_POWTBL

#define CFG_I2C_GPIO_MAP_15_17						1
#define CFG_I2C_GPIO_MAP_24_26						0
#define CFG_I2C_GPIO_MAP						CFG_I2C_GPIO_MAP_15_17

#define CFG_SUPPORT_SPI_TEST						0

#define CFG_USE_FORCE_LOWVOL_PS                    0

#define CFG_NO_POWTBL
#define CFG_BK7238_WORKAROUND                      1
#define CFG_BK7238_NON_SIGNALING_OPTIMIZE          1
#define CFG_NX_SOFTWARE_TX_RETRY                   1

#define BUILD_MODE_FULL_BIN                        2 /* APP with ATE code */
#define BUILD_MODE_FULL_ATE                        3 /* ATE full code */
#define BUILD_MODE_CALI_ATE                        4 /* ATE code just for calibration in factory */
#define BUILD_MODE_THIN_BIN                        5 /* APP without ATE code */

#if (CFG_BUILD_MODE == BUILD_MODE_THIN_BIN)
#undef  CFG_SUPPORT_BKREG
#define CFG_SUPPORT_BKREG                          1
#elif (CFG_BUILD_MODE == BUILD_MODE_FULL_ATE)
#undef  CFG_CLI_UART
#define CFG_CLI_UART                               1
#undef  CFG_LESS_CODE_SIZE
#define CFG_LESS_CODE_SIZE                         0
#undef  CFG_RX_SENSITIVITY_TEST
#define CFG_RX_SENSITIVITY_TEST                    1
#endif

#define CFG_DEFAULT_ADC_HIGH_BITS                  0x84

#define CFG_TUYA_EXTEND                            1
#define ATE_RF_SELF_CAL_USE_LOG_RX                 0
#endif // _SYS_CONFIG_H_
