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


#define LIGHT_IR_REMOTE_USER_GPIO            22
#define LIGHT_IR_REMOTE_LONG_PRESS_TIME_MS   150

#define IR_REMOTE_CODE_BRIGHT_ADD            0x00
#define IR_REMOTE_CODE_BRIGHT_SUB            0x01
#define IR_REMOTE_CODE_SWITCH_OFF            0x02
#define IR_REMOTE_CODE_SWITCH_ON             0x03
#define IR_REMOTE_CODE_COLOR_RED             0x04
#define IR_REMOTE_CODE_COLOR_GREEN           0x05
#define IR_REMOTE_CODE_COLOR_BLUE            0x06
#define IR_REMOTE_CODE_COLOR_MIX_WHITE       0x07
#define IR_REMOTE_CODE_RANDOM_COLOR_1        0x08
#define IR_REMOTE_CODE_RANDOM_COLOR_2        0x09
#define IR_REMOTE_CODE_RANDOM_COLOR_3        0x0A
#define IR_REMOTE_CODE_SCENE_4               0x0B
#define IR_REMOTE_CODE_RANDOM_COLOR_4        0x0C
#define IR_REMOTE_CODE_RANDOM_COLOR_5        0x0D
#define IR_REMOTE_CODE_RANDOM_COLOR_6        0x0E
#define IR_REMOTE_CODE_SCENE_5               0x0F
#define IR_REMOTE_CODE_RANDOM_COLOR_7        0x10
#define IR_REMOTE_CODE_RANDOM_COLOR_8        0x11
#define IR_REMOTE_CODE_RANDOM_COLOR_9        0x12
#define IR_REMOTE_CODE_SCENE_6               0x13
#define IR_REMOTE_CODE_RANDOM_COLOR_10       0x14
#define IR_REMOTE_CODE_RANDOM_COLOR_11       0x15
#define IR_REMOTE_CODE_RANDOM_COLOR_12       0x16
// #define IR_REMOTE_CODE_SCENE_7               0x17
#define IR_REMOTE_CODE_MUSIC_MODE_2          0x17
#define IR_REMOTE_BRIGHT_STEP_PERCENT        20

#define IR_HSV_PERCENT_RED                   0
#define IR_HSV_PERCENT_ORANGE_RED            4
#define IR_HSV_PERCENT_ORANGE_YELLOW         12
#define IR_HSV_PERCENT_GREEN                 33
#define IR_HSV_PERCENT_CYAN_GREEN           42
#define IR_HSV_PERCENT_LAKE_BLUE            58
#define IR_HSV_PERCENT_BLUE                  67
#define IR_HSV_PERCENT_DEEP_BLUE            72
#define IR_HSV_PERCENT_SKY_BLUE             56
#define IR_HSV_PERCENT_BRIGHT_BLUE          62
#define IR_HSV_PERCENT_PURPLE               78
#define IR_HSV_PERCENT_WINE_RED_BROWN       96
#define IR_HSV_PERCENT_ROSE_RED             92
#define IR_HSV_PERCENT_PINK                 94

STATIC VOID __post_ble_remote_scene_fixed(UCHAR_T scene_id)
{
    UCHAR_T scene_data[2] = {0x01, scene_id};
    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_BLE_REMOTE_SCENE_CHANGE, scene_data, SIZEOF(scene_data));
}

STATIC VOID __post_ble_remote_hsv(UCHAR_T hue_pct, UCHAR_T sat_pct, UCHAR_T val_pct)
{
    UCHAR_T hsv_data[3] = {hue_pct, sat_pct, val_pct};
    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_BLE_REMOTE_COLOR_HSV_SET, hsv_data, SIZEOF(hsv_data));
}

STATIC VOID __post_ble_remote_bright_step(BOOL_T is_add)
{
    UCHAR_T bright_data[3] = {0};

    bright_data[0] = is_add ? 0x01 : 0x02;
    bright_data[1] = 0x00;
    bright_data[2] = IR_REMOTE_BRIGHT_STEP_PERCENT;

    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_BLE_REMOTE_SINGLE_STEP_BRIGHT, bright_data, SIZEOF(bright_data));
}

STATIC VOID __post_ble_remote_music_select(UCHAR_T music_mode)
{
    UCHAR_T music_data[2] = {0x01, music_mode};

    ty_app_event_post(APP_EVT_GROUP_LIGHT, EVT_LIG_BLE_REMOTE_MUSIC, music_data, SIZEOF(music_data));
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

    if (event != IR_REMOTE_PRESS_CLICK) {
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

        case IR_REMOTE_CODE_COLOR_GREEN:
            TAL_PR_NOTICE("ir key map: 0x%02X -> green", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_GREEN, 100, 100);
            break;

        case IR_REMOTE_CODE_COLOR_BLUE:
            TAL_PR_NOTICE("ir key map: 0x%02X -> blue", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_BLUE, 100, 100);
            break;

        case IR_REMOTE_CODE_COLOR_MIX_WHITE:
            TAL_PR_NOTICE("ir key map: 0x%02X -> mixed white", remote_code);
            __post_ble_remote_hsv(0, 0, 100);
            break;

        case IR_REMOTE_CODE_SCENE_4:
            TAL_PR_NOTICE("ir key map: 0x%02X -> scene 4", remote_code);
            __post_ble_remote_scene_fixed(4);
            break;

        case IR_REMOTE_CODE_SCENE_5:
            TAL_PR_NOTICE("ir key map: 0x%02X -> scene 5", remote_code);
            __post_ble_remote_scene_fixed(5);
            break;

        case IR_REMOTE_CODE_SCENE_6:
            TAL_PR_NOTICE("ir key map: 0x%02X -> scene 6", remote_code);
            __post_ble_remote_scene_fixed(9);
            break;

        // case IR_REMOTE_CODE_SCENE_7:
        //     TAL_PR_NOTICE("ir key map: 0x%02X -> scene 7", remote_code);
        //     __post_ble_remote_scene_fixed(10);
        //     break;
         case IR_REMOTE_CODE_MUSIC_MODE_2:
            TAL_PR_NOTICE("ir key map: 0x%02X -> music mode 2", remote_code);
            __post_ble_remote_music_select(0x01);
            break;

        case IR_REMOTE_CODE_RANDOM_COLOR_1:
            TAL_PR_NOTICE("ir key map: 0x%02X -> orange red", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_ORANGE_RED, 100, 100);
            break;

        case IR_REMOTE_CODE_RANDOM_COLOR_2:
            TAL_PR_NOTICE("ir key map: 0x%02X -> cyan green", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_CYAN_GREEN, 100, 100);
            break;

        case IR_REMOTE_CODE_RANDOM_COLOR_3:
            TAL_PR_NOTICE("ir key map: 0x%02X -> deep blue", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_DEEP_BLUE, 100, 100);
            break;

        case IR_REMOTE_CODE_RANDOM_COLOR_4:
            TAL_PR_NOTICE("ir key map: 0x%02X -> wine red brown", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_WINE_RED_BROWN, 100, 100);
            break;

        case IR_REMOTE_CODE_RANDOM_COLOR_5:
            TAL_PR_NOTICE("ir key map: 0x%02X -> lake blue", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_LAKE_BLUE, 100, 100);
            break;

        case IR_REMOTE_CODE_RANDOM_COLOR_6:
            TAL_PR_NOTICE("ir key map: 0x%02X -> purple", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_PURPLE, 100, 100);
            break;

        case IR_REMOTE_CODE_RANDOM_COLOR_7:
            TAL_PR_NOTICE("ir key map: 0x%02X -> orange yellow", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_ORANGE_YELLOW, 100, 100);
            break;

        case IR_REMOTE_CODE_RANDOM_COLOR_8:
            TAL_PR_NOTICE("ir key map: 0x%02X -> sky blue", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_SKY_BLUE, 100, 100);
            break;

        case IR_REMOTE_CODE_RANDOM_COLOR_9:
            TAL_PR_NOTICE("ir key map: 0x%02X -> rose red", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_ROSE_RED, 100, 100);
            break;

        case IR_REMOTE_CODE_RANDOM_COLOR_10:
            TAL_PR_NOTICE("ir key map: 0x%02X -> yellow", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_ORANGE_YELLOW + 5, 100, 100);
            break;

        case IR_REMOTE_CODE_RANDOM_COLOR_11:
            TAL_PR_NOTICE("ir key map: 0x%02X -> bright blue", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_BRIGHT_BLUE, 100, 100);
            break;

        case IR_REMOTE_CODE_RANDOM_COLOR_12:
            TAL_PR_NOTICE("ir key map: 0x%02X -> pink", remote_code);
            __post_ble_remote_hsv(IR_HSV_PERCENT_PINK, 100, 100);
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
