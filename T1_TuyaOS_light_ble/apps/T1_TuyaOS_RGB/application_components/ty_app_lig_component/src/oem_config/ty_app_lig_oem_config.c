/**
 * @file ty_app_lig_oem_config.c
 * @author www.tuya.com
 * @brief ty_app_lig_oem_config module is used to analysis light oem configuration
 * @version 0.1
 * @date 2023-02-06
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#include "tuya_app_config.h"
#include "ty_sys.h"

#include "tdu_light_types.h"

#if (defined(ENABLE_TY_LOAD_OEM_PAR) && (ENABLE_TY_LOAD_OEM_PAR))
#include "tbs_color_gamma.h"
#include "tfm_oem_cfg_handle.h"
#include "tfm_oem_cfg_parse.h"

#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON) 
#include "app_light_button.h"
#endif

#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
#include "app_light_ir.h"
#include "tdl_ir_dev_manage.h"
#include "tdl_ir_driver.h"
#endif

#include "ty_app_lig_module.h"
#include "ty_app_lig_oem_config.h"

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
#include "app_dimmer_paint_method.h"
#endif

/***********************************************************
*********************** macro define ***********************
***********************************************************/
#define KEY_LIGHT_OEM_CFG          "oem_cfg"

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
typedef UCHAR_T OEM_BUTTON_FUN_E;
#define OEM_BUTTON_FUNC_NONE                     0
#define OEM_BUTTON_SWITCH_ON_OFF                 1
#define OEM_BUTTON_SWITCH_ON                     2
#define OEM_BUTTON_SWITCH_OFF                    3

#define OEM_BUTTON_SHORT_CHANGE_SCENE            4
#define OEM_BUTTON_SHORT_CHANGE_SCENE_ON         5
#define OEM_BUTTON_SHORT_CHANGE_MUSIC            6
#define OEM_BUTTON_SHORT_CHANGE_MUSIC_ON         7
#define OEM_BUTTON_SHORT_STEP_SET_BRIGHT         8
#define OEM_BUTTON_SHORT_STEP_SET_TEMPER         9
#define OEM_BUTTON_SHORT_STEP_SET_HUE            10

#define OEM_BUTTON_LONG_STEPLESS_SET_BRIGHT      4
#define OEM_BUTTON_LONG_STEP_SET_BRIGHT          5
#define OEM_BUTTON_LONG_STEPLESS_SET_TEMPER      6
#define OEM_BUTTON_LONG_STEP_SET_TEMPER          7
#define OEM_BUTTON_LONG_STEPLESS_SET_HUE         8
#define OEM_BUTTON_LONG_STEP_SET_HUE             9

#define OEM_BUTTON_DOUBLE_CLICK_CHANGE_SCENE     4
#define OEM_BUTTON_DOUBLE_CLICK_CHANGE_SCENE_ON  5
#define OEM_BUTTON_DOUBLE_CLICK_CHANGE_MUSIC     6
#define OEM_BUTTON_DOUBLE_CLICK_CHANGE_MUSIC_ON  7

#else
typedef UCHAR_T OEM_BUTTON_FUN_E;
#define OEM_BUTTON_FUNC_NONE                            0

#define OEM_BUTTON_SHORT_SCENE_ONLY                     1     //开灯+循环切换场景
#define OEM_BUTTON_SHORT_BRIGHT_DIMMING                 2     //分段调节亮度
#define OEM_BUTTON_SHORT_SWITCH_ON_OFF                  3     //开/关
#define OEM_BUTTON_SHORT_SWITCH_ON                      4     //开
#define OEM_BUTTON_SHORT_SWITCH_OFF                     5     //关
#define OEM_BUTTON_SHORT_COLOR_CYCLE                    6     //循环切换7彩
#define OEM_BUTTON_SHORT_WARM3_COLOR_CYCLE              7     //循环切换3挡色温+7彩
#define OEM_BUTTON_SHORT_WARM5_COLOR_CYCLE              8     //循环切换5挡色温+7彩
#define OEM_BUTTON_SHORT_WARM_DIMMING                   9     //分段调节色温
#define OEM_BUTTON_SHORT_SCENE_SWITCH                   10    //开灯+切换场景+关灯
#define OEM_BUTTON_SHORT_MUSIC_SWITCH                   11    //切换音乐模式+开关
#define OEM_BUTTON_SHORT_MUSIC_ONLY                     12    //切换音乐模式
#define OEM_BUTTON_SHORT_TWENTY_COLOR_CYCLE             13    //循环切换20彩    
#define OEM_BUTTON_SHORT_DYNAMIC_MUSIC_UP               14    //动态场景速度增加/本地音乐灵敏度增加
#define OEM_BUTTON_SHORT_DYNAMIC_MUSIC_DOWN             15    //动态场景速度减小/本地音乐灵敏度减小
#define OEM_BUTTON_SHORT_STATIC_DYNAMIC_MUSIC_UP        16    //静态颜色时亮度增加/动态场景速度增加/本地音乐灵敏度增加
#define OEM_BUTTON_SHORT_STATIC_DYNAMIC_MUSIC_DOWN      17    //静态颜色时亮度减小/动态场景速度减小/本地音乐灵敏度减小

#define OEM_BUTTON_LONG_BRIGHT_DIMMING_STEPLESS         1      //无极调节亮度
#define OEM_BUTTON_LONG_BRIGHT_DIMMING                  2      //分段调节亮度
#define OEM_BUTTON_LONG_SWITCH_ON_OFF                   3      //开/关
#define OEM_BUTTON_LONG_SWITCH_ON                       4      //开
#define OEM_BUTTON_LONG_SWITCH_OFF                      5      //关
#define OEM_BUTTON_LONG_COLOR_CYCLE                     6      //循环切换7彩
#define OEM_BUTTON_LONG_WARM3_COLOR_CYCLE               7      //循环切换3挡色温+7彩
#define OEM_BUTTON_LONG_WARM5_COLOR_CYCLE               8      //循环切换5挡色温+7彩
#define OEM_BUTTON_LONG_WARM_DIMMING_STEPLESS           9      //无极调节色温
#define OEM_BUTTON_LONG_WARM_DIMMING                    10     //分段调节色温
#define OEM_BUTTON_LONG_TWENTY_COLOR_CYCLE              11     //循环切换20彩    
#define OEM_BUTTON_LONG_DYNAMIC_MUSIC_UP                12     //动态场景速度增加/本地音乐灵敏度增加
#define OEM_BUTTON_LONG_DYNAMIC_MUSIC_DOWN              13     //动态场景速度减小/本地音乐灵敏度减小
#define OEM_BUTTON_LONG_STATIC_DYNAMIC_MUSIC_UP         14     //静态颜色时亮度增加/动态场景速度增加/本地音乐灵敏度增加
#define OEM_BUTTON_LONG_STATIC_DYNAMIC_MUSIC_DOWN       15     //静态颜色时亮度减小/动态场景速度减小/本地音乐灵敏度减小

#define OEM_BUTTON_DOUBLE_SCENE_ONLY                    1    //开灯+循环切换场景
#define OEM_BUTTON_DOUBLE_BRIGHT_DIMMING                2    //分段调节亮度
#define OEM_BUTTON_DOUBLE_SWITCH_ON_OFF                 3    //开/关
#define OEM_BUTTON_DOUBLE_SWITCH_ON                     4    //开
#define OEM_BUTTON_DOUBLE_SWITCH_OFF                    5    //关
#define OEM_BUTTON_DOUBLE_COLOR_CYCLE                   6    //循环切换7彩
#define OEM_BUTTON_DOUBLE_WARM3_COLOR_CYCLE             7    //循环切换3挡色温+7彩
#define OEM_BUTTON_DOUBLE_WARM5_COLOR_CYCLE             8    //循环切换5挡色温+7彩
#define OEM_BUTTON_DOUBLE_WARM_DIMMING                  9    //分段调节色温
#define OEM_BUTTON_DOUBLE_SCENE_SWITCH                  10   //开灯+切换场景+关灯
#define OEM_BUTTON_DOUBLE_MUSIC_SWITCH                  11   //切换音乐模式+开关
#define OEM_BUTTON_DOUBLE_MUSIC_ONLY                    12   //切换音乐模式
#define OEM_BUTTON_DOUBLE_TWENTY_COLOR_CYCLE            13   //循环切换20彩    
#define OEM_BUTTON_DOUBLE_DYNAMIC_MUSIC_UP              14   //动态场景速度增加/本地音乐灵敏度增加
#define OEM_BUTTON_DOUBLE_DYNAMIC_MUSIC_DOWN            15   //动态场景速度减小/本地音乐灵敏度减小
#define OEM_BUTTON_DOUBLE_STATIC_DYNAMIC_MUSIC_UP       16   //静态颜色时亮度增加/动态场景速度增加/本地音乐灵敏度增加
#define OEM_BUTTON_DOUBLE_STATIC_DYNAMIC_MUSIC_DOWN     17   //静态颜色时亮度减小/动态场景速度减小/本地音乐灵敏度减小
#endif

/***********************************************************
********************** typedef define **********************
***********************************************************/

#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON) 
typedef struct {
    OEM_BUTTON_FUN_E oem_button_fun;
    LIG_BUTTON_FUN_E button_fun;
} OEM_KEY_FUNC_MAP_T;
#endif

typedef struct {
    GW_WF_CFG_MTHD_SEL wf_cfg;
    UINT_T             wf_cfg_time_s;
} OEM_CFG_CACHE_T;
/***********************************************************
********************** const define *********************
***********************************************************/
STATIC CONST TFM_OEM_CFG_STR_MAP_S cLIG_CMOD_TABLE[] = {
    {"c",     LIGHT_DEV_TP_C     },
    {"cw",    LIGHT_DEV_TP_CW    },
    {"rgb",   LIGHT_DEV_TP_RGB   },
    {"rgbc",  LIGHT_DEV_TP_RGBC  },
    {"rgbcw", LIGHT_DEV_TP_RGBCW },
};

STATIC CONST TFM_OEM_CFG_STR_MAP_S cWF_CFG_TABLE[] = {
    {"old",       GWCM_OLD          },
    {"low",       GWCM_LOW_POWER    },
    {"spcl",      GWCM_SPCL_MODE    },
    {"prod",      GWCM_OLD_PROD     },
    {"spcl_auto", GWCM_SPCL_AUTOCFG },
};

STATIC CONST TFM_OEM_CFG_STR_MAP_S cCOLOR_TABLE[] = {
    {"c", LIGHT_COLOR_CW },
    {"r", LIGHT_COLOR_R },
    {"g", LIGHT_COLOR_G },
    {"b", LIGHT_COLOR_B },
    {"RGB", LIGHT_COLOR_RGB },
};

STATIC CONST TFM_OEM_CFG_MAP_TABLE_S cLIG_STRING_TABLE[] = {
    {KEY_CMOD,      (TFM_OEM_CFG_STR_MAP_S*)cLIG_CMOD_TABLE,  CNTSOF(cLIG_CMOD_TABLE) },
    {KEY_WFCFG,     (TFM_OEM_CFG_STR_MAP_S*)cWF_CFG_TABLE,    CNTSOF(cWF_CFG_TABLE)   },
    {KEY_DEF_COLOR, (TFM_OEM_CFG_STR_MAP_S*)cCOLOR_TABLE,     CNTSOF(cCOLOR_TABLE)    },
    {KEY_RST_COLOR, (TFM_OEM_CFG_STR_MAP_S*)cCOLOR_TABLE,     CNTSOF(cCOLOR_TABLE)    }
};

STATIC CONST TFM_OEM_CFG_KEY_TP_S cKEY_TP_TABLE[] = {
    {KEY_CATEGORY,       OEM_CFG_TP_STRING },
#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
    {KEY_IR_CUSTOM_CODE, OEM_CFG_TP_HEX    },
#elif defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
    {KEY_IR_CUSTOM_CODE, OEM_CFG_TP_VALUE    },
#endif
};

#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON) 
#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
STATIC CONST OEM_KEY_FUNC_MAP_T c_BUTTON_SHORT_FUNC_MAP[] = {
    {OEM_BUTTON_FUNC_NONE,             BUTTON_FUN_EMPTY},
    {OEM_BUTTON_SWITCH_ON_OFF,         BUTTON_SWITCH_ON_OFF},
    {OEM_BUTTON_SWITCH_ON,             BUTTON_SWITCH_ON},
    {OEM_BUTTON_SWITCH_OFF,            BUTTON_SWITCH_OFF},

    {OEM_BUTTON_SHORT_CHANGE_SCENE,    BUTTON_CHANGE_SCENE},
    {OEM_BUTTON_SHORT_CHANGE_SCENE_ON, BUTTON_CHANGE_SCENE_ON},
    {OEM_BUTTON_SHORT_CHANGE_MUSIC,    BUTTON_CHANGE_LOCAL_MUSIC},
    {OEM_BUTTON_SHORT_CHANGE_MUSIC_ON, BUTTON_CHANGE_LOCAL_MUSIC_ON},
    {OEM_BUTTON_SHORT_STEP_SET_BRIGHT, BUTTON_STEP_SET_BRIGHT},
    {OEM_BUTTON_SHORT_STEP_SET_TEMPER, BUTTON_STEP_SET_TEMPER},
    {OEM_BUTTON_SHORT_STEP_SET_HUE,    BUTTON_STEP_SET_HUE},
};

STATIC CONST OEM_KEY_FUNC_MAP_T c_BUTTON_LONG_FUNC_MAP[] = {
    {OEM_BUTTON_FUNC_NONE,                BUTTON_FUN_EMPTY},
    {OEM_BUTTON_SWITCH_ON_OFF,            BUTTON_SWITCH_ON_OFF},
    {OEM_BUTTON_SWITCH_ON,                BUTTON_SWITCH_ON},
    {OEM_BUTTON_SWITCH_OFF,               BUTTON_SWITCH_OFF},

    {OEM_BUTTON_LONG_STEPLESS_SET_BRIGHT, BUTTON_STEPLESS_SET_BRIGHT},
    {OEM_BUTTON_LONG_STEP_SET_BRIGHT,     BUTTON_STEP_SET_BRIGHT},
    {OEM_BUTTON_LONG_STEPLESS_SET_TEMPER, BUTTON_STEPLESS_SET_TEMPER},
    {OEM_BUTTON_LONG_STEP_SET_TEMPER,     BUTTON_STEP_SET_TEMPER},
    {OEM_BUTTON_LONG_STEPLESS_SET_HUE,    BUTTON_STEPLESS_SET_HUE},
    {OEM_BUTTON_LONG_STEP_SET_HUE,        BUTTON_STEP_SET_HUE},

};

STATIC CONST OEM_KEY_FUNC_MAP_T c_BUTTON_DOUBLE_CLICK_FUNC_MAP[] = {
    {OEM_BUTTON_FUNC_NONE,                    BUTTON_FUN_EMPTY},
    {OEM_BUTTON_SWITCH_ON_OFF,                BUTTON_SWITCH_ON_OFF},
    {OEM_BUTTON_SWITCH_ON,                    BUTTON_SWITCH_ON},
    {OEM_BUTTON_SWITCH_OFF,                   BUTTON_SWITCH_OFF},

    {OEM_BUTTON_DOUBLE_CLICK_CHANGE_SCENE,    BUTTON_CHANGE_SCENE},
    {OEM_BUTTON_DOUBLE_CLICK_CHANGE_SCENE_ON, BUTTON_CHANGE_SCENE_ON},
    {OEM_BUTTON_DOUBLE_CLICK_CHANGE_MUSIC,    BUTTON_CHANGE_LOCAL_MUSIC},
    {OEM_BUTTON_DOUBLE_CLICK_CHANGE_MUSIC_ON, BUTTON_CHANGE_LOCAL_MUSIC_ON},
};

#else

//外部按键与内部功能映射表
STATIC CONST OEM_KEY_FUNC_MAP_T c_BUTTON_SHORT_FUNC_MAP[] = {
    {OEM_BUTTON_FUNC_NONE                       ,BUTTON_FUN_EMPTY                   },
    {OEM_BUTTON_SHORT_SCENE_ONLY                ,BUTTON_SCENE_ON                    },
    {OEM_BUTTON_SHORT_BRIGHT_DIMMING            ,BUTTON_BRIGHT_DIMMING              },
    {OEM_BUTTON_SHORT_SWITCH_ON_OFF             ,BUTTON_SWITCH_ON_OFF               },
    {OEM_BUTTON_SHORT_SWITCH_ON                 ,BUTTON_SWITCH_ON                   },
    {OEM_BUTTON_SHORT_SWITCH_OFF                ,BUTTON_SWITCH_OFF                  },
    {OEM_BUTTON_SHORT_COLOR_CYCLE               ,BUTTON_COLOR_CYCLE                 },
    {OEM_BUTTON_SHORT_WARM3_COLOR_CYCLE         ,BUTTON_WARM3_COLOR_CYCLE           },
    {OEM_BUTTON_SHORT_WARM5_COLOR_CYCLE         ,BUTTON_WARM5_COLOR_CYCLE           },
    {OEM_BUTTON_SHORT_WARM_DIMMING              ,BUTTON_WARM_DIMMING                },
    {OEM_BUTTON_SHORT_SCENE_SWITCH              ,BUTTON_SCENE_SWITCH                },
    {OEM_BUTTON_SHORT_MUSIC_SWITCH              ,BUTTON_MUSIC_SWITCH                },
    {OEM_BUTTON_SHORT_MUSIC_ONLY                ,BUTTON_MUSIC_ONLY                  },
    {OEM_BUTTON_SHORT_TWENTY_COLOR_CYCLE        ,BUTTON_TWENTY_COLOR_CYCLE          },
    {OEM_BUTTON_SHORT_DYNAMIC_MUSIC_UP          ,BUTTON_DYNAMIC_MUSIC_UP            },
    {OEM_BUTTON_SHORT_DYNAMIC_MUSIC_DOWN        ,BUTTON_DYNAMIC_MUSIC_DOWN          },
    {OEM_BUTTON_SHORT_STATIC_DYNAMIC_MUSIC_UP   ,BUTTON_STATIC_DYNAMIC_MUSIC_UP     },
    {OEM_BUTTON_SHORT_STATIC_DYNAMIC_MUSIC_DOWN ,BUTTON_STATIC_DYNAMIC_MUSIC_DOWN   },
};

STATIC CONST OEM_KEY_FUNC_MAP_T c_BUTTON_LONG_FUNC_MAP[] = {
    {OEM_BUTTON_FUNC_NONE                       ,BUTTON_FUN_EMPTY                   },
    {OEM_BUTTON_LONG_BRIGHT_DIMMING_STEPLESS    ,BUTTON_STEPLESS_SET_DIMMING_BRIGHT },
    {OEM_BUTTON_LONG_BRIGHT_DIMMING             ,BUTTON_STEPLESS_SET_BLOCK_BRIGHT   },
    {OEM_BUTTON_LONG_SWITCH_ON_OFF              ,BUTTON_SWITCH_ON_OFF               },
    {OEM_BUTTON_LONG_SWITCH_ON                  ,BUTTON_SWITCH_ON                   },
    {OEM_BUTTON_LONG_SWITCH_OFF                 ,BUTTON_SWITCH_OFF                  },
    {OEM_BUTTON_LONG_COLOR_CYCLE                ,BUTTON_AUTO_SIX_COLOR_CYCLE        },
    {OEM_BUTTON_LONG_WARM3_COLOR_CYCLE          ,BUTTON_AUTO_WARM3_COLOR_CYCLE      },
    {OEM_BUTTON_LONG_WARM5_COLOR_CYCLE          ,BUTTON_AUTO_WARM5_COLOR_CYCLE      },
    {OEM_BUTTON_LONG_WARM_DIMMING_STEPLESS      ,BUTTON_STEPLESS_SET_DIMMING_TEMPER },
    {OEM_BUTTON_LONG_WARM_DIMMING               ,BUTTON_STEPLESS_SET_BLOCK_TEMPER   },
    {OEM_BUTTON_LONG_TWENTY_COLOR_CYCLE         ,BUTTON_STEPLESS_TWENTY_COLOR_CYCLE },
    {OEM_BUTTON_LONG_DYNAMIC_MUSIC_UP           ,BUTTON_DYNAMIC_MUSIC_UP            },
    {OEM_BUTTON_LONG_DYNAMIC_MUSIC_DOWN         ,BUTTON_DYNAMIC_MUSIC_DOWN          },
    {OEM_BUTTON_LONG_STATIC_DYNAMIC_MUSIC_UP    ,BUTTON_STATIC_DYNAMIC_MUSIC_UP     },
    {OEM_BUTTON_LONG_STATIC_DYNAMIC_MUSIC_DOWN  ,BUTTON_STATIC_DYNAMIC_MUSIC_DOWN   },
};

STATIC CONST OEM_KEY_FUNC_MAP_T c_BUTTON_DOUBLE_CLICK_FUNC_MAP[] = {
    {OEM_BUTTON_FUNC_NONE                       ,BUTTON_FUN_EMPTY                   },
    {OEM_BUTTON_DOUBLE_SCENE_ONLY               ,BUTTON_SCENE_ON                    },
    {OEM_BUTTON_DOUBLE_BRIGHT_DIMMING           ,BUTTON_BRIGHT_DIMMING              },
    {OEM_BUTTON_DOUBLE_SWITCH_ON_OFF            ,BUTTON_SWITCH_ON_OFF               },
    {OEM_BUTTON_DOUBLE_SWITCH_ON                ,BUTTON_SWITCH_ON                   },
    {OEM_BUTTON_DOUBLE_SWITCH_OFF               ,BUTTON_SWITCH_OFF                  },
    {OEM_BUTTON_DOUBLE_COLOR_CYCLE              ,BUTTON_COLOR_CYCLE                 },
    {OEM_BUTTON_DOUBLE_WARM3_COLOR_CYCLE        ,BUTTON_WARM3_COLOR_CYCLE           },
    {OEM_BUTTON_DOUBLE_WARM5_COLOR_CYCLE        ,BUTTON_WARM5_COLOR_CYCLE           },
    {OEM_BUTTON_DOUBLE_WARM_DIMMING             ,BUTTON_WARM_DIMMING                },
    {OEM_BUTTON_DOUBLE_SCENE_SWITCH             ,BUTTON_SCENE_SWITCH                },
    {OEM_BUTTON_DOUBLE_MUSIC_SWITCH             ,BUTTON_MUSIC_SWITCH                },
    {OEM_BUTTON_DOUBLE_MUSIC_ONLY               ,BUTTON_MUSIC_ONLY                  },
    {OEM_BUTTON_DOUBLE_TWENTY_COLOR_CYCLE       ,BUTTON_TWENTY_COLOR_CYCLE          },
    {OEM_BUTTON_DOUBLE_DYNAMIC_MUSIC_UP         ,BUTTON_DYNAMIC_MUSIC_UP            },
    {OEM_BUTTON_DOUBLE_DYNAMIC_MUSIC_DOWN       ,BUTTON_DYNAMIC_MUSIC_DOWN          },
    {OEM_BUTTON_DOUBLE_STATIC_DYNAMIC_MUSIC_UP  ,BUTTON_STATIC_DYNAMIC_MUSIC_UP     },
    {OEM_BUTTON_DOUBLE_STATIC_DYNAMIC_MUSIC_DOWN,BUTTON_STATIC_DYNAMIC_MUSIC_DOWN   },
};

#endif

#endif

STATIC OEM_CFG_CACHE_T sg_oem_cfg_cache = {
    .wf_cfg        = TY_WIFI_CFG_MTHD,
    .wf_cfg_time_s = TY_NET_CFG_TIME,
};
/***********************************************************
********************** function define *********************
***********************************************************/
#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON) 
/* 将OEM配置项的按键功能映射到组件定义的按键功能 */
STATIC VOID __light_oem_button_func_remap(BUTTON_FUN_CFG_T *cfg)
{
    UINT_T i = 0;

    for (i = 0; i < CNTSOF(c_BUTTON_SHORT_FUNC_MAP); i++) {
        if (cfg->short_press == c_BUTTON_SHORT_FUNC_MAP[i].oem_button_fun) {
            cfg->short_press = c_BUTTON_SHORT_FUNC_MAP[i].button_fun;
            break;
        }
    }

    //未匹配到置空
    if (i == CNTSOF(c_BUTTON_SHORT_FUNC_MAP)) {
        cfg->short_press = BUTTON_FUN_EMPTY;
    }

    for (i = 0; i < CNTSOF(c_BUTTON_DOUBLE_CLICK_FUNC_MAP); i++) {
        if (cfg->double_click == c_BUTTON_DOUBLE_CLICK_FUNC_MAP[i].oem_button_fun) {
            cfg->double_click = c_BUTTON_DOUBLE_CLICK_FUNC_MAP[i].button_fun;
            break;
        }
    }

    //未匹配到置空
    if (i == CNTSOF(c_BUTTON_DOUBLE_CLICK_FUNC_MAP)) {
        cfg->double_click = BUTTON_FUN_EMPTY;
    }

    for (i = 0; i < CNTSOF(c_BUTTON_LONG_FUNC_MAP); i++) {
        if (cfg->long_press == c_BUTTON_LONG_FUNC_MAP[i].oem_button_fun) {
            cfg->long_press = c_BUTTON_LONG_FUNC_MAP[i].button_fun;
            break;
        }
    }

    //未匹配到置空
    if (i == CNTSOF(c_BUTTON_LONG_FUNC_MAP)) {
        cfg->long_press = BUTTON_FUN_EMPTY;
    }

    return;
    
}
#endif

/**
* @brief    设置需要缓存的配置项
*
* @param    none
*
* @return NONE
*/
STATIC VOID_T __light_oem_config_set_cache(VOID_T)
{
    UINT_T wf_cfg_tm_min = 0;

#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
    sg_oem_cfg_cache.wf_cfg = GWCM_SPCL_AUTOCFG;
#else
    tfm_oem_cfg_get_value(KEY_WFCFG, &sg_oem_cfg_cache.wf_cfg, SIZEOF(sg_oem_cfg_cache.wf_cfg));
#endif
    tfm_oem_cfg_get_value(KEY_WF_CFG_TIME, &wf_cfg_tm_min, SIZEOF(wf_cfg_tm_min));
    if(wf_cfg_tm_min) {
        sg_oem_cfg_cache.wf_cfg_time_s = wf_cfg_tm_min *60;
    }else {
        sg_oem_cfg_cache.wf_cfg_time_s = 0;
    }

    return;
}

#if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
STATIC VOID_T __light_oem_cfg_night(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    BOOL_T enable = FALSE;
    UCHAR_T night_pin = LIGHT_NIGHT_PIN;
    BOOL_T level = LIGHT_NIGHT_PIN_LEVEL;

    rt = tfm_oem_cfg_get_value(KEY_NIGHT_LIGHT, &enable, SIZEOF(enable));
    if(OPRT_OK == rt){
        tfm_oem_cfg_get_value(KEY_NIGHT_PIN, &night_pin, SIZEOF(night_pin));
        tfm_oem_cfg_get_value(KEY_NIGHT_LV, &level, SIZEOF(level));
    }

    app_light_night_pin_cfg(enable, night_pin, level);

    return;
} 
#endif

#if defined(ENABLE_LIGHT_BUZZER) && (ENABLE_LIGHT_BUZZER)
STATIC VOID_T __light_oem_cfg_buzzer(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    BOOL_T enable = FALSE;
    UCHAR_T buzzer_pin = LIGHT_BUZZER_PIN;
    INT_T  pwm_freq = LIGHT_BUZZER_PWM_FREQURNCY;

    rt = tfm_oem_cfg_get_value(KEY_BUZZER, &enable, SIZEOF(enable));
    if(OPRT_OK == rt){
        tfm_oem_cfg_get_value(KEY_BUZZER_PIN, &buzzer_pin, SIZEOF(buzzer_pin));
        tfm_oem_cfg_get_value(KEY_BUZZER_FREQ, &pwm_freq, SIZEOF(pwm_freq));
    }else{
        enable = FALSE;
    }

    app_light_buzzer_cfg(enable, buzzer_pin, pwm_freq);

    return;
} 
#endif



#if defined(ENABLE_LIGHT_CTRL_PIN) && (ENABLE_LIGHT_CTRL_PIN)
STATIC VOID_T __light_oem_cfg_control_pin(VOID_T) 
{
    OPERATE_RET op_ret = OPRT_OK;
    BOOL_T enable = FALSE;
    UCHAR_T ctrl_pin = LIGHT_CTRL_PIN;
    BOOL_T level = LIGHT_CTRL_PIN_LEVEL;
    
    op_ret = tfm_oem_cfg_get_value(KEY_CTRL_PIN, &ctrl_pin, SIZEOF(ctrl_pin));
    if (OPRT_OK == op_ret) {
        enable = TRUE;
        tfm_oem_cfg_get_value(KEY_CTRL_LV, &level, SIZEOF(level));
    } else {
        enable = FALSE;
    }

    app_light_control_pin_cfg(enable, ctrl_pin, level);

#if defined(ENABLE_LIGHT_OTA_KEEP) && (ENABLE_LIGHT_OTA_KEEP)
    app_ota_control_pin_cfg(ctrl_pin, (UCHAR_T)level);
#endif

    return;
}
#endif

STATIC VOID_T __light_oem_cfg_switch_gradual(VOID_T) 
{
    OEM_SWITCH_GRADUAL_TYPE_E is_gradual = 0;
    UINT_T time_ms = SWITCH_GRADUAL_DEF_TIME_MS;

    is_gradual = (0 == time_ms) ? OEM_SWITCH_IMMEDICATE : OEM_SWITCH_GRADUAL;
    tfm_oem_cfg_get_value(KEY_ON_OFF_MODE, &is_gradual, SIZEOF(is_gradual));
    
    if(OEM_SWITCH_GRADUAL == is_gradual) {
        tfm_oem_cfg_get_value(KEY_ON_OFF_TIME, &time_ms, SIZEOF(time_ms));
    }else {
        time_ms = 0; 
    }

    app_light_set_switch_default_gradual_time(time_ms);
}


#if defined(ENABLE_DEV_RESET_POWER_ON) && (ENABLE_DEV_RESET_POWER_ON) 
STATIC VOID_T __light_oem_cfg_power_on_reset(VOID_T)
{
    UINT_T reset_num = DEV_POWER_ON_NUM;
    OEM_RST_MODE_TP_E reset_mode = OEM_POWER_RST_MODE;

    tfm_oem_cfg_get_value(KEY_RST_MODE, &reset_mode, sizeof(UINT_T));
    if (OEM_POWER_RST_MODE == reset_mode || OEM_POWER_BUTTON_RST_MODE == reset_mode) {
        TAL_PR_DEBUG("reset mode is %d", reset_mode);
        tfm_oem_cfg_get_value(KEY_RST_NUM, &reset_num, sizeof(reset_num));
        app_set_rst_threshold_num(reset_num);

        #if defined(ENABLE_LIGHT_NET_ACTIVE_RECORD) && (ENABLE_LIGHT_NET_ACTIVE_RECORD)  
        UINT_T reset_add_num = DEV_POWER_ON_ADDITION_NUM;
        BOOL_T is_active = FALSE;
        tfm_oem_cfg_get_value(KEY_RST_ADD_NUM, &reset_add_num, sizeof(reset_add_num));
        is_active = app_read_dev_active_status();
        TAL_PR_DEBUG("is_active:%d,oem_rst_add_num=%d", is_active, reset_add_num);
        if(is_active == TRUE){
            app_set_rst_addition_num_after_active(reset_add_num);
        }else{
            app_set_rst_addition_num_after_active(0);
        }
        #endif
    }   

    return;
}
#endif


#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
STATIC VOID_T __light_oem_cfg_memory(VOID_T)
{
    UCHAR_T is_memory = 1;

    /* read memory funciton flag */   
    tfm_oem_cfg_get_value(KEY_PMEMORY, &is_memory, SIZEOF(UCHAR_T)); 
    if(0 == is_memory) {
        app_light_set_default_startup_show(LIG_STARTUP_SHOW_DEFAULT, NULL);
    }else {
        app_light_set_default_startup_show(LIG_STARTUP_SHOW_MEMORY, NULL);
    }
 
    return;
}
#endif

#if defined (LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
STATIC VOID_T __light_oem_cfg_dimmer_button_paint_method(VOID_T)
{
    PAINT_METHOD_CFG_T paint_cfg = {0};
    USHORT_T stepless_time = LIG_RATE_TO_TIME(LIGHT_STEPLESS_BRIGHT_RATE, STEPLESS_TIME_MIN);
    UCHAR_T bright_step = LIGHT_BRIGHT_STEP;
    UCHAR_T is_bright_cycle = TRUE;
    UCHAR_T is_long_bright_cycle = TRUE;
    UCHAR_T temper_step = LIGHT_TEMPER_STEP;
    UCHAR_T is_temper_cycle = TRUE;
    UCHAR_T is_long_temper_cycle = TRUE;
    UCHAR_T is_bri_tangent = 0;             //短按强切亮度100%标志   0:保持当前亮度，1:强切亮度100%
    UCHAR_T is_long_bright_tangent = 0;     //长按强切亮度100%标志   0:保持当前亮度，1:强切亮度100%
    USHORT_T dir_change_stop_time = 500;    //长按循环调光峰值停留时间
    USHORT_T continue_change_time = 500;    //长按分段调光切换时间
    UCHAR_T single_dimming_dir[LIGHT_BUTTON_NUM_MAX] = {0};
    UCHAR_T long_dimming_dir[LIGHT_BUTTON_NUM_MAX] = {0};

    memset(&paint_cfg, 0, SIZEOF(paint_cfg));

    tfm_oem_cfg_get_value(KEY_BRIGHT_FOLLOW, &is_bri_tangent, SIZEOF(is_bri_tangent));
    tfm_oem_cfg_get_value(KEY_L_WHITE_RIGHT, &is_long_bright_tangent, SIZEOF(is_long_bright_tangent));  //长按色温调节亮度是否切100%, 0-保持当前亮度， 1-强切亮度100%

    tfm_oem_cfg_get_value(KEY_BRIGHT_STEP,  &bright_step,  SIZEOF(bright_step));
    tfm_oem_cfg_get_value(KEY_TEMP_STEP, &temper_step, SIZEOF(temper_step));

    tfm_oem_cfg_get_value(KEY_SWG_MODE, &is_temper_cycle, SIZEOF(is_temper_cycle));
    tfm_oem_cfg_get_value(KEY_L_TEMP_CYCLE, &is_long_temper_cycle, SIZEOF(is_long_temper_cycle));
    tfm_oem_cfg_get_value(KEY_SCG_MODE, &is_bright_cycle, SIZEOF(is_bright_cycle));
    tfm_oem_cfg_get_value(KEY_L_BRIGHT_CYCLE, &is_long_bright_cycle, SIZEOF(is_long_bright_cycle));

    tfm_oem_cfg_get_value(KEY_L_DIR_CHANGE_STOP_TIME, &dir_change_stop_time, SIZEOF(dir_change_stop_time));

    tfm_oem_cfg_get_value(KEY_DIMMING_L_TIME, &stepless_time, SIZEOF(stepless_time));    //长按无极调光时间
    tfm_oem_cfg_get_value(KEY_L_BLOCK_CHANGE_TIME, &continue_change_time, SIZEOF(continue_change_time));    //长按分段调光切换时间

    app_dimmer_paint_method_init();

    app_dimmer_paint_method_mode_upload_resgister(app_light_set_mode);
    app_paint_method_create(LIGHT_BUTTON_NAME);

    paint_cfg.dir = PAINT_STEP_DIR_SUB;                 //按键会有4个的短按和长按，8个方向
    paint_cfg.continue_change_time = continue_change_time;    //长按分段调光切换时间

    //设置步进调节亮度参数
    if(0 == is_bright_cycle) {
        paint_cfg.cycle_type = PAINT_STEP_CYCLE_TWO_WAY;
    } else {
        paint_cfg.cycle_type = PAINT_STEP_NO_CYCLE_ONE_WAY;
    }
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(bright_step, LIGHT_COLOR_RESOLUTION);
    paint_cfg.is_bright_follow = is_bri_tangent ? 0 : 1;
    app_paint_method_register(LIGHT_BUTTON_NAME, SINGLE_STEP_BRIGHT, &paint_cfg);
    //设置持续步进调节亮度参数
    if(0 == is_long_bright_cycle) {
        paint_cfg.cycle_type = PAINT_STEP_CYCLE_TWO_WAY;
    } else if(1 == is_long_bright_cycle) {
        paint_cfg.cycle_type = PAINT_STEP_NO_CYCLE_TWO_WAY;
    } else {
        paint_cfg.cycle_type = PAINT_STEP_NO_CYCLE_ONE_WAY;
    }
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(bright_step, LIGHT_COLOR_RESOLUTION);
    paint_cfg.is_bright_follow = is_long_bright_tangent ? 0 : 1;
    app_paint_method_register(LIGHT_BUTTON_NAME, CONTINUE_STEP_BRIGHT, &paint_cfg);
    //设置亮度无极调节参数
    paint_cfg.stay_time     = dir_change_stop_time;
    paint_cfg.stepless_time = stepless_time * 1000;
    paint_cfg.step_val      = BRIGHT_STEPLESS_STEP_VAL(paint_cfg.stepless_time);
    paint_cfg.is_bright_follow = is_long_bright_tangent ? 0 : 1;
    app_paint_method_register(LIGHT_BUTTON_NAME, CONTINUE_STEPLESS_BRIGHT, &paint_cfg);

    //设置步进调节色温参数
    if(0 == is_temper_cycle) {
        paint_cfg.cycle_type = PAINT_STEP_CYCLE_TWO_WAY;
    } else {
        paint_cfg.cycle_type = PAINT_STEP_NO_CYCLE_ONE_WAY;
    }
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(temper_step, LIGHT_COLOR_RESOLUTION);
    paint_cfg.is_bright_follow = is_bri_tangent ? 0 : 1;
    app_paint_method_register(LIGHT_BUTTON_NAME, SINGLE_STEP_TEMPER, &paint_cfg);
    //设置持续步进调节色温参数
    if(0 == is_long_temper_cycle) {
        paint_cfg.cycle_type = PAINT_STEP_CYCLE_TWO_WAY;
    } else if(1 == is_long_temper_cycle) {
        paint_cfg.cycle_type = PAINT_STEP_NO_CYCLE_TWO_WAY;
    } else {
        paint_cfg.cycle_type = PAINT_STEP_NO_CYCLE_ONE_WAY;
    }
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(temper_step, LIGHT_COLOR_RESOLUTION);
    paint_cfg.is_bright_follow = is_long_bright_tangent ? 0 : 1;
    app_paint_method_register(LIGHT_BUTTON_NAME, CONTINUE_STEP_TEMPER, &paint_cfg);
    //设置色温无极调节参数
    paint_cfg.stay_time     = dir_change_stop_time;
    paint_cfg.stepless_time = stepless_time * 1000;
    paint_cfg.step_val      = TEMPER_STEPLESS_STEP_VAL(paint_cfg.stepless_time);
    paint_cfg.is_bright_follow = is_long_bright_tangent ? 0 : 1;
    app_paint_method_register(LIGHT_BUTTON_NAME, CONTINUE_STEPLESS_TEMPER, &paint_cfg);

    //设置色调步进调节参数
    paint_cfg.cycle_type = PAINT_STEP_NO_CYCLE_ONE_WAY;
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.is_bright_follow = is_bri_tangent ? 0 : 1;
    app_paint_method_register(LIGHT_BUTTON_NAME, SINGLE_STEP_HUE, &paint_cfg);
    //设置色调持续步进调节参数（用做各颜色切换的时间间隔）
    paint_cfg.stay_time     = DEF_STEPLESS_STAY_TIME;
    paint_cfg.is_bright_follow = is_long_bright_tangent ? 0 : 1;
    app_paint_method_register(LIGHT_BUTTON_NAME, CONTINUE_STEP_HUE, &paint_cfg);
    //设置色调分段无极调节参数
    paint_cfg.stay_time     = DEF_STEPLESS_STAY_TIME;
    paint_cfg.stepless_time = stepless_time * 1000;
    paint_cfg.is_bright_follow = is_long_bright_tangent ? 0 : 1;
    app_paint_method_register(LIGHT_BUTTON_NAME, CONTINUE_STEPLESS_HUE, &paint_cfg);

    tfm_oem_cfg_get_value(KEY_K1_S_DIR, &single_dimming_dir[0], SIZEOF(single_dimming_dir[0]));
    tfm_oem_cfg_get_value(KEY_K2_S_DIR, &single_dimming_dir[1], SIZEOF(single_dimming_dir[1]));
    tfm_oem_cfg_get_value(KEY_K3_S_DIR, &single_dimming_dir[2], SIZEOF(single_dimming_dir[2]));
    tfm_oem_cfg_get_value(KEY_K4_S_DIR, &single_dimming_dir[3], SIZEOF(single_dimming_dir[3]));
    tfm_oem_cfg_get_value(KEY_K1_L_DIR, &long_dimming_dir[0], SIZEOF(long_dimming_dir[0]));
    tfm_oem_cfg_get_value(KEY_K2_L_DIR, &long_dimming_dir[1], SIZEOF(long_dimming_dir[1]));
    tfm_oem_cfg_get_value(KEY_K3_L_DIR, &long_dimming_dir[2], SIZEOF(long_dimming_dir[2]));
    tfm_oem_cfg_get_value(KEY_K4_L_DIR, &long_dimming_dir[3], SIZEOF(long_dimming_dir[3]));

    app_light_button_set_single_dimming_dir_follow(&single_dimming_dir);
    app_light_button_set_long_dimming_dir_follow(&long_dimming_dir);

    TAL_PR_DEBUG("is_bri_tangent:%d", is_bri_tangent);
    TAL_PR_DEBUG("is_long_bright_tangent:%d", is_long_bright_tangent);
    TAL_PR_DEBUG("bright_step:%d", bright_step);
    TAL_PR_DEBUG("temper_step:%d", temper_step);
    TAL_PR_DEBUG("is_temper_cycle:%d", is_temper_cycle);
    TAL_PR_DEBUG("is_long_temper_cycle:%d", is_long_temper_cycle);
    TAL_PR_DEBUG("is_bright_cycle:%d", is_bright_cycle);
    TAL_PR_DEBUG("is_long_bright_cycle:%d", is_long_bright_cycle);
    TAL_PR_DEBUG("dir_change_stop_time:%d", dir_change_stop_time);
    TAL_PR_DEBUG("stepless_time:%d", stepless_time);
    TAL_PR_DEBUG("continue_change_time:%d", continue_change_time);
    TAL_PR_DEBUG("single_dimming_dir:%d,%d,%d,%d", single_dimming_dir[0], single_dimming_dir[1], single_dimming_dir[2], single_dimming_dir[3]);
    TAL_PR_DEBUG("long_dimming_dir:%d,%d,%d,%d", long_dimming_dir[0], long_dimming_dir[1], long_dimming_dir[2], long_dimming_dir[3]);

    return;
}
#endif

#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
STATIC VOID_T __light_oem_cfg_dimmer_ir_paint_method(VOID_T)
{
    PAINT_METHOD_CFG_T paint_cfg = {0};
    UCHAR_T bright_step = LIGHT_BRIGHT_STEP;
    LIG_PAINT_STEP_CYCLE_E is_bright_cycle = PAINT_STEP_NO_CYCLE_ONE_WAY;
    UCHAR_T is_temper_cycle = TRUE;
    UCHAR_T temper_step = LIGHT_TEMPER_STEP;
    UCHAR_T is_bri_follow = 1;             //短按强切亮度100%标志   0:强切亮度100% 1:保持当前亮度

    memset(&paint_cfg, 0, SIZEOF(paint_cfg));

    tfm_oem_cfg_get_value(KEY_IR_STEP,  &bright_step,  SIZEOF(bright_step));
    tfm_oem_cfg_get_value(KEY_IR_STEP, &temper_step, SIZEOF(temper_step));
    tfm_oem_cfg_get_value(KEY_IR_BRIGHT_MEM, &is_bri_follow, SIZEOF(is_bri_follow));

    app_dimmer_paint_method_init();
    app_paint_method_create(LIGHT_IR_NAME);

    paint_cfg.dir = PAINT_STEP_DIR_ADD;                     //方向
    paint_cfg.is_bright_follow = is_bri_follow ? 1 : 0;

    TAL_PR_DEBUG("is_bright_follow:%d", paint_cfg.is_bright_follow);

    //设置步进调节亮度参数
    paint_cfg.cycle_type = is_bright_cycle;
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(bright_step, LIGHT_COLOR_RESOLUTION);
    TAL_PR_DEBUG("bright_step:%d", bright_step);
    app_paint_method_register(LIGHT_IR_NAME, SINGLE_STEP_BRIGHT, &paint_cfg);

    //设置步进调节色温参数
    paint_cfg.cycle_type = is_temper_cycle;
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(temper_step, LIGHT_COLOR_RESOLUTION);
    app_paint_method_register(LIGHT_IR_NAME, SINGLE_STEP_TEMPER, &paint_cfg);

    return;
}
#endif  //ENABLE_LIGHT_IR
#endif  //LIGHT_PRRODUCT_DIMMER

#if defined(ENABLE_LIGHT_BLE_REMOTE) && (ENABLE_LIGHT_BLE_REMOTE) || defined(ENABLE_LIGHT_FFC_REMOTE) && (ENABLE_LIGHT_FFC_REMOTE)
    #if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
STATIC VOID_T __light_oem_cfg_dimmer_ble_ffc_remote_paint_method(VOID_T)
{
    PAINT_METHOD_CFG_T paint_cfg = {0};

    app_dimmer_paint_method_init();
    app_paint_method_create(BLE_REMOTE_NAME);

    memset(&paint_cfg, 0, SIZEOF(paint_cfg));

    paint_cfg.dir = PAINT_STEP_DIR_SUB;
    paint_cfg.continue_change_time = DEF_STEPLESS_STAY_TIME;    //长按分段调光切换时间
    paint_cfg.is_bright_follow = 0;

    //设置步进调节亮度参数
    paint_cfg.cycle_type  = PAINT_STEP_NO_CYCLE_ONE_WAY;
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(20, LIGHT_COLOR_RESOLUTION);
    app_paint_method_register(BLE_REMOTE_NAME, SINGLE_STEP_BRIGHT, &paint_cfg);

    //设置持续步进调节亮度参数
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(20, LIGHT_COLOR_RESOLUTION);
    app_paint_method_register(BLE_REMOTE_NAME, CONTINUE_STEP_BRIGHT, &paint_cfg);

    //设置亮度无极调节参数
    paint_cfg.cycle_type    = PAINT_STEP_NO_CYCLE_ONE_WAY;
    paint_cfg.stay_time     = DEF_STEPLESS_STAY_TIME;
    paint_cfg.stepless_time = DEF_STEPLESS_TIME;
    paint_cfg.step_val      = BRIGHT_STEPLESS_STEP_VAL(paint_cfg.stepless_time);
    app_paint_method_register(BLE_REMOTE_NAME, CONTINUE_STEPLESS_BRIGHT, &paint_cfg);

    //设置步进调节色温参数
    paint_cfg.cycle_type  = PAINT_STEP_NO_CYCLE_ONE_WAY;
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(20, LIGHT_COLOR_RESOLUTION);
    app_paint_method_register(BLE_REMOTE_NAME, SINGLE_STEP_TEMPER, &paint_cfg);

    //设置持续步进调节色温参数
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(20, LIGHT_COLOR_RESOLUTION);
    app_paint_method_register(BLE_REMOTE_NAME, CONTINUE_STEP_TEMPER, &paint_cfg);

    //设置色温无极调节参数
    paint_cfg.cycle_type    = PAINT_STEP_NO_CYCLE_ONE_WAY;
    paint_cfg.stay_time     = DEF_STEPLESS_STAY_TIME;
    paint_cfg.stepless_time = DEF_STEPLESS_TIME;
    paint_cfg.step_val      = TEMPER_STEPLESS_STEP_VAL(paint_cfg.stepless_time);
    app_paint_method_register(BLE_REMOTE_NAME, CONTINUE_STEPLESS_TEMPER, &paint_cfg);

    //设置色调步进无极调节参数
    paint_cfg.stay_time     = DEF_STEPLESS_STAY_TIME;
    paint_cfg.step_val      = DEF_HUE_STEPLESS_STEP_VAL;
    paint_cfg.stepless_time = DEF_STEPLESS_TIME;
    app_paint_method_register(BLE_REMOTE_NAME, CONTINUE_STEPLESS_HUE, &paint_cfg);
}
    #endif  //LIGHT_PRRODUCT_DIMMER
#endif  //ENABLE_LIGHT_BLE_REMOTE

#if defined(ENABLE_LIGHT_BLE_REMOTE) && (ENABLE_LIGHT_BLE_REMOTE)
    #if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
STATIC VOID_T __light_oem_cfg_pixels_ble_remote_paint_method(VOID_T)
{
    PIXELS_PAINT_METHOD_CFG_T paint_cfg = {0};

    app_smear_paint_method_init();
    app_pixel_paint_method_create(BLE_REMOTE_NAME);

    memset(&paint_cfg, 0, SIZEOF(paint_cfg));

    paint_cfg.dir = PAINT_STEP_DIR_SUB;
    paint_cfg.continue_change_time = DEF_CONTINUE_CHANGE_TIME;    //长按分段调光切换时间
    paint_cfg.is_bright_follow = 0;

    //设置步进调节亮度参数
    paint_cfg.cycle_type  = PAINT_STEP_NO_CYCLE_ONE_WAY;
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(20, LIGHT_COLOR_RESOLUTION);
    app_pixel_paint_method_register(BLE_REMOTE_NAME, SINGLE_STEP_BRIGHT, &paint_cfg);

    //设置持续步进调节亮度参数
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(20, LIGHT_COLOR_RESOLUTION);
    app_pixel_paint_method_register(BLE_REMOTE_NAME, CONTINUE_STEP_BRIGHT, &paint_cfg);

    //设置亮度无极调节参数
    paint_cfg.cycle_type    = PAINT_STEP_NO_CYCLE_ONE_WAY;
    paint_cfg.stay_time     = DEF_STEPLESS_STAY_TIME;
    paint_cfg.stepless_time = DEF_STEPLESS_TIME;
    paint_cfg.step_val      = BRIGHT_STEPLESS_STEP_VAL(paint_cfg.stepless_time);
    app_pixel_paint_method_register(BLE_REMOTE_NAME, CONTINUE_STEPLESS_BRIGHT, &paint_cfg);

    //设置步进调节色温参数
    paint_cfg.cycle_type  = PAINT_STEP_NO_CYCLE_ONE_WAY;
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(20, LIGHT_COLOR_RESOLUTION);
    app_pixel_paint_method_register(BLE_REMOTE_NAME, SINGLE_STEP_TEMPER, &paint_cfg);

    //设置持续步进调节色温参数
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(20, LIGHT_COLOR_RESOLUTION);
    app_pixel_paint_method_register(BLE_REMOTE_NAME, CONTINUE_STEP_TEMPER, &paint_cfg);

    //设置色温无极调节参数
    paint_cfg.cycle_type    = PAINT_STEP_NO_CYCLE_ONE_WAY;
    paint_cfg.stay_time     = DEF_STEPLESS_STAY_TIME;
    paint_cfg.stepless_time = DEF_STEPLESS_TIME;
    paint_cfg.step_val      = TEMPER_STEPLESS_STEP_VAL(paint_cfg.stepless_time);
    app_pixel_paint_method_register(BLE_REMOTE_NAME, CONTINUE_STEPLESS_TEMPER, &paint_cfg);

    //设置色调步进无极调节参数
    paint_cfg.stay_time     = DEF_STEPLESS_STAY_TIME;
    paint_cfg.step_val      = DEF_HUE_STEPLESS_STEP_VAL;
    paint_cfg.stepless_time = DEF_STEPLESS_TIME;
    app_pixel_paint_method_register(BLE_REMOTE_NAME, CONTINUE_STEPLESS_HUE, &paint_cfg);
}
    #endif  //LIGHT_PRRODUCT_DIMMER
#endif  //ENABLE_LIGHT_BLE_REMOTE

#if defined(ENABLE_LIGHT_SMEAR) && (ENABLE_LIGHT_SMEAR)
#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
STATIC VOID_T __light_oem_cfg_pixels_button_paint_method(VOID_T)
{
    PIXELS_PAINT_METHOD_CFG_T paint_cfg = {0};
    USHORT_T bright_speed = LIGHT_STEPLESS_BRIGHT_RATE;
    USHORT_T color_speed = LIGHT_STEPLESS_BRIGHT_RATE;
    UCHAR_T bright_step = LIGHT_BRIGHT_STEP;
    UCHAR_T is_bri_follow = 1;
    LIGHT_HSV_T rgb_to_w = {0};
    LIGHT_HSV_T rgb_to_c = {0};
    app_smear_paint_method_init();
    app_pixel_paint_method_create(LIGHT_BUTTON_NAME);

    tfm_oem_cfg_get_value(KEY_BRIGHT_FOLLOW, &is_bri_follow, SIZEOF(is_bri_follow));

    tfm_oem_cfg_get_value(KEY_BRIGHT_STEP,  &bright_step,  SIZEOF(bright_step));        //短按
    tfm_oem_cfg_get_value(KEY_BRIGHT_RATE,  &bright_speed, SIZEOF(bright_speed));       //长按
    tfm_oem_cfg_get_value(KEY_COLOR_RATE,   &color_speed, SIZEOF(color_speed));         //长按调H

    paint_cfg.cycle_type = PAINT_STEP_CYCLE_TWO_WAY;
    paint_cfg.dir = PAINT_STEP_DIR_SUB;
    paint_cfg.is_bright_follow = is_bri_follow ? 1 : 0;
    paint_cfg.continue_change_time = DEF_CONTINUE_CHANGE_TIME;

    /*********短按分段调节*********/
    //设置步进调节亮度参数
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(bright_step, LIGHT_COLOR_RESOLUTION);
    app_pixel_paint_method_register(LIGHT_BUTTON_NAME, SINGLE_STEP_BRIGHT, &paint_cfg);

    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(bright_step, LIGHT_COLOR_RESOLUTION);
    app_pixel_paint_method_register(LIGHT_BUTTON_NAME, SINGLE_STEP_TEMPER, &paint_cfg);

    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(bright_step, LIGHT_COLOR_RESOLUTION);
    app_pixel_paint_method_register(LIGHT_BUTTON_NAME, SINGLE_STEP_HUE, &paint_cfg);
    /*********长按分段调节*********/
    //设置持续步进调节亮度参数
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(bright_speed, LIGHT_COLOR_RESOLUTION);
    app_pixel_paint_method_register(LIGHT_BUTTON_NAME, CONTINUE_STEP_BRIGHT, &paint_cfg);

    //设置持续步进调节色温参数
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(bright_speed, LIGHT_COLOR_RESOLUTION);
    app_pixel_paint_method_register(LIGHT_BUTTON_NAME, CONTINUE_STEP_TEMPER, &paint_cfg);

    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(bright_speed, LIGHT_COLOR_RESOLUTION);
    app_pixel_paint_method_register(LIGHT_BUTTON_NAME, CONTINUE_STEP_HUE, &paint_cfg);
    /*********长按无极调节*********/
    //设置亮度无极调节参数
    paint_cfg.stay_time     = DEF_STEPLESS_STAY_TIME;
    paint_cfg.stepless_time = LIG_RATE_TO_TIME(bright_speed, STEPLESS_TIME_MIN);
    paint_cfg.step_val      = BRIGHT_STEPLESS_STEP_VAL(paint_cfg.stepless_time);
    app_pixel_paint_method_register(LIGHT_BUTTON_NAME, CONTINUE_STEPLESS_BRIGHT, &paint_cfg);

    //设置色温无极调节参数
    paint_cfg.stay_time     = DEF_STEPLESS_STAY_TIME;
    paint_cfg.stepless_time = LIG_RATE_TO_TIME(bright_speed, STEPLESS_TIME_MIN);//DEF_STEPLESS_TIME;
    paint_cfg.step_val      = TEMPER_STEPLESS_STEP_VAL(paint_cfg.stepless_time);
    app_pixel_paint_method_register(LIGHT_BUTTON_NAME, CONTINUE_STEPLESS_TEMPER, &paint_cfg);

    //设置色调步进无极调节参数
    paint_cfg.stay_time     = DEF_STEPLESS_STAY_TIME;
    paint_cfg.stepless_time = LIG_RATE_TO_TIME(color_speed, STEPLESS_TIME_MIN);//DEF_STEPLESS_TIME;
    paint_cfg.step_val      = DEF_HUE_STEPLESS_STEP_VAL;
    app_pixel_paint_method_register(LIGHT_BUTTON_NAME, CONTINUE_STEPLESS_HUE, &paint_cfg);

    tfm_oem_cfg_get_value(KEY_RGB_TO_W_HUE,  &rgb_to_w.hue, SIZEOF(rgb_to_w.hue));
    tfm_oem_cfg_get_value(KEY_RGB_TO_W_SAT,  &rgb_to_w.sat,  SIZEOF(rgb_to_w.sat));
    app_pixel_set_paint_method_rgb_mix_color(LIG_RGB_MIX_WARM, &rgb_to_w);

    tfm_oem_cfg_get_value(KEY_RGB_TO_C_HUE,  &rgb_to_c.hue, SIZEOF(rgb_to_c.hue));
    tfm_oem_cfg_get_value(KEY_RGB_TO_C_SAT,  &rgb_to_c.sat,  SIZEOF(rgb_to_c.sat));
    app_pixel_set_paint_method_rgb_mix_color(LIG_RGB_MIX_COLD, &rgb_to_c);

    return;
}
#endif

#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
STATIC VOID_T __light_oem_cfg_pixels_ir_paint_method(VOID_T)
{
    PIXELS_PAINT_METHOD_CFG_T paint_cfg = {0};
    UCHAR_T bright_step = LIGHT_BRIGHT_STEP;
    UCHAR_T is_bri_follow = 1;
    LIGHT_HSV_T rgb_to_w = {0};
    LIGHT_HSV_T rgb_to_c = {0};

    app_smear_paint_method_init();
    app_pixel_paint_method_create(LIGHT_IR_NAME);

    tfm_oem_cfg_get_value(KEY_BRIGHT_FOLLOW, &is_bri_follow, SIZEOF(is_bri_follow));
    tfm_oem_cfg_get_value(KEY_BRIGHT_STEP,  &bright_step,  SIZEOF(bright_step));

    paint_cfg.cycle_type = PAINT_STEP_CYCLE_TWO_WAY;
    paint_cfg.dir = PAINT_STEP_DIR_SUB;
    paint_cfg.is_bright_follow = is_bri_follow ? 1 : 0;

    //设置步进调节彩色参数
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(bright_step, LIGHT_COLOR_RESOLUTION);
    app_pixel_paint_method_register(LIGHT_IR_NAME, SINGLE_STEP_HUE, &paint_cfg);

    //设置步进调节亮度参数
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(bright_step, LIGHT_COLOR_RESOLUTION);
    app_pixel_paint_method_register(LIGHT_IR_NAME, SINGLE_STEP_BRIGHT, &paint_cfg);

    //设置步进调节色温参数
    paint_cfg.stay_time = DEF_STEP_STAY_TIME;
    paint_cfg.step_val  = LIG_PERCENT_TO_INT(bright_step, LIGHT_COLOR_RESOLUTION);
    app_pixel_paint_method_register(LIGHT_IR_NAME, SINGLE_STEP_TEMPER, &paint_cfg);

    tfm_oem_cfg_get_value(KEY_RGB_TO_W_HUE,  &rgb_to_w.hue, SIZEOF(rgb_to_w.hue));
    tfm_oem_cfg_get_value(KEY_RGB_TO_W_SAT,  &rgb_to_w.sat,  SIZEOF(rgb_to_w.sat));
    app_pixel_set_paint_method_rgb_mix_color(LIG_RGB_MIX_WARM, &rgb_to_w);

    tfm_oem_cfg_get_value(KEY_RGB_TO_C_HUE,  &rgb_to_c.hue, SIZEOF(rgb_to_c.hue));
    tfm_oem_cfg_get_value(KEY_RGB_TO_C_SAT,  &rgb_to_c.sat,  SIZEOF(rgb_to_c.sat));
    app_pixel_set_paint_method_rgb_mix_color(LIG_RGB_MIX_COLD, &rgb_to_c);

    return;
}
#endif
#endif

#if defined (LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
#if (defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)) || \
    (defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR))
STATIC VOID_T __light_oem_cfg_dimmer_scene_method(VOID_T)
{
    SCENE_METHOD_CTRL_T cfg = {0};
    UCHAR_T key_type = 0;

    cfg.scene_ratio = 5;
    cfg.val_pct = LIGHT_BRIGHT_STEP;

    tfm_oem_cfg_get_value(KEY_IR_SCENE_SPCT, &cfg.scene_ratio, sizeof(cfg.scene_ratio));
    tfm_oem_cfg_get_value(KEY_IR_STEP, &cfg.val_pct, SIZEOF(cfg.val_pct));
    tfm_oem_cfg_get_value(KEY_IR_KEY_TYPE, &key_type, sizeof(key_type));

    cfg.scene_type = (0 == key_type) ? 0 : 1;

    TAL_PR_DEBUG("scene speed step pct:%d, val_pct:%d", cfg.scene_ratio, cfg.val_pct);
    app_dimmer_scene_method_set_param(&cfg);

    return;
}
#endif  //(ENABLE_LIGHT_BUTTON) || (ENABLE_LIGHT_IR)
#endif  //ENABLE_DIMMER_SCENE
#endif  //LIGHT_PRRODUCT_DIMMER

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
#if defined(ENABLE_LIGHT_PIXELS_SCENE) && (ENABLE_LIGHT_PIXELS_SCENE) 
STATIC VOID_T __light_oem_cfg_pixels_scene_method(VOID_T)
{
    PIXEL_SCENE_METHOD_CTRL_T cfg = {0};
    UCHAR_T speed_step = LIGHT_BRIGHT_STEP;  

    tfm_oem_cfg_get_value(KEY_BRIGHT_STEP,  &speed_step,  SIZEOF(speed_step));
    cfg.val_step = speed_step;

    app_pixels_scene_method_set_param(&cfg);
    return;
}
#endif  //ENABLE_LIGHT_PIXELS_SCENE
#endif  //LIGHT_PRRODUCT_PIXELS

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
#if (defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)) || \
    (defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR))
STATIC VOID_T __light_oem_cfg_dimmer_local_music_method(VOID_T)
{
    UCHAR_T sensitive_step = 5;

    app_dimmer_local_music_method_param(sensitive_step);
}
#endif  //(ENABLE_LIGHT_BUTTON) || (ENABLE_LIGHT_IR)
#endif  //ENABLE_DIMMER_LOCAL_MUSIC
#endif  //LIGHT_PRRODUCT_DIMMER

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
#if defined(ENABLE_LIGHT_PIXELS_LOCAL_MUSIC) && (ENABLE_LIGHT_PIXELS_LOCAL_MUSIC)
#if (defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)) || \
    (defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR))
STATIC VOID_T __light_oem_cfg_pixels_local_music_method(VOID_T)
{
    UCHAR_T sensitive_step = 20;

    tfm_oem_cfg_get_value(KEY_BRIGHT_STEP, &sensitive_step, SIZEOF(sensitive_step));
    app_pixels_local_music_method_param(sensitive_step);
}
#endif  //(ENABLE_LIGHT_BUTTON) || (ENABLE_LIGHT_IR)
#endif  //ENABLE_LIGHT_PIXELS_LOCAL_MUSIC
#endif  //LIGHT_PRRODUCT_PIXELS

#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON) 
STATIC UINT_T __get_oem_button_long_time(LIG_BUTTON_FUN_E long_fun)
{
    STATIC BOOL_T s_is_get_oem_par = FALSE;
    STATIC UINT_T s_pair_long_time = 0;
    STATIC USHORT_T s_dimming_time = 0;

    if(FALSE == s_is_get_oem_par) {
        tfm_oem_cfg_get_value(KEY_DIMMING_TIME, &s_dimming_time,   SIZEOF(USHORT_T));
        tfm_oem_cfg_get_value(KEY_PAIR_L_TIME,  &s_pair_long_time, SIZEOF(UINT_T));
        s_is_get_oem_par = TRUE;
    }

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
    //配网或开关长按生效时间
    if(s_pair_long_time) {
        if( BUTTON_SWITCH_ON_OFF == long_fun || BUTTON_SWITCH_ON == long_fun ||\
            BUTTON_SWITCH_OFF == long_fun ||  BUTTON_LOCAL_RESET == long_fun ) {
            return s_pair_long_time * 1000;
        }
    }
#else
    //配网或开关长按生效时间
    if(s_pair_long_time) {
        return s_pair_long_time * 1000;
    }
#endif
    //调光长按生效时间
    return (UINT_T)s_dimming_time;
}

//按键功能 OEM 参数配置 
STATIC VOID_T __light_oem_cfg_button(VOID_T)
{
    UINT_T button_num = 0, reset_mode = 0, long_time = 0;
    BUTTON_FUN_CFG_T button_fun = {0};

    BOOL_T is_enable = FALSE;
    tfm_oem_cfg_get_value(KEY_BTN_FUNC, &is_enable, sizeof(is_enable));

    if (FALSE == is_enable) {
        TAL_PR_NOTICE("No button func");
        return;
    }

    button_num = LIGHT_BUTTON_NUM_MAX;
    tfm_oem_cfg_get_value(KEY_BTN_NUMBER, &button_num, SIZEOF(UINT_T));

    //button 1
    tfm_oem_cfg_get_value(KEY_K1_S_FUNC, &button_fun.short_press,  SIZEOF(UCHAR_T));
    tfm_oem_cfg_get_value(KEY_K1_D_FUNC, &button_fun.double_click, SIZEOF(UCHAR_T));
    tfm_oem_cfg_get_value(KEY_K1_L_FUNC, &button_fun.long_press,   SIZEOF(UCHAR_T));

    __light_oem_button_func_remap(&button_fun);
    
    tfm_oem_cfg_get_value(KEY_RST_MODE,  &reset_mode, SIZEOF(UINT_T));
    if (OEM_POWER_RST_MODE != reset_mode) {
        button_fun.long_press = BUTTON_LOCAL_RESET;
    }

    long_time= __get_oem_button_long_time(button_fun.long_press);
    app_light_set_button_long_start_time(0, long_time);
    app_light_button_fun_cfg(0, &button_fun);   
 
    //button 2
    if(button_num > 1) {
        tfm_oem_cfg_get_value(KEY_K2_S_FUNC, &button_fun.short_press,  SIZEOF(UCHAR_T));
        tfm_oem_cfg_get_value(KEY_K2_D_FUNC, &button_fun.double_click, SIZEOF(UCHAR_T));
        tfm_oem_cfg_get_value(KEY_K2_L_FUNC, &button_fun.long_press,   SIZEOF(UCHAR_T));

        __light_oem_button_func_remap(&button_fun);

        long_time= __get_oem_button_long_time(button_fun.long_press);
        app_light_set_button_long_start_time(1, long_time);
        app_light_button_fun_cfg(1, &button_fun); 
    }

    //button 3
    if(button_num > 2) {
        tfm_oem_cfg_get_value(KEY_K3_S_FUNC, &button_fun.short_press,  SIZEOF(UCHAR_T));
        tfm_oem_cfg_get_value(KEY_K3_D_FUNC, &button_fun.double_click, SIZEOF(UCHAR_T));
        tfm_oem_cfg_get_value(KEY_K3_L_FUNC, &button_fun.long_press,   SIZEOF(UCHAR_T));

        __light_oem_button_func_remap(&button_fun);
        
        long_time= __get_oem_button_long_time(button_fun.long_press);
        app_light_set_button_long_start_time(2, long_time);
        app_light_button_fun_cfg(2, &button_fun); 
    }

    //button 4
    if(button_num > 3) {
        tfm_oem_cfg_get_value(KEY_K4_S_FUNC, &button_fun.short_press,  SIZEOF(UCHAR_T));
        tfm_oem_cfg_get_value(KEY_K4_D_FUNC, &button_fun.double_click, SIZEOF(UCHAR_T));
        tfm_oem_cfg_get_value(KEY_K4_L_FUNC, &button_fun.long_press,   SIZEOF(UCHAR_T));

        __light_oem_button_func_remap(&button_fun);

        long_time= __get_oem_button_long_time(button_fun.long_press);
        app_light_set_button_long_start_time(3, long_time);
        app_light_button_fun_cfg(3, &button_fun); 
    }

    return;
}
#endif

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
STATIC VOID_T __light_oem_cfg_dimmer_ir(VOID_T)
{
    OPERATE_RET op_ret = OPRT_OK;
    IR_DEV_CFG_T ir_cfg = {0};
    IR_USER_CFG_U ir_user_cfg = {0};      //用户IOT前台配置数据
    USHORT_T row_nums, colum_nums = 0;
    UCHAR_T row_cnt = 0;
    LIGHT_IR_CMD_FUNC_T *p_table = NULL;

    ir_cfg.ir_mode = IR_MODE_RECV_ONLY;
    ir_cfg.recv_queue_num = 3;
    ir_cfg.recv_buf_size = 512;
    ir_cfg.recv_timeout = 250;
    ir_cfg.prot_opt = IR_PROT_NEC;
    ir_cfg.prot_cfg.nec_cfg.is_nec_msb = LIGHT_IR_ENDIAN;
    ir_cfg.prot_cfg.nec_cfg.lead_err = LIGHT_IR_LEADER_CODE_ERR;
    ir_cfg.prot_cfg.nec_cfg.logics_err = LIGHT_IR_START_CODE_ERR;
    ir_cfg.prot_cfg.nec_cfg.logic0_err = LIGHT_IR_LOGIC_CODE0_ERR;
    ir_cfg.prot_cfg.nec_cfg.logic1_err = LIGHT_IR_LOGIC_CODE1_ERR;
    ir_cfg.prot_cfg.nec_cfg.repeat_err = LIGHT_IR_LEADER_CODE_ERR;
    tfm_oem_cfg_get_value(KEY_IR_BIT_SEQ, &ir_cfg.prot_cfg.nec_cfg.is_nec_msb, SIZEOF(ir_cfg.prot_cfg.nec_cfg.is_nec_msb));
    tfm_oem_cfg_get_value(KEY_IR_LEAD_ERR, &ir_cfg.prot_cfg.nec_cfg.lead_err, SIZEOF(ir_cfg.prot_cfg.nec_cfg.lead_err));
    tfm_oem_cfg_get_value(KEY_IR_START_ERR, &ir_cfg.prot_cfg.nec_cfg.logics_err, SIZEOF(ir_cfg.prot_cfg.nec_cfg.logics_err));
    tfm_oem_cfg_get_value(KEY_IR_0_ERR, &ir_cfg.prot_cfg.nec_cfg.logic0_err, SIZEOF(ir_cfg.prot_cfg.nec_cfg.logic0_err));
    tfm_oem_cfg_get_value(KEY_IR_1_ERR, &ir_cfg.prot_cfg.nec_cfg.logic1_err, SIZEOF(ir_cfg.prot_cfg.nec_cfg.logic1_err));
    tfm_oem_cfg_get_value(KEY_IR_LEAD_ERR, &ir_cfg.prot_cfg.nec_cfg.repeat_err, SIZEOF(ir_cfg.prot_cfg.nec_cfg.repeat_err));

    UINT16_T custom_code = 0xef;
    tfm_oem_cfg_get_value(KEY_IR_CUSTOM_CODE, &custom_code, SIZEOF(custom_code));

    app_light_ir_dev_cfg(&ir_cfg, custom_code);
    TAL_PR_DEBUG("custom_code=%d", custom_code);

    ir_user_cfg.key_num = 0;
    ir_user_cfg.scene_ratio = 5;
    ir_user_cfg.step_val = 10;
    ir_user_cfg.night_time = 10;
    ir_user_cfg.bright_mem = 0;
    ir_user_cfg.key_type = 0;
    tfm_oem_cfg_get_value(KEY_IR_KEY_NUMBER, &ir_user_cfg.key_num, sizeof(ir_user_cfg.key_num));
    tfm_oem_cfg_get_value(KEY_IR_SCENE_SPCT, &ir_user_cfg.scene_ratio, sizeof(ir_user_cfg.scene_ratio));
    tfm_oem_cfg_get_value(KEY_IR_STEP, &ir_user_cfg.step_val, sizeof(ir_user_cfg.step_val));
    tfm_oem_cfg_get_value(KEY_IR_NIGHTT, &ir_user_cfg.night_time, sizeof(ir_user_cfg.night_time));
    tfm_oem_cfg_get_value(KEY_IR_BRIGHT_MEM, &ir_user_cfg.bright_mem, sizeof(ir_user_cfg.bright_mem));
    tfm_oem_cfg_get_value(KEY_IR_KEY_TYPE, &ir_user_cfg.key_type, sizeof(ir_user_cfg.key_type));

    app_light_ir_user_cfg_register(ir_user_cfg);

    if(0 == ir_user_cfg.key_type) {
        row_nums = CNTSOF(ir_std_cmd_cb);

        p_table = tal_malloc(SIZEOF(LIGHT_IR_CMD_FUNC_T) * row_nums);
        if(NULL == p_table) {
            return;
        }
        memset(p_table, 0, SIZEOF(LIGHT_IR_CMD_FUNC_T) * row_nums);

        for(UCHAR_T i=0; i < row_nums; i++) {
            p_table[i].cmd = ir_std_cmd_cb[i].cmd;
            p_table[i].func = ir_std_cmd_cb[i].func;
        }

        app_light_ir_cmd_func_register(p_table, row_nums);

    } else {
        row_nums = 0, colum_nums = 0;
        tfm_oem_cfg_parse_combine_info_get(KEY_IR_FUNC_SET, &row_nums, &colum_nums);

        if (row_nums == 0 || colum_nums == 0) {
            return ;
        }

        p_table = tal_malloc(SIZEOF(LIGHT_IR_CMD_FUNC_T) * row_nums);
        if (NULL == p_table) {
            return ;
        }
        memset(p_table, 0, SIZEOF(LIGHT_IR_CMD_FUNC_T) * row_nums);

        for (UINT_T i = 1; i <= row_nums; i++) {
            tfm_oem_cfg_parse_combine_colum_value_get(KEY_IR_FUNC_SET, i, 1, OEM_CFG_TP_VALUE, &p_table[i-1].func, SIZEOF(p_table[i-1].func));
            tfm_oem_cfg_parse_combine_colum_value_get(KEY_IR_FUNC_SET, i, 2, OEM_CFG_TP_HEX, &p_table[i-1].cmd, SIZEOF(p_table[i-1].cmd));
            TAL_PR_DEBUG(">[ir]:find cmd %x func %d",p_table[i-1].cmd, p_table[i-1].func);
        }

        app_light_ir_cmd_func_register(p_table, row_nums);

        USHORT_T time_min = 0;
        time_min = 15;
        tfm_oem_cfg_get_value(KEY_COUNT_DOWN_1, &time_min, SIZEOF(time_min));
        app_light_ir_set_count_down_time(0, time_min);

        time_min = 60;
        tfm_oem_cfg_get_value(KEY_COUNT_DOWN_2, &time_min, SIZEOF(time_min));
        app_light_ir_set_count_down_time(1, time_min);

        time_min = 120;
        tfm_oem_cfg_get_value(KEY_COUNT_DOWN_3, &time_min, SIZEOF(time_min));
        app_light_ir_set_count_down_time(2, time_min);

        time_min = 240;
        tfm_oem_cfg_get_value(KEY_COUNT_DOWN_4, &time_min, SIZEOF(time_min));
        app_light_ir_set_count_down_time(3, time_min);

    }
}
#endif  //ENABLE_LIGHT_IR
#endif  //LIGHT_PRRODUCT_DIMMER

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
STATIC VOID_T __light_oem_cfg_pixels_ir(VOID_T)
{
    IR_DEV_CFG_T ir_cfg = {0};

    ir_cfg.ir_mode = IR_MODE_RECV_ONLY;
    ir_cfg.recv_queue_num = 3;
    ir_cfg.recv_buf_size = 512;
    ir_cfg.recv_timeout = 250;
    ir_cfg.prot_opt = IR_PROT_NEC;
    ir_cfg.prot_cfg.nec_cfg.is_nec_msb = LIGHT_IR_ENDIAN;
    ir_cfg.prot_cfg.nec_cfg.lead_err = LIGHT_IR_LEADER_CODE_ERR;
    ir_cfg.prot_cfg.nec_cfg.logics_err = LIGHT_IR_START_CODE_ERR;
    ir_cfg.prot_cfg.nec_cfg.logic0_err = LIGHT_IR_LOGIC_CODE0_ERR;
    ir_cfg.prot_cfg.nec_cfg.logic1_err = LIGHT_IR_LOGIC_CODE1_ERR;
    ir_cfg.prot_cfg.nec_cfg.repeat_err = 25;
    tfm_oem_cfg_get_value(KEY_IR_BIT_SEQ, &ir_cfg.prot_cfg.nec_cfg.is_nec_msb, SIZEOF(ir_cfg.prot_cfg.nec_cfg.is_nec_msb));
    tfm_oem_cfg_get_value(KEY_IR_LEAD_ERR, &ir_cfg.prot_cfg.nec_cfg.lead_err, SIZEOF(ir_cfg.prot_cfg.nec_cfg.lead_err));
    tfm_oem_cfg_get_value(KEY_IR_START_ERR, &ir_cfg.prot_cfg.nec_cfg.logics_err, SIZEOF(ir_cfg.prot_cfg.nec_cfg.logics_err));
    tfm_oem_cfg_get_value(KEY_IR_0_ERR, &ir_cfg.prot_cfg.nec_cfg.logic0_err, SIZEOF(ir_cfg.prot_cfg.nec_cfg.logic0_err));
    tfm_oem_cfg_get_value(KEY_IR_1_ERR, &ir_cfg.prot_cfg.nec_cfg.logic1_err, SIZEOF(ir_cfg.prot_cfg.nec_cfg.logic1_err));
    // tfm_oem_cfg_get_value(KEY_IR_LEAD_ERR, &ir_cfg.prot_cfg.nec_cfg.repeat_err, SIZEOF(ir_cfg.prot_cfg.nec_cfg.repeat_err));

    UINT16_T custom_code = 0;
    tfm_oem_cfg_get_value(KEY_IR_CUSTOM_CODE, &custom_code, SIZEOF(custom_code));
    app_light_ir_dev_cfg(&ir_cfg, custom_code);


    USHORT_T row_nums, colum_nums = 0;
    tfm_oem_cfg_parse_combine_info_get(KEY_IR_FUNC_SET, &row_nums, &colum_nums);

    if (row_nums == 0 || colum_nums == 0) {
        return ;
    }

    LIGHT_IR_CMD_FUNC_T *p_table = tal_malloc(SIZEOF(LIGHT_IR_CMD_FUNC_T) * row_nums);

    for (UINT_T i = 1; i <= row_nums; i++) {
        tfm_oem_cfg_parse_combine_colum_value_get(KEY_IR_FUNC_SET, i, 1, OEM_CFG_TP_VALUE, &p_table[i-1].func, SIZEOF(p_table[i-1].func));
        tfm_oem_cfg_parse_combine_colum_value_get(KEY_IR_FUNC_SET, i, 2, OEM_CFG_TP_HEX, &p_table[i-1].cmd, SIZEOF(p_table[i-1].cmd));
        TAL_PR_DEBUG(">[ir]:find cmd %x func %d",p_table[i-1].cmd, p_table[i-1].func);
    }


    app_light_ir_cmd_func_register(p_table, row_nums);

    USHORT_T time_min = 0;
    if (OPRT_OK == tfm_oem_cfg_get_value(KEY_COUNT_DOWN_1, &time_min, SIZEOF(time_min))) {
      app_light_ir_set_count_down_time(0, time_min);
    }
    if (OPRT_OK == tfm_oem_cfg_get_value(KEY_COUNT_DOWN_2, &time_min, SIZEOF(time_min))) {
      app_light_ir_set_count_down_time(1, time_min);
    }
    if (OPRT_OK == tfm_oem_cfg_get_value(KEY_COUNT_DOWN_3, &time_min, SIZEOF(time_min))) {
      app_light_ir_set_count_down_time(2, time_min);
    }
    if (OPRT_OK == tfm_oem_cfg_get_value(KEY_COUNT_DOWN_4, &time_min, SIZEOF(time_min))) {
      app_light_ir_set_count_down_time(3, time_min);
    }
}
#endif
#endif

#if defined(ENABLE_LIGHT_NET_INDICATE) && (ENABLE_LIGHT_NET_INDICATE)
STATIC VOID_T __light_oem_cfg_indicate(VOID_T) 
{
    LIGHT_DEV_TP_E dev_tp = LIGHT_DEV_TP_RGBCW;
    USHORT_T bright = LIGHT_NET_INDICATE_BRIGHT;
    USHORT_T temper = LIGHT_NET_INDICATE_TEMPER;
    UCHAR_T indicate_color = LIGHT_NET_INDICATE_COLOR, indicate_mode = LIGHT_NET_INDICATE_MODE;
    USHORT_T min_bright = LIGHT_WHITE_BRIGHT_MAX;
    UCHAR_T white_min_pct = LIGHT_WHITE_BRIGHT_MIN;
    UCHAR_T color_min_pct = LIGHT_COLOR_BRIGHT_MIN;

    tfm_oem_cfg_get_value(KEY_CMOD,       &dev_tp,             SIZEOF(dev_tp));
    tfm_oem_cfg_get_value(KEY_RST_COLOR,  &indicate_color,     SIZEOF(indicate_color));
    tfm_oem_cfg_get_value(KEY_RST_BRIGHT, &bright,             SIZEOF(bright));
    tfm_oem_cfg_get_value(KEY_RST_TEMP,   &temper,             SIZEOF(temper));
    tfm_oem_cfg_get_value(KEY_REMD_MODE,  &indicate_mode,      SIZEOF(indicate_mode));
    tfm_oem_cfg_get_value(KEY_BRIGHT_MIN, &white_min_pct,      SIZEOF(white_min_pct));
    tfm_oem_cfg_get_value(KEY_COLOR_MIN,  &color_min_pct,      SIZEOF(color_min_pct));

    //用配网超时时长初始化
    UINT_T indicate_pair_time = ty_app_lig_oem_get_wf_cfg_time();
    tfm_oem_cfg_get_value(KEY_PAIR_TIME,  &indicate_pair_time, SIZEOF(indicate_pair_time));

    // 颜色切换&呼吸提醒
    if(NET_INDICATE_BLINK_BREATH_CHANGE_MODE == indicate_mode) {
        bright = LIGHT_WHITE_BRIGHT_MAX;
        temper = LIGHT_WHITE_TEMPER_MAX;
        if (LIGHT_DEV_TP_RGB == dev_tp) {
            indicate_color = LIGHT_COLOR_R;
        } else {
            indicate_color = LIGHT_COLOR_C;
        }
    }

    if((LIGHT_COLOR_C == indicate_color) || (LIGHT_COLOR_CW == indicate_color)) {
        min_bright = LIGHT_COLOR_RESOLUTION / 100 * white_min_pct;
    } else {
        min_bright = LIGHT_COLOR_RESOLUTION / 100 * color_min_pct;
    }

    app_light_net_indicate_cfg(indicate_mode, indicate_pair_time, bright, temper, indicate_color, min_bright);

#if defined(ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
    app_light_identify_cfg(bright, temper, indicate_color);
#endif
    return;
}
#endif

#if defined(ENABLE_LIGHT_PIXELS_LOCAL_MUSIC) && (ENABLE_LIGHT_PIXELS_LOCAL_MUSIC)
STATIC VOID_T __light_oem_cfg_local_music(VOID_T)
{
    USHORT_T mic_vth_max = LIGHT_MIC_VOLTAGE_RANGE * LIGHT_MIC_VTH_MAX / 100;
    USHORT_T mic_vth_min = LIGHT_MIC_VOLTAGE_RANGE * LIGHT_MIC_VTH_MIN / 100;
    USHORT_T mic_vlimit  = LIGHT_MIC_VOLTAGE_RANGE;
    USHORT_T mic_prod_voltage = LIGHT_MIC_VOLTAGE_RANGE * LIGHT_MIC_VPROD / 100;

    TY_PIXELS_LOCAL_MUSIC_CFG_T cfg = {
        .mic_vth_max_percent = LIGHT_MIC_VTH_MAX,
        .mic_vth_min_percent = LIGHT_MIC_VTH_MIN,
        .mic_prod_voltage_percent = LIGHT_MIC_VPROD
    };

    tfm_oem_cfg_get_value(KEY_SENSI_MAX, &mic_vth_max, SIZEOF(mic_vth_max));
    tfm_oem_cfg_get_value(KEY_SENSI_MIN, &mic_vth_min, SIZEOF(mic_vth_min));
    tfm_oem_cfg_get_value(KEY_ADC_LIMIT, &mic_vlimit, SIZEOF(mic_vlimit));
    tfm_oem_cfg_get_value(KEY_MIC_VAL, &mic_prod_voltage, SIZEOF(mic_prod_voltage));

    cfg.mic_vth_max_percent = mic_vth_max * 100 / mic_vlimit;
    cfg.mic_vth_min_percent = mic_vth_min * 100 / mic_vlimit;
    cfg.mic_prod_voltage_percent = mic_prod_voltage * 100 / mic_vlimit;

    app_set_local_music_param(&cfg);
}
#endif

#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
STATIC VOID_T __light_oem_cfg_local_music(VOID_T)
{
    USHORT_T mic_vth_max = LIGHT_MIC_VOLTAGE_RANGE * LIGHT_MIC_VTH_MAX / 100;
    USHORT_T mic_vth_min = LIGHT_MIC_VOLTAGE_RANGE * LIGHT_MIC_VTH_MIN / 100;
    USHORT_T mic_vlimit  = LIGHT_MIC_VOLTAGE_RANGE;
    USHORT_T mic_prod_voltage = LIGHT_MIC_VOLTAGE_RANGE * LIGHT_MIC_VPROD / 100;

    LOCAL_MUSIC_MIC_PARAM_T cfg = {
        .mic_vth_max_percent = LIGHT_MIC_VTH_MAX,
        .mic_vth_min_percent = LIGHT_MIC_VTH_MIN,
        .mic_prod_voltage_percent = LIGHT_MIC_VPROD
    };

    tfm_oem_cfg_get_value(KEY_SENSI_MAX, &mic_vth_max, SIZEOF(mic_vth_max));
    tfm_oem_cfg_get_value(KEY_SENSI_MIN, &mic_vth_min, SIZEOF(mic_vth_min));
    tfm_oem_cfg_get_value(KEY_ADC_LIMIT, &mic_vlimit, SIZEOF(mic_vlimit));
    tfm_oem_cfg_get_value(KEY_MIC_VAL, &mic_prod_voltage, SIZEOF(mic_prod_voltage));

    cfg.mic_vth_max_percent = mic_vth_max * 100 / mic_vlimit;
    cfg.mic_vth_min_percent = mic_vth_min * 100 / mic_vlimit;
    cfg.mic_prod_voltage_percent = mic_prod_voltage * 100 / mic_vlimit;

    app_dimmer_set_local_music_mic_param(&cfg);
}
#endif


#if defined(ENABLE_LIGHT_CLIP) && (ENABLE_LIGHT_CLIP)
STATIC VOID_T __light_oem_cfg_clip(VOID_T)
{
    UINT_T total_num = PIXEL_TOTAL_NUM;
    UINT_T total_length = LIGHT_TOTAL_PIXEL_LENGTH;

    tfm_oem_cfg_get_value(KEY_LED_NUM, &total_num, SIZEOF(total_num));
    tfm_oem_cfg_get_value(KEY_TOTAL_LEN, &total_length, SIZEOF(total_length));
    
    app_set_clip_param(total_num, total_length);
}
#endif

//button
#if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON) 
STATIC VOID_T __light_oem_cfg_button_param(VOID_T)
{
    UINT_T button_num = LIGHT_BUTTON_NUM_MAX;
    BOOL_T is_enable = FALSE;
    tfm_oem_cfg_get_value(KEY_BTN_FUNC, &is_enable, sizeof(is_enable));

    if (FALSE == is_enable) {
        app_set_button_num(0);
        TAL_PR_NOTICE("No button func");
        return;
    }

    tfm_oem_cfg_get_value(KEY_BTN_NUMBER, &button_num, sizeof(button_num));
    
    app_set_button_num(button_num);
}
#endif


#if defined(ENABLE_LIGHT_PRODUCT_TEST) && (ENABLE_LIGHT_PRODUCT_TEST) 
STATIC VOID_T __light_oem_cfg_product_test_param(VOID_T)
{
#if defined(ENABLE_LIGHT_AGING_TEST) && (ENABLE_LIGHT_AGING_TEST) 
    USHORT_T is_aging_test_en = 1;
    AGING_TEST_CFG_T aging_cfg = {0};

    memset((UCHAR_T *)&aging_cfg, 0x00, SIZEOF(aging_cfg));

    tfm_oem_cfg_get_value(KEY_AGAIN, &is_aging_test_en, SIZEOF(is_aging_test_en));

    if(0 == is_aging_test_en) {
        app_light_prod_disable_aging_test();
    }else {
        aging_cfg.rgb_time = LIGHT_COLORFUL_AGING_TIME;
        tfm_oem_cfg_get_value(KEY_RGB_TIME, &aging_cfg.rgb_time, SIZEOF(aging_cfg.rgb_time));
        aging_cfg.cold_time = LIGHT_WHITE_AGING_TIME;
        tfm_oem_cfg_get_value(KEY_CAGT, &aging_cfg.cold_time, SIZEOF(aging_cfg.cold_time));
        aging_cfg.warm_time = LIGHT_WARM_AGING_TIME;
        tfm_oem_cfg_get_value(KEY_W_TIME, &aging_cfg.warm_time, SIZEOF(aging_cfg.warm_time));

        app_light_prod_cfg_aging_test_param(&aging_cfg);
    }
#endif

#if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT) 
    OPERATE_RET rt = OPRT_OK;
    BOOL_T enable = FALSE;
    UCHAR_T night_pin = LIGHT_NIGHT_PIN;
    BOOL_T level = LIGHT_NIGHT_PIN_LEVEL;

    rt = tfm_oem_cfg_get_value(KEY_NIGHT_LIGHT, &enable, SIZEOF(enable));
    if(OPRT_OK == rt){
        tfm_oem_cfg_get_value(KEY_NIGHT_PIN, &night_pin, SIZEOF(night_pin));
        tfm_oem_cfg_get_value(KEY_NIGHT_LV, &level, SIZEOF(level));
    }

    app_light_prod_cfg_night_test_param(enable, night_pin, level);
#endif


#if defined(ENABLE_LIGHT_REPEAT_CLASSIC_TEST) && (ENABLE_LIGHT_REPEAT_CLASSIC_TEST) 
    USHORT_T is_repeat_en = FALSE;
    tfm_oem_cfg_get_value(KEY_PROD_AGAIN, &is_repeat_en, SIZEOF(is_repeat_en));

    if(FALSE == is_repeat_en) {
        app_light_close_classic_test_repeat();
    }
#endif

    return;
}
#endif

#if defined(ENABLE_BT_SERVICE) && (ENABLE_BT_SERVICE) 
STATIC VOID_T __light_oem_cfg_ble_service_param(VOID_T)
{
#if defined(ENABLE_LIGHT_BLE) && (ENABLE_LIGHT_BLE)
    BOOL_T ble_status = ENABLE_LIGHT_BLE;
#else
    BOOL_T ble_status = FALSE;
#endif

    tfm_oem_cfg_get_value(KEY_BLE_ONOFF, &ble_status, SIZEOF(ble_status));

    app_light_set_ble_enable(ble_status);

    return;
}
#endif

#if defined(ENABLE_LIGHT_FFC_REMOTE) && (ENABLE_LIGHT_FFC_REMOTE) 
STATIC VOID_T __light_oem_cfg_ffc_remote_service_param(VOID_T)
{
    BOOL_T ffc_status = FALSE;

    tfm_oem_cfg_get_value(KEY_FFC_REMOTE_SWITCH, &ffc_status, SIZEOF(ffc_status));

    if(ffc_status)
    {//方案默认是开启，所以直接用的 0代表开启
        ffc_status = FALSE;
    }else{
        ffc_status = TRUE;
    }

    app_ffc_lig_enable_state_set(ffc_status);

    return;
}
#endif

#if defined(ENABLE_LIGHT_WHITE_COLOR_COEXIST) && (ENABLE_LIGHT_WHITE_COLOR_COEXIST)
STATIC VOID_T __light_oem_cfg_white_color_coexist_param(VOID_T)
{
    BOOL_T is_mutex = TRUE;
    tfm_oem_cfg_get_value(KEY_WHITE_COLOR_MUTEX, &is_mutex, SIZEOF(is_mutex));
    
    app_dimmer_paint_set_white_color_coexist_param(!is_mutex);
    app_dimmer_scene_set_white_color_coexist_param(!is_mutex);

    return;
}
#endif


#if defined(ENABLE_LIGHT_POR_DND) && (ENABLE_LIGHT_POR_DND) 
STATIC VOID_T __light_oem_cfg_por_dnd_param(VOID_T)
{
    UCHAR_T is_not_disturb = 0;
    BOOL_T state = FALSE;

    tfm_oem_cfg_get_value(KEY_NO_DISTURB, &is_not_disturb, SIZEOF(is_not_disturb));

    state = (0 == is_not_disturb)? FALSE:TRUE;
    app_light_set_default_por_dnd_state(state);

    return;
}
#endif

#if defined(ENABLE_LIGHT_BLE_REMOTE) && (ENABLE_LIGHT_BLE_REMOTE)
/**
 * @brief   获取 oem 配置中本蓝牙遥控器是否使能
 *
 * @param  none
 *
 * @return TRUE->蓝牙遥控器使能, FALSE->蓝牙遥控器未使能
 */
STATIC VOID_T __light_oem_cfg_ble_remote_enable(VOID_T)
{
    BOOL_T ble_remote = ENABLE_LIGHT_BLE_REMOTE;

    tfm_oem_cfg_get_value(KEY_BLE_REMOTE, &ble_remote, SIZEOF(ble_remote));
    app_light_set_ble_remote_enable(ble_remote);

    return;
}
#endif

/**
* @brief    照明 OEM 配置参数初始化
*
* @param    none
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET ty_app_lig_oem_config_init(VOID)
{
    OPERATE_RET rt = OPRT_OK;

    TUYA_CALL_ERR_RETURN(tfm_oem_cfg_parse_str_to_value_appoint((TFM_OEM_CFG_MAP_TABLE_S *)cLIG_STRING_TABLE, \
                                                                 CNTSOF(cLIG_STRING_TABLE)));

    TUYA_CALL_ERR_RETURN(tfm_oem_cfg_parse_key_type_appoint((TFM_OEM_CFG_KEY_TP_S *)cKEY_TP_TABLE, \
                                                             CNTSOF(cKEY_TP_TABLE)));

    return OPRT_OK; 
}

/**
* @brief    读取并解析照明 OEM 配置参数
*
* @param[in]  type   oem 参数存储位置  OEM_PARAM_AREA_UF: 从 UF 区读取并解析
*                                    OEM_PARAM_AREA_KV: 从 KV 区读取解析，并将 KV 中的数据拷贝至 UF
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET ty_app_lig_parse_oem_param(OEM_PARAM_MEMORY_AREA_E type)
{
    OPERATE_RET rt = OPRT_OK;

    if(OEM_PARAM_AREA_UF == type) {
        TUYA_CALL_ERR_RETURN(tfm_oem_cfg_handle(OEM_UF_READ, KEY_LIGHT_OEM_CFG));
    }else if(OEM_PARAM_AREA_KV == type) {
        TUYA_CALL_ERR_RETURN(tfm_oem_cfg_handle(OEM_KV_UF_READ, KEY_LIGHT_OEM_CFG));
    }else {
        return OPRT_NOT_SUPPORTED;
    }

    __light_oem_config_set_cache();

    return OPRT_OK;
}

STATIC OPERATE_RET __light_oem_cfg_method_register(VOID_T)
{
    #if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
        #if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT)
            #if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
            __light_oem_cfg_dimmer_button_paint_method();
            #endif  //ENABLE_LIGHT_BUTTON

            #if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
            __light_oem_cfg_dimmer_ir_paint_method();
            #endif  //ENABLE_LIGHT_IR

            #if((ENABLE_LIGHT_FFC_REMOTE == 1)||(ENABLE_LIGHT_BLE_REMOTE == 1))
            __light_oem_cfg_dimmer_ble_ffc_remote_paint_method();
            #endif  //ENABLE_LIGHT_BLE_REMOTE

        #endif  //ENABLE_DIMMER_PAINT

        #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
            #if (defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)) || \
                (defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR))
                __light_oem_cfg_dimmer_scene_method();
            #endif  //(ENABLE_LIGHT_BUTTON) || (ENABLE_LIGHT_IR)
        #endif  //ENABLE_DIMMER_SCENE

        #if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
            #if (defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)) || \
                (defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR))
                __light_oem_cfg_dimmer_local_music_method();
            #endif  //(ENABLE_LIGHT_BUTTON) || (ENABLE_LIGHT_IR)
        #endif  //ENABLE_DIMMER_LOCAL_MUSIC

        #if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
        __light_oem_cfg_dimmer_ir();
        #endif  //ENABLE_LIGHT_IR

    #endif  //LIGHT_PRRODUCT_DIMMER

    #if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
        #if defined(ENABLE_LIGHT_SMEAR) && (ENABLE_LIGHT_SMEAR)
            #if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
            __light_oem_cfg_pixels_button_paint_method();
            #endif  //ENABLE_LIGHT_BUTTON

            #if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
            __light_oem_cfg_pixels_ir_paint_method();
            #endif  //ENABLE_LIGHT_IR

            #if defined(ENABLE_LIGHT_BLE_REMOTE) && (ENABLE_LIGHT_BLE_REMOTE)
            __light_oem_cfg_pixels_ble_remote_paint_method();
            #endif  //ENABLE_LIGHT_BLE_REMOTE

        #endif  //ENABLE_LIGHT_SMEAR

        #if defined(ENABLE_LIGHT_PIXELS_SCENE) && (ENABLE_LIGHT_PIXELS_SCENE)
        #if (defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)) || \
        (defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR))
        __light_oem_cfg_pixels_scene_method();
        #endif  //(ENABLE_LIGHT_BUTTON) || (ENABLE_LIGHT_IR)
        #endif  //ENABLE_LIGHT_PIXELS_SCENE

        #if defined(ENABLE_LIGHT_PIXELS_LOCAL_MUSIC) && (ENABLE_LIGHT_PIXELS_LOCAL_MUSIC)
        #if (defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)) || \
        (defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR))
        __light_oem_cfg_pixels_local_music_method();
        #endif  //(ENABLE_LIGHT_BUTTON) || (ENABLE_LIGHT_IR)
        #endif  //ENABLE_LIGHT_PIXELS_LOCAL_MUSIC

        #if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
        __light_oem_cfg_pixels_ir();
        #endif  //ENABLE_LIGHT_IR

    #endif  //LIGHT_PRRODUCT_PIXELS

    #if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
    __light_oem_cfg_button();
    #endif  //ENABLE_LIGHT_BUTTON

    #if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
    __light_oem_cfg_button_param();
    #endif  //ENABLE_LIGHT_BUTTON

    #if defined(ENABLE_LIGHT_BLE_REMOTE) && (ENABLE_LIGHT_BLE_REMOTE)
    __light_oem_cfg_ble_remote_enable();
    #endif  //ENABLE_LIGHT_BLE_REMOTE

    return OPRT_OK;
}

/**
 * @brief  将OEM 参数配置到各个模块中
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_app_lig_oem_param_config(VOID_T)
{
    __light_oem_cfg_switch_gradual();

#if defined(ENABLE_BT_SERVICE) && (ENABLE_BT_SERVICE) 
    __light_oem_cfg_ble_service_param();
#endif

#if defined(ENABLE_LIGHT_WHITE_COLOR_COEXIST) && (ENABLE_LIGHT_WHITE_COLOR_COEXIST)
    __light_oem_cfg_white_color_coexist_param();
#endif

#if defined(ENABLE_LIGHT_POR_DND) && (ENABLE_LIGHT_POR_DND) 
    __light_oem_cfg_por_dnd_param();
#endif

#if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
    __light_oem_cfg_night();
#endif

#if defined(ENABLE_LIGHT_BUZZER) && (ENABLE_LIGHT_BUZZER)
    __light_oem_cfg_buzzer();
#endif

#if defined(ENABLE_LIGHT_CTRL_PIN) && (ENABLE_LIGHT_CTRL_PIN)
    __light_oem_cfg_control_pin();
#endif

#if defined(ENABLE_DEV_RESET_POWER_ON) && (ENABLE_DEV_RESET_POWER_ON) 
    __light_oem_cfg_power_on_reset();
#endif

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    __light_oem_cfg_memory();
#endif

    __light_oem_cfg_method_register();

#if defined(ENABLE_LIGHT_CLIP) && (ENABLE_LIGHT_CLIP)
    __light_oem_cfg_clip();
#endif

#if defined(ENABLE_LIGHT_NET_INDICATE) && (ENABLE_LIGHT_NET_INDICATE)
    __light_oem_cfg_indicate();
#endif

#if (defined(ENABLE_LIGHT_PIXELS_LOCAL_MUSIC) && (ENABLE_LIGHT_PIXELS_LOCAL_MUSIC)) || \
    (defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC))
    if (TRUE == ty_app_lig_oem_is_local_music_enable()) {
        __light_oem_cfg_local_music();
    }else {
#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
        app_dimmer_disable_local_music();
#endif
    }
#endif

#if defined(ENABLE_LIGHT_PRODUCT_TEST) && (ENABLE_LIGHT_PRODUCT_TEST)
    __light_oem_cfg_product_test_param();
#endif

#if defined(ENABLE_LIGHT_FFC_REMOTE) && (ENABLE_LIGHT_FFC_REMOTE) 
    __light_oem_cfg_ffc_remote_service_param();
#endif

    return OPRT_OK;
}

/**
* @brief    将 OEM 配置参数写入 UF 区
*
* @param[in] :   data     oem 配置参数数据
*                len      数据长度
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET ty_app_lig_oem_uf_write_config(IN CONST BYTE_T *data, IN CONST UINT_T len)
{
    return tfm_oem_cfg_handle_uf_write(KEY_LIGHT_OEM_CFG, (CHAR_T *)data, len);
}

/**
 * @brief   获取 oem 配置中的配网工作方式
 *
 * @param  none
 *
 * @return gateway wifi config method type
 */
GW_WF_CFG_MTHD_SEL ty_app_lig_oem_get_wf_cfg(VOID_T)
{
    return sg_oem_cfg_cache.wf_cfg; 
}

/**
 * @brief   获取 oem 配置中的配网时长
 *
 * @param  none
 *
 * @return the time(s) of the gateway wifi config method type
 */
UINT_T ty_app_lig_oem_get_wf_cfg_time(VOID_T)
{
    return sg_oem_cfg_cache.wf_cfg_time_s;
}

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
/**
 * @brief   获取 oem 配置中的灯珠数
 *
 * @param  none
 *
 * @return 灯珠数
 */
UINT_T ty_app_lig_oem_get_led_total_num(VOID_T)
{
    UINT_T total_num = PIXEL_TOTAL_NUM;

    tfm_oem_cfg_get_value(KEY_LED_NUM, &total_num, SIZEOF(total_num));

    return total_num;  
}
#endif

/**
 * @brief   获取 oem 配置中的T20使能状态
 *
 * @param  none
 *
 * @return T20是否使能
 */
BOOL_T ty_app_lig_oem_get_t20_status(VOID_T)
{
    BOOL_T status = FALSE;

    tfm_oem_cfg_get_value(KEY_T20, &status, SIZEOF(status));

    return status;  
}

/**
 * @brief   获取 oem 配置中的重置模式
 *
 * @param  none
 *
 * @return 重置模式
 */
OEM_RST_MODE_TP_E ty_app_lig_oem_get_reset_mode(VOID_T)
{
    OEM_RST_MODE_TP_E reset_mode = OEM_POWER_RST_MODE;
    
    tfm_oem_cfg_get_value(KEY_RST_MODE,  &reset_mode, SIZEOF(reset_mode));

    return reset_mode;
}

/**
 * @brief   获取 oem 配置中本地音乐是否使能
 *
 * @param  none
 *
 * @return TRUE->本地音乐使能, FALSE->本地音乐未使能
 */
BOOL_T ty_app_lig_oem_is_local_music_enable(VOID_T)
{
    BOOL_T enable = FALSE;
 
    tfm_oem_cfg_get_value(KEY_LOCAL_MUSIC,  &enable, SIZEOF(enable));

    return enable;
}

#if defined(ENABLE_LIGHT_NET_CHANNEL_PRIORITY) && (ENABLE_LIGHT_NET_CHANNEL_PRIORITY)
/**
 * @brief   获取 oem 配置中网络通道优先级
 *
 * @param  none
 *
 * @return 网络通道优先级
 */
LIGHT_NET_CHANNEL_PRIORITY_E ty_app_lig_oem_get_net_channel_priority(VOID_T)
{
    LIGHT_NET_CHANNEL_PRIORITY_E ch_priority = LIGHT_NET_CHANNEL_PRIORITY;
 
    tfm_oem_cfg_get_value(KEY_CH_PRIO,  &ch_priority, SIZEOF(ch_priority));

    return ch_priority;
}
#endif

/**
 * @brief  释放 oem 配置解析列表
 *
 * @param  none
 *
 * @return none
 */
VOID_T ty_app_lig_oem_release(VOID_T)
{
    tfm_oem_cfg_parse_free();
}

#endif