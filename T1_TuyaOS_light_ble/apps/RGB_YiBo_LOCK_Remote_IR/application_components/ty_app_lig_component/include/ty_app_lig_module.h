/**
 * @file ty_app_lig_module.h
 * @author www.tuya.com
 * @brief ty_app_lig_module module is used to display light app module headers
 * @version 0.1
 * @date 2023-02-07
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __TY_APP_LIG_MODULE_H__
#define __TY_APP_LIG_MODULE_H__

#include "tuya_app_config.h"

#include "app_light_startup_status.h"
#include "app_light_switch.h"
#include "app_light_mode.h"

/**************应用功能模块头文件***************/
#include "app_light_startup_status.h"
#include "app_light_switch.h"
#include "app_light_mode.h"
#include "app_light_ble.h"

#if defined(ENABLE_LIGHT_FFC_REMOTE) && (ENABLE_LIGHT_FFC_REMOTE)
#include "app_light_ffc.h"
#endif

#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
#include "app_light_button.h"
#endif

#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
#include "app_light_ir.h"
#endif

#if defined(ENABLE_DEV_RESET_POWER_ON) && (ENABLE_DEV_RESET_POWER_ON)  
#include "app_count_reset_times.h"
#endif

#if defined(ENABLE_LIGHT_NET_INDICATE) && (ENABLE_LIGHT_NET_INDICATE) 
#include "app_light_net_indicate.h"
#endif

#if defined(ENABLE_LIGHT_NET_ACTIVE_RECORD) && (ENABLE_LIGHT_NET_ACTIVE_RECORD) 
#include "app_light_net_active.h"
#endif

#if defined(ENABLE_LIGHT_PRODUCT_TEST) && (ENABLE_LIGHT_PRODUCT_TEST)
#include "app_light_product_test.h"
#endif

#if defined(ENABLE_LIGHT_MCAST) && (ENABLE_LIGHT_MCAST)
#include "app_light_mcast.h"
#endif

#if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
#include "app_light_night.h"
#endif

#if defined(ENABLE_LIGHT_BUZZER) && (ENABLE_LIGHT_BUZZER)
#include "app_light_buzzer.h"
#endif

/**************定时功能模块头文件***************/
#if defined(ENABLE_LIGHT_TIMER) && (ENABLE_LIGHT_TIMER)

#if defined(ENABLE_LIGHT_TM_COUNT_DOWN) && (ENABLE_LIGHT_TM_COUNT_DOWN) 
#include "app_light_tm_count_down.h"
#endif

#if defined(ENABLE_LIGHT_TM_RHYTHM) && (ENABLE_LIGHT_TM_RHYTHM) 
#include "app_light_tm_rhythm.h"
#endif

#if defined(ENABLE_LIGHT_TM_SLEEP) && (ENABLE_LIGHT_TM_SLEEP)
#include "app_light_tm_sleep.h"
#endif

#if defined(ENABLE_LIGHT_TM_WAKE) && (ENABLE_LIGHT_TM_WAKE)
#include "app_light_tm_wake.h"
#endif

#if defined(ENABLE_LIGHT_TM_CYCLE) && (ENABLE_LIGHT_TM_CYCLE) 
#include "app_light_tm_cycle.h"
#endif

#if defined(ENABLE_LIGHT_TM_RANDOM) && (ENABLE_LIGHT_TM_RANDOM) 
#include "app_light_tm_random.h"
#endif

#endif

/********全彩功能模块头文件********/
#if defined(ENABLE_DIMMER_OTA_KEEP) && (ENABLE_DIMMER_OTA_KEEP)
#include "app_dimmer_ota_keep.h"
#endif

#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT)
#include "app_dimmer_paint.h"
#include "app_dimmer_paint_protocol.h"
#include "app_dimmer_paint_method.h"
#endif

#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE) 
#include "app_dimmer_scene.h"
#include "app_dimmer_scene_method.h"
#endif

#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC) 
#if defined(ENABLE_DIMMER_REAL_MUSIC) && (ENABLE_DIMMER_REAL_MUSIC)
#include "app_dimmer_music.h"
#endif
#endif

/********幻彩功能模块头文件********/
#if defined(ENABLE_LIGHT_CLIP) && (ENABLE_LIGHT_CLIP)
#include "app_pixels_clip.h"
#endif

#if defined(ENABLE_LIGHT_SMEAR) && (ENABLE_LIGHT_SMEAR) 
#include "app_pixels_smear.h"
#include "app_pixels_smear_paint_method.h"
#endif

#if defined(ENABLE_LIGHT_PIXELS_SCENE) && (ENABLE_LIGHT_PIXELS_SCENE) 
#include "app_pixels_scene.h"
#endif

#if defined(ENABLE_LIGHT_PIXELS_LOCAL_MUSIC) && (ENABLE_LIGHT_PIXELS_LOCAL_MUSIC) 
#include "app_pixels_music.h"
#endif

#if defined(ENABLE_LIGHT_PIXELS_APP_MUSIC) && (ENABLE_LIGHT_PIXELS_APP_MUSIC) 
#include "app_pixels_real_music.h"
#endif

#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
#include "tal_matter_event.h"
#include "tal_matter_attribute.h"
#include "tal_matter_command.h"
#include "zcl_attribute_id.h"
#include "app_light_matter.h"
#endif

#endif /* __TY_APP_LIG_MODULE_H__ */
