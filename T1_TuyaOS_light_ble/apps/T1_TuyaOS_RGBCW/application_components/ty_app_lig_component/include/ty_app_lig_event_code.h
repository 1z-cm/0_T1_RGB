/**
 * @file ty_app_lig_event_code.h
 * @author www.tuya.com
 * @brief ty_app_event_code module is used to dispaly light app event id
 * @version 0.1
 * @date 2022-07-11
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#ifndef __TY_APP_EVENT_CODE_H__
#define __TY_APP_EVENT_CODE_H__

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
************************macro define************************
***********************************************************/
#define INVALID_LIG_EVENT                       0

//device control  0x00000001- 0x0000002F
#define LIG_DEV_CTRL_EVT_START                  0x00000001 
#define EVT_LIG_DEV_STARTUP_SHOW                LIG_DEV_CTRL_EVT_START
#define EVT_LIG_SET_SWITCH_ON                  (LIG_DEV_CTRL_EVT_START + 1)
#define EVT_LIG_SET_SWITCH_OFF                 (LIG_DEV_CTRL_EVT_START + 2)
#define EVT_LIG_SET_SWITCH_TRIG                (LIG_DEV_CTRL_EVT_START + 3)
#define EVT_LIG_RECOVER_MODE_SHOW              (LIG_DEV_CTRL_EVT_START + 4)
#define EVT_LIG_SET_MODE                       (LIG_DEV_CTRL_EVT_START + 5)
#define EVT_LIG_REPORT_DEV_STATE               (LIG_DEV_CTRL_EVT_START + 6)
#define EVT_LIG_RESET_DEV_DATA                 (LIG_DEV_CTRL_EVT_START + 7)
#define EVT_LIG_ENABLE_POR_DND                 (LIG_DEV_CTRL_EVT_START + 8)
#define EVT_LIG_DISABLE_POR_DND                (LIG_DEV_CTRL_EVT_START + 9)
#define EVT_LIG_CFG_STARTUP_SHOW               (LIG_DEV_CTRL_EVT_START + 10)
#define EVT_LIG_CFG_SEGMENT_DIMMING            (LIG_DEV_CTRL_EVT_START + 11)
#define EVT_LIG_CFG_SWITCH_GRADUAL_TIME        (LIG_DEV_CTRL_EVT_START + 12)
#define EVT_LIG_WHITE_COLOR_RT_CTRL            (LIG_DEV_CTRL_EVT_START + 13)
#define EVT_LIG_SET_NIGHT_ON                   (LIG_DEV_CTRL_EVT_START + 14)
#define EVT_LIG_SET_NIGHT_OFF                  (LIG_DEV_CTRL_EVT_START + 15)

#define LIG_DEV_CTRL_EVT_END                    0x0000002F 

// network  0x00000030- 0x0000003F
#define LIG_NETWORK_START                       0x00000030
#define EVT_LIG_LOCAL_NET_RESET                 LIG_NETWORK_START
#define EVT_LIG_EZ_INDICATE                    (LIG_NETWORK_START + 1)
#define EVT_LIG_AP_INDICATE                    (LIG_NETWORK_START + 2)
#define EVT_LIG_STOP_NET_INDICATE              (LIG_NETWORK_START + 3)
#define EVT_LIG_IDENTIFY                       (LIG_NETWORK_START + 4)
#define EVT_LIG_STOP_IDENTIFY                  (LIG_NETWORK_START + 5)
#define EVT_LIG_SAVE_ACTIVE_STATUS             (LIG_NETWORK_START + 6)
#define LIG_NETWORK_END                         0x0000003F

//白光
#define LIG_WHITE_EVT_START                     0x00000040
#define EVT_LIG_SET_BRIGHT                     (LIG_WHITE_EVT_START)
#define EVT_LIG_SET_TEMPER                     (LIG_WHITE_EVT_START + 1)
#define EVT_LIG_SET_WHITE                      (LIG_WHITE_EVT_START + 2)
#define EVT_LIG_SINGEL_STEP_BRIGHT             (LIG_WHITE_EVT_START + 3)
#define EVT_LIG_SINGEL_STEP_TEMPER             (LIG_WHITE_EVT_START + 4)
#define EVT_LIG_CONTINUE_STEP_BRIGHT           (LIG_WHITE_EVT_START + 5)
#define EVT_LIG_STEPLESS_BRIGHT                (LIG_WHITE_EVT_START + 6)
#define EVT_LIG_CONTINUE_STEP_TEMPER           (LIG_WHITE_EVT_START + 7)
#define EVT_LIG_STEPLESS_TEMPER                (LIG_WHITE_EVT_START + 8)
#define EVT_LIG_WHITE_RT_CTRL                  (LIG_WHITE_EVT_START + 9) 
#define EVT_LIG_WHITE_GAMMA_DEBUG              (LIG_WHITE_EVT_START + 10) 
#define LIG_WHITE_EVT_END                       0x0000004F

//彩光
#define LIG_COLOR_EVT_START                     0x00000050
#define EVT_LIG_SET_HSV                         LIG_COLOR_EVT_START
#define EVT_LIG_SET_HUE_SAT                    (LIG_COLOR_EVT_START + 1)
#define EVT_LIG_SET_VAL                        (LIG_COLOR_EVT_START + 2)
#define EVT_LIG_SINGEL_STEP_HUE                (LIG_COLOR_EVT_START + 3)
#define EVT_LIG_STEPLESS_HUE                   (LIG_COLOR_EVT_START + 4)
#define EVT_LIG_CONTINUE_STEP_HUE              (LIG_COLOR_EVT_START + 5)
#define EVT_LIG_SINGEL_STEP_VAL                (LIG_COLOR_EVT_START + 6)
#define EVT_LIG_STEPLESS_VAL                   (LIG_COLOR_EVT_START + 7)
#define EVT_LIG_CONTINUE_STEP_VAL              (LIG_COLOR_EVT_START + 8)
#define EVT_LIG_STOP_CONTINUE_SET              (LIG_COLOR_EVT_START + 9)
#define EVT_LIG_COLOR_RT_CTRL                  (LIG_COLOR_EVT_START + 10)
#define EVT_LIG_COLOR_GAMMA_DEBUG              (LIG_COLOR_EVT_START + 11)
#define EVT_LIG_MIXED_WHITE_COLOR              (LIG_COLOR_EVT_START + 12)
#define EVT_LIG_SET_TEMPER3_COLOR7_CYCLE       (LIG_COLOR_EVT_START + 13)
#define EVT_LIG_CONTINUE_STEP_TEMPER3_COLOR7   (LIG_COLOR_EVT_START + 14)
#define EVT_LIG_SET_TEMPER5_COLOR7_CYCLE       (LIG_COLOR_EVT_START + 15)
#define EVT_LIG_CONTINUE_STEP_TEMPER5_COLOR7   (LIG_COLOR_EVT_START + 16)
#define EVT_LIG_SET_COLOR20_CYCLE              (LIG_COLOR_EVT_START + 17)
#define EVT_LIG_CONTINUE_STEP_COLOR20          (LIG_COLOR_EVT_START + 18)
#define LIG_COLOR_EVT_END                       0x0000005F

//场景事件
#define LIG_SCENE_EVT_START                     0x00000060
#define EVT_LIG_SCENE_START                     LIG_SCENE_EVT_START
#define EVT_LIG_SCENE_STOP                     (LIG_SCENE_EVT_START + 1)
#define EVT_LIG_SCENE_CFG                      (LIG_SCENE_EVT_START + 2)
#define EVT_LIG_CHANGE_LOCAL_SCENE             (LIG_SCENE_EVT_START + 3)
#define EVT_LIG_CHANGE_LOCAL_SCENE_ON          (LIG_SCENE_EVT_START + 4)   //强制打开开关
#define EVT_LIG_MIXED_SCENE_START              (LIG_SCENE_EVT_START + 5)
#define EVT_LIG_MIXED_SCENE_STOP               (LIG_SCENE_EVT_START + 6)
#define EVT_LIG_MIXED_SCENE_CFG                (LIG_SCENE_EVT_START + 7)
#define EVT_LIG_CANDLE_SCENE_START             (LIG_SCENE_EVT_START + 8)
#define LIG_SCENE_EVT_END                       0x0000006F

//音乐事件
#define LIG_MUSIC_EVT_START                     0x00000070
#define EVT_LIG_LOCAL_MUSIC_START               LIG_MUSIC_EVT_START
#define EVT_LIG_LOCAL_MUSIC_STOP               (LIG_MUSIC_EVT_START + 1)
#define EVT_LIG_LOCAL_MUSIC_CFG                (LIG_MUSIC_EVT_START + 2)
#define EVT_LIG_CHANGE_LOCAL_MUSIC             (LIG_MUSIC_EVT_START + 3)
#define EVT_LIG_CHANGE_LOCAL_MUSIC_ON          (LIG_MUSIC_EVT_START + 4)   //强制打开开关
#define EVT_LIG_CHANGE_LOCAL_MUSIC_ON_OFF      (LIG_MUSIC_EVT_START + 5)
#define EVT_LIG_REAL_MUSIC_START               (LIG_MUSIC_EVT_START + 6)
#define EVT_LIG_REAL_MUSIC_STOP                (LIG_MUSIC_EVT_START + 7)
#define LIG_MUSIC_EVT_END                       0x0000007F

//产测事件
#define LIG_PROD_TEST_EVT_START                 0x00000080
#define EVT_LIG_PROD_UNAUTHOR                   LIG_PROD_TEST_EVT_START
#define EVT_LIG_PROD_WEAK_SIGNAL               (LIG_PROD_TEST_EVT_START + 1)
#define EVT_LIG_PROD_TEST_1                    (LIG_PROD_TEST_EVT_START + 2)
#define EVT_LIG_PROD_TEST_2                    (LIG_PROD_TEST_EVT_START + 3)
#define EVT_LIG_PROD_RESP_EXT_TRIG             (LIG_PROD_TEST_EVT_START + 4)
#define LIG_PROD_TEST_EVT_END                   0x0000008F

//timer 
#define LIG_TIMER_EVT_START                     0x00000090
#define EVT_LIG_COUNTDOWN_START                 LIG_TIMER_EVT_START       //倒计时
#define EVT_LIG_COUNTDOWN_STOP                 (LIG_TIMER_EVT_START + 1)
#define EVT_LIG_SET_RHYTHM_TM                  (LIG_TIMER_EVT_START + 2)  //生物节律
#define EVT_LIG_RHYTHM_TM_START                (LIG_TIMER_EVT_START + 3)
#define EVT_LIG_RHYTHM_IN_TIME                 (LIG_TIMER_EVT_START + 4)
#define EVT_LIG_SET_SLEEP_TM                   (LIG_TIMER_EVT_START + 5)  //入睡
#define EVT_LIG_SLEEP_TM_START                 (LIG_TIMER_EVT_START + 6)
#define EVT_LIG_SLEEP_TM_IN_TIME               (LIG_TIMER_EVT_START + 7) 
#define EVT_LIG_SLEEP_TM_END                   (LIG_TIMER_EVT_START + 8)
#define EVT_LIG_SET_WAKE_TM                    (LIG_TIMER_EVT_START + 9)  //唤醒
#define EVT_LIG_WAKE_TM_START                  (LIG_TIMER_EVT_START + 10)
#define EVT_LIG_WAKE_TM_GRADUAL                (LIG_TIMER_EVT_START + 11)
#define EVT_LIG_WAKE_TM_KEEP                   (LIG_TIMER_EVT_START + 12)
#define EVT_LIG_WAKE_TM_END                    (LIG_TIMER_EVT_START + 13)
#define EVT_LIG_SET_CYCLE_TM                   (LIG_TIMER_EVT_START + 14) //循环
#define EVT_LIG_CYCLE_TM_START                 (LIG_TIMER_EVT_START + 15)
#define EVT_LIG_CYCLE_TM_IN_TIME               (LIG_TIMER_EVT_START + 16)
#define EVT_LIG_CYCLE_TM_END                   (LIG_TIMER_EVT_START + 17)
#define EVT_LIG_SET_RANDOM_TM                  (LIG_TIMER_EVT_START + 18) //随机
#define EVT_LIG_RANDOM_TM_START                (LIG_TIMER_EVT_START + 19)
#define EVT_LIG_RANDOM_TM_END                  (LIG_TIMER_EVT_START + 20)
#define LIG_TIMER_EVT_END                       0x000000AF




/*-------------------------------幻彩独立功能事件---------------------------------------*/
#define LIG_PIXELS_EVT_START                    0x00100000

//裁剪事件
#define EVT_PIXELS_CLIP_START                   LIG_PIXELS_EVT_START
//涂抹事件
#define EVT_PIXELS_SMEAR_ENTER                 (LIG_PIXELS_EVT_START + 1)
#define EVT_PIXELS_SMEAR_EXIT                  (LIG_PIXELS_EVT_START + 2)
#define EVT_PIXELS_SMEAR_CFG                   (LIG_PIXELS_EVT_START + 3)
#define EVT_PIXELS_SMEAR_PAINT_ALL             (LIG_PIXELS_EVT_START + 4)
#define EVT_PIXELS_SMEAR_RGB_ORDER_SET         (LIG_PIXELS_EVT_START + 5)
#define LIG_PIXELS_EVT_END                     0x001000FF
/*-------------------------------END-------------------------------------------------*/

//红外事件
#define LIG_IR_EVT_START                                0x00110000
#define LIG_IR_STD_EVT_START                            LIG_IR_EVT_START
#define EVT_LIG_IR_STD_SWITCH_ON                        (LIG_IR_STD_EVT_START + 1)
#define EVT_LIG_IR_STD_SWITCH_OFF                       (LIG_IR_STD_EVT_START + 2)
#define EVT_LIG_IR_STD_BRIGHT_SPEED_UP                  (LIG_IR_STD_EVT_START + 3)
#define EVT_LIG_IR_STD_BRIGHT_SPEED_DOWN                (LIG_IR_STD_EVT_START + 4)
#define EVT_LIG_IR_STD_RED                              (LIG_IR_STD_EVT_START + 5)
#define EVT_LIG_IR_STD_GREEN                            (LIG_IR_STD_EVT_START + 6)
#define EVT_LIG_IR_STD_WHITE                            (LIG_IR_STD_EVT_START + 7)
#define EVT_LIG_IR_STD_BLUE                             (LIG_IR_STD_EVT_START + 8)
#define EVT_LIG_IR_STD_ROSY                             (LIG_IR_STD_EVT_START + 9)
#define EVT_LIG_IR_STD_LAWNGREEN                        (LIG_IR_STD_EVT_START + 10)
#define EVT_LIG_IR_STD_SAPPHIRE                         (LIG_IR_STD_EVT_START + 11)
#define EVT_LIG_IR_STD_ORANGE                           (LIG_IR_STD_EVT_START + 12)
#define EVT_LIG_IR_STD_ULTRAMARINE                      (LIG_IR_STD_EVT_START + 13)
#define EVT_LIG_IR_STD_PURPLEGREY                       (LIG_IR_STD_EVT_START + 14)
#define EVT_LIG_IR_STD_LIGHTYELLOW                      (LIG_IR_STD_EVT_START + 15)
#define EVT_LIG_IR_STD_SKYBLUE                          (LIG_IR_STD_EVT_START + 16)
#define EVT_LIG_IR_STD_GARNET                           (LIG_IR_STD_EVT_START + 17)
#define EVT_LIG_IR_STD_YELLOW                           (LIG_IR_STD_EVT_START + 18)
#define EVT_LIG_IR_STD_CYAN                             (LIG_IR_STD_EVT_START + 19)
#define EVT_LIG_IR_STD_PURPLE                           (LIG_IR_STD_EVT_START + 20)
#define EVT_LIG_IR_STD_FLASH                            (LIG_IR_STD_EVT_START + 21)
#define EVT_LIG_IR_STD_STROBE                           (LIG_IR_STD_EVT_START + 22)
#define EVT_LIG_IR_STD_FADE                             (LIG_IR_STD_EVT_START + 23)
#define EVT_LIG_IR_STD_SMOOTH                           (LIG_IR_STD_EVT_START + 24)
#define LIG_IR_STD_EVT_END                              0x001100FF

#define LIG_IR_CUSTOM_EVT_START                         0x00110100
#define EVT_LIG_IR_LOCK_UNLOCK                          LIG_IR_CUSTOM_EVT_START
#define EVT_LIG_IR_PAUSE_START                          (LIG_IR_CUSTOM_EVT_START + 1)
#define EVT_LIG_IR_SPEED_BRIGHT_MIC_POINT               (LIG_IR_CUSTOM_EVT_START + 2)
#define EVT_LIG_IR_STEP_HUE                             (LIG_IR_CUSTOM_EVT_START + 3)
#define EVT_LIG_IR_STEP_TAMPER                          (LIG_IR_CUSTOM_EVT_START + 4)
#define EVT_LIG_IR_STEP_SPEED                           (LIG_IR_CUSTOM_EVT_START + 5)
#define EVT_LIG_IR_STEP_BRIGHT                          (LIG_IR_CUSTOM_EVT_START + 6)
#define EVT_LIG_IR_STEP_POINT                           (LIG_IR_CUSTOM_EVT_START + 7)
#define EVT_LIG_IR_STEP_SET_POINT                       (LIG_IR_CUSTOM_EVT_START + 8)
#define EVT_LIG_IR_SET_COLOR                            (LIG_IR_CUSTOM_EVT_START + 9)
#define EVT_LIG_IR_COLOR_SWITCH_RGB_WHITE_OR_TEMPER     (LIG_IR_CUSTOM_EVT_START + 10)
#define EVT_LIG_IR_SET_WHITE_TEMPER                     (LIG_IR_CUSTOM_EVT_START + 11)
#define EVT_LIG_IR_SET_COLOR_BRIGHTNESS                 (LIG_IR_CUSTOM_EVT_START + 12)
#define EVT_LIG_IR_COLORFUL_SWITCH                      (LIG_IR_CUSTOM_EVT_START + 13)
#define EVT_LIG_IR_WHITE_THREE_LEVEL                    (LIG_IR_CUSTOM_EVT_START + 14)
#define EVT_LIG_IR_LOCAL_SCENE_CTRL                     (LIG_IR_CUSTOM_EVT_START + 15)
#define EVT_LIG_IR_CHANGE_SCENE                         (LIG_IR_CUSTOM_EVT_START + 16)
#define EVT_LIG_IR_LOCAL_MUSIC_SWITCH                   (LIG_IR_CUSTOM_EVT_START + 17)
#define EVT_LIG_IR_CHANGE_LOCAL_MUSIC                   (LIG_IR_CUSTOM_EVT_START + 18)
#define EVT_LIG_IR_COUNTING_DOWN                        (LIG_IR_CUSTOM_EVT_START + 19)
#define EVT_LIG_IR_COUNTING_DOWN_TIME                   (LIG_IR_CUSTOM_EVT_START + 20)
#define EVT_LIG_IR_SET_TEMPER                           (LIG_IR_CUSTOM_EVT_START + 21)
#define LIG_IR_CUSTOM_EVT_END                           0x001101FF
#define LIG_IR_EVT_END                                  LIG_IR_CUSTOM_EVT_END


//按键事件
#define LIG_BUTTON_EVT_START                            0x00110200
#define EVT_LIG_BUTTON_SCENE_ON                         (LIG_BUTTON_EVT_START + 1)        //开灯+循环切换场景
#define EVT_LIG_BUTTON_BRIGHT_DIMMING                   (LIG_BUTTON_EVT_START + 2)        //分段调节亮度
#define EVT_LIG_BUTTON_SWITCH_ON_OFF                    (LIG_BUTTON_EVT_START + 3)        //开/关
#define EVT_LIG_BUTTON_SWITCH_ON                        (LIG_BUTTON_EVT_START + 4)        //开
#define EVT_LIG_BUTTON_SWITCH_OFF                       (LIG_BUTTON_EVT_START + 5)        //关
#define EVT_LIG_BUTTON_COLOR_CYCLE                      (LIG_BUTTON_EVT_START + 6)        //循环切换7彩
#define EVT_LIG_BUTTON_WARM3_COLOR_CYCLE                (LIG_BUTTON_EVT_START + 7)        //循环切换3挡色温+7彩
#define EVT_LIG_BUTTON_WARM5_COLOR_CYCLE                (LIG_BUTTON_EVT_START + 8)        //循环切换5挡色温+7彩
#define EVT_LIG_BUTTON_WARM_DIMMING                     (LIG_BUTTON_EVT_START + 9)        //分段调节色温
#define EVT_LIG_BUTTON_SCENE_SWITCH                     (LIG_BUTTON_EVT_START + 10)       //开灯+切换场景+关灯
#define EVT_LIG_BUTTON_MUSIC_SWITCH                     (LIG_BUTTON_EVT_START + 11)       //开灯+切换音乐模式+关灯
#define EVT_LIG_BUTTON_MUSIC_ONLY                       (LIG_BUTTON_EVT_START + 12)       //切换音乐模式
#define EVT_LIG_BUTTON_TWENTY_COLOR_CYCLE               (LIG_BUTTON_EVT_START + 13)       //循环切换20彩
#define EVT_LIG_BUTTON_DYNAMIC_MUSIC_UP                 (LIG_BUTTON_EVT_START + 14)       //动态场景速度增加/本地音乐灵敏度增加
#define EVT_LIG_BUTTON_DYNAMIC_MUSIC_DOWN               (LIG_BUTTON_EVT_START + 15)       //动态场景速度减小/本地音乐灵敏度减小
#define EVT_LIG_BUTTON_STATIC_DYNAMIC_MUSIC_UP          (LIG_BUTTON_EVT_START + 16)       //静态颜色时亮度增加/动态场景速度增加/本地音乐灵敏度增加
#define EVT_LIG_BUTTON_STATIC_DYNAMIC_MUSIC_DOWN        (LIG_BUTTON_EVT_START + 17)       //静态颜色时亮度减小/动态场景速度减小/本地音乐灵敏度减小

#define EVT_LIG_BUTTON_LONG_BRIGHT_DIMMING_STEPLESS     (LIG_BUTTON_EVT_START + 21)       //无极调节亮度
#define EVT_LIG_BUTTON_LONG_BRIGHT_DIMMING              (LIG_BUTTON_EVT_START + 22)       //分段调节亮度
#define EVT_LIG_BUTTON_LONG_COLOR_CYCLE                 (LIG_BUTTON_EVT_START + 23)       //循环切换7彩
#define EVT_LIG_BUTTON_LONG_WARM3_COLOR_CYCLE           (LIG_BUTTON_EVT_START + 24)       //循环切换3挡色温+7彩
#define EVT_LIG_BUTTON_LONG_WARM5_COLOR_CYCLE           (LIG_BUTTON_EVT_START + 25)       //循环切换5挡色温+7彩
#define EVT_LIG_BUTTON_LONG_WARM_DIMMING_STEPLESS       (LIG_BUTTON_EVT_START + 26)       //无极调节色温
#define EVT_LIG_BUTTON_LONG_WARM_DIMMING                (LIG_BUTTON_EVT_START + 27)       //分段调节色温
#define EVT_LIG_BUTTON_LONG_TWENTY_COLOR_CYCLE          (LIG_BUTTON_EVT_START + 28)       //循环切换20彩

#define EVT_LIG_BUTTON_LONG_BUTTON_RELEASE              (LIG_BUTTON_EVT_START + 40)       //长按释放    
#define LIG_BUTTON_EVT_END                              0x001102FF


/*-------------------------------beacon遥控器独立功能事件---------------------------------------*/
#define LIG_BLE_REMOTE_EVT_START                                0x00110300
#define EVT_LIG_BLE_REMOTE_BIND_INDICATE                        LIG_BLE_REMOTE_EVT_START
#define EVT_LIG_BLE_REMOTE_UNBIND_INDICATE                      (LIG_BLE_REMOTE_EVT_START + 1)
#define EVT_LIG_BLE_REMOTE_FAVORITES                            (LIG_BLE_REMOTE_EVT_START + 2)
#define EVT_LIG_BLE_REMOTE_COUNTDOWN                            (LIG_BLE_REMOTE_EVT_START + 3)
#define EVT_LIG_BLE_REMOTE_SINGLE_STEP_BRIGHT                   (LIG_BLE_REMOTE_EVT_START + 4)
#define EVT_LIG_BLE_REMOTE_BRIGHT_STEPLESS                      (LIG_BLE_REMOTE_EVT_START + 5)
#define EVT_LIG_BLE_REMOTE_SINGLE_STEP_TEMPR                    (LIG_BLE_REMOTE_EVT_START + 6)
#define EVT_LIG_BLE_REMOTE_TEMPR_STEPLESS                       (LIG_BLE_REMOTE_EVT_START + 7)
#define EVT_LIG_BLE_REMOTE_SEVEN_COLOR_STEP                     (LIG_BLE_REMOTE_EVT_START + 8)
#define EVT_LIG_BLE_REMOTE_COLOR_H_SPELESS                      (LIG_BLE_REMOTE_EVT_START + 9)
#define EVT_LIG_BLE_REMOTE_COLOR_HSV_SET                        (LIG_BLE_REMOTE_EVT_START + 10)
#define EVT_LIG_BLE_REMOTE_SCENE_CHANGE                         (LIG_BLE_REMOTE_EVT_START + 11)
#define EVT_LIG_BLE_REMOTE_NIGHT                                (LIG_BLE_REMOTE_EVT_START + 12)
#define EVT_LIG_BLE_REMOTE_MUSIC            (LIG_BLE_REMOTE_EVT_START + 13) // 音乐模式
#define EVT_LIG_BLE_REMOTE_ACTIVE           (LIG_BLE_REMOTE_EVT_START + 14) // 动态模式
// 【新增】：冷暖光切换事件
#define EVT_LIG_BLE_REMOTE_TEMPR_TOGGLE     (LIG_BLE_REMOTE_EVT_START + 15)


#define LIG_BLE_REMOTE_EVT_END                                  0x001103FF
/*-------------------------------END-------------------------------------------------*/

//FFC事件
#define LIG_FFC_EVT_START                                   0x00110400   
#define EVT_LIG_FFC_EVT_FAVORITES                           LIG_FFC_EVT_START //喜好收藏
#define EVT_LIG_FFC_EVT_SCHEDULED_CLOSE                     (LIG_FFC_EVT_START + 1) //定时关断
#define EVT_LIG_FFC_EVT_BRIGHT_STEP                         (LIG_FFC_EVT_START + 2) //亮度步进
#define EVT_LIG_FFC_EVT_BRIGHT_STEPLESS                     (LIG_FFC_EVT_START + 3) //亮度无级
#define EVT_LIG_FFC_EVT_TEMP_STEP                           (LIG_FFC_EVT_START + 4) //色温步进
#define EVT_LIG_FFC_EVT_TEMP_STEPLESS                       (LIG_FFC_EVT_START + 5) //色温无极
#define EVT_LIG_FFC_EVT_COLOR_CHANGE                        (LIG_FFC_EVT_START + 6) //颜色切换
#define EVT_LIG_FFC_EVT_SWITCH_SCENES                       (LIG_FFC_EVT_START + 7) //场景切换
#define EVT_LIG_FFC_EVT_NIGHT                               (LIG_FFC_EVT_START + 8) //夜灯等模式eg：一体式夜灯  
#define EVT_LIG_FFC_EVT_H_STEP                              (LIG_FFC_EVT_START + 9) //H值步进  
#define EVT_LIG_FFC_EVT_COLOR_H_SPELESS                     (LIG_FFC_EVT_START + 10) //H值无级   
#define EVT_LIG_FFC_EVT_COLOR_HSV_SET                       (LIG_FFC_EVT_START + 11) //HSV值      
#define EVT_LIG_FFC_EVT_MESH_BTIGHT_INCREMENT               (LIG_FFC_EVT_START + 12) //亮度增减--白光 or 彩光
#define EVT_LIG_FFC_EVT_SWITCH_ONOFF                        (LIG_FFC_EVT_START + 13) //开关切换
#define EVT_LIG_FFC_BIND_INDICATE                           (LIG_FFC_EVT_START + 14) //绑定提示
#define EVT_LIG_FFC_DP_PROC                                 (LIG_FFC_EVT_START + 15) //dp下发处理 
#define LIG_FFC_EVT_END                                     0x001104FF

//Multicast局域网组播事件
#define LIG_MCAST_EVT_START                             0x00110500
#define EVT_LIG_MCAST_CTRL                              (LIG_MCAST_EVT_START)
#define LIG_MCAST_EVT_END                               0x001105FF

#ifdef __cplusplus
}
#endif

#endif /* __TY_APP_EVENT_CODE_H__ */
