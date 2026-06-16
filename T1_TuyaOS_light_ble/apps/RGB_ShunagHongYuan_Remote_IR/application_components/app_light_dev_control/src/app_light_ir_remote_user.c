/**
 * @file app_light_ir_remote_user.c
 * @brief engineer-style IR receiver adapter for logging raw NEC codes
 */
#include "tuya_app_config.h"
#include "ty_sys.h"


#include "app_light_ir_remote_user.h"
#include "ir_remote.h"
#include "tkl_gpio.h"
#include "ty_app_lig_event.h"
#include "ty_app_lig_evt_remote_private.h"

#define LIGHT_IR_REMOTE_USER_GPIO            22
#define LIGHT_IR_REMOTE_LONG_PRESS_TIME_MS   200

// #define IR_REMOTE_CODE_SWITCH_OFF            0x02
// #define IR_REMOTE_CODE_SWITCH_ON             0x03
// #define IR_REMOTE_CODE_ACTIVE_MODE           0x04
// #define IR_REMOTE_CODE_MUSIC_MODE_1          0x05
// #define IR_REMOTE_CODE_MUSIC_MODE_2          0x06
// #define IR_REMOTE_CODE_MUSIC_MODE_3          0x07
// #define IR_REMOTE_CODE_COUNTDOWN_1H          0x08
// #define IR_REMOTE_CODE_COUNTDOWN_2H          0x09
// #define IR_REMOTE_CODE_COUNTDOWN_3H          0x0A
// #define IR_REMOTE_CODE_SENSI_ADD             0x0B
// #define IR_REMOTE_CODE_SCENE_ADD             0x0C
// #define IR_REMOTE_CODE_BRIGHT_ADD            0x00
// #define IR_REMOTE_CODE_SENSI_SUB             0x0D
// #define IR_REMOTE_CODE_SCENE_SUB             0x8E
// #define IR_REMOTE_CODE_BRIGHT_SUB            0x01
// #define IR_REMOTE_CODE_COLOR_RED             0x0F
// #define IR_REMOTE_CODE_COLOR_GREEN           0x10
// #define IR_REMOTE_CODE_COLOR_BLUE            0x11
// #define IR_REMOTE_CODE_COLOR_YELLOW          0x12
// #define IR_REMOTE_CODE_COLOR_CYAN            0x13
// #define IR_REMOTE_CODE_COLOR_INDIGO          0x14
// #define IR_REMOTE_CODE_COLOR_ORANGE          0x15
// #define IR_REMOTE_CODE_COLOR_PURPLE          0x16
// #define IR_REMOTE_CODE_COLOR_MIX_WHITE       0x17
// #define IR_REMOTE_BRIGHT_STEP_PERCENT        10

#define IR_REMOTE_CODE_SWITCH_OFF            0x25
#define IR_REMOTE_CODE_SWITCH_ON             0x26
#define IR_REMOTE_CODE_ACTIVE_MODE           0x2D
#define IR_REMOTE_CODE_MUSIC_MODE_1          0x0B
#define IR_REMOTE_CODE_MUSIC_MODE_2          0x0A
#define IR_REMOTE_CODE_MUSIC_MODE_3          0x0F
#define IR_REMOTE_CODE_COUNTDOWN_1H          0x5B
#define IR_REMOTE_CODE_COUNTDOWN_2H          0x5C
#define IR_REMOTE_CODE_COUNTDOWN_3H          0x6E
#define IR_REMOTE_CODE_SENSI_ADD             0x06
#define IR_REMOTE_CODE_SCENE_ADD             0x08
#define IR_REMOTE_CODE_BRIGHT_ADD            0x5A
#define IR_REMOTE_CODE_SENSI_SUB             0x09
#define IR_REMOTE_CODE_SCENE_SUB             0x8A
#define IR_REMOTE_CODE_BRIGHT_SUB            0x10
#define IR_REMOTE_CODE_COLOR_RED             0x1C
#define IR_REMOTE_CODE_COLOR_GREEN           0x52
#define IR_REMOTE_CODE_COLOR_BLUE            0x53
#define IR_REMOTE_CODE_COLOR_YELLOW          0x0C
#define IR_REMOTE_CODE_COLOR_CYAN            0x1A
#define IR_REMOTE_CODE_COLOR_INDIGO          0x1F
#define IR_REMOTE_CODE_COLOR_ORANGE          0x01
#define IR_REMOTE_CODE_COLOR_PURPLE          0x00
#define IR_REMOTE_CODE_COLOR_MIX_WHITE       0x02
#define IR_REMOTE_BRIGHT_STEP_PERCENT        20

#define IR_HSV_PERCENT_RED                   0
#define IR_HSV_PERCENT_ORANGE                8
#define IR_HSV_PERCENT_YELLOW                17
#define IR_HSV_PERCENT_GREEN                 33
#define IR_HSV_PERCENT_CYAN                  50
#define IR_HSV_PERCENT_BLUE                  67
#define IR_HSV_PERCENT_INDIGO                75
#define IR_HSV_PERCENT_PURPLE                83
#define IR_HSV_PERCENT_ALT_GREEN             42
#define IR_HSV_PERCENT_SKY_BLUE              58

STATIC VOID __post_ble_remote_music(UCHAR_T action, UCHAR_T data)
{
    UCHAR_T music_data[2] = {action, data};
    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_BLE_REMOTE_MUSIC, music_data, SIZEOF(music_data));
}

STATIC VOID __post_ble_remote_scene_change(UCHAR_T action)
{
    UCHAR_T scene_data[2] = {action, 0};
    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_BLE_REMOTE_SCENE_CHANGE, scene_data, SIZEOF(scene_data));
}

STATIC VOID __post_ble_remote_hsv(UCHAR_T hue_pct, UCHAR_T sat_pct, UCHAR_T val_pct)
{
    UCHAR_T hsv_data[3] = {hue_pct, sat_pct, val_pct};
    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_BLE_REMOTE_COLOR_HSV_SET, hsv_data, SIZEOF(hsv_data));
}

STATIC VOID __post_countdown_seconds(UINT_T time_s)
{
    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_COUNTDOWN_START, &time_s, SIZEOF(time_s));
}

STATIC VOID __post_ble_remote_bright_step(BOOL_T is_add)
{
    UCHAR_T bright_data[3] = {0};

    bright_data[0] = is_add ? 0x01 : 0x02;
    bright_data[1] = 0x00;
    bright_data[2] = IR_REMOTE_BRIGHT_STEP_PERCENT;

    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_BLE_REMOTE_SINGLE_STEP_BRIGHT, bright_data, SIZEOF(bright_data));
}


STATIC CONST CHAR_T *__ir_remote_event_to_str(ir_remote_event_t event)
{
    switch (event) {
        case IR_REMOTE_PRESS_START:
            return "start";
        case IR_REMOTE_PRESS_CLICK:
            return "click";
        case IR_REMOTE_PRESS_REPEAT:
            return "repeat";
        case IR_REMOTE_PRESS_DOUBLE_CLICK:
            return "double_click";
        case IR_REMOTE_PRESS_REPEAT_CLICK:
            return "repeat_click";
        case IR_REMOTE_PRESS_LONG_START:
            return "long_start";
        case IR_REMOTE_PRESS_LONG_UP:
            return "long_up";
        case IR_REMOTE_PRESS_NONE:
            return "none";
        default:
            return "unknown";
    }
}

STATIC VOID __ir_remote_ctrl_cb(ir_remote_event_t event, uint32_t remote_addr, uint16_t remote_code, uint16_t repeat)
{
    TAL_PR_NOTICE("ir_remote event:%s(%d) addr:0x%04X code:0x%02X repeat:%d",
                  __ir_remote_event_to_str(event), event, remote_addr, remote_code, repeat);

    if (event != IR_REMOTE_PRESS_CLICK ) {
        return;
    }

    switch (remote_code) {
        case IR_REMOTE_CODE_SWITCH_OFF:
            TAL_PR_NOTICE("ir key map: 0x%02X -> switch off", remote_code);
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_SWITCH_OFF, NULL, 0);
            break;

        case IR_REMOTE_CODE_SWITCH_ON:
            TAL_PR_NOTICE("ir key map: 0x%02X -> switch on", remote_code);
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_SET_SWITCH_ON, NULL, 0);
            break;

        case IR_REMOTE_CODE_ACTIVE_MODE: {
            UCHAR_T active_mode = 0x01;
            TAL_PR_NOTICE("ir key map: 0x%02X -> active mode", remote_code);
            ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_BLE_REMOTE_ACTIVE, &active_mode, SIZEOF(active_mode));
            break;
        }
          case IR_REMOTE_CODE_MUSIC_MODE_1:
            TAL_PR_NOTICE("ir key map: 0x%02X -> music mode 1", remote_code);
            __post_ble_remote_music(0x01, 0x00);
            break;

        case IR_REMOTE_CODE_MUSIC_MODE_2:
            TAL_PR_NOTICE("ir key map: 0x%02X -> music mode 2", remote_code);
            __post_ble_remote_music(0x01, 0x01);
            break;

        case IR_REMOTE_CODE_MUSIC_MODE_3:
            TAL_PR_NOTICE("ir key map: 0x%02X -> music mode 3", remote_code);
            __post_ble_remote_music(0x01, 0x02);
            break;

        case IR_REMOTE_CODE_COUNTDOWN_1H:
            TAL_PR_NOTICE("ir key map: 0x%02X -> countdown 1h", remote_code);
            __post_countdown_seconds(3600);
            break;

        case IR_REMOTE_CODE_COUNTDOWN_2H:
            TAL_PR_NOTICE("ir key map: 0x%02X -> countdown 2h", remote_code);
            __post_countdown_seconds(7200);
            break;

        case IR_REMOTE_CODE_COUNTDOWN_3H:
            TAL_PR_NOTICE("ir key map: 0x%02X -> countdown 3h", remote_code);
            __post_countdown_seconds(10800);
            break;

        case IR_REMOTE_CODE_SENSI_ADD:
            TAL_PR_NOTICE("ir key map: 0x%02X -> music sensitivity add", remote_code);
            __post_ble_remote_music(0x03, 0x00);
            break;

        case IR_REMOTE_CODE_SENSI_SUB:
            TAL_PR_NOTICE("ir key map: 0x%02X -> music sensitivity sub", remote_code);
            __post_ble_remote_music(0x04, 0x00);
            break;

        case IR_REMOTE_CODE_SCENE_ADD:
            TAL_PR_NOTICE("ir key map: 0x%02X -> scene add", remote_code);
            __post_ble_remote_scene_change(0x00);
            break;

        case IR_REMOTE_CODE_SCENE_SUB:
            TAL_PR_NOTICE("ir key map: 0x%02X -> scene sub", remote_code);
            __post_ble_remote_scene_change(0x02);
            break;

        case IR_REMOTE_CODE_BRIGHT_ADD:
            TAL_PR_NOTICE("ir key map: 0x%02X -> brightness add", remote_code);
            __post_ble_remote_bright_step(TRUE);
            break;

        case IR_REMOTE_CODE_BRIGHT_SUB:
            TAL_PR_NOTICE("ir key map: 0x%02X -> brightness sub", remote_code);
            __post_ble_remote_bright_step(FALSE);
            break;

        case IR_REMOTE_CODE_COLOR_RED:
            TAL_PR_NOTICE("ir key map: 0x%02X -> red", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_RED, 100, 100);
            break;

        case IR_REMOTE_CODE_COLOR_ORANGE:
            TAL_PR_NOTICE("ir key map: 0x%02X -> orange", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_ORANGE, 100, 100);
            break;

        case IR_REMOTE_CODE_COLOR_YELLOW:
            TAL_PR_NOTICE("ir key map: 0x%02X -> yellow", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_YELLOW, 100, 100);
            break;

        case IR_REMOTE_CODE_COLOR_GREEN:
            TAL_PR_NOTICE("ir key map: 0x%02X -> green", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_GREEN, 100, 100);
            break;

        case IR_REMOTE_CODE_COLOR_CYAN:
            // TAL_PR_NOTICE("ir key map: 0x%02X -> cyan", remote_code);
            // __post_ble_remote_hsv(IR_HSV_PERCENT_CYAN, 100, 100);
            TAL_PR_NOTICE("ir key map: 0x%02X -> alt green", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_ALT_GREEN, 100, 100);
            break;

        case IR_REMOTE_CODE_COLOR_BLUE:
            // TAL_PR_NOTICE("ir key map: 0x%02X -> blue", remote_code);
            // __post_ble_remote_hsv(IR_HSV_PERCENT_BLUE, 100, 100);
            TAL_PR_NOTICE("ir key map: 0x%02X -> sky blue", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_SKY_BLUE, 100, 100);
            break;

        case IR_REMOTE_CODE_COLOR_INDIGO:
            TAL_PR_NOTICE("ir key map: 0x%02X -> indigo", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_INDIGO, 100, 100);
            break;

        case IR_REMOTE_CODE_COLOR_PURPLE:
            TAL_PR_NOTICE("ir key map: 0x%02X -> purple", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_PURPLE, 100, 100);
            break;

        case IR_REMOTE_CODE_COLOR_MIX_WHITE:
            TAL_PR_NOTICE("ir key map: 0x%02X -> mixed white", remote_code);
            __post_ble_remote_hsv(0, 0, 100);
            break;

        default:
            break;
    }
    
}



OPERATE_RET app_light_ir_remote_user_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    TUYA_GPIO_BASE_CFG_T gpio_cfg = {
        .direct = TUYA_GPIO_INPUT,
        .mode = TUYA_GPIO_PULLUP,
        .level = TUYA_GPIO_LEVEL_NONE,
    };

    TAL_PR_NOTICE("init engineer ir receiver on gpio:%d", LIGHT_IR_REMOTE_USER_GPIO);

    rt = tkl_gpio_init(LIGHT_IR_REMOTE_USER_GPIO, &gpio_cfg);
    if (OPRT_OK != rt) {
        TAL_PR_ERR("ir_remote gpio init failed, gpio:%d ret:%d", LIGHT_IR_REMOTE_USER_GPIO, rt);
        return rt;
    }

    ir_remote_set_long_press_time(LIGHT_IR_REMOTE_LONG_PRESS_TIME_MS);
    ir_remote_init(LIGHT_IR_REMOTE_USER_GPIO, __ir_remote_ctrl_cb);

    TAL_PR_NOTICE("ir_remote init done, wait for NEC key");

    return OPRT_OK;
}
