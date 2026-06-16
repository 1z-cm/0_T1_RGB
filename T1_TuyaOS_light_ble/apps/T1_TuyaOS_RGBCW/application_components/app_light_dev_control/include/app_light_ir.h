/**
* @file app_light_ir.h
* @author www.tuya.com
* @brief app_light_ir module is used to 
* @version 0.1
* @date 2023-12-28
*
* @copyright Copyright (c) tuya.inc 2023
*
*/
#ifndef __APP_LIGHT_IR_H__
#define __APP_LIGHT_IR_H__

#include "tuya_cloud_types.h"
#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
#include "tdl_ir_dev_manage.h"
#endif
#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
#include "app_dimmer_scene.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif 
#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
/***********************************************************
*************************micro define***********************
***********************************************************/
#define IR_COUNT_DOWN_MAX_NUM        4

 
/***********************************************************
***********************typedef define***********************
***********************************************************/


typedef UINT_T LIG_IR_MODE_E;
#define LIG_IR_SHORT                        0x01
#define LIG_IR_LONG                         0x02
#define LIG_IR_RELEASE                      0x03

typedef UCHAR_T LIG_IR_FUN_E;
#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
#define IR_FUN_EMPTY                            0

#define IR_SWITCH_ON_OFF                        1
#define IR_SWITCH_ON                            2
#define IR_SWITCH_OFF                           3

#define IR_LOCK_UNLOCK                          4
#define IR_PAUSE_START                          5

#define IR_SPEED_BRIGHT_MIC_POINT_ADD           6
#define IR_SPEED_BRIGHT_MIC_POINT_DEL           7

#define IR_STEP_ADD_HUE                         8
#define IR_STEP_DEL_HUE                         9
#define IR_STEP_ADD_TAMPER                      10
#define IR_STEP_DEL_TAMPER                      11
#define IR_STEP_ADD_SPEED                       12
#define IR_STEP_DEL_SPEED                       13
#define IR_STEP_ADD_BRIGHT                      14
#define IR_STEP_DEL_BRIGHT                      15

#define IR_STEP_ADD_POINT                       16
#define IR_STEP_DEL_POINT                       17
#define IR_STEP_SET_POINT                       18

#define IR_COLOR_RED                            19
#define IR_COLOR_ORANGE                         20
#define IR_COLOR_YELLOW                         21
#define IR_COLOR_YELLOWISH_GREEN                22
#define IR_COLOR_GREEN                          23
#define IR_COLOR_TURQUOISE                      24
#define IR_COLOR_CYAN                           25
#define IR_COLOR_INDIGO                         26
#define IR_COLOR_BLUE                           27
#define IR_COLOR_MAGENTA                        28
#define IR_COLOR_PURPLE                         29
#define IR_COLOR_PURPLE_RED                     30
#define IR_COLOR_PINK_WHITE                     31
#define IR_COLOR_GREEN_WHITE                    32
#define IR_COLOR_RGB_WHITE                      33
#define IR_COLOR_RGB_TEMPER                     34

#define IR_COLOR_SWITCH_RGB_WHITE_OR_TEMPER     35

#define IR_WHITE_TEMPER_0                       36
#define IR_WHITE_TEMPER_10                      37
#define IR_WHITE_TEMPER_20                      38
#define IR_WHITE_TEMPER_30                      39
#define IR_WHITE_TEMPER_40                      40
#define IR_WHITE_TEMPER_50                      41
#define IR_WHITE_TEMPER_60                      42
#define IR_WHITE_TEMPER_70                      43
#define IR_WHITE_TEMPER_80                      44
#define IR_WHITE_TEMPER_90                      45
#define IR_WHITE_TEMPER_100                     46


#define IR_COLOR_BRIGHTNESS_1                   47
#define IR_COLOR_BRIGHTNESS_10                  48
#define IR_COLOR_BRIGHTNESS_20                  49
#define IR_COLOR_BRIGHTNESS_30                  50
#define IR_COLOR_BRIGHTNESS_40                  51
#define IR_COLOR_BRIGHTNESS_50                  52
#define IR_COLOR_BRIGHTNESS_60                  53
#define IR_COLOR_BRIGHTNESS_70                  54
#define IR_COLOR_BRIGHTNESS_80                  55
#define IR_COLOR_BRIGHTNESS_90                  56
#define IR_COLOR_BRIGHTNESS_100                 57

#define IR_COLORFUL_SWITCH                      58
#define IR_THREE_COLOR_DEPART                   59
#define IR_SEVEN_COLOR_DEPART                   60
#define IR_SIXTEEN_COLOR_DEPART                 61

#define IR_WHITE_THREE_LEVEL                    62


#define IR_WATER_POSITIVE                       63
#define IR_WATER_REVERSE                        64
#define IR_RAINBOW_POSITIVE                     65
#define IR_RAINBOW_REVERSE                      66
#define IR_METEOR_POSITIVE                      67
#define IR_METEOR_REVERSE                       68
#define IR_FLUTTER_POSITIVE                     69     // 飘动 正向
#define IR_FLUTTER_REVERSE                      70     // 飘动 反向
#define IR_CHASING_POSITIVE                     71     // 追光 正向
#define IR_CHASING_REVERSE                      72     // 追光 反向
#define IR_SHADE                                73     // 渐变
#define IR_JUMP                                 74     // 跳变
#define IR_BREATH                               75     // 呼吸
#define IR_BLINK                                76     // 闪烁
#define IR_ACCUMULATION                         77     // 堆积
#define IR_FLOAT                                78     // 飘落
#define IR_FLASH                                79     // 闪现
#define IR_BOUNCE                               80     // 反弹
#define IR_SHUTTLE                              81     // 穿梭
#define IR_RANDOM                               82     // 乱闪
#define IR_OPEN_CLOSE                           83     // 开合
#define IR_MIX                                  84     // 混合
#define IR_CHANGE_SCENE_DOWN                    85     // 动销切换下一个
#define IR_CHANGE_SCENE_UP                      86     // 动销切换上一个

#define IR_LOCAL_MUSIC_ROCK                     87     // 本地音乐摇滚
#define IR_LOCAL_MUSIC_JAZZ                     88     // 本地音乐爵士
#define IR_LOCAL_MUSIC_CLASSIC                  89     // 本地音乐经典
#define IR_LOCAL_MUSIC_ROLLING                  90     // 本地音乐滚动
#define IR_LOCAL_MUSIC_ENERGY                   91     // 本地音乐能量
#define IR_LOCAL_MUSIC_FREQ                     92     // 本地音乐频谱
#define IR_CHANGE_LOCAL_MUSIC_DOWN              93     // 本地音乐下一个
#define IR_CHANGE_LOCAL_MUSIC_UP                94     // 本地音乐上一个

#define IR_COUNTING_DOWN_1                      95     // 倒计时1
#define IR_COUNTING_DOWN_2                      96     // 倒计时1
#define IR_COUNTING_DOWN_3                      97     // 倒计时1
#define IR_COUNTING_DOWN_4                      98     // 倒计时1

#else

#define IR_STD_SWITCH_ON                        1                       //开
#define IR_STD_SWITCH_OFF                       2                       //关
#define IR_STD_BRIGHT_SPEED_UP                  3                       //静态调节亮度/动态调节速度增加
#define IR_STD_BRIGHT_SPEED_DOWN                4                       //静态调节亮度/动态调节速度减少
#define IR_STD_RED                              5                       //静态红色
#define IR_STD_GREEN                            6                       //静态绿色
#define IR_STD_BLUE                             7                       //静态蓝色
#define IR_STD_WHITE                            8                       //静态白色(冷暖切换)
#define IR_STD_ROSY                             9                       //静态玫瑰红色
#define IR_STD_LAWNGREEN                        10                      //静态草绿色
#define IR_STD_SAPPHIRE                         11                      //静态宝石蓝
#define IR_STD_FLASH                            12                      //FLASH
#define IR_STD_ORANGE                           13                      //静态橙色
#define IR_STD_ULTRAMARINE                      14                      //静态青蓝色
#define IR_STD_PURPLEGREY                       15                      //静态紫灰色
#define IR_STD_STROBE                           16                      //STROBE
#define IR_STD_LIGHTYELLOW                      17                      //静态鹅黄色
#define IR_STD_SKYBLUE                          18                      //静态天蓝色
#define IR_STD_GARNET                           19                      //静态酱紫色
#define IR_STD_FADE                             20                      //FADE
#define IR_STD_YELLOW                           21                      //静态黄色
#define IR_STD_CYAN                             22                      //静态青色
#define IR_STD_PURPLE                           23                      //静态紫色
#define IR_STD_SMOOTH                           24                      //SMOOTH

#define IR_SWITCH_ON_OFF                        1                       //总开关
#define IR_SWITCH_ON                            2                       //开
#define IR_SWITCH_OFF                           3                       //关
#define IR_PAUSE_START                          4                       //锁定/解锁
#define IR_LOCK                                 5                       //锁定
#define IR_UNLOCK                               6                       //解锁
#define IR_LOCK_UNLOCK                          7                       //锁定解锁
#define IR_RED                                  8                       //红
#define IR_GREEN                                9                       //绿
#define IR_BLUE                                 10                      //蓝
#define IR_WHITE                                11                      //白(混光)
#define IR_ROSY                                 12                      //玫瑰红
#define IR_LAWNGREEN                            13                      //草绿
#define IR_SAPPHIRE                             14                      //宝石蓝
#define IR_ORANGE                               15                      //橙色
#define IR_ULTRAMARINE                          16                      //青蓝
#define IR_PURPLEGREY                           17                      //紫灰
#define IR_LIGHTYELLOW                          18                      //鹅黄
#define IR_SKYBLUE                              19                      //天蓝
#define IR_GARNET                               20                      //绛紫
#define IR_YELLOW                               21                      //黄
#define IR_CYAN                                 22                      //青
#define IR_PURPLE                               23                      //紫
#define IR_CREAM                                24                      //乳白
#define IR_PINK                                 25                      //粉白
#define IR_GREENWHITE                           26                      //绿白
#define IR_BLUEWHITE                            27                      //蓝白
#define IR_BRIGHT_10                            28                      //10%
#define IR_BRIGHT_20                            29                      //20%
#define IR_BRIGHT_30                            30                      //30%
#define IR_BRIGHT_40                            31                      //40%
#define IR_BRIGHT_50                            32                      //50%
#define IR_BRIGHT_60                            33                      //60%
#define IR_BRIGHT_70                            34                      //70%
#define IR_BRIGHT_80                            35                      //80%
#define IR_BRIGHT_90                            36                      //90%
#define IR_BRIGHT_100                           37                      //100%
#define IR_2700K                                38                      //2700K
#define IR_3000K                                39                      //3000K
#define IR_3300K                                40                      //3300K
#define IR_3600K                                41                      //3600K
#define IR_3900K                                42                      //3900K
#define IR_4200K                                43                      //4200K
#define IR_4350K                                44                      //4350K
#define IR_4500K                                45                      //4500K
#define IR_4800K                                46                      //4800K
#define IR_5100K                                47                      //5100K
#define IR_5400K                                48                      //5400K
#define IR_5700K                                49                      //5700K
#define IR_6000K                                50                      //6000K
#define IR_WHITECOLOR_CHANGE                    51                      //白光彩光切换
#define IR_NIGHTCW_STATIC                       52                      //白光夜灯固定亮度
#define IR_NIGHTCW_TURNOFF                      53                      //白光夜灯关灯
#define IR_NIGHTCW_SHADEOFF                     54                      //白光夜灯渐变熄灭
#define IR_NIGHTRGB_STATIC                      55                      //彩光夜灯固定亮度
#define IR_NIGHTRGB_TURNOFF                     56                      //彩光夜灯关灯
#define IR_NIGHTRGB_SHADEOFF                    57                      //彩光夜灯渐变熄灭
#define IR_BRIGHT_UP                            58                      //调高亮度
#define IR_BRIGHT_DOWN                          59                      //调低亮度
#define IR_SPEEDUP                              60                      //调高亮度/加速/灵敏度增
#define IR_SPEEDDOWN                            61                      //调低亮度/减速/灵敏度减
#define IR_TEMPER_UP                            62                      //调高色温
#define IR_TEMPER_DOWN                          63                      //调低色温
#define IR_TEMPER_3STEP                         64                      //3档色温调节
#define IR_TEMPER_5STEP                         65                      //5档色温调节
#define IR_RGB_R_UP                             66                      //R+
#define IR_RGB_R_DOWN                           67                      //R-
#define IR_RGB_G_UP                             68                      //G+
#define IR_RGB_G_DOWN                           69                      //G-
#define IR_RGB_B_UP                             70                      //B+
#define IR_RGB_B_DOWN                           71                      //B-
#define IR_DIY1                                 72                      //DIY1
#define IR_DIY2                                 73                      //DIY2
#define IR_DIY3                                 74                      //DIY3
#define IR_DIY4                                 75                      //DIY4
#define IR_DIY5                                 76                      //DIY5
#define IR_DIY6                                 77                      //DIY6
#define IR_SCENE_APPLOOP                        78                      //面板场景循环切换
#define IR_SCENE_CONROL_LOOP                    79                      //遥控器场景循环切换
#define IR_SCENE_CONROL_UP                      80                      //场景上一个
#define IR_SCENE_CONROL_DOWN                    81                      //场景下一个
#define IR_SCENE_CONROL_AUTOLOOP                82                      //场景自动循环切换
#define IR_SCENE_SPEED_LOOP                     83                      //场景速度循环调节
#define IR_SCENE_SPEED_UP                       84                      //场景速度加快
#define IR_SCENE_SPEED_DOWN                     85                      //场景速度间校
#define IR_SCENE_WHITE_SHADE                    86                      //白光渐明渐暗
#define IR_SCENE_WHITE_FLASH                    87                      //白光频闪
#define IR_SCENE_CW_DIM                         88                      //冷暖渐变
#define IR_SCENE_CW_JUMP                        89                      //冷暖跳变
#define IR_SCENE_RGB_DIM                        90                      //三色渐变
#define IR_SCENE_RGB_JUMP                       91                      //三色跳变
#define IR_SCENE_COLOR7_DIM                     92                      //七色渐变
#define IR_SCENE_COLOR7_JUMP                    93                      //七色跳变
#define IR_SCENE_COLOR3_FLASH                   94                      //七色频闪
#define IR_SCENE_COLOR1_FLASH                   95                      //单色频闪
#define IR_SCENE_COLOR3_SHADE                   96                      //七色渐明渐暗
#define IR_SCENE_COLOR1_SHADE                   97                      //单色渐明渐暗
#define IR_MUSIC_MODE1                          98                      //音乐模式1
#define IR_MUSIC_MODE2                          99                      //音乐模式2
#define IR_MUSIC_MODE3                          100                     //音乐模式3
#define IR_MUSIC_MODE4                          101                     //音乐模式4
#define IR_MUSIC_MODE5                          102                     //音乐模式5
#define IR_MUSIC_SENES_UP                       103                     //调高灵敏度
#define IR_MUSIC_SENES_DOWN                     104                     //降低灵敏度
#define IR_MUSIC_LOOP                           105                     //音乐模式循环
#define IR_MUSIC_UP                             106                     //音乐 上一个
#define IR_MUSIC_DOWN                           107                     //音乐 下一个
#define IR_TIME_COUNTDOWWN_1min                 108                     //倒计时1min
#define IR_TIME_COUNTDOWWN_5min                 109                     //倒计时5min
#define IR_TIME_COUNTDOWWN_30min                110                     //倒计时30min
#define IR_TIME_COUNTDOWWN_1hour                111                     //倒计时1hour
#define IR_TIME_COUNTDOWWN_2hour                112                     //倒计时2hour
#define IR_TIME_COUNTDOWWN_3hour                113                     //倒计时3hour
#define IR_TIME_COUNTDOWWN_6hour                114                     //倒计时6hour
#define IR_TIME_COUNTDOWWN_12hour               115                     //倒计时12hour
#define IR_TIME_COUNTDOWWN_24hour               116                     //倒计时24hour
#define IR_ORANGERED                            117                     //橙红
#define IR_ORANGEYELLOW                         118                     //橙黄
#define IR_YELLOWGREEN                          119                     //黄绿
#define IR_CYANGREEN                            120                     //青绿
#define IR_BLUECYAN                             121                     //蓝青
#define IR_BLUEPURPLE                           122                     //蓝紫
#define IR_REDPURPLE                            123                     //红紫
#define IR_STATICWHITE                          124                     //白(静态)
#define IR_COLORSWITCH7                         125                     //7色轮询
#define IR_COLORSWITCH20                        126                     //20色轮询

#endif
typedef struct {
  UCHAR_T cmd;
  UCHAR_T func;
} LIGHT_IR_CMD_FUNC_T;

typedef struct {
    UCHAR_T key_type;           //0-24key;1-DIY                         红外按键类型
    UCHAR_T key_num;            // ir key num, 0-40a
    UCHAR_T scene_ratio;         // white brightness segment,2 - 20     按键动态场景速度系数
    UCHAR_T step_val;         // white temperature segment,2 - 20       亮度/色温/速度调节步进
    UCHAR_T night_time;            // color bright segment, 2 - 20      遥控器夜灯时间
    UCHAR_T bright_mem;         //static color bright data maintain;    亮度记忆
} IR_USER_CFG_U;

typedef VOID_T (*APP_LIG_IR_FUN_CB)(LIG_IR_MODE_E mode, LIG_IR_FUN_E fun);

/***********************************************************
***********************variable define**********************
***********************************************************/
#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
CONST STATIC LIGHT_IR_CMD_FUNC_T ir_std_cmd_cb[] = {
  {0x03,          IR_STD_SWITCH_ON                },  //开
  {0x02,          IR_STD_SWITCH_OFF               },  //关
  {0x00,          IR_STD_BRIGHT_SPEED_UP          },  //静态调节亮度/动态调节速度增加
  {0x01,          IR_STD_BRIGHT_SPEED_DOWN        },  //静态调节亮度/动态调节速度减少
  {0x04,          IR_STD_RED                      },  //静态红色
  {0x05,          IR_STD_GREEN                    },  //静态绿色
  {0x07,          IR_STD_WHITE                    },  //静态白色
  {0x06,          IR_STD_BLUE                     },  //静态蓝色
  {0x08,          IR_STD_ROSY                     },  //静态玫瑰红色
  {0x09,          IR_STD_LAWNGREEN                },  //静态草绿色
  {0x0a,          IR_STD_SAPPHIRE                 },  //静态宝石蓝
  {0x0c,          IR_STD_ORANGE                   },  //静态橙色
  {0x0d,          IR_STD_ULTRAMARINE              },  //静态青蓝色
  {0x0e,          IR_STD_PURPLEGREY               },  //静态紫灰色
  {0x10,          IR_STD_LIGHTYELLOW              },  //静态鹅黄色
  {0x11,          IR_STD_SKYBLUE                  },  //静态天蓝色
  {0x12,          IR_STD_GARNET                   },  //静态酱紫色
  {0x14,          IR_STD_YELLOW                   },  //静态黄色
  {0x15,          IR_STD_CYAN                     },  //静态青色
  {0x16,          IR_STD_PURPLE                   },  //静态紫色
  {0x0b,          IR_STD_FLASH                    },  //FLASH
  {0x0f,          IR_STD_STROBE                   },  //STROBE
  {0x13,          IR_STD_FADE                     },  //FADE
  {0x17,          IR_STD_SMOOTH                   },  //SMOOTH
};
#endif
/***********************************************************
***********************function define**********************
***********************************************************/

/**
* @brief 获取红外倒计时功能时间
*
* @param[in] indx 0 - 3 
* @param[in] time_min 倒计时时间 分钟
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET app_light_ir_get_count_down_time(UCHAR_T indx, USHORT_T *time_min);

/**
* @brief 设置红外倒计时功能时间
*
* @param[in] indx 0 - 3 
* @param[in] time_min 倒计时时间 分钟
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET app_light_ir_set_count_down_time(UCHAR_T indx, USHORT_T time_min);

/**
 * @brief 红外用户设置注册
 * 
 * @param[in] ir_user_cfg 红外用户配置
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_ir_user_cfg_register(IN IR_USER_CFG_U ir_user_cfg);

/**
* @brief 注册红外功能
*
* @param[in] table 红外命令码对应的功能表
* @param[in] nums 功能表数量
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET app_light_ir_cmd_func_register(LIGHT_IR_CMD_FUNC_T *table, UCHAR_T nums);

/**
* @brief 红外参数注册
*
* @param[in] p_cfg 红外硬件参数
* @param[in] custom_code  用户码
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET app_light_ir_dev_cfg(IR_DEV_CFG_T *p_cfg, UINT16_T custom_code);

/**
 * @brief: scene data earse
 * @param {none}
 * @attention: this function earse scene data.
 * @retval: none
 */
OPERATE_RET app_dimmer_scene_speed_data_erase(VOID);

/**
 * @brief: cycle time data write
 * @param {none}
 * @attention: this function write cycle time data.
 * @retval: none
 */
OPERATE_RET app_dimmer_scene_write_speed_data(IN USHORT_T data);

/**
* @brief 红外初始化
*
* @param[in] fun_cb 红外触发功能处理回调
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET app_light_ir_init(APP_LIG_IR_FUN_CB fun_cb);
#endif
#ifdef __cplusplus
}
#endif


#endif /* __APP_LIGHT_IR_H__ */
