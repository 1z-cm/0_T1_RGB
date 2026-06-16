/**
 * @file ty_app_lig_trigger.c
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-02-05
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#include "tuya_app_config.h"
#include "ty_sys.h"

#include "tbs_light_color_converter.h"

#include "ty_app_lig_event.h"
#include "ty_app_lig_module.h"
#include "ty_app_lig_trigger.h"
/***********************************************************
*********************** macro define ***********************
***********************************************************/


/***********************************************************
********************** typedef define **********************
***********************************************************/
#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON) 
typedef struct {
    LIG_BUTTON_FUN_E   fun;
    UINT_T             mode;
    UINT_T             evt_id;
} BUTTON_FUN_EVT_T;

typedef struct {
    UINT_T white_event;
    UINT_T color_event;
} BRIGHT_EVT_MAP_T;
#endif

/***********************************************************
********************* const define *************************
***********************************************************/
#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON) 
STATIC CONST BUTTON_FUN_EVT_T c_BUTTON_EVT_LIST[] = {
#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
    {BUTTON_SWITCH_ON_OFF, LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK|LIG_BUTTON_LONG, EVT_LIG_SET_SWITCH_TRIG},
    {BUTTON_SWITCH_ON,     LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK|LIG_BUTTON_LONG, EVT_LIG_SET_SWITCH_ON  },
    {BUTTON_SWITCH_OFF,    LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK|LIG_BUTTON_LONG, EVT_LIG_SET_SWITCH_OFF },

    {BUTTON_CHANGE_SCENE,          LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK, EVT_LIG_CHANGE_LOCAL_SCENE     },
    {BUTTON_CHANGE_SCENE_ON,       LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK, EVT_LIG_CHANGE_LOCAL_SCENE_ON  },
    {BUTTON_CHANGE_LOCAL_MUSIC,    LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK, EVT_LIG_CHANGE_LOCAL_MUSIC     },
    {BUTTON_CHANGE_LOCAL_MUSIC_ON, LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK, EVT_LIG_CHANGE_LOCAL_MUSIC_ON  },

    {BUTTON_STEP_SET_BRIGHT, LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK, EVT_LIG_SINGEL_STEP_BRIGHT},
    {BUTTON_STEP_SET_HUE,    LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK, EVT_LIG_SINGEL_STEP_HUE   },
    {BUTTON_STEP_SET_TEMPER, LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK, EVT_LIG_SINGEL_STEP_TEMPER},

    {BUTTON_STEP_SET_BRIGHT,     LIG_BUTTON_LONG, EVT_LIG_CONTINUE_STEP_BRIGHT},
    {BUTTON_STEP_SET_HUE,        LIG_BUTTON_LONG, EVT_LIG_CONTINUE_STEP_HUE   },
    {BUTTON_STEPLESS_SET_BRIGHT, LIG_BUTTON_LONG, EVT_LIG_STEPLESS_BRIGHT     },
    {BUTTON_STEPLESS_SET_HUE,    LIG_BUTTON_LONG, EVT_LIG_STEPLESS_HUE        },
    {BUTTON_STEP_SET_TEMPER,     LIG_BUTTON_LONG, EVT_LIG_CONTINUE_STEP_TEMPER},
    {BUTTON_STEPLESS_SET_TEMPER, LIG_BUTTON_LONG, EVT_LIG_STEPLESS_TEMPER},

    {BUTTON_LOCAL_RESET, LIG_BUTTON_LONG, EVT_LIG_LOCAL_NET_RESET},

    {BUTTON_STOP_CONTINUE_PAINT, LIG_BUTTON_RELEASE, EVT_LIG_STOP_CONTINUE_SET},
    
#else
    {BUTTON_SCENE_ON                    ,LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK,                  EVT_LIG_BUTTON_SCENE_ON                         }, //开灯+循环切换场景      EVT_LIG_BUTTON_SCENE_ON
    {BUTTON_BRIGHT_DIMMING              ,LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK,                  EVT_LIG_BUTTON_BRIGHT_DIMMING                   }, //分段调节亮度
    {BUTTON_SWITCH_ON_OFF               ,LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK|LIG_BUTTON_LONG,  EVT_LIG_SET_SWITCH_TRIG                         }, //开/关
    {BUTTON_SWITCH_ON                   ,LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK|LIG_BUTTON_LONG,  EVT_LIG_SET_SWITCH_ON                           }, //开
    {BUTTON_SWITCH_OFF                  ,LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK|LIG_BUTTON_LONG,  EVT_LIG_SET_SWITCH_OFF                          }, //关
    {BUTTON_COLOR_CYCLE                 ,LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK,                  EVT_LIG_BUTTON_COLOR_CYCLE                      }, //循环切换7彩
    {BUTTON_WARM3_COLOR_CYCLE           ,LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK,                  EVT_LIG_BUTTON_WARM3_COLOR_CYCLE                }, //循环切换3挡色温+7彩
    {BUTTON_WARM5_COLOR_CYCLE           ,LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK,                  EVT_LIG_BUTTON_WARM5_COLOR_CYCLE                }, //循环切换5挡色温+7彩
    {BUTTON_WARM_DIMMING                ,LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK,                  EVT_LIG_BUTTON_WARM_DIMMING                     }, //分段调节色温
    {BUTTON_SCENE_SWITCH                ,LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK,                  EVT_LIG_BUTTON_SCENE_SWITCH                     }, //开灯+切换场景+关灯
    {BUTTON_MUSIC_SWITCH                ,LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK,                  EVT_LIG_BUTTON_MUSIC_SWITCH                     }, //切换音乐模式+开关
    {BUTTON_MUSIC_ONLY                  ,LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK,                  EVT_LIG_BUTTON_MUSIC_ONLY                       }, //切换音乐模式
    {BUTTON_TWENTY_COLOR_CYCLE          ,LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK,                  EVT_LIG_BUTTON_TWENTY_COLOR_CYCLE               }, //循环切换20彩    
    //{BUTTON_DYNAMIC_MUSIC_UP            ,LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK|LIG_BUTTON_LONG,  EVT_LIG_BUTTON_DYNAMIC_MUSIC_UP                 }, //动态场景速度增加/本地音乐灵敏度增加
    {BUTTON_DYNAMIC_MUSIC_DOWN          ,LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK|LIG_BUTTON_LONG,  EVT_LIG_BUTTON_DYNAMIC_MUSIC_DOWN               }, //动态场景速度减小/本地音乐灵敏度减小
    {BUTTON_STATIC_DYNAMIC_MUSIC_UP     ,LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK|LIG_BUTTON_LONG,  EVT_LIG_BUTTON_STATIC_DYNAMIC_MUSIC_UP          }, //静态颜色时亮度增加/动态场景速度增加/本地音乐灵敏度增加
    {BUTTON_STATIC_DYNAMIC_MUSIC_DOWN   ,LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK|LIG_BUTTON_LONG,  EVT_LIG_BUTTON_STATIC_DYNAMIC_MUSIC_DOWN        }, //静态颜色时亮度减小/动态场景速度减小/本地音乐灵敏度减小
    {BUTTON_STATIC_nat   ,LIG_BUTTON_SHORT|LIG_BUTTON_DOUBLE_CLICK|LIG_BUTTON_LONG,  EVT_LIG_LOCAL_NET_RESET        }, 

    //长按功能  
    {BUTTON_STEPLESS_SET_DIMMING_BRIGHT ,LIG_BUTTON_LONG,                                           EVT_LIG_BUTTON_LONG_BRIGHT_DIMMING_STEPLESS     }, //无极调节亮度
    {BUTTON_STEPLESS_SET_BLOCK_BRIGHT   ,LIG_BUTTON_LONG,                                           EVT_LIG_BUTTON_LONG_BRIGHT_DIMMING              }, //分段调节亮度
    {BUTTON_AUTO_SIX_COLOR_CYCLE        ,LIG_BUTTON_LONG,                                           EVT_LIG_BUTTON_LONG_COLOR_CYCLE                 }, //循环切换7彩
    {BUTTON_AUTO_WARM3_COLOR_CYCLE      ,LIG_BUTTON_LONG,                                           EVT_LIG_BUTTON_LONG_WARM3_COLOR_CYCLE           }, //循环切换3挡色温+7彩
    {BUTTON_AUTO_WARM5_COLOR_CYCLE      ,LIG_BUTTON_LONG,                                           EVT_LIG_BUTTON_LONG_WARM5_COLOR_CYCLE           }, //循环切换5挡色温+7彩
    {BUTTON_STEPLESS_SET_DIMMING_TEMPER ,LIG_BUTTON_LONG,                                           EVT_LIG_BUTTON_LONG_WARM_DIMMING_STEPLESS       }, //无极调节色温
    {BUTTON_STEPLESS_SET_BLOCK_TEMPER   ,LIG_BUTTON_LONG,                                           EVT_LIG_BUTTON_LONG_WARM_DIMMING                }, //分段调节色温
    {BUTTON_STEPLESS_TWENTY_COLOR_CYCLE ,LIG_BUTTON_LONG,                                           EVT_LIG_BUTTON_LONG_TWENTY_COLOR_CYCLE          }, //循环切换20彩
    
    {BUTTON_STOP_LONG_PRESS             ,LIG_BUTTON_RELEASE,                                        EVT_LIG_BUTTON_LONG_BUTTON_RELEASE              },  //长按释放

    {BUTTON_LOCAL_RESET                 ,LIG_BUTTON_LONG,                                           EVT_LIG_LOCAL_NET_RESET                         },  //本地重置
#endif
};

STATIC CONST BRIGHT_EVT_MAP_T c_BRIGHT_EVE_MAP[] = {
    {EVT_LIG_SINGEL_STEP_BRIGHT,   EVT_LIG_SINGEL_STEP_VAL},
    {EVT_LIG_STEPLESS_BRIGHT,      EVT_LIG_STEPLESS_VAL},
    {EVT_LIG_CONTINUE_STEP_BRIGHT, EVT_LIG_CONTINUE_STEP_VAL},

    //
    {EVT_LIG_BUTTON_STATIC_DYNAMIC_MUSIC_UP, EVT_LIG_BUTTON_STATIC_DYNAMIC_MUSIC_UP},
};
#endif

/***********************************************************
********************** variable define *********************
***********************************************************/


/***********************************************************
********************** function define *********************
***********************************************************/
#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON) 
//按键调亮度,如果是彩光需要更新事件
STATIC UINT_T __ty_app_light_button_remap_event(UINT_T event_id)
{
    LIGHT_MODE_E mode = app_light_get_running_mode();

    switch (mode) {
        case LIGHT_MODE_WHITE:
        break;
        case LIGHT_MODE_COLOR:
            for (UINT_T i = 0; i < CNTSOF(c_BRIGHT_EVE_MAP); i++) {
                if (event_id == c_BRIGHT_EVE_MAP[i].white_event) {
                    return c_BRIGHT_EVE_MAP[i].color_event;
                }
            }
        break;
        default:{
            LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
            tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
            if (LIGHT_DEV_TP_RGB != tp) {
                break;
            }

            for (UINT_T i = 0; i < CNTSOF(c_BRIGHT_EVE_MAP); i++) {
                if (event_id == c_BRIGHT_EVE_MAP[i].white_event) {
                    return c_BRIGHT_EVE_MAP[i].color_event;
                }
            }
        }
            
        break;
    }

    return event_id;
}

STATIC UINT_T __ty_app_lig_button_get_event_id(LIG_BUTTON_MODE_E mode, LIG_BUTTON_FUN_E fun)
{
    UINT_T i = 0;
    BUTTON_FUN_EVT_T *p_evt = NULL;
    STATIC UINT_T last_button_mode = 0;

    // 跳过非长按后的松手事件
    if((LIG_BUTTON_LONG != last_button_mode) && (LIG_BUTTON_RELEASE == mode)) {
        return INVALID_LIG_EVENT;
    }

    last_button_mode = mode;

    for(i = 0; i < CNTSOF(c_BUTTON_EVT_LIST); i++) {
        p_evt = (BUTTON_FUN_EVT_T *)&c_BUTTON_EVT_LIST[i];
        if((p_evt->fun == fun) && (p_evt->mode & mode)) {
            return __ty_app_light_button_remap_event(p_evt->evt_id);
        }
    }

    return INVALID_LIG_EVENT;
}

/**
 * @brief       检测到有效按键后，触发相应事件
 *
 * @param[in] :    mode     按键模式
 * @param[in] :    fun      按键功能
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_button_trigger(IN CHAR_T *name, LIG_BUTTON_MODE_E mode, LIG_BUTTON_FUN_E fun)
{
    UINT_T event_id = 0;

#if defined(ENABLE_LIGHT_NET_INDICATE) && (ENABLE_LIGHT_NET_INDICATE)
    //配网指示阶段不响应按键，除了重置按键
    if (TRUE == app_light_net_indicate_is_running() && BUTTON_LOCAL_RESET != fun) {
        return;
    }
#endif

#if defined(ENABLE_LIGHT_PRODUCT_TEST) && (ENABLE_LIGHT_PRODUCT_TEST)
    if (app_light_is_prod_test_running() && (mode != LIG_BUTTON_RELEASE)) {
        //进入按键产测
        TAL_PR_NOTICE("button product test");
        ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_PROD_RESP_EXT_TRIG, NULL, 0);
        return;
    }
#endif

    TAL_PR_NOTICE("button mode:%d, fun:%d", mode, fun);

    event_id = __ty_app_lig_button_get_event_id(mode, fun);
    if (INVALID_LIG_EVENT != event_id) {
        UCHAR_T ucBtnNo = app_light_get_button_index(name);
        ty_app_event_post(APP_EVT_GROUP_LIGHT, event_id, &ucBtnNo, SIZEOF(ucBtnNo));
    }

    return;
}

#endif


