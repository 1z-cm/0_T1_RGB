/**
 * @file ty_app_lig_oem_key.h
 * @author www.tuya.com
 * @brief ty_app_lig_oem_key module is used to display light oem config key
 * @version 0.1
 * @date 2023-02-06
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#ifndef __TY_APP_LIG_OEM_KEY_H__
#define __TY_APP_LIG_OEM_KEY_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "tdu_light_types.h"


/***********************************************************
*********************** macro define ***********************
***********************************************************/
#define KEY_JSON_VER                "Jsonver"//json版本
#define KEY_CATEGORY                "category"//类型
#define KEY_MODULE                  "module"//模组型号
#define KEY_CMOD                    "cmod"//灯类型
#define KEY_DMOD                    "dmod"
#define KEY_CW_TYPE                 "cwtype"
#define KEY_ON_OFF_MODE             "onoffmode"//是否开关渐变
#define KEY_ON_OFF_TIME             "onofftime"//开关渐变时间
#define KEY_PMEMORY                 "pmemory"//断电记忆
#define KEY_PMEMORY_MODE            "memory_mode"//断电记忆模式
#define KEY_BLE_ONOFF               "bleonoff"//蓝牙功能开关
#define KEY_CH_PRIO                 "control_priority"//网络控制通道优先级

#define KEY_CTRL_PIN                "ctrl_pin"//控制管脚
#define KEY_CTRL_LV                 "ctrl_lv"//控制管脚电平

#define KEY_LOCAL_MUSIC             "ismusic"

#define KEY_MIC_PIN                 "micpin"//MIC 引脚
#define KEY_SENSI_MIN               "sensimin"//最小灵敏度
#define KEY_SENSI_MAX               "sensimax"//最大灵敏度
#define KEY_MIC_VAL                 "micproc"//产测mic 电压
#define KEY_ADC_LIMIT               "adclimit" //麦克风最大电压

#define KEY_DEF_COLOR               "defcolor"//默认颜色
#define KEY_DEF_BRIGHT              "defbright"//默认亮度
#define KEY_DEF_TEMP                "deftemp"//默认色温
#define KEY_CW_MAXP                 "cwmaxp" //冷暖混色最大功率
#define KEY_BRIGHT_MAX              "brightmax"//白光最大亮度
#define KEY_BRIGHT_MIN              "brightmin"//白光最小亮度
#define KEY_COLOR_MAX               "colormax"//彩光最大亮度
#define KEY_COLOR_MIN               "colormin"//彩光最小亮度
#define KEY_MAX_COLOR_TEMP          "maxcolortemp"//色温最大值
#define KEY_MIN_COLOR_TEMP          "mincolortemp"//色温最小值

#define KEY_WFCFG                   "wfcfg"//配网模式
#define KEY_WFSM                    "wfsm"//wifi start mode
#define KEY_REMD_MODE               "remdmode"//配网提醒模式
#define KEY_RST_MODE                "rstmode"//触发配网方式，手动重置
#define KEY_RST_NUM                 "rstnum"//重置次数
#define KEY_RST_ADD_NUM             "rstaddnum"//已配网重置追加次数
#define KEY_RST_COLOR               "rstcor"//配网颜色
#define KEY_RST_BRIGHT              "rstbr"//配网亮度
#define KEY_RST_TEMP                "rsttemp"//配网色温
#define KEY_PAIR_TIME               "pairt" //配网提醒时长
#define KEY_WF_CFG_TIME             "wfct" //配网超时时间
#define KEY_PWM_HZ                  "pwmhz"
#define KEY_R_PIN                   "r_pin"
#define KEY_R_LV                    "r_lv"
#define KEY_G_PIN                   "g_pin"
#define KEY_G_LV                    "g_lv"
#define KEY_B_PIN                   "b_pin"
#define KEY_B_LV                    "b_lv"
#define KEY_C_PIN                   "c_pin"
#define KEY_C_LV                    "c_lv"
#define KEY_W_PIN                   "w_pin"
#define KEY_W_LV                    "w_lv"
#define KEY_IIC_R                   "iicr"
#define KEY_IIC_G                   "iicg"
#define KEY_IIC_B                   "iicb"
#define KEY_IIC_C                   "iicc"
#define KEY_IIC_W                   "iicw"
#define KEY_IIC_SCL                 "iicscl"
#define KEY_IIC_SDA                 "iicsda"
#define KEY_WAMPERE                 "wampere"
#define KEY_CAMPERE                 "campere"
#define KEY_EH_WCUR                 "ehwcur"
#define KEY_EH_CCUR                 "ehccur"
#define KEY_EJ_WCUR                 "iiwccur"
#define KEY_EJ_CCUR                 "iicccur"
#define KEY_CJ_WCUR                 "cjwcur"
#define KEY_CJ_CCUR                 "cjccur"
#define KEY_2235_WCUR               "2235wcur"
#define KEY_2235_CCUR               "2235ccur"
#define KEY_2335_WCUR               "2335wcur"
#define KEY_2335_CCUR               "2335ccur"
#define KEY_D_RGB_CUR               "drgbcur"
#define KEY_D_R_CUR                 "drcur"
#define KEY_D_G_CUR                 "dgcur"
#define KEY_D_B_CUR                 "dbcur"
#define KEY_D_C_CUR                 "dccur"
#define KEY_D_W_CUR                 "dwcur"
#define KEY_KP58_COMPS_LV           "kp58comps_lv"
#define KEY_KP58_COMPS_RC           "kp58comps_rc"
#define KEY_KP58_COMPS_START        "kp58comps_start"
#define KEY_KP58_COMPS_SLOPE        "kp58comps_slope"
#define KEY_KP58_CTRL_MODE          "kp58rgb_mode"
#define KEY_KP58_PWM_FRQ            "kp58rgb_pwm_frq"
#define KEY_KP58_CCUR               "kp58ccur"
#define KEY_KP58_WCUR               "kp58wcur"
#define KEY_KP59_CCUR               "kp59ccur"
#define KEY_KP59_WCUR               "kp59wcur"

#define KEY_AGAIN                   "aging" //老化功能
#define KEY_PROD_AGAIN              "prodagain" //重复产测
#define KEY_CAGT                    "cagt"//白光老化时间
#define KEY_W_TIME                  "wt" //暖光老化时间
#define KEY_RGB_TIME                "rgbt" //彩光老化时间

#define KEY_BTN_FUNC                "keyfunc" //按键功能
#define KEY_BTN_NUMBER              "knum" //按键数量
#define KEY_PAIR_L_TIME             "ktime" //配网或开关长按生效时间
#define KEY_DIMMING_L_TIME          "periodtime" //长按无极调光时间
#define KEY_L_BLOCK_CHANGE_TIME     "lbltt" //长按分段调光切换时间
#define KEY_L_DIR_CHANGE_STOP_TIME  "standtime" //长按循环调光峰值停留时间 ldirchangestoptime
#define KEY_L_BRIGHT_CYCLE          "cgmode" //长按亮度调节是否循环0 - 循环， 1-不循环 lbrightcycle
#define KEY_L_TEMP_CYCLE            "wgmod" //长按色温调节是否循环0 - 循环， 1-不循环 ltempercycle
#define KEY_L_WHITE_RIGHT           "lwbright" //长按色温调节亮度是否切100%, 0-保持当前亮度， 1-强切亮度100% ltemperBright
#define KEY_L_P_TIME                "lptime"
#define KEY_BRIGHT_STEP             "brightstep"//调光步进      //幻彩短按调光步进
#define KEY_SCG_MODE                "scgmod"//亮度调节是否循环0 - 循环， 1-不循环
#define KEY_TEMP_STEP               "tempstep"//色温调节步进
#define KEY_SWG_MODE                "swgmod"//色温调节是否循环0 - 循环， 1-不循环
#define KEY_SCENE_TYPE              "scenetype"//情景类型

#define KEY_SPEED_STEP              "speedstep"
#define KEY_BRIGHT_RATE             "brightrate"//白光步进  //幻彩长按调光步进

#define KEY_K1_PIN                  "key_pin"
#define KEY_K1_LV                   "key_lv"
#define KEY_K1_S_FUNC               "sfunc"
#define KEY_K1_D_FUNC               "k1dfunc"
#define KEY_K1_L_FUNC               "lfunc"
#define KEY_K1_S_DIR                "scgdir"
#define KEY_K1_L_DIR                "cgdirection"

#define KEY_K2_PIN                  "k2pin_pin"
#define KEY_K2_LV                   "k2pin_lv"
#define KEY_K2_S_FUNC               "k2sfunc"
#define KEY_K2_D_FUNC               "k2dfunc"
#define KEY_K2_L_FUNC               "k2lfunc"
#define KEY_K2_S_DIR                "k2sdir"
#define KEY_K2_L_DIR                "k2ldir"

#define KEY_K3_PIN                  "k3pin_pin"
#define KEY_K3_LV                   "k3pin_lv"
#define KEY_K3_S_FUNC               "k3sfunc"
#define KEY_K3_D_FUNC               "k3dfunc"
#define KEY_K3_L_FUNC               "k3lfunc"
#define KEY_K3_S_DIR                "k3sdir"
#define KEY_K3_L_DIR                "k3ldir"

#define KEY_K4_PIN                  "k4pin_pin"
#define KEY_K4_LV                   "k4pin_lv"
#define KEY_K4_S_FUNC               "k4sfunc"
#define KEY_K4_D_FUNC               "k4dfunc"
#define KEY_K4_L_FUNC               "k4lfunc"
#define KEY_K4_S_DIR                "k4sdir"
#define KEY_K4_L_DIR                "k4ldir"

#define KEY_T20                     "title20"//低功耗
#define KEY_BLE_REMOTE              "beaconrc"//蓝牙遥控器

/*      gamme 参数      */
#define KEY_GMKR                    "gmkr"
#define KEY_GMKG                    "gmkg"
#define KEY_GMKB                    "gmkb"
#define KEY_GMWR                    "gmwr"
#define KEY_GMWG                    "gmwg"
#define KEY_GMWB                    "gmwb"

#define KEY_NO_DISTURB              "notdisturb"
#define KEY_COLOR_PFUN              "colorpfun"//彩光功率限制
#define KEY_COLOR_MAXP              "colormaxp"
#define KEY_TEMP_MIX                "tempmix"
#define KEY_MIX_WAY                 "mixway"

#define KEY_RGB_POWER               "rgbpower" 

#define KEY_COLOR_ORDER             "colororder"//线序
#define KEY_TOTAL_LEN               "totallen"//总长
#define KEY_LED_NUM                 "LedNum" //灯珠数

#define KEY_SPI_MISO_PIN            "miso"
#define KEY_SPI_MSOI_PIN            "mosi"
#define KEY_SPI_CS_PIN              "cs"

#define KEY_IR_FUNC                 "irfunc"//红外功能
#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
#define KEY_IR_PIN                  "irpin"//红外引脚
#elif defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
#define KEY_IR_PIN                  "ir"    //红外引脚
#endif
#define KEY_IR_KEY_TYPE             "irkeytype" //红外按键类型
#define KEY_IR_CUSTOM_CODE          "customcode"
#define KEY_IR_LEAD_ERR             "leaderr"
#define KEY_IR_0_ERR                "0err"
#define KEY_IR_1_ERR                "1err"
#define KEY_IR_START_ERR            "starterr"
#define KEY_IR_BIT_SEQ              "bitseq"
#define KEY_IR_KEY_NUMBER           "keynumber"
#define KEY_IR_FUNC_SET             "irfunset"//红外功能组合数据
#define KEY_IR_SCENE_SPCT           "scenespct"
#define KEY_IR_STEP                 "irstep"
#define KEY_IR_NIGHTT               "irnightt"
#define KEY_IR_BRIGHT_MEM           "brightmem"

#define KEY_SLIDE_DRIVER_MODE       "slidemod"//驱动信号 

#define KEY_BRIGHT_FOLLOW           "brifollow"//亮度记忆
#define KEY_DIMMING_TIME            "dimmingtime"//调光长按生效时间
#define KEY_COLOR_RATE              "colorrate"//彩光步进

#define KEY_RGB_TO_W_HUE            "rgbtowh"
#define KEY_RGB_TO_W_SAT            "rgbtows"
#define KEY_RGB_TO_C_HUE            "rgbtoch"
#define KEY_RGB_TO_C_SAT            "rgbtocs"
#define KEY_COUNT_DOWN_1            "cdtime1"
#define KEY_COUNT_DOWN_2            "cdtime2"
#define KEY_COUNT_DOWN_3            "cdtime3"
#define KEY_COUNT_DOWN_4            "cdtime4"

#define KEY_WHITE_COLOR_MUTEX       "mutex" //白光和彩光互斥使能

#define KEY_NIGHT_LIGHT             "nightled"      //独立夜灯功能
#define KEY_NIGHT_PIN               "nightctrl_pin" //独立夜灯引脚
#define KEY_NIGHT_LV                "nightctrl_lv"  //独立夜灯有效电平

#define KEY_BUZZER                  "buzzer"  //蜂鸣器功能
#define KEY_BUZZER_PIN              "buzzctrl"//蜂鸣器引脚
#define KEY_BUZZER_FREQ             "buzzpwm" //蜂鸣器频率 
#define KEY_FFC_REMOTE_SWITCH       "remote_switch" //WIFI遥控器使能状态  
/***********************************************************
********************** typedef define **********************
***********************************************************/



#ifdef __cplusplus
}
#endif

#endif /* __TY_APP_LIG_OEM_KEY_H__ */
