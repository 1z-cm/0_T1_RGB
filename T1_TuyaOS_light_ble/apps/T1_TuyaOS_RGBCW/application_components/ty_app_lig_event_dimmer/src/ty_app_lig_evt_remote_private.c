/**
 * @file ty_app_lig_evt_remote.c
 * @author www.tuya.com
 * @version 0.1
 * @date 2025-5-27
 *
 * @copyright Copyright (c) tuya.inc 2024
 *
 */

#include "tuya_iot_wifi_api.h"
#include "ty_app_lig_event.h"
#include "ty_sys.h"
#include "ty_app_lig_module.h"
#include "tuya_uf_db.h"
#include "tuya_app_config.h"
#include "ty_app_lig_evt_timer.h"

#include "app_dimmer_paint_method.h"
#include "app_dimmer_scene.h"
#include "app_dimmer_music.h"
#include "tal_sw_timer.h"

#if((ENABLE_LIGHT_FFC_REMOTE == 1)||(ENABLE_LIGHT_BLE_REMOTE == 1))

#include "ty_app_lig_evt_remote_private.h"

/***********************************************************
************************macro define************************
***********************************************************/
#define REMOTE_PERCENT_LIMIT(prct)    (prct > 100)?(100):(prct)

#define REMOTE_FAVORITE_NUM     4

/***********************************************************
***********************typedef define***********************
***********************************************************/

#pragma pack(1)
typedef struct{
    LIGHT_PAINT_T           paint;
    LIGHT_MODE_E            light_mode;
    APP_DIMMER_SCENE_CFG_T  scene_data;
    APP_MUSIC_TYPE_E        music_type;
    UCHAR_T                 local_music_data[(LOCAL_MUSIC_MAX_LENGTH * 2) + 1];   //strlen + \0
}REMOTE_FAVORITE_T;
#pragma pack()

typedef struct{
    LIGHT_MODE_E mode;
    LIGHT_PAINT_T paint;
}REMOTE_CUR_PAINT;

/***********************************************************
***********************variable define**********************
***********************************************************/
STATIC REMOTE_CUR_PAINT sg_before_indicate_paint = {0};
STATIC REMOTE_FAVORITE_T sg_remote_favorite[REMOTE_FAVORITE_NUM] = {0};
STATIC BOOL_T sg_favorate_init = FALSE;

//动态模式变量
STATIC TIMER_ID sg_auto_scene_timer = NULL;
STATIC BOOL_T   sg_auto_scene_running = FALSE;
STATIC BOOL_T   sg_auto_scene_pause = FALSE; 
STATIC UCHAR_T  sg_active_list_index = 4; // 场景 4-11

/***********************************************************
***********************function define**********************
***********************************************************/

#if 1
VOID_T __remote_debug(UCHAR_T *p_buf)
{
    TAL_PR_DEBUG("ffc/ble remote data:");
    for(int m = 0; m < REMOTE_DATA_LEN; m++){
        TAL_PR_DEBUG_RAW("0x%02x ", *p_buf++);
    }
    TAL_PR_DEBUG("end");
}
#endif

/**
 * @brief        读取uf数据
 *
 * @param[in]     key          存储索引
 * @param[out]    p_buf        数据缓存地址    
 * @param[in]     buf_len      缓存大小     
 * 
 * @return read_len  读取数据长度
 */
STATIC UINT_T __ty_remote_favorite_read_data(CHAR_T *key, OUT UCHAR_T *p_buf, UINT_T buf_len)
{
    OPERATE_RET ret = OPRT_OK;
    uFILE *fp = NULL;
    INT_T read_len  = 0;

    if (NULL == key || NULL == p_buf) {
        return 0;
    }

    fp = ufopen(key, "r+");
    if (NULL == fp) {
        TAL_PR_ERR("uf %s can't open", key);
        return 0;
    }

    read_len = ufread(fp, p_buf, buf_len);

    ret = ufclose(fp);
    if (OPRT_OK != ret) {
        TAL_PR_ERR("uf %s close error!", key);
        return 0;
    }

    return read_len;
}

/**
 * @brief         读取uf数据
 *
 * @param[in]     key          存储索引
 * @param[in]     p_value      数据指针
 * @param[in]     len          数据长度 
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET __ty_remote_favorite_write_data(CHAR_T *key, IN UCHAR_T *p_value, UINT_T len)
{
    OPERATE_RET ret = OPRT_OK;
    uFILE *fp = NULL;
    UINT_T offset = 0, write_cnt = 0;

    if (NULL == key || NULL == p_value) {
        return OPRT_INVALID_PARM;
    }

    fp = ufopen(key, "a+");
    if (NULL == fp) {
        return OPRT_COM_ERROR;
    }

    offset = ufseek(fp, 0, UF_SEEK_SET);
    if (0 != offset) {
        ufclose(fp);
        TAL_PR_ERR("uf %s seek err:%d!", key, offset);
        return OPRT_COM_ERROR;
    }   

    write_cnt = ufwrite(fp, p_value, len);
    if (write_cnt != len) {
        ufclose(fp);
        TAL_PR_ERR("uf %s write err", key);
        return OPRT_COM_ERROR;
    }

    ret = ufclose(fp);
    if (OPRT_OK != ret) {
        TAL_PR_ERR("uf %s close err!", key);
        return ret;
    }  

    return OPRT_OK;
}

/**
 * @brief         擦除uf数据
 *
 * @param[in]     key          存储索引
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET ty_remote_favorite_erase_data(CHAR_T *key)
{
    OPERATE_RET ret = 0;

    if (NULL == key) {
        return OPRT_INVALID_PARM;
    }

    // file don't exist
    if (!ufexist(key)) {
        return OPRT_OK;
    }

    ret = ufdelete(key);
    if (OPRT_OK != ret) {
        TAL_PR_ERR("del %s file err!", key);
        return ret;
    }

    return OPRT_OK;
}


STATIC OPERATE_RET __ty_app_lig_prepare(LIGHT_MODE_E last_mode, LIGHT_MODE_E new_mode)
{
    OPERATE_RET rt = OPRT_OK;
    if(last_mode == new_mode){
        return rt;
    }

     // 当从情景模式切换到其他模式时，停止动态模式
    if (last_mode == LIGHT_MODE_SCENE && new_mode != LIGHT_MODE_SCENE && sg_auto_scene_running && NULL != sg_auto_scene_timer) {
        tal_sw_timer_stop(sg_auto_scene_timer);
        sg_auto_scene_running = FALSE;
        TAL_PR_NOTICE("Dynamic mode stopped by mode change");
    }

#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
    app_dimmer_exit_scene();
#endif

#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT)
    app_dimmer_exit_paint();
#endif

#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
    app_dimmer_exit_music();
#endif

    rt = app_light_set_mode(new_mode);

    return rt;
}


STATIC VOID_T __ty_app_indicate_restore_cb(VOID_T)
{
    if(TRUE == app_light_get_switch_state()) {
        if(sg_before_indicate_paint.mode == LIGHT_MODE_WHITE || sg_before_indicate_paint.mode == LIGHT_MODE_COLOR){
            app_dimmer_ctrl_paint_color(&sg_before_indicate_paint.paint, 500, FALSE, FALSE);
        }else if(sg_before_indicate_paint.mode == LIGHT_MODE_SCENE){
            #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
            app_dimmer_recover_scene();
            #endif
        }else if(sg_before_indicate_paint.mode == LIGHT_MODE_MUSIC){
            #if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
            app_dimmer_recover_music();
            #endif
        }
    } else {
        #if defined(ENABLE_DIMMING_PAINT_WHITE_CONTROL) && (ENABLE_DIMMING_PAINT_WHITE_CONTROL)
        WHITE_BT_T white_data = {0, 0};
        app_dimmer_realtime_paint_white(&white_data, 500);
        #endif
    }
    return;
}

/**
 * @brief         beacon/ffc遥控器提示
 *
 * @param[in] :   cnt 提示次数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC VOID_T __ty_app_lig_indicate(UCHAR_T cnt)
{
    LIGHT_MODE_E cur_mode = LIGHT_MODE_INVALID;
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    APP_PAINT_INDICATE_T indicate = {0};

    if(cnt == 0) {
        return;
    }

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);

    cur_mode = app_light_get_running_mode();
    if(tp == LIGHT_DEV_TP_RGB){
        indicate.paint.mode = LIGHT_PAINT_MODE_COLOR;
    }else{
        indicate.paint.mode = LIGHT_PAINT_MODE_WHITE;
    }
    
    sg_before_indicate_paint.mode = cur_mode;
    app_dimmer_get_paint_color(&sg_before_indicate_paint.paint);

#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
    app_dimmer_exit_scene();
#endif

#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT)
    app_dimmer_exit_paint();
#endif

#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
    app_dimmer_pause_music();
#endif

    //set beacon indicate
    if(indicate.paint.mode == LIGHT_PAINT_MODE_WHITE){
        indicate.paint.bt.bright = 400; //b=40%
        indicate.paint.bt.temper = 1000; //t=100%
    }else{
        indicate.paint.hsv.hue = 0;//h=240
        indicate.paint.hsv.sat = 1000;//s=100%
        indicate.paint.hsv.val = 400; //v=40%
    }

    indicate.sw = app_light_get_switch_state();
    indicate.cnt = cnt;
    indicate.time_ms = 1000;//周期1s
    indicate.type = APP_PAINT_INDICATE_TYPE_BREATH;
    indicate.cb = __ty_app_indicate_restore_cb;
    app_pait_indicate_start(indicate);

    return;    
}

/**
 * @brief         beacon/ffc遥控器喜爱收藏
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_favorites(UCHAR_T *p_data, UCHAR_T len)
{
    OPERATE_RET rt = OPRT_OK;
    UCHAR_T remote_data[REMOTE_DATA_LEN] = {0};

    REMOTE_FAVORITE_T *p_favorite = NULL;
    LIGHT_MODE_E cur_mode = LIGHT_MODE_INVALID;
    UCHAR_T idx = 0;
    UINT_T read_len = 0;
    APP_MUSIC_TYPE_E music_tp  = MUSIC_TYPE_INVALID;
    
    if((NULL == p_data) || (len == 0)){
        return;
    }
    
    
    cur_mode = app_light_get_running_mode();
    memcpy(remote_data, p_data, REMOTE_DATA_LEN);
    //__remote_debug(remote_data);

    if(sg_favorate_init == FALSE){
        memset(sg_remote_favorite, 0, SIZEOF(sg_remote_favorite));
        read_len = __ty_remote_favorite_read_data(REMOTE_FAVORITE_FILE, (UCHAR_T *)sg_remote_favorite, SIZEOF(REMOTE_FAVORITE_T) * REMOTE_FAVORITE_NUM);
        if(read_len > 0){
            TAL_PR_ERR("read favorite OK");
            sg_favorate_init = TRUE;
        }else{
            //首次上电,设置默认收藏为本地情景模式
            TAL_PR_ERR("read favorite err");
            for(int i = 0; i < REMOTE_FAVORITE_NUM; i++){
                memset(&sg_remote_favorite[i].scene_data, 0, SIZEOF(APP_DIMMER_SCENE_CFG_T));
                #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
                app_dimmer_get_local_scene_default(i, &sg_remote_favorite[i].scene_data);
                #endif
                sg_remote_favorite[i].light_mode = LIGHT_MODE_SCENE;
            }
            __ty_remote_favorite_write_data(REMOTE_FAVORITE_FILE, (UCHAR_T *)sg_remote_favorite, SIZEOF(REMOTE_FAVORITE_T) * REMOTE_FAVORITE_NUM);
            sg_favorate_init = TRUE;
        }
    }

    //data[0]: 0x01:save favorite; 0x02:change favorite
    //data[1]: favorite index

    idx = remote_data[1] % REMOTE_FAVORITE_NUM;

    p_favorite = &sg_remote_favorite[idx];

    if(remote_data[0] == 0x01){
        //保存收藏
        if(cur_mode == LIGHT_MODE_MUSIC)
        {
            #if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
            music_tp = app_dimmer_get_music_type();
            if(music_tp != LOCAL_MUSIC_TYPE)
            {
                TAL_PR_NOTICE("music_type %d not support favorite", music_tp);
                return;//其他模式不支持收藏 
            }
            #else
            return;
            #endif
        }
        p_favorite->light_mode = cur_mode;
        if(cur_mode == LIGHT_MODE_WHITE || cur_mode == LIGHT_MODE_COLOR){
            memset(&p_favorite->paint, 0, SIZEOF(LIGHT_PAINT_T));
            app_dimmer_get_paint_color(&p_favorite->paint);
        }else if (cur_mode == LIGHT_MODE_SCENE){
            #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
            app_dimmer_get_scene_data(&p_favorite->scene_data);
            #endif
        }else if(cur_mode == LIGHT_MODE_MUSIC){
            #if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
            p_favorite->music_type = app_dimmer_get_music_type();
            TAL_PR_NOTICE("music_type=%d",p_favorite->music_type);
            if(p_favorite->music_type == LOCAL_MUSIC_TYPE){
                //save local music
            #if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
                DIMMER_LOCAL_MUSIC_CTRL_T local_music_cfg = {0};
                UCHAR_T *p_str = NULL;
                USHORT_T str_len = 0;

                p_str = (UCHAR_T *)tal_malloc((LOCAL_MUSIC_MAX_LENGTH * 2) + 1); //max strlen + \0
                if(NULL == p_str) {
                    return;
                }
                memset(&local_music_cfg, 0x00, SIZEOF(DIMMER_LOCAL_MUSIC_CTRL_T));
                app_dimmer_get_local_music(&local_music_cfg);
                TAL_PR_NOTICE("unit=%d", local_music_cfg.music_unit);
                rt = app_dimmer_local_music_dp_data_compose(&local_music_cfg, TRUE, p_str, &str_len);
                if (OPRT_OK != rt) {
                    tal_free(p_str);p_str = NULL;
                    return;
                }else{
                    memset(p_favorite->local_music_data, 0, SIZEOF(p_favorite->local_music_data));
                    memcpy(p_favorite->local_music_data, p_str, str_len);
                    TAL_PR_NOTICE("save strlen=%d", str_len);
                    tal_free(p_str);p_str = NULL;
                }
            #endif
            }else{
                //other
            }
            #else
            return;
            #endif
        }else{
            return;
        }

        rt = __ty_remote_favorite_write_data(REMOTE_FAVORITE_FILE, (UCHAR_T *)sg_remote_favorite, SIZEOF(REMOTE_FAVORITE_T) * REMOTE_FAVORITE_NUM);
        if(rt != OPRT_OK){
            TAL_PR_ERR("write favorite err");
        }else{
            __ty_app_lig_indicate(2);//收藏成功提示
            TAL_PR_NOTICE("write favorite OK");
        }

    }else if(remote_data[0] == 0x02){
        //切换到收藏
        TAL_PR_NOTICE("switch to mode:%d", p_favorite->light_mode);

        __ty_app_lig_prepare(cur_mode, p_favorite->light_mode);//退出当前模式,切换到下一个模式
        if(p_favorite->light_mode == LIGHT_MODE_WHITE || p_favorite->light_mode == LIGHT_MODE_COLOR){
            TAL_PR_NOTICE("rgbcw=%d,%d,%d,%d,%d", p_favorite->paint.hsv.hue, p_favorite->paint.hsv.sat, \
                            p_favorite->paint.hsv.val, p_favorite->paint.bt.bright, p_favorite->paint.bt.temper);
            LIGHT_PAINT_T p_paint_data = {0};
            memcpy(&p_paint_data, &p_favorite->paint, SIZEOF(LIGHT_PAINT_T));
            app_dimmer_ctrl_paint_color(&p_paint_data, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);
        }else if(p_favorite->light_mode == LIGHT_MODE_SCENE){
            TAL_PR_NOTICE("scene id=%d", p_favorite->scene_data.id);
            APP_DIMMER_SCENE_CFG_T p_scene_data = {0};
            memcpy(&p_scene_data, &p_favorite->scene_data, SIZEOF(APP_DIMMER_SCENE_CFG_T));
            #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
            app_dimmer_enter_scene(&p_scene_data);
            #endif
        } else if(p_favorite->light_mode == LIGHT_MODE_MUSIC){
            #if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
            TAL_PR_NOTICE("music_type=%d",p_favorite->music_type);
            if(p_favorite->music_type == LOCAL_MUSIC_TYPE){
                //change local music
                #if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
                OPERATE_RET rt = OPRT_OK;
                BOOL_T local_music_switch = FALSE;
                DIMMER_LOCAL_MUSIC_CTRL_T *p_local_music = NULL;

                p_local_music = (DIMMER_LOCAL_MUSIC_CTRL_T *)tal_malloc(SIZEOF(DIMMER_LOCAL_MUSIC_CTRL_T));
                if (NULL == p_local_music) {
                    return;
                }
                TAL_PR_NOTICE("len=%d", strlen((CHAR_T *)p_favorite->local_music_data));
                UCHAR_T p_local_music_data[(LOCAL_MUSIC_MAX_LENGTH * 2) + 1] = {0};
                memset(p_local_music_data, 0, SIZEOF(p_local_music_data));
                memcpy(p_local_music_data, p_favorite->local_music_data, SIZEOF(p_favorite->local_music_data));
                rt = app_dimmer_local_music_dp_data_ananlyse(p_local_music_data, strlen((CHAR_T *)p_local_music_data), p_local_music, &local_music_switch);
                if(OPRT_OK != rt){
                    tal_free(p_local_music);p_local_music = NULL;
                    return;
                }

                if (local_music_switch == TRUE) {
                    app_dimmer_enter_music(LOCAL_MUSIC_TYPE, p_local_music, NULL);
                }
                tal_free(p_local_music);p_local_music = NULL;
                #endif
            }else{
                //change app music
                app_dimmer_exit_music();
                #if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
                app_dimmer_set_local_music_state(FALSE);
                #endif
                app_dimmer_recover_music();
                TAL_PR_NOTICE("switch to app music");
            }
            #endif
        }
    }

    return;
}

/**
 * @brief         beacon/ffc遥控器无极调亮度
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_set_bright_stepless(UCHAR_T *p_data, UCHAR_T len)
{
    UCHAR_T remote_data[REMOTE_DATA_LEN] = {0};
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    LIGHT_MODE_E cur_mode = LIGHT_MODE_INVALID;
    LIGHT_PAINT_T paint = {0};
    UCHAR_T speed = 20;

    if((NULL == p_data) || (len == 0)){
        return;
    }
    
    memcpy(remote_data, p_data, REMOTE_DATA_LEN);

    __remote_debug(remote_data);

    //data[0]: 0x00:stepless+ start; 0x01:stepless- start; 0x02:stepless stop
    //data[1]: 0x00:current bright; 0x01:white bright
    //data[2]: speed(%)
    //data[3]: target bright(%)
    app_dimmer_get_paint_color(&paint);

    cur_mode = app_light_get_running_mode();

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(tp == LIGHT_DEV_TP_RGB){
        paint.mode = LIGHT_PAINT_MODE_COLOR;
        __ty_app_lig_prepare(cur_mode, LIGHT_MODE_COLOR);
    }else{
        if((cur_mode == LIGHT_MODE_SCENE) || (cur_mode == LIGHT_MODE_MUSIC)){
            paint.mode = LIGHT_PAINT_MODE_WHITE;
            __ty_app_lig_prepare(cur_mode, LIGHT_MODE_WHITE);
        }
    }

    app_dimmer_set_cache_paint(&paint, FALSE, FALSE);//同步调光模式

    speed = REMOTE_PERCENT_LIMIT(remote_data[2]);
    if(remote_data[0] == 0x00){
        //stepless+ start
        PAINT_METHOD_CFG_T paint_cfg = {0};
        paint_cfg.step_val = 1;
        paint_cfg.stay_time = 0;//不停留
        paint_cfg.stepless_time = 1000 * 100 / speed;//5000ms
        paint_cfg.cycle_type = PAINT_STEP_NO_CYCLE_ONE_WAY;//单向循环
        app_paint_method_register(BLE_REMOTE_NAME, CONTINUE_STEPLESS_BRIGHT, &paint_cfg);
        app_paint_continue_stepless_set_bright(BLE_REMOTE_NAME, PAINT_STEP_DIR_ADD);
    }else if(remote_data[0] == 0x01){
        //stepless- start
        PAINT_METHOD_CFG_T paint_cfg = {0};
        paint_cfg.step_val = 1;
        paint_cfg.stay_time = 0;//不停留
        paint_cfg.stepless_time = 1000 * 100 / speed;//5000ms
        paint_cfg.cycle_type = PAINT_STEP_NO_CYCLE_ONE_WAY;//单向循环
        app_paint_method_register(BLE_REMOTE_NAME, CONTINUE_STEPLESS_BRIGHT, &paint_cfg);
        app_paint_continue_stepless_set_bright(BLE_REMOTE_NAME, PAINT_STEP_DIR_SUB);
    }else if(remote_data[0] == 0x02){
        //stepless stop
        app_paint_stop_continue_set();
    }else if(remote_data[0] == 0x03)
    {//ffc 独有
        //stepless- cycle
        PAINT_METHOD_CFG_T paint_cfg = {0};
        paint_cfg.step_val = 1;
        paint_cfg.stay_time = 0;//不停留
        paint_cfg.stepless_time = 1000 * 100 / speed;//5000ms
        paint_cfg.cycle_type = PAINT_STEP_CYCLE_TWO_WAY;//双向循环
        app_paint_method_register(BLE_REMOTE_NAME, CONTINUE_STEPLESS_BRIGHT, &paint_cfg);
        app_paint_continue_stepless_set_bright(BLE_REMOTE_NAME, PAINT_STEP_DIR_SUB);
    }
}

/**
 * @brief         beacon/ffc遥控器亮度步进调节
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_set_bright(UCHAR_T *p_data, UCHAR_T len)
{
    OPERATE_RET rt = OPRT_OK;
    UCHAR_T remote_data[REMOTE_DATA_LEN] = {0};
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    LIGHT_MODE_E cur_mode = LIGHT_MODE_INVALID, set_mode = LIGHT_MODE_INVALID; 
    LIGHT_PAINT_T paint = {0};
    UCHAR_T percent = 20;

    if((NULL == p_data) || (len == 0)){
        return;
    }
    
    memcpy(remote_data, p_data, REMOTE_DATA_LEN);

    //data[0]: 0x00:fix value; 0x01:+; 0x02:-
    //data[1]: 0x00:current bright; 0x01:white bright
    //data[2]: data[0] == 0x00:bright value(%); data[0] == 0x01 or 0x02: step(%)
    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);

    if(remote_data[1] == 0x01){
        //调节白光亮度,需要切换到白光模式
        if ((tp & LIGHT_C_BIT) || (tp & LIGHT_W_BIT)) {
            set_mode = LIGHT_MODE_WHITE;
        }else{
            TAL_PR_ERR("not support white");
            return;
        }
    }

    cur_mode = app_light_get_running_mode();
    switch (cur_mode){
    case LIGHT_MODE_WHITE:
        set_mode = LIGHT_MODE_WHITE;
        break;
    case LIGHT_MODE_COLOR:
        if(set_mode == LIGHT_MODE_INVALID){
            set_mode = LIGHT_MODE_COLOR;
        }
        break;
    case LIGHT_MODE_SCENE:
        if(set_mode == LIGHT_MODE_INVALID){
            if ((tp & LIGHT_C_BIT) || (tp & LIGHT_W_BIT)) {
                set_mode = LIGHT_MODE_WHITE;
            }else if ((tp & LIGHT_R_BIT)||(tp & LIGHT_G_BIT)||(tp & LIGHT_B_BIT)) {
                set_mode = LIGHT_MODE_COLOR;
            }else{
                break;//找不到模式,不用停止场景
            }
        }
    #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
        app_dimmer_exit_scene();
    #endif
        break;
    case LIGHT_MODE_MUSIC:
        if(set_mode == LIGHT_MODE_INVALID){
            if ((tp & LIGHT_C_BIT) || (tp & LIGHT_W_BIT)) {
                set_mode = LIGHT_MODE_WHITE;
            }else if ((tp & LIGHT_R_BIT)||(tp & LIGHT_G_BIT)||(tp & LIGHT_B_BIT)) {
                set_mode = LIGHT_MODE_COLOR;
            }else{
                break;//找不到模式,不用停止音乐
            }
        }
    #if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
        app_dimmer_exit_music();
    #endif
        break;
    default:
        break;
    }

    rt = app_light_set_mode(set_mode);
    if(rt != OPRT_OK){
        TAL_PR_ERR("ble remote not ctrl");
        return;
    }
    
    app_dimmer_get_paint_color(&paint);
    paint.mode = set_mode;
    app_dimmer_set_cache_paint(&paint, FALSE, FALSE);//同步调光模式

    percent = REMOTE_PERCENT_LIMIT(remote_data[2]);
    if(remote_data[0] == 0x00){
        //fix value
        if(cur_mode == LIGHT_MODE_WHITE){
            paint.mode = LIGHT_PAINT_MODE_WHITE;
            paint.bt.bright = LIG_PERCENT_TO_INT(percent, LIGHT_COLOR_RESOLUTION);
        }else{
            paint.mode = LIGHT_PAINT_MODE_COLOR;
            paint.hsv.val = LIG_PERCENT_TO_INT(percent, LIGHT_COLOR_RESOLUTION);
        }
        app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);


    }else if(remote_data[0] == 0x01){
        //+
        PAINT_METHOD_CFG_T paint_cfg = {0};
        app_paint_method_get_cfg(BLE_REMOTE_NAME, SINGLE_STEP_BRIGHT, &paint_cfg);
        paint_cfg.step_val = LIG_PERCENT_TO_INT(percent, LIGHT_COLOR_RESOLUTION);
        app_paint_method_register(BLE_REMOTE_NAME, SINGLE_STEP_BRIGHT, &paint_cfg);
        app_paint_single_step_set_bright(BLE_REMOTE_NAME, PAINT_STEP_DIR_ADD);//执行步进调节
    }else if(remote_data[0] == 0x02){
        //-
        PAINT_METHOD_CFG_T paint_cfg = {0};
        app_paint_method_get_cfg(BLE_REMOTE_NAME, SINGLE_STEP_BRIGHT, &paint_cfg);
        paint_cfg.step_val = LIG_PERCENT_TO_INT(percent, LIGHT_COLOR_RESOLUTION);
        app_paint_method_register(BLE_REMOTE_NAME, SINGLE_STEP_BRIGHT, &paint_cfg);
        app_paint_single_step_set_bright(BLE_REMOTE_NAME, PAINT_STEP_DIR_SUB);//执行步进调节
    }else if(remote_data[0] == 0x03){//ffc 独有
        //cycle
        PAINT_METHOD_CFG_T paint_cfg = {0};
        app_paint_method_get_cfg(BLE_REMOTE_NAME, SINGLE_STEP_BRIGHT, &paint_cfg);
        paint_cfg.step_val = LIG_PERCENT_TO_INT(percent, LIGHT_COLOR_RESOLUTION);
        paint_cfg.stay_time = 0;//不停留
        paint_cfg.cycle_type = PAINT_STEP_CYCLE_ONE_WAY;//单向循环
        paint_cfg.is_bright_follow = 1;
        app_paint_method_register(BLE_REMOTE_NAME, SINGLE_STEP_BRIGHT, &paint_cfg);
        app_paint_single_step_set_bright(BLE_REMOTE_NAME, PAINT_STEP_DIR_ADD);//执行步进调节
    }

    return;
}

/**
 * @brief         beacon/ffc遥控器色温步进调节
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_set_tempr(UCHAR_T *p_data, UCHAR_T len, LIGHT_REMOTE_CTRL_TYPE remote_type)
{
    OPERATE_RET rt = OPRT_OK;
    UCHAR_T remote_data[REMOTE_DATA_LEN] = {0};
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    LIGHT_MODE_E cur_mode = LIGHT_MODE_INVALID; 
    LIGHT_PAINT_T paint = {0};
    UCHAR_T percent = 20;

    if((NULL == p_data) || (len == 0)){
        return;
    }
    
    memcpy(remote_data, p_data, REMOTE_DATA_LEN);

    __remote_debug(remote_data);

    //data[0]: 0x00:fix value; 0x01:+; 0x02:-; 0x03:cycle
    //data[1]: data[0] == 0x00:bright value(%); data[0] == 0x01 or 0x02: step(%)
    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(tp == LIGHT_DEV_TP_RGB){
        //三路灯不支持色温调节
        TAL_PR_ERR("tempr is not support");
        return;
    }

    cur_mode = app_light_get_running_mode();

    rt = __ty_app_lig_prepare(cur_mode, LIGHT_MODE_WHITE);
    if(rt != OPRT_OK){
        TAL_PR_ERR("ble remote not ctrl");
        return;
    }

    app_dimmer_get_paint_color(&paint);
    paint.mode = LIGHT_PAINT_MODE_WHITE;//同步调光模式

    if(!(tp & LIGHT_W_BIT)){
        //前面三路灯判断已经确认支持c/w
        //这里判断不支持色温,只切换到白光模式,不做步进调色温
        app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);
        TAL_PR_ERR("not tempr step");
        return;
    }

    app_dimmer_set_cache_paint(&paint, FALSE, FALSE);//缓存调光模式

    if(remote_type == FFC_REMOTE)
    {
        percent = REMOTE_PERCENT_LIMIT(remote_data[2]); 
    }else if(remote_type == BLE_REMOTE)
    {
        percent = REMOTE_PERCENT_LIMIT(remote_data[1]);
    }

    if(remote_data[0] == 0x00){
        //fix value
        if(cur_mode == LIGHT_MODE_WHITE){
            paint.mode = LIGHT_PAINT_MODE_WHITE;
            paint.bt.bright = LIG_PERCENT_TO_INT(percent, LIGHT_COLOR_RESOLUTION);
        }else{
            paint.mode = LIGHT_PAINT_MODE_COLOR;
            paint.hsv.val = LIG_PERCENT_TO_INT(percent, LIGHT_COLOR_RESOLUTION);
        }
        app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);

    }else if(remote_data[0] == 0x01){
        //+
        PAINT_METHOD_CFG_T paint_cfg = {0};
        app_paint_method_get_cfg(BLE_REMOTE_NAME, SINGLE_STEP_TEMPER, &paint_cfg);
        paint_cfg.step_val = LIG_PERCENT_TO_INT(percent, LIGHT_COLOR_RESOLUTION);
        paint_cfg.cycle_type = PAINT_STEP_NO_CYCLE_ONE_WAY;//不循环
        paint_cfg.is_bright_follow = 1;
        app_paint_method_register(BLE_REMOTE_NAME, SINGLE_STEP_TEMPER, &paint_cfg);
        app_paint_single_step_set_temper(BLE_REMOTE_NAME, PAINT_STEP_DIR_ADD);//执行步进调节
    }else if(remote_data[0] == 0x02){
        //-
        PAINT_METHOD_CFG_T paint_cfg = {0};
        app_paint_method_get_cfg(BLE_REMOTE_NAME, SINGLE_STEP_TEMPER, &paint_cfg);
        paint_cfg.step_val = LIG_PERCENT_TO_INT(percent, LIGHT_COLOR_RESOLUTION);
        paint_cfg.cycle_type = PAINT_STEP_NO_CYCLE_ONE_WAY;//不循环
        paint_cfg.is_bright_follow = 1;
        app_paint_method_register(BLE_REMOTE_NAME, SINGLE_STEP_TEMPER, &paint_cfg);
        app_paint_single_step_set_temper(BLE_REMOTE_NAME, PAINT_STEP_DIR_SUB);//执行步进调节
    }else if(remote_data[0] == 0x03){
        //cycle
        PAINT_METHOD_CFG_T paint_cfg = {0};
        app_paint_method_get_cfg(BLE_REMOTE_NAME, SINGLE_STEP_TEMPER, &paint_cfg);
        paint_cfg.step_val = LIG_PERCENT_TO_INT(percent, LIGHT_COLOR_RESOLUTION);
        paint_cfg.stay_time = 0;//不停留
        paint_cfg.cycle_type = PAINT_STEP_CYCLE_ONE_WAY;//单向循环
        paint_cfg.is_bright_follow = 1;
        app_paint_method_register(BLE_REMOTE_NAME, SINGLE_STEP_TEMPER, &paint_cfg);
        app_paint_single_step_set_temper(BLE_REMOTE_NAME, PAINT_STEP_DIR_ADD);//执行步进调节
    }

    return;
}

/**
 * @brief         beacon/ffc遥控器七彩步进调节
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_set_seven_color(UCHAR_T *p_data, UCHAR_T len)
{
    UCHAR_T remote_data[REMOTE_DATA_LEN] = {0};
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    LIGHT_MODE_E cur_mode = LIGHT_MODE_INVALID; 
    LIGHT_PAINT_T paint = {0};
    UCHAR_T id = 0;
    STATIC UCHAR_T color_num = 0;
    UINT_T time_ms = 0;//ms
    USHORT_T sevent_color_list[7][3] = {
        {  0, 1000, 1000},//红
        { 30, 1000, 1000},//橙
        { 60, 1000, 1000},//黄
        {120, 1000, 1000},//绿
        {180, 1000, 1000},//青
        {240, 1000, 1000},//蓝
        {300, 1000, 1000}//紫
    };

    if((NULL == p_data) || (len == 0)){
        return;
    }
    
    memcpy(remote_data, p_data, REMOTE_DATA_LEN);

    __remote_debug(remote_data);

    //data[0]: 0x00:++; 0x01:fix id; 0x02:stepless stop; 0x03:stepless start;
    //data[1]: data[0] == 0: null; data[0] == 0x01:fix id 0~6; data[0] == 0x02 or 0x03: speed(%)
    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_R_BIT) || !(tp & LIGHT_G_BIT) || !(tp & LIGHT_B_BIT)){
        TAL_PR_ERR("color is not support");
        return;
    }

    cur_mode = app_light_get_running_mode();
    __ty_app_lig_prepare(cur_mode, LIGHT_MODE_COLOR);

    app_dimmer_get_paint_color(&paint);

    if(remote_data[0] == 0x00){
        //++
        paint.mode = LIGHT_PAINT_MODE_COLOR;
        paint.hsv.hue = sevent_color_list[color_num%7][0];
        paint.hsv.sat = sevent_color_list[color_num%7][1];
        paint.hsv.val = sevent_color_list[color_num%7][2];

        app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);

        color_num++;
    }else if(remote_data[0] == 0x01){
        //fix id
        id = remote_data[1] % 7;
        paint.mode = LIGHT_PAINT_MODE_COLOR;
        paint.hsv.hue = sevent_color_list[id][0];
        paint.hsv.sat = sevent_color_list[id][1];
        paint.hsv.val = sevent_color_list[id][2];
        app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);
    }else if(remote_data[0] == 0x02){
        //stepless stop
        app_paint_stop_continue_set();
    }else if(remote_data[0] == 0x03){
        PAINT_METHOD_CFG_T paint_cfg = {0};
        time_ms = 1000 * 100 / remote_data[1];
        app_paint_method_get_cfg(BLE_REMOTE_NAME, CONTINUE_STEPLESS_HUE, &paint_cfg);
        paint_cfg.step_val = 1;
        paint_cfg.stay_time = 0;//不停留
        paint_cfg.stepless_time = time_ms;
        paint_cfg.cycle_type = PAINT_STEP_CYCLE_TWO_WAY;//双向循环
        paint_cfg.is_bright_follow = 1;
        app_paint_method_register(BLE_REMOTE_NAME, CONTINUE_STEPLESS_HUE, &paint_cfg);
        app_paint_continue_stepless_set_hue(BLE_REMOTE_NAME, paint_cfg.dir);
    }

    return;
}

/**
 * @brief         ffc遥控器彩光设置
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC VOID_T __ty_app_ffc_lig_set_hsv(UCHAR_T *remote_data)
{
    LIGHT_PAINT_T paint_cur = {0};
    LIGHT_PAINT_T paint = {0};
    USHORT_T hsv_change;
    USHORT_T step_val = 0;

    if(NULL == remote_data){
        return;
    }
    //目前只支持h步进 默认不循环 
    app_dimmer_get_paint_color(&paint_cur);

    hsv_change = paint_cur.hsv.hue;

    TAL_PR_DEBUG("before hsv hue=%d sat=%d val=%d", paint_cur.hsv.hue, paint_cur.hsv.sat, paint_cur.hsv.val);

    step_val = LIGHT_COLOR_HUE_MAX * remote_data[1] / 100;

    TAL_PR_DEBUG("step_val %d ",step_val);
    if (remote_data[0] == 0x01) {//HSV_TYPE +
        hsv_change = (hsv_change + step_val > LIGHT_COLOR_HUE_MAX) ? LIGHT_COLOR_HUE_MAX:(hsv_change + step_val);
    } else if(remote_data[0] == 0x02) {//HSV_TYPE -
        hsv_change = (hsv_change - step_val < 0) ? 0 : (hsv_change - step_val);
    } else {
        return;
    }

    paint.mode = LIGHT_PAINT_MODE_COLOR;
    paint.hsv.hue = hsv_change;
    paint.hsv.sat = paint_cur.hsv.sat;
    paint.hsv.val = paint_cur.hsv.val;

    TAL_PR_DEBUG("after hsv hue=%d sat=%d val=%d", paint.hsv.hue, paint.hsv.sat, paint.hsv.val);

    app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);

    return;
}

/**
 * @brief         beacon遥控器彩光设置
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC VOID_T __ty_app_ble_lig_set_hsv(UCHAR_T *remote_data)
{
    COLOR_HSV_T hsv = {0};
    LIGHT_PAINT_T paint = {0};
    
    if(NULL == remote_data){
        return;
    }

    //data[0]: 0%-100% H百分比值
    //data[1]: 0%-100% S百分比值
    //data[2]: 1%-100% V百分比值
    hsv.hue = REMOTE_PERCENT_LIMIT(remote_data[0]) * 360 / 100;
    hsv.sat = REMOTE_PERCENT_LIMIT(remote_data[1]) * 10;
    hsv.val = REMOTE_PERCENT_LIMIT(remote_data[2]) * 10;

    TAL_PR_NOTICE("after hsv hue=%d sat=%d val=%d", hsv.hue, hsv.sat, hsv.val);
    
    paint.mode = LIGHT_PAINT_MODE_COLOR;
    paint.hsv.hue = hsv.hue;
    paint.hsv.sat = hsv.sat;
    paint.hsv.val = hsv.val;
    app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);

    return;
}

/**
 * @brief         beacon/ffc遥控器彩光设置
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_set_hsv(UCHAR_T *p_data, UCHAR_T len, LIGHT_REMOTE_CTRL_TYPE remote_type)
{
    UCHAR_T remote_data[REMOTE_DATA_LEN] = {0};
    LIGHT_MODE_E cur_mode = LIGHT_MODE_INVALID;
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGBCW;

    if((NULL == p_data) || (len == 0)){
        return;
    }

    memcpy(remote_data, p_data, REMOTE_DATA_LEN);

    __remote_debug(remote_data);

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if((LIGHT_DEV_TP_C == tp) || (LIGHT_DEV_TP_CW == tp)) {
        //1/2路灯不支持彩光调节
        TAL_PR_ERR("1/2 ways not support hsv");
        return;
    }

    cur_mode = app_light_get_running_mode();

    __ty_app_lig_prepare(cur_mode, LIGHT_MODE_COLOR);

    if(remote_type == BLE_REMOTE)
    {
        __ty_app_ble_lig_set_hsv(remote_data);
    }else if(remote_type == FFC_REMOTE)
    {
        __ty_app_ffc_lig_set_hsv(remote_data);
    }

    return;
}


/**
 * @brief         beacon/ffc遥控器切换情景
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_change_scene(UCHAR_T *p_data, UCHAR_T len)
{
    UCHAR_T remote_data[REMOTE_DATA_LEN] = {0};
    LIGHT_MODE_E cur_mode = LIGHT_MODE_INVALID;

    if((NULL == p_data) || (len == 0)){
        return;
    }
    
    //data[0]: 0x00:scene+  0x01:fix scene
    //data[1]: data[0] == 0x01:scene id
    memcpy(remote_data, p_data, REMOTE_DATA_LEN);
    
    __remote_debug(remote_data);

    // 停止动态模式
    if (sg_auto_scene_running && NULL != sg_auto_scene_timer) {
        tal_sw_timer_stop(sg_auto_scene_timer);
        sg_auto_scene_running = FALSE;
        TAL_PR_NOTICE("Dynamic mode stopped by manual scene selection");
    }

    cur_mode = app_light_get_running_mode();

    __ty_app_lig_prepare(cur_mode, LIGHT_MODE_SCENE);
    
    if(remote_data[0] == 0x00){
        #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
        app_dimmer_change_default_scene(TRUE);
        #endif
    }
    else if(remote_data[0] == 0x02){
        #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
        app_dimmer_change_default_scene(FALSE);
        #endif
    }
    else if(remote_data[0] == 0x01){
        #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
        app_dimmer_change_default_scene_id(remote_data[1]);
        #endif
    }

    return;
}



//音乐模式
VOID_T ty_app_remote_lig_music(UCHAR_T *p_data, UCHAR_T len)
{
  if(app_light_get_switch_state() == TRUE){
    UCHAR_T remote_data[REMOTE_DATA_LEN] = {0};
    LIGHT_MODE_E cur_mode = app_light_get_running_mode();
    BOOL_T is_music_running = app_dimmer_music_is_running();
    BOOL_T need_sync = FALSE; // 标记是否需要上报状态

    if((NULL == p_data) || (len == 0)){
        return;
    }

    memcpy(remote_data, p_data, REMOTE_DATA_LEN);
    __remote_debug(remote_data); 

    TAL_PR_NOTICE("Remote Music Ctrl: Action=0x%02X, Data=0x%02X, CurMode=%d", remote_data[0], remote_data[1], cur_mode);

    // 1. 模式切换预处理
    if (cur_mode != LIGHT_MODE_MUSIC) {
        __ty_app_lig_prepare(cur_mode, LIGHT_MODE_MUSIC);
        is_music_running = FALSE;
    }

    // 2. 暂停/恢复 (0x02)
    if (remote_data[0] == 0x02) {
        if (is_music_running) {
            app_dimmer_pause_music();
            TAL_PR_NOTICE("BLE Remote: Pausing Music Mode.");
        } else {
            app_dimmer_recover_music();
            TAL_PR_NOTICE("BLE Remote: Resuming Music Mode.");
        }
        // 标记需要同步状态到 App
        need_sync = TRUE; 
    }

    // 3. 确保音乐启动 (针对模式切换和灵敏度)
    if (remote_data[0] != 0x02 && !is_music_running) {
        app_dimmer_recover_music();
        is_music_running = TRUE;
        need_sync = TRUE; // 状态改变，需要同步
    }

    // 4. 功能分发
    #if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
    
    if (remote_data[0] == 0x00) {
        // 切换下一个模式
        app_dimmer_change_local_music_mode(TRUE);
        need_sync = TRUE;
    }
    else if (remote_data[0] == 0x01) {
        // 指定模式
        app_dimmer_enter_selected_local_music_mode(remote_data[1]);
        need_sync = TRUE;
    }
    else if (remote_data[0] == 0x03) {
        // 灵敏度 +
        app_dimmer_local_music_change_sensi(DIMMER_LOCAL_MUSIC_SENSI_ADD);
        need_sync = TRUE;
    }
    else if (remote_data[0] == 0x04) {
        // 灵敏度 -
        app_dimmer_local_music_change_sensi(DIMMER_LOCAL_MUSIC_SENSI_SUB);
        need_sync = TRUE;
    }
    
    #endif

    // 5. 统一上报状态给 App (关键步骤)
    if (need_sync == TRUE) {
        // 这里调用同步函数，强制将当前的音乐状态(开关、模式、灵敏度等)打包上报给云端/App
        app_dimmer_music_syn(); 
        TAL_PR_NOTICE("BLE Remote: Sync Music State to App");
    }

    return;
  } 
}
// //动态模式
// // --- 变量定义 ---
// // --- 变量定义 ---
// STATIC TIMER_ID sg_auto_scene_timer = NULL;
// STATIC BOOL_T   sg_auto_scene_running = FALSE;
// STATIC BOOL_T   sg_auto_scene_pause = FALSE; 
// STATIC UCHAR_T  sg_active_list_index = 4; // 场景 4-11

// 引用刚才在 app_dimmer_scene.c 里新加的函数
extern VOID_T app_dimmer_scene_jump_to_index(UCHAR_T index);

/**
 * @brief 定时器回调：每10秒自动跳下一个
 */
STATIC VOID_T __ty_app_auto_scene_loop_cb(UINT_T timer_id, PVOID_T p_args)
{
    if(app_light_get_switch_state() == TRUE){
    if (TRUE == sg_auto_scene_pause) return; // 暂停时不执行切换

    if (LIGHT_MODE_SCENE != app_light_get_running_mode()) {
        tal_sw_timer_stop(sg_auto_scene_timer);
        sg_auto_scene_running = FALSE;
        return;
    }

    sg_active_list_index++;
    if (sg_active_list_index == 8) {
        sg_active_list_index = 9;
    }

    if (sg_active_list_index > 11 || sg_active_list_index < 4) {
        sg_active_list_index = 4;
    }

    // 调用新接口切换灯光
    app_dimmer_scene_jump_to_index(sg_active_list_index);

  }
}

/**
 * @brief 动态模式暂停和恢复核心处理
 */
// VOID_T ty_app_remote_lig_active(UCHAR_T *p_data, UCHAR_T len)
// {
//     UCHAR_T remote_data[REMOTE_DATA_LEN] = {0};
//     memcpy(remote_data, p_data, REMOTE_DATA_LEN);

//     if (remote_data[0] == 0x01) { 
//         // --- 启动流程 ---
//         __ty_app_lig_prepare(app_light_get_running_mode(), LIGHT_MODE_SCENE);
        
//         sg_active_list_index = 4;
//         sg_auto_scene_pause = FALSE;
//         sg_auto_scene_running = TRUE;

//         if (NULL == sg_auto_scene_timer) {
//             tal_sw_timer_create(__ty_app_auto_scene_loop_cb, NULL, &sg_auto_scene_timer);
//         }
//         tal_sw_timer_start(sg_auto_scene_timer, 10000, TAL_TIMER_CYCLE);
        
//         // 启动瞬间立刻亮起场景 4
//         app_dimmer_scene_jump_to_index(sg_active_list_index);

//     } else if (remote_data[0] == 0x00) { 
//         // --- 0x00: 暂停(切白光) / 恢复(回场景) ---
//         if (TRUE == sg_auto_scene_running) {
//             if (FALSE == sg_auto_scene_pause) {
//                 // 执行退出暂停
//                 sg_auto_scene_pause = TRUE;
//                 // 切换到白光，视觉上“退出”场景
//                 __ty_app_lig_prepare(LIGHT_MODE_SCENE, LIGHT_MODE_WHITE);
//                 TAL_PR_NOTICE("Paused at Index %d, Exit to White", sg_active_list_index);
//             } else {
//                 // 执行恢复
//                 sg_auto_scene_pause = FALSE;
//                 // 切回场景模式
//                 __ty_app_lig_prepare(LIGHT_MODE_WHITE, LIGHT_MODE_SCENE);
//                 // 立即恢复到刚才记忆的场景索引
//                 app_dimmer_scene_jump_to_index(sg_active_list_index);
//                 TAL_PR_NOTICE("Resume to Scene Index %d", sg_active_list_index);
//             }
//         }
//     }
// }
// ========================================================
// 动态模式核心逻辑 (替换原有的 ty_app_remote_lig_active)
// ========================================================
VOID_T ty_app_remote_lig_active(UCHAR_T *p_data, UCHAR_T len)
{
    UCHAR_T remote_data[REMOTE_DATA_LEN] = {0};
    memcpy(remote_data, p_data, REMOTE_DATA_LEN);

    if (remote_data[0] == 0x01) { 
        // --- 启动流程 ---
        __ty_app_lig_prepare(app_light_get_running_mode(), LIGHT_MODE_SCENE);
        
        sg_active_list_index = 4;
        sg_auto_scene_pause = FALSE;
        sg_auto_scene_running = TRUE;

        if (NULL == sg_auto_scene_timer) {
            tal_sw_timer_create(__ty_app_auto_scene_loop_cb, NULL, &sg_auto_scene_timer);
        }
        tal_sw_timer_start(sg_auto_scene_timer, 10000, TAL_TIMER_CYCLE);
        
        // 启动瞬间立刻亮起场景 4
        app_dimmer_scene_jump_to_index(sg_active_list_index);

    } else if (remote_data[0] == 0x00) { 
        // --- 0x00: 暂停(切彩光) / 恢复(回场景) ---
        if (TRUE == sg_auto_scene_running) {
            if (FALSE == sg_auto_scene_pause) {
                // 执行退出暂停
                sg_auto_scene_pause = TRUE;
                // 切换到白光，视觉上“退出”场景
                __ty_app_lig_prepare(LIGHT_MODE_SCENE, LIGHT_MODE_COLOR);
                TAL_PR_NOTICE("Paused at Index %d, Exit to White", sg_active_list_index);
            } else {
                // 执行恢复
                sg_auto_scene_pause = FALSE;
                // 切回场景模式
                __ty_app_lig_prepare(LIGHT_MODE_WHITE, LIGHT_MODE_SCENE);
                // 立即恢复到刚才记忆的场景索引
                app_dimmer_scene_jump_to_index(sg_active_list_index);
                TAL_PR_NOTICE("Resume to Scene Index %d", sg_active_list_index);
            }
        }
    }
}

/**
 * @brief         遥控器一键循环切换冷暖光 (纯暖 -> 中性 -> 纯冷)
 */
VOID_T ty_app_remote_lig_tempr_toggle(UCHAR_T *p_data, UCHAR_T len)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    LIGHT_MODE_E cur_mode = app_light_get_running_mode();
    LIGHT_PAINT_T paint = {0};
    
    // 用静态变量记住当前在哪个状态 (0:纯暖, 1:中性, 2:纯冷)
    static UCHAR_T tempr_step = 0; 

    // 1. 安全检查：确认硬件配置了 C/W 通道
    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_W_BIT) && !(tp & LIGHT_C_BIT)){
        TAL_PR_ERR("Hardware does not support C/W!");
        return;
    }

    // 2. 强制切换到白光模式
    // extern OPERATE_RET __ty_app_lig_prepare(LIGHT_MODE_E last_mode, LIGHT_MODE_E new_mode);
    __ty_app_lig_prepare(cur_mode, LIGHT_MODE_WHITE);

    // 获取当前灯光参数（主要为了保持用户调好的亮度不变）
    app_dimmer_get_paint_color(&paint);
    paint.mode = LIGHT_PAINT_MODE_WHITE;

    // 3. 核心切换逻辑：涂鸦的 temper 范围是 0~1000
    if (tempr_step == 0) {
        paint.bt.temper = 1000; // 纯冷光 (只亮冷色灯珠)
        tempr_step = 1;
    } else if (tempr_step == 1) {
        paint.bt.temper = 500;  // 中性光 (冷暖灯珠按 50% 混合)
        tempr_step = 2;
    } else {
        paint.bt.temper = 0;    // 纯暖光 (只亮暖色灯珠)
        tempr_step = 0;
    }

    // 4. 执行变化
    app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);
    TAL_PR_NOTICE(">>> Tempr Toggled to: %d", paint.bt.temper);
}

/**
 * @brief         beacon/ffc遥控器无极调色温
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_set_tempr_stepless(UCHAR_T *p_data, UCHAR_T len, LIGHT_REMOTE_CTRL_TYPE remote_type)
{
    OPERATE_RET rt = OPRT_OK;
    UCHAR_T remote_data[REMOTE_DATA_LEN] = {0};
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    LIGHT_MODE_E cur_mode = LIGHT_MODE_INVALID; 
    LIGHT_PAINT_T paint = {0};
    UCHAR_T speed = 20;

    if((NULL == p_data) || (len == 0)){
        return;
    }
    
    memcpy(remote_data, p_data, REMOTE_DATA_LEN);

    __remote_debug(remote_data);

    //data[0]: 0x00:stepless+ start; 0x01:stepless- start; 0x02:stepless stop; 0x03:stepless cycle
    //data[1]: speed(%)
    //data[2]: target tempr(%)

    cur_mode = app_light_get_running_mode();

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(tp == LIGHT_DEV_TP_RGB){
        TAL_PR_ERR("not support tempr");
        return;
    }

    rt = __ty_app_lig_prepare(cur_mode, LIGHT_MODE_WHITE);
    if(rt != OPRT_OK){
        TAL_PR_ERR("ble remote not ctrl");
        return;
    }

    app_dimmer_get_paint_color(&paint);
    paint.mode = LIGHT_PAINT_MODE_WHITE;//同步调光模式

    if(!(tp & LIGHT_W_BIT)){
        //前面三路灯判断已经确认支持c/w
        //这里判断不支持色温,只切换到白光模式,不做无极调色温
        app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);
        TAL_PR_ERR("not tempr stepless");
        return;
    }

    app_dimmer_set_cache_paint(&paint, FALSE, FALSE);//同步调光模式
    
    if(FFC_REMOTE == remote_type)
    {
        speed = REMOTE_PERCENT_LIMIT(remote_data[2]);
    }else
    {
        speed = REMOTE_PERCENT_LIMIT(remote_data[1]);
    }

    if(remote_data[0] == 0x00){
        //stepless+ start
        PAINT_METHOD_CFG_T paint_cfg = {0};
        paint_cfg.step_val = 1;
        paint_cfg.stay_time = 0;//不停留
        paint_cfg.stepless_time = 1000 * 100 / speed;//5000ms
        paint_cfg.cycle_type = PAINT_STEP_NO_CYCLE_ONE_WAY;//不循环
        paint_cfg.is_bright_follow = 1;
        app_paint_method_register(BLE_REMOTE_NAME, CONTINUE_STEPLESS_TEMPER, &paint_cfg);
        app_paint_continue_stepless_set_temper(BLE_REMOTE_NAME, PAINT_STEP_DIR_ADD);
    }else if(remote_data[0] == 0x01){
        //stepless- start
        PAINT_METHOD_CFG_T paint_cfg = {0};
        paint_cfg.step_val = 1;
        paint_cfg.stay_time = 0;//不停留
        paint_cfg.stepless_time = 1000 * 100 / speed;//5000ms
        paint_cfg.cycle_type = PAINT_STEP_NO_CYCLE_ONE_WAY;//不循环
        paint_cfg.is_bright_follow = 1;
        app_paint_method_register(BLE_REMOTE_NAME, CONTINUE_STEPLESS_TEMPER, &paint_cfg);
        app_paint_continue_stepless_set_temper(BLE_REMOTE_NAME, PAINT_STEP_DIR_SUB);
    }else if(remote_data[0] == 0x02){
        //stepless stop
        app_paint_stop_continue_set();
    }else if(remote_data[0] == 0x03){
        //stepless cycle start
        PAINT_METHOD_CFG_T paint_cfg = {0};
        paint_cfg.step_val = 1;
        paint_cfg.stay_time = 0;//不停留
        paint_cfg.stepless_time = 1000 * 100 / speed;//5000ms
        paint_cfg.cycle_type = PAINT_STEP_CYCLE_TWO_WAY;//双向循环
        paint_cfg.is_bright_follow = 1;
        app_paint_method_register(BLE_REMOTE_NAME, CONTINUE_STEPLESS_TEMPER, &paint_cfg);
        app_paint_continue_stepless_set_temper(BLE_REMOTE_NAME, PAINT_STEP_DIR_MAX);
    }
    return;
}

/**
 * @brief         beacon/ffc遥控器夜灯
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_night(UCHAR_T *p_data, UCHAR_T len, LIGHT_REMOTE_CTRL_TYPE remote_type)
{
    OPERATE_RET rt = OPRT_OK;
    UCHAR_T remote_data[REMOTE_DATA_LEN] = {0};
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    LIGHT_MODE_E cur_mode = LIGHT_MODE_INVALID;
    LIGHT_PAINT_T paint = {0};
    UCHAR_T bright_percent = 0;
    UCHAR_T tempr_percent = 0;

    if((NULL == p_data) || (len == 0)){
        return;
    }

    //data[0]: bright value(%)
    //data[1]: tempr value(%)
    memcpy(remote_data, p_data, REMOTE_DATA_LEN);

    __remote_debug(remote_data);

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);

    cur_mode = app_light_get_running_mode();

    rt = __ty_app_lig_prepare(cur_mode, LIGHT_MODE_WHITE);
    if(rt != OPRT_OK){
        TAL_PR_ERR("not support white");
        return;
    }
    if(BLE_REMOTE == remote_type)
    {
        bright_percent = REMOTE_PERCENT_LIMIT(remote_data[0]);
        tempr_percent = REMOTE_PERCENT_LIMIT(remote_data[1]);
    }else if(FFC_REMOTE == remote_type){
        bright_percent = REMOTE_PERCENT_LIMIT(remote_data[1]);
        tempr_percent = REMOTE_PERCENT_LIMIT(remote_data[2]);
    }
    //bright
    paint.bt.bright = LIG_PERCENT_TO_INT(bright_percent, LIGHT_COLOR_RESOLUTION);
    //tempr
    paint.bt.temper = LIG_PERCENT_TO_INT(tempr_percent, LIGHT_COLOR_RESOLUTION);

    paint.mode = LIGHT_PAINT_MODE_WHITE;

    app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);
}

/**
 * @brief         beacon/ffc遥控器倒计时
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_remote_countdown(UCHAR_T *p_data, UCHAR_T len)
{
    UCHAR_T remote_data[REMOTE_DATA_LEN] = {0};
    UINT_T time_s = 0;

    if((NULL == p_data) || (len == 0)){
        return;
    }
    
    //data[0]: HIGHT
    //data[1]: LOW

    memcpy(remote_data, p_data, REMOTE_DATA_LEN);

    __remote_debug(remote_data);

    time_s = (remote_data[0] << 8) | remote_data[1];

#if defined(ENABLE_LIGHT_TM_COUNT_DOWN) && (ENABLE_LIGHT_TM_COUNT_DOWN) 

    if(time_s == 0){
        app_light_stop_count_down_timer();
        __ty_app_lig_indicate(2);
    }else{
        app_light_start_count_down_timer(time_s);
        __ty_app_lig_indicate(1);
    }
#endif

    return;
}

/**
 * @brief         beacon/ffc遥控器提示
 *
 * @param[in] :   cnt 提示次数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_lig_indicate(UCHAR_T cnt)
{
    LIGHT_MODE_E cur_mode = LIGHT_MODE_INVALID;
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    APP_PAINT_INDICATE_T indicate = {0};

    if(cnt == 0) {
        return;
    }

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);

    cur_mode = app_light_get_running_mode();
    if(tp == LIGHT_DEV_TP_RGB){
        indicate.paint.mode = LIGHT_PAINT_MODE_COLOR;
    }else{
        indicate.paint.mode = LIGHT_PAINT_MODE_WHITE;
    }
    
    sg_before_indicate_paint.mode = cur_mode;
    app_dimmer_get_paint_color(&sg_before_indicate_paint.paint);

#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
    app_dimmer_exit_scene();
#endif

#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT)
    app_dimmer_exit_paint();
#endif

#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
    app_dimmer_pause_music();
#endif

    //set beacon indicate
    if(indicate.paint.mode == LIGHT_PAINT_MODE_WHITE){
        indicate.paint.bt.bright = 400; //b=40%
        indicate.paint.bt.temper = 1000; //t=100%
    }else{
        indicate.paint.hsv.hue = 0;//h=240
        indicate.paint.hsv.sat = 1000;//s=100%
        indicate.paint.hsv.val = 400; //v=40%
    }

    indicate.sw = app_light_get_switch_state();
    indicate.cnt = cnt;
    indicate.time_ms = 1000;//周期1s
    indicate.type = APP_PAINT_INDICATE_TYPE_BREATH;
    indicate.cb = __ty_app_indicate_restore_cb;
    app_pait_indicate_start(indicate);

    return;    
}

VOID_T ty_app_remote_lig_set_hsv_stepless(UCHAR_T *p_data, UCHAR_T len)
{
    UCHAR_T remote_data[REMOTE_DATA_LEN] = {0};
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    LIGHT_MODE_E cur_mode = LIGHT_MODE_INVALID; 
    LIGHT_PAINT_T paint = {0};
    UINT_T time_ms = 0;//ms

    if((NULL == p_data) || (len == 0)){
        return;
    }

    memcpy(remote_data, p_data, REMOTE_DATA_LEN);

    __remote_debug(remote_data);
    
    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_R_BIT) || !(tp & LIGHT_G_BIT) || !(tp & LIGHT_B_BIT)){
        TAL_PR_ERR("color is not support");
        return;
    }

    cur_mode = app_light_get_running_mode();

    __ty_app_lig_prepare(cur_mode, LIGHT_MODE_COLOR);

    app_dimmer_get_paint_color(&paint);

    if(remote_data[0] == 0x02) {
        //stepless stop
        app_paint_stop_continue_set();
    } else if(remote_data[0] == 0x00 || remote_data[0] == 0x01) {
        PAINT_METHOD_CFG_T paint_cfg = {0};
        time_ms = 1000 * 100 / remote_data[1];
        app_paint_method_get_cfg(BLE_REMOTE_NAME, CONTINUE_STEPLESS_HUE, &paint_cfg);
        paint_cfg.step_val = 1;
        paint_cfg.dir = remote_data[0];//0:+ 1:-
        paint_cfg.stay_time = 0;//不停留
        paint_cfg.stepless_time = time_ms;
        paint_cfg.cycle_type = PAINT_STEP_NO_CYCLE_ONE_WAY;//不循环
        paint_cfg.is_bright_follow = 1;
        app_paint_method_register(BLE_REMOTE_NAME, CONTINUE_STEPLESS_HUE, &paint_cfg);
        app_paint_continue_stepless_set_hue(BLE_REMOTE_NAME, paint_cfg.dir);
    }

    return;
}

/**
 * @brief 处理遥控器如果处于高级定时功能则停止收藏
 * 
 * 
 * 
 * @return 操作结果状态：
 *         TRUE  - 可以处理收藏
 *         FALSE - 不处理收藏，退出遥控器
 */
BOOL_T ty_app_remote_lig_stop_favourite(UCHAR_T *p_data)
{
    UCHAR_T remote_data[REMOTE_DATA_LEN] = {0};
    memcpy(remote_data, p_data, REMOTE_DATA_LEN);
    if(remote_data[0] == 0x01 && TRUE == ty_app_lig_get_is_timing())
    {
        TAL_PR_NOTICE("timing can not favourite");
        return FALSE;
    }

    return TRUE;
}

#endif