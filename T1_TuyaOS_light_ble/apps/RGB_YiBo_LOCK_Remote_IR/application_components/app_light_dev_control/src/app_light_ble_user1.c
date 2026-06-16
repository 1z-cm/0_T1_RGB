

#include "tuya_app_config.h"
#include "ty_sys.h" 

#include "app_light_ble.h"
#include "app_light_net_indicate.h"

#if (defined (ENABLE_LIGHT_BLE_USER_REMOTE) && (ENABLE_LIGHT_BLE_USER_REMOTE))
#include "tbl_light_storage.h"
#include "tfm_timing_storage.h"
static const char *TAG = "user_remote";

#ifndef CONFIG_REMOTE_MAX_PAIR_NUM
#define CONFIG_REMOTE_MAX_PAIR_NUM              5
#endif

extern APP_LIG_BLE_FUN_CB g_app_lig_ble_cb;
void app_light_ble_user_remote_cb(remote_ctrl_event_t event, uint32_t remote_addr, uint16_t remote_code, uint16_t repeat);
remote_ctrl_cb_t ble_button_cb = app_light_ble_user_remote_cb;

typedef struct {
    uint16_t id;
    uint16_t pair_code;
}ble_remote_pair1_t;

ble_remote_pair1_t ble_remote_pair_list[CONFIG_REMOTE_MAX_PAIR_NUM] = {0};

// 锁定状态管理结构体
typedef struct {
    uint8_t locked;          // 锁定状态：0-未锁定，1-已锁定
    uint16_t locked_remote;  // 锁定遥控器的ID
}ble_remote_lock_state_t;

// 锁定状态变量
ble_remote_lock_state_t g_ble_remote_lock_state = {0};

OPERATE_RET cls_all_pair_code(void){
    TAL_PR_NOTICE("cls_all_pair_code");

    memset(ble_remote_pair_list, 0, sizeof(ble_remote_pair_list));

    // 擦除 KV 数据
    tfm_kv_uf_storage_erase_data("pair_list");

    // 重写空数组（保持一致逻辑）
    tfm_kv_uf_storage_write_data("pair_list",
                                 (UCHAR_T *)ble_remote_pair_list,
                                 sizeof(ble_remote_pair_list));
    return OPRT_OK;
}


OPERATE_RET cls_pair_code(uint16_t pair_code){
    TAL_PR_NOTICE("cls_pair_code: 0x%04x", pair_code);

    if(g_app_lig_ble_cb != NULL){
        UCHAR_T post_data[9] = {0};
        post_data[4] = BLE_REMOTE_UNBIND_INDICATE_CMD;
        g_app_lig_ble_cb(BLE_DATA_REMOTE_TYPE, NULL, post_data, 9);
    }

    for(int j=0; j<CONFIG_REMOTE_MAX_PAIR_NUM; j++){
        if(ble_remote_pair_list[j].id > 0 &&
           ble_remote_pair_list[j].pair_code == pair_code){
            ble_remote_pair_list[j].id = 0;
            ble_remote_pair_list[j].pair_code = 0;
        }
    }

    tfm_kv_uf_storage_write_data("pair_list",
                                 (UCHAR_T *)ble_remote_pair_list,
                                 sizeof(ble_remote_pair_list));

    return OPRT_OK;
}


OPERATE_RET add_pair_code(uint16_t pair_code){
    TAL_PR_NOTICE("add_pair_code: 0x%04x", pair_code);

    if(g_app_lig_ble_cb != NULL){
        UCHAR_T post_data[9] = {0};
        post_data[4] = BLE_REMOTE_BIND_INDICATE_CMD;
        g_app_lig_ble_cb(BLE_DATA_REMOTE_TYPE, NULL, post_data, 9);
    }

    uint16_t min_id = ble_remote_pair_list[0].id;
    uint16_t max_id = ble_remote_pair_list[0].id;

    uint8_t code_same = 0, code_same_index = 0;

    for(int j = 0; j < CONFIG_REMOTE_MAX_PAIR_NUM; j++){
        min_id = ble_remote_pair_list[j].id < min_id ? ble_remote_pair_list[j].id : min_id;
        max_id = ble_remote_pair_list[j].id > max_id ? ble_remote_pair_list[j].id : max_id;

        if(ble_remote_pair_list[j].pair_code == pair_code){
            code_same = 1;
            code_same_index = j;
        }
    }

    if(min_id == max_id){
        max_id = 0;
    }

    if(code_same){
        ble_remote_pair_list[code_same_index].id = max_id + 1;
    }else{
        for(int i = 0; i < CONFIG_REMOTE_MAX_PAIR_NUM; i++){
            if(ble_remote_pair_list[i].id == min_id){
                ble_remote_pair_list[i].id = max_id + 1;
                ble_remote_pair_list[i].pair_code = pair_code;
                break;
            }
        }
    }

    tfm_kv_uf_storage_write_data("pair_list",
                                 (UCHAR_T *)ble_remote_pair_list,
                                 sizeof(ble_remote_pair_list));

    return OPRT_OK;
}


uint8_t is_pair(uint16_t pair_code){
    uint16_t j = 0;
    for(j = 0; j < CONFIG_REMOTE_MAX_PAIR_NUM; j++){
        if(ble_remote_pair_list[j].id > 0 && ble_remote_pair_list[j].pair_code == pair_code){
            return 1;
        }
    }
    return 0;
}

uint8_t get_pair_num(void){
    uint16_t j = 0;
    uint16_t num = 0;
    for(j = 0; j < CONFIG_REMOTE_MAX_PAIR_NUM; j++){
        if(ble_remote_pair_list[j].id > 0){
            num++;
        }
    }
    return num;
}

OPERATE_RET read_pair_code(void){
    memset(ble_remote_pair_list, 0, sizeof(ble_remote_pair_list));

    UINT_T read_len = tfm_kv_uf_storage_read_data("pair_list",
                                                  (UCHAR_T *)ble_remote_pair_list,
                                                  sizeof(ble_remote_pair_list));

    TAL_PR_NOTICE("KV read len: %d", read_len);

    for(int j=0; j<CONFIG_REMOTE_MAX_PAIR_NUM; j++){
        TAL_PR_NOTICE("id: %d, code: %04x", 
            ble_remote_pair_list[j].id,
            ble_remote_pair_list[j].pair_code);
    }

    return OPRT_OK;
}

// 读取锁定状态
OPERATE_RET read_lock_state(void){
    memset(&g_ble_remote_lock_state, 0, sizeof(g_ble_remote_lock_state));

    UINT_T read_len = tfm_kv_uf_storage_read_data("remote_lock_state",
                                                  (UCHAR_T *)&g_ble_remote_lock_state,
                                                  sizeof(g_ble_remote_lock_state));

    TAL_PR_NOTICE("Lock state read len: %d, locked: %d, locked_remote: %04x", 
                 read_len, g_ble_remote_lock_state.locked, g_ble_remote_lock_state.locked_remote);

    return OPRT_OK;
}

// 写入锁定状态
OPERATE_RET write_lock_state(void){
    tfm_kv_uf_storage_write_data("remote_lock_state",
                                 (UCHAR_T *)&g_ble_remote_lock_state,
                                 sizeof(g_ble_remote_lock_state));

    TAL_PR_NOTICE("Lock state written: locked=%d, locked_remote=%04x", 
                 g_ble_remote_lock_state.locked, g_ble_remote_lock_state.locked_remote);

    return OPRT_OK;
}


void app_light_ble_user_remote_cb(remote_ctrl_event_t event, uint32_t remote_addr, uint16_t remote_code, uint16_t repeat){
    bk_printf("event: %d, remote_addr: %04X, remote_code: %02X, repeat: %d\n", event, remote_addr, remote_code, (repeat) & 0x7FFF);

    UCHAR_T post = 0;
    UCHAR_T post_data[9] = {0};
    static uint8_t pair_init = 0;
    
    if(pair_init == 0){
        pair_init = 1;
        read_pair_code();
        read_lock_state();
    }

    if(is_pair(remote_addr) == 1 && remote_code == 0xFF && (event == REMOTE_CTRL_PRESS_START || event == REMOTE_CTRL_PRESS_REPEAT)){
        if(tkl_system_get_millisecond() < 10000){
            cls_pair_code(remote_addr);
        }
        return;
    }

    if(is_pair(remote_addr) == 0  && (event == REMOTE_CTRL_PRESS_START || event == REMOTE_CTRL_PRESS_CLICK || event == REMOTE_CTRL_PRESS_REPEAT)){
        if(tkl_system_get_millisecond() < 10000){
            add_pair_code(remote_addr);
        }
        return;
    }

    if(is_pair(remote_addr) == 0){
        TAL_PR_NOTICE("not pair");
        return;
    }

    // 权限验证：如果设备处于锁定状态，只有锁定遥控器可以控制
    if(g_ble_remote_lock_state.locked == 1 && g_ble_remote_lock_state.locked_remote != remote_addr){
        TAL_PR_NOTICE("Device locked, only remote %04x can control", g_ble_remote_lock_state.locked_remote);
        return;
    }

    if(app_light_net_indicate_is_running()){
        app_light_net_indicate_stop();
    }

    // 参考ty_app_lig_ble_data_trigger, 对应CMD就行，如果没有的功能，需要参考ty_app_lig_trigger_dp.c自己配置数据
    post_data[4] = 0xFF;

    if(event == REMOTE_CTRL_PRESS_START
    || event == REMOTE_CTRL_PRESS_REPEAT
    || event == REMOTE_CTRL_PRESS_CLICK){
        switch (remote_code)
        {

        case 0x01:
            post_data[4] = BLE_REMOTE_SWITCH_OFF_CMD;
            break;
        case 0x02:
            if(app_light_get_switch_state() == TRUE){
                post_data[4] = BLE_REMOTE_LIG_ACTIVE_CMD;
                post_data[5] = 0x01;
            }
            break;
        case 0x03:
            post_data[4] = BLE_REMOTE_SWITCH_ON_CMD;
            break;

        case 0x0A:
       // TAL_PR_NOTICE(">>> STEP 1: Button 0x10 Pressed, preparing CMD 13");
            post_data[4] = BLE_REMOTE_LIG_SEVEN_COLOR_STEP_CMD;
            post_data[5] = 0x01; // Data[0]
            post_data[6] = 0x00; // Data[1] (ID 0)
            break;
        case 0x0B:
            post_data[4] = BLE_REMOTE_LIG_SEVEN_COLOR_STEP_CMD;
            post_data[5] = 0x01; 
            post_data[6] = 0x03; 
            break;
        case 0x0C:
            post_data[4] = BLE_REMOTE_LIG_SEVEN_COLOR_STEP_CMD;
            post_data[5] = 0x01; 
            post_data[6] = 0x05; 
            break;
        case 0x0D:
            post_data[4] = BLE_REMOTE_LIG_SEVEN_COLOR_STEP_CMD;
            post_data[5] = 0x01; 
            post_data[6] = 0x02; 
            break;
        case 0x0E:
            post_data[4] = BLE_REMOTE_LIG_SEVEN_COLOR_STEP_CMD;
            post_data[5] = 0x01; 
            post_data[6] = 0x04; 
            break;
        case 0x0F:
            post_data[4] = BLE_REMOTE_LIG_SEVEN_COLOR_STEP_CMD;
            post_data[5] = 0x01; 
            post_data[6] = 0x06; 
            break;
        case 0x06:
                // 单击：步进增加亮度
                post_data[4] = BLE_REMOTE_LIG_BRIGHT_STEP_CMD;
                post_data[5] = 0x01; // 增加操作 '+'
                post_data[6] = 0x00; // 作用于当前模式
                post_data[7] = 0x0A; // 每次步进 10%
            break;           
        case 0x09:
                // 单击：步进减少亮度
                post_data[4] = BLE_REMOTE_LIG_BRIGHT_STEP_CMD;
                post_data[5] = 0x02; // 减少操作 '-' 
                post_data[6] = 0x00; // 作用于当前模式
                post_data[7] = 0x0A; // 每次步进 10%
            break;
        case 0x10:
            post_data[4] = BLE_REMOTE_COUNTDOWN_CMD;
            post_data[5] = 0x0E; 
            post_data[6] = 0x10; //1小时
            break;
        case 0x11:
            post_data[4] = BLE_REMOTE_COUNTDOWN_CMD;
            post_data[5] = 0x1C; 
            post_data[6] = 0x20; //2小时
            break;
        case 0x13:
            post_data[4] = BLE_REMOTE_COUNTDOWN_CMD;
            post_data[5] = 0x2A; 
            post_data[6] = 0x30; //3小时
            break;
        case 0x14:
            post_data[4] = BLE_REMOTE_COUNTDOWN_CMD;
            post_data[5] = 0x38; 
            post_data[6] = 0x40; //4小时
            break;
        case 0x15:
            post_data[4] = BLE_REMOTE_LIG_SEVEN_COLOR_STEP_CMD;
            post_data[5] = 0x00; 
            break;

        // case 0x16:
        //     post_data[4] = BLE_REMOTE_LIG_SCENE_CHANGE_CMD;
        //     post_data[5] = 0x01; //固定
        //     post_data[6] = 0x03; //id
        //     break;
        // case 0x17:
        //     post_data[4] = BLE_REMOTE_LIG_SCENE_CHANGE_CMD;
        //     post_data[5] = 0x01; //固定
        //     post_data[6] = 0x04; //id
        //     break;
        // case 0x18:
        //     post_data[4] = BLE_REMOTE_LIG_SCENE_CHANGE_CMD;
        //     post_data[5] = 0x01; //固定
        //     post_data[6] = 0x05; //id
        //     break;
        case 0x12:
            post_data[4] = BLE_REMOTE_LIG_COLOR_HSV_CMD;
            post_data[5] = 0x00;
            post_data[6] = 0x00;
            post_data[7] = 0x64;
            break;
        // case 0x13:
        //     post_data[4] = BLE_REMOTE_LIG_MUSIC_CMD;
        //     post_data[5] = 0x01;
        //     post_data[6] = 0x00;
        //     break;
        case 0x16:
            post_data[4] = BLE_REMOTE_LIG_MUSIC_CMD;
            post_data[5] = 0x01;
            post_data[6] = 0x01;
            break;
        case 0x18:
            post_data[4] = BLE_REMOTE_LIG_MUSIC_CMD;
            post_data[5] = 0x01;
            post_data[6] = 0x04;
            break;
        case 0x17: // 锁定/解锁键
            if(g_ble_remote_lock_state.locked == 0){
                // 进入锁定状态
                g_ble_remote_lock_state.locked = 1;
                g_ble_remote_lock_state.locked_remote = remote_addr;
                TAL_PR_NOTICE("Remote locked by: %04x", remote_addr);
                // 锁定成功，启动快速闪烁
                ty_app_remote_lig_indicate(3);
            }else if(g_ble_remote_lock_state.locked_remote == remote_addr){
                // 解除锁定状态
                g_ble_remote_lock_state.locked = 0;
                g_ble_remote_lock_state.locked_remote = 0;
                TAL_PR_NOTICE("Remote unlocked by: %04x", remote_addr);
                // 解锁成功，启动快速闪烁
                ty_app_remote_lig_indicate(3);
            }else{
                // 非锁定遥控器尝试解锁，忽略
                TAL_PR_NOTICE("Unlock attempt from non-locked remote: %04x", remote_addr);
                return;
            }
            write_lock_state();
            break;
        case 0x04:
            post_data[4] = BLE_REMOTE_LIG_SCENE_CHANGE_CMD;
            post_data[5] = 0x00;
            break;
        case 0x05:
            post_data[4] = BLE_REMOTE_LIG_SCENE_CHANGE_CMD;
            post_data[5] = 0x02;
            break;
        // case 0x01:
        //     post_data[4] = BLE_REMOTE_LIG_MUSIC_CMD;
        //     post_data[5] = 0x02;
        //     break;
        // case 0x05:
        //     post_data[4] = BLE_REMOTE_LIG_MUSIC_CMD;
        //     post_data[5] = 0x03;
        //     break;
        // case 0x08:
        //     post_data[4] = BLE_REMOTE_LIG_MUSIC_CMD;
        //     post_data[5] = 0x04;
        //     break;
        
        // case 0x01:
        // if(app_light_get_switch_state() == TRUE){
        //     post_data[4] = BLE_REMOTE_LIG_ACTIVE_CMD;
        //     post_data[5] = 0x00;
        // }
        //     break;
        case 0x07: 
        if(app_light_get_switch_state() == TRUE){
            // 调节：情景变快 / 音乐更灵敏
            post_data[4] = app_dimmer_remote_paint_val_dynamic_music_speed_ctrl(TRUE); 
        }
            break;       
        case 0x08: 
        if(app_light_get_switch_state() == TRUE){
            // 调节：情景变慢 / 音乐欠灵敏
            post_data[4] = app_dimmer_remote_paint_val_dynamic_music_speed_ctrl(FALSE);
        }
            break;
        default:
            break;
        }

    }
    if(post_data[4] != 0xFF && g_app_lig_ble_cb != NULL){
       //bk_printf(">>> STEP 2: Sending to system cb, cmd: %d\n", post_data[4]);
        bk_printf("g_app_lig_ble_cb cmd: %d\n", post_data[4]);
        g_app_lig_ble_cb(BLE_DATA_REMOTE_TYPE, NULL, post_data, 9);
    }
}

#pragma pack(1)
typedef struct {
    uint16_t head;
    uint16_t id;
    uint8_t sn;
    uint8_t cmd;
    uint32_t _a;
    uint8_t tick;
    uint8_t _b[0]
}_ble_pack_t;
#pragma pack()
#define LONG_TICK   20
void app_light_ble_user_remote_handler(uint8_t *data, uint8_t len){
    static uint16_t last_sn = 0xFFFF;
    static uint32_t curr_code = 0xFFFFFFFF;
    static uint32_t curr_addr = 0xFFFFFFFF;
    static uint32_t curr_repeat = 0;
    static uint32_t curr_press_tick = 0;
    static uint32_t start_press_tick = 0;

    _ble_pack_t *pack = (_ble_pack_t *)data;

    if(pack->head != 0x5655){
        return;
    }

    if(pack->sn != last_sn){
        uint16_t remote_addr = pack->id;
        uint16_t remote_code = pack->cmd;
        last_sn = pack->sn;

        if(pack->tick == 1){
            if(curr_code != remote_code){
                if(ble_button_cb){
                    ble_button_cb(REMOTE_CTRL_PRESS_START, remote_addr, remote_code, 0);
                }
                curr_code = remote_code;
                curr_addr = remote_addr;
                curr_repeat = 1;
            }else{
                curr_repeat += 1;
            }
            if(curr_repeat > 1 ){
                if(ble_button_cb){
                    ble_button_cb(REMOTE_CTRL_PRESS_REPEAT, remote_addr, remote_code, curr_repeat);
                }
            }
        }else if(pack->tick == 0){
            if(curr_press_tick >= LONG_TICK){
                if(ble_button_cb){
                    ble_button_cb(REMOTE_CTRL_PRESS_LONG_UP, remote_addr, remote_code, 0);
                }
            }else{
                if(curr_repeat == 1 || curr_repeat == 0){
                    if(ble_button_cb){
                        ble_button_cb(REMOTE_CTRL_PRESS_CLICK, remote_addr, remote_code, 0);
                    }
                }else if(curr_repeat == 2){
                    if(ble_button_cb){
                        ble_button_cb(REMOTE_CTRL_PRESS_DOUBLE_CLICK, remote_addr, remote_code, curr_repeat);
                    }
                }else{
                    if(ble_button_cb){
                        ble_button_cb(REMOTE_CTRL_PRESS_REPEAT_CLICK, remote_addr, remote_code, curr_repeat);
                    }
                }
            }

            curr_code = 0xFFFFFFFF;
            curr_addr = 0xFFFFFFFF;
            curr_repeat = 0;
            curr_press_tick = 0;
            start_press_tick = 0;
        }else{
            if(remote_addr == 0xBB){
                curr_press_tick = pack->tick + 15;
            }else{
                curr_press_tick = pack->tick;
            }
            if(ble_button_cb){
                ble_button_cb(REMOTE_CTRL_PRESS_REPEAT, remote_addr, remote_code, 0x8000 | pack->tick);
            }
            if(curr_press_tick >= LONG_TICK && start_press_tick == 0){
                start_press_tick = curr_press_tick;
                if(ble_button_cb){
                    ble_button_cb(REMOTE_CTRL_PRESS_LONG_START, remote_addr, remote_code, 0);
                }
            }
        }    
    }
}

#endif