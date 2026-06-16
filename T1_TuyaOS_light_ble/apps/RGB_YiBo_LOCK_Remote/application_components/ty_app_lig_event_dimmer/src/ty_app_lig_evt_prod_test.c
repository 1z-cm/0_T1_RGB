/**
 * @file ty_app_lig_evt_prod_test.c
 * @author www.tuya.com
 * @brief ty_app_lig_evt_prod_test module is used to process device product test events
 * @version 0.1
 * @date 2023-02-20
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#include "tuya_app_config.h"
#include "ty_sys.h"

#include "ty_app_lig_module.h"
#include "ty_app_lig_event.h"
/***********************************************************
*********************** macro define ***********************
***********************************************************/


/***********************************************************
********************** typedef define **********************
***********************************************************/


/***********************************************************
********************** variable define *********************
***********************************************************/


/***********************************************************
********************** function define *********************
***********************************************************/
#if defined(ENABLE_LIGHT_PRODUCT_TEST) && (ENABLE_LIGHT_PRODUCT_TEST) 

STATIC VOID_T __app_enter_product_test(VOID_T)
{
   if(TRUE == app_light_is_prod_test_running()) {
        return;
   }

#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE) 
    app_dimmer_exit_scene();
#endif

#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
    app_dimmer_exit_music();
#endif

#if defined(ENABLE_LIGHT_SMEAR) && (ENABLE_LIGHT_SMEAR) 
    app_pixels_exit_smear();
#endif

    app_light_enter_prod_test();

    return;
}

/**
 * @brief        成品产测事件处理
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_prod_test(APP_EVENT_MSG_S *event)
{
    if(NULL == event) {
        return;
    }

    //产测流程需要先记录混光类型
    LIGHT_MIX_TYPE_E mix_tp = LIGHT_MIX_TP_NONE;
    tbs_light_get_mix_tp(LIGHT_DEV_NAME, &mix_tp);
    #if defined(ENABLE_COLOR_TEMPER_MIX) && (ENABLE_COLOR_TEMPER_MIX)
    app_light_prod_set_mix_type(mix_tp);
    #endif

    //产测计算输出时, 不需要混色温
    tbs_light_set_mix_tp(LIGHT_DEV_NAME, LIGHT_MIX_TP_NONE);


    __app_enter_product_test();

    switch(event->event_id) {
        case EVT_LIG_PROD_UNAUTHOR:
            app_light_prod_test_unauthorized();
        break;
        case EVT_LIG_PROD_WEAK_SIGNAL:
            app_light_prod_test_weak_signal();
        break;
        case EVT_LIG_PROD_TEST_1: {
        #if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC) 
            if(TRUE == app_dimmer_is_local_music_enable()) {
                app_dimmer_enter_mic_prod_test(); 
            }
        #endif
            app_light_prod_start_classic_test();
        }
        break;        
        case EVT_LIG_PROD_TEST_2: {
            app_light_prod_start_cycle_breath_test();
        }
        break;        
        case EVT_LIG_PROD_RESP_EXT_TRIG:
            app_light_prod_test_response_ext_trigger();
        break;        
        default:
            TAL_PR_ERR("not support product test event:0X%X", event->event_id);
        break;
    }
    return;
}

#else 
/**
 * @brief        成品产测事件处理
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_prod_test(APP_EVENT_MSG_S *event)
{
    TAL_PR_ERR("light product test event not support");
    
    return;
}

#endif