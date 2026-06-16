/**
 * @file ty_app_lig_remote_private.c
 * @author www.tuya.com
 * @brief ty_app_lig_remote_private module is used to process light remote control
 * @version 0.1
 * @date 2025-06-04
 *
 * @copyright Copyright (c) tuya.inc 2025
 *
 */

#include "tuya_app_config.h"
#include "tuya_cloud_types.h"
#include "ty_sys.h"

#include "tuya_uf_db.h"

#include "tdl_dimmer_manage.h"
#include "tbs_math_tools.h"


#include "ty_app_lig_module.h"
#include "ty_app_lig_trigger.h"
#include "ty_app_lig_remote_private.h"
#include "ty_app_lig_evt_timer.h"
#include "ty_app_lig_evt_dev_ctrl.h"
#include "ty_app_lig_event.h"
#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
#include "app_light_ir.h"
#include "ty_app_lig_trigger.h"
#endif
#include "app_dimmer_scene.h"
/***********************************************************
************************macro define************************
***********************************************************/


/***********************************************************
***********************typedef define***********************
***********************************************************/
//喜好结构
typedef struct {
    BOOL_T light_sw;
    BOOL_T night_sw;
    LIGHT_MODE_E light_mode;
    LIGHT_PAINT_T paint;
    APP_DIMMER_SCENE_CFG_T standard_scene;
}REMOTE_FAVORITE_T;

//记录当前模式和调光数据
typedef struct{
    LIGHT_MODE_E mode;
    LIGHT_PAINT_T paint;
}REMOTE_CUR_PAINT;

typedef struct {
    TIMER_ID night_off_timer;//夜灯定时器
    USHORT_T night_off_cnt;//定时器回调次数
    UCHAR_T is_gradual;//是否渐变关闭
}REMOTE_NIGHT_OFF_T;

/***********************************************************
********************function declaration********************
***********************************************************/


/***********************************************************
***********************variable define**********************
***********************************************************/
STATIC BOOL_T sg_scene_pause = FALSE; //场景暂停标志
STATIC BOOL_T sg_remote_lock = FALSE; //遥控器锁定标志
STATIC REMOTE_NIGHT_OFF_T sg_night_off = {
    .night_off_timer = NULL,
    .night_off_cnt = 0,
    .is_gradual = 0
}; //夜灯关闭
STATIC REMOTE_FAVORITE_T sg_remote_favorite[REMOTE_FAVORITE_NUM];
STATIC REMOTE_CUR_PAINT sg_remote_before_indicate_paint = {0};

/***********************************************************
***********************function define**********************
***********************************************************/
/**
 * @brief       遥控器控制前准备
 *
 * @param[in]   new_mode: 模式
 * 
 * @return none
 */
VOID_T ty_app_remote_prepare(LIGHT_MODE_E new_mode)
{
    if(new_mode == app_light_get_running_mode()){
        return;
    }

#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT)
    app_dimmer_exit_paint();
#endif

#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
    app_dimmer_exit_scene();
#endif

#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC) 
    app_dimmer_exit_music();
#endif

    app_light_set_mode(new_mode);

    return;
}


/**
 * @brief        读取uf数据
 *
 * @param[in]     key          存储索引
 * @param[out]    p_buf        数据缓存地址
 * @param[in]     buf_len      缓存大小
 * 
 * @return read_len  读取数据长度
 */
UINT_T __app_remote_favorite_read_data(CHAR_T *key, OUT UCHAR_T *p_buf, UINT_T buf_len)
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
OPERATE_RET __app_remote_favorite_write_data(CHAR_T *key, IN UCHAR_T *p_value, UINT_T len)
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
OPERATE_RET ty_app_remote_favorite_erase_data(CHAR_T *key)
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


/**
 * @brief         红外遥控器提示恢复
 *
 * @param[in] :   VOID_T
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC VOID_T __app_remote_indicate_restore_cb(VOID_T)
{
    BOOL_T sw_state = FALSE;

    tal_system_sleep(20);//延时等提示完成
    sw_state = app_light_get_switch_state();

    if(TRUE == sw_state) {
        if(sg_remote_before_indicate_paint.mode <= LIGHT_MODE_COLOR) {
            app_dimmer_recover_paint(sg_remote_before_indicate_paint.paint.mode, APP_PAINT_SHADE_DEF_TIME);
        }else if(LIGHT_MODE_SCENE == sg_remote_before_indicate_paint.mode) {
            #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
            app_dimmer_recover_scene();
            #endif
        }else if(LIGHT_MODE_MUSIC == sg_remote_before_indicate_paint.mode) {
            #if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
            app_dimmer_recover_music();
            #endif
        }else{
            TAL_PR_ERR("mode %d not support", sg_remote_before_indicate_paint.mode);
        }
    }else{
        //关闭灯光
        LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
        tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
        WHITE_BT_T white_data = {0, 0};
        COLOR_HSV_T color_data = {0, 0, 0};

        if (tp & LIGHT_C_BIT) {
            #if defined(ENABLE_DIMMING_PAINT_WHITE_CONTROL) && (ENABLE_DIMMING_PAINT_WHITE_CONTROL)
            app_dimmer_realtime_paint_white(&white_data, 800);
            #endif
        }else if(tp & LIGHT_R_BIT){
            //color
            #if defined(ENABLE_DIMMING_PAINT_COLOR_CONTROL) && (ENABLE_DIMMING_PAINT_COLOR_CONTROL)
            app_dimmer_realtime_paint_color(&color_data, 800);
            #endif
        }else{
            //white
            #if defined(ENABLE_DIMMING_PAINT_WHITE_CONTROL) && (ENABLE_DIMMING_PAINT_WHITE_CONTROL)
            app_dimmer_realtime_paint_white(&white_data, 800);
            #endif
        }
    }
    return;
}


/**
 * @brief         遥控器提示
 *
 * @param[in] :   cnt 提示次数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_remote_indicate(UCHAR_T cnt)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    LIGHT_MODE_E cur_mode = LIGHT_MODE_INVALID;
    APP_PAINT_INDICATE_T indicate = {0};
    BOOL_T sw_state = FALSE;

    if(cnt == 0){
        return;
    }

    sw_state = app_light_get_switch_state();

    cur_mode = app_light_get_running_mode();
    sg_remote_before_indicate_paint.mode = cur_mode;
    app_dimmer_get_paint_color(&sg_remote_before_indicate_paint.paint);

#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT)
    app_dimmer_exit_paint();
#endif

#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
    app_dimmer_exit_scene();
#endif

#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
    app_dimmer_pause_music();
#endif

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);

    if (tp & LIGHT_C_BIT) {
        //bright indicate
        indicate.paint.mode = LIGHT_PAINT_MODE_WHITE;
        indicate.paint.bt.bright = 500;     //b=50%
        indicate.paint.bt.temper = 1000;    //t=100%
    }else if(tp & LIGHT_R_BIT){
        //color indicate
        indicate.paint.mode = LIGHT_PAINT_MODE_COLOR;
        indicate.paint.hsv.hue = 0;     //red
        indicate.paint.hsv.sat = 1000; 
        indicate.paint.hsv.val = 500;   //50%
    }else{
        //bright indicate
        indicate.paint.mode = LIGHT_PAINT_MODE_WHITE;
        indicate.paint.bt.bright = 500;     //b=50%
        indicate.paint.bt.temper = 1000;    //t=100%
    }


    //set beacon indicate
    indicate.sw = sw_state;
    indicate.cnt = cnt;
    indicate.time_ms = 1000;//周期1s
    indicate.type = APP_PAINT_INDICATE_TYPE_BREATH;
    indicate.cb = __app_remote_indicate_restore_cb;
    app_pait_indicate_start(indicate);

    return;
}


/**
 * @brief       遥控器暂停/继续场景
 *
 * @param[in]   none
 * 
 * @return none
 */
#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
VOID_T ty_app_remote_pause_continue_scene(VOID_T)
{
    BOOL_T is_scene_running = app_dimmer_scene_is_running();
    LIGHT_MODE_E cur_mode = app_light_get_running_mode();
    if(LIGHT_MODE_SCENE != cur_mode){
        TAL_PR_ERR("not scene mode");
        return;
    }
    if(is_scene_running){
        if(FALSE == sg_scene_pause){
            //暂停场景
            app_dimmer_pause_scene();
            TAL_PR_NOTICE("scene pause");
        }else{
            //继续场景
            app_dimmer_continue_scene();
            TAL_PR_NOTICE("scene continue");
        }
        sg_scene_pause = !sg_scene_pause; //切换状态
    }
}
#endif

/**
 * @brief       遥控器暂停/继续场景标志释放
 *
 * @param[in]   none
 * 
 * @return none
 */
VOID ty_app_remote_pause_continue_scene_flag_release(VOID)
{
    sg_scene_pause = FALSE;
}

/**
 * @brief       遥控器锁定
 *
 * @param[in]   none
 * 
 * @return none
 */
VOID_T ty_app_remote_set_lock(VOID_T)
{
    sg_remote_lock = TRUE;
    ty_app_remote_indicate(1);//灯光提示
    TAL_PR_NOTICE("lock");
}


/**
 * @brief       遥控器解锁
 *
 * @param[in]   none
 * 
 * @return none
 */
VOID_T ty_app_remote_set_unlock(VOID_T)
{
    sg_remote_lock = FALSE;
    ty_app_remote_indicate(1);//灯光提示
    TAL_PR_NOTICE("unlock");
}


/**
 * @brief       遥控器锁定/解锁
 *
 * @param[in]   none
 * 
 * @return none
 */
VOID_T ty_app_remote_set_lock_unlock(VOID_T)
{
    sg_remote_lock = !sg_remote_lock;
    ty_app_remote_indicate(1);//灯光提示
    if(sg_remote_lock){
        TAL_PR_NOTICE("lock");
    } else {
        TAL_PR_NOTICE("unlock");
    }
}

/**
 * @brief       获取遥控器锁定标志
 *
 * @param[in]   none
 * 
 * @return TRUE: 锁定   FALSE: 未锁定
 */
BOOL_T ty_app_remote_get_lock(VOID_T)
{
    return sg_remote_lock;
}


/**
 * @brief       遥控器hsvbt步进/无极调节
 *
 * @param[in]   p_name:       名称
 * @param[in]   method_type:  调光类型
 * @param[in]   style:        调光方式
 * @param[in]   p_cfg:        调光参数
 * 
 * @return none
 */
VOID_T ty_app_remote_hsvbt_step(CHAR_T *p_name, PAINT_METHOD_TP_E method_type, REMOTE_PAINT_STYLE_E style, PAINT_METHOD_CFG_T *p_cfg)
{
    LIG_PAINT_STEP_DIR_E dir = PAINT_STEP_DIR_MAX;

    if(NULL == p_cfg){
        TAL_PR_ERR("p_cfg is NULL");
        return;
    }

    if(PAINT_STYLE_ADD == style){
        dir = PAINT_STEP_DIR_ADD; //step+
    }else if(PAINT_STYLE_SUB == style){
        dir = PAINT_STEP_DIR_SUB; //step-
    }else{
        return; //不支持其他类型
    }

    app_paint_method_register(p_name, method_type, p_cfg);

    switch (method_type){
        case SINGLE_STEP_BRIGHT:
            app_paint_single_step_set_bright(p_name, dir);//执行亮度步进调节
            break;
        case SINGLE_STEP_TEMPER:
            app_paint_single_step_set_temper(p_name, dir);//执行色温步进调节
            break;
        case SINGLE_STEP_HUE:
            app_paint_single_step_set_hue(p_name, dir);//执行色度步进调节
            break;
        case SINGLE_STEP_SAT:
            app_paint_single_step_set_sat(p_name, dir);//执行饱和度步进调节
            break;
        case CONTINUE_STEPLESS_BRIGHT:
            app_paint_continue_stepless_set_bright(p_name, dir);//执行亮度无极调节
            break;
        case CONTINUE_STEPLESS_TEMPER:
            app_paint_continue_stepless_set_temper(p_name, dir);//执行色温无极调节
            break;
        case CONTINUE_STEPLESS_HUE:
            app_paint_continue_stepless_set_hue(p_name, dir);//执行色度无极调节
            break;
        case CONTINUE_STEPLESS_SAT:
            app_paint_continue_stepless_set_sat(p_name, dir);//执行饱和度无极调节
            break;
        default:
            break;
    }
}


/**
 * @brief       遥控器倒计时
 *
 * @param[in]   time_s:     倒计时时间(s)
 * 
 * @return none
 */
VOID_T ty_app_remote_count_down(UINT_T time_s)
{
    UCHAR_T indicate_cnt = 0;

    if(0 == time_s){
        //stop countdown
        #if defined(ENABLE_LIGHT_TM_COUNT_DOWN) && (ENABLE_LIGHT_TM_COUNT_DOWN) 
        app_light_stop_count_down_timer();
        #endif
        indicate_cnt = 2;
    }else{
        //start countdown
        #if defined(ENABLE_LIGHT_TM_COUNT_DOWN) && (ENABLE_LIGHT_TM_COUNT_DOWN) 
        app_light_start_count_down_timer(time_s);
        #endif
        indicate_cnt = 1;
    }

    ty_app_remote_indicate(indicate_cnt);//灯光提示
}



//设置喜好默认值
STATIC OPERATE_RET __app_remote_favorite_data_default(VOID_T)
{
    for(int i = 0; i < REMOTE_FAVORITE_NUM; i++){
        sg_remote_favorite[i].light_sw = TRUE;
        sg_remote_favorite[i].night_sw = FALSE;
        memset(&sg_remote_favorite[i].paint, 0, SIZEOF(sg_remote_favorite[i].paint));
    }

    #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
    for(int i = 0; i < REMOTE_FAVORITE_NUM; i++){
        memset(&sg_remote_favorite[i].standard_scene, 0, SIZEOF(APP_DIMMER_SCENE_CFG_T));
        app_dimmer_get_local_scene_default(i, &sg_remote_favorite[i].standard_scene);

        sg_remote_favorite[i].light_mode = LIGHT_MODE_SCENE;
    }
    #endif

    return OPRT_OK;
}


//获取调光数据
STATIC OPERATE_RET __app_remote_get_paint_data(INOUT REMOTE_FAVORITE_T *p_data)
{
    memset(&p_data->paint, 0, SIZEOF(LIGHT_PAINT_T));
    app_dimmer_get_paint_color(&p_data->paint);

    return OPRT_OK;
}


#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
//获取场景数据
STATIC OPERATE_RET __app_remote_get_scene_data(INOUT REMOTE_FAVORITE_T *p_data)
{
    OPERATE_RET rt = OPRT_OK;

    memset(&p_data->standard_scene, 0, SIZEOF(APP_DIMMER_SCENE_CFG_T));
    rt = app_dimmer_get_scene_data(&p_data->standard_scene);

    return rt;
}
#endif


//恢复调光数据
STATIC OPERATE_RET __app_remote_recover_paint_from_memory(IN REMOTE_FAVORITE_T *p_data)
{
    //普通方案
    app_dimmer_ctrl_paint_color(&p_data->paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);

    return OPRT_OK;
}


#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
STATIC OPERATE_RET __app_remote_recover_scene_from_memory(IN REMOTE_FAVORITE_T *p_data)
{
    OPERATE_RET rt = OPRT_OK;

    rt = app_dimmer_enter_scene(&p_data->standard_scene);
    return rt;
}
#endif



/**
 * @brief       遥控器喜好收藏/执行
 *
 * @param[in]   type: 保存/执行
 * @param[in]   idx:  位置(0~1)
 * 
 * @return none
 */
VOID_T ty_app_remote_favorite(REMOTE_FAVORITE_TYPE_E type, UCHAR_T idx)
{
    OPERATE_RET rt = OPRT_OK;
    STATIC BOOL_T memory_init = FALSE;
    REMOTE_FAVORITE_T *p_favorite = NULL;
    BOOL_T cur_switch = FALSE;
    LIGHT_MODE_E cur_mode = LIGHT_MODE_INVALID;
    UINT_T read_len = 0;
    TAL_PR_NOTICE("favorite idx=%d", idx);
    if(idx >= REMOTE_FAVORITE_NUM){
        TAL_PR_ERR("favorite idx >= %d", REMOTE_FAVORITE_NUM);
        return;
    }

    cur_switch = app_light_get_switch_state();

#if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
    BOOL_T cur_night = app_light_get_night_state();
    if((FALSE == cur_switch) && (FALSE == cur_night)){
#else
    if(FALSE == cur_switch) {
#endif
        //关灯下记忆不生效
        return;
    }

    // 首次初始化收藏功能
    if(memory_init == FALSE) {
        memset(sg_remote_favorite, 0, SIZEOF(REMOTE_FAVORITE_T) * REMOTE_FAVORITE_NUM);
        read_len = __app_remote_favorite_read_data(REMOTE_FAVORITE_FILE, (UCHAR_T *)sg_remote_favorite, SIZEOF(REMOTE_FAVORITE_T) * REMOTE_FAVORITE_NUM);
        if(read_len > 0){
            TAL_PR_NOTICE("read remote memory OK");
            memory_init = TRUE;
        }else{
            //首次上电,设置默认记忆为本地情景模式
            TAL_PR_ERR("remote set default memory");
            __app_remote_favorite_data_default();
            __app_remote_favorite_write_data(REMOTE_FAVORITE_FILE, (UCHAR_T *)sg_remote_favorite, SIZEOF(REMOTE_FAVORITE_T) * REMOTE_FAVORITE_NUM);
            memory_init = TRUE;
        }
    }

    p_favorite = &sg_remote_favorite[idx];

    if(REMOTE_FAVORITE_SAVE == type){
        //save favorite
        cur_mode = app_light_get_running_mode();
        p_favorite->light_sw = cur_switch;
        #if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
        p_favorite->night_sw = cur_night;
        #endif
        p_favorite->light_mode = cur_mode;

        if((LIGHT_MODE_WHITE == cur_mode) || (LIGHT_MODE_COLOR == cur_mode)) {
            __app_remote_get_paint_data(p_favorite);
        } else if(LIGHT_MODE_SCENE == cur_mode) {
            #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
            __app_remote_get_scene_data(p_favorite);
            #endif
        } else if(LIGHT_MODE_MUSIC == cur_mode) {
            //app music 无数据
        } else {
            TAL_PR_ERR("memory mode err");
            return;
        }

        rt = __app_remote_favorite_write_data(REMOTE_FAVORITE_FILE, (UCHAR_T *)sg_remote_favorite, SIZEOF(REMOTE_FAVORITE_T) * REMOTE_FAVORITE_NUM);
        if(rt != OPRT_OK){
            TAL_PR_ERR("write favorite err");
        }else{
            TAL_PR_NOTICE("write favorite OK");
            #if defined(ENABLE_LIGHT_BUZZER) && (ENABLE_LIGHT_BUZZER)
            if(TRUE == app_light_get_buzzer_enable()){
                app_light_set_buzzer_short(100, 2);
            }else{
                ty_app_remote_indicate(2);//灯光提示
            }
            #else
            ty_app_remote_indicate(2);//灯光提示
            #endif
        }
    }else if(REMOTE_FAVORITE_CHANGE == type){
        //show favorite
        //切换到收藏
        ty_app_remote_prepare(p_favorite->light_mode);

        TAL_PR_NOTICE("show memory light_mode=%d", p_favorite->light_mode);

        if(cur_switch != p_favorite->light_sw) {
            app_light_set_switch_state(p_favorite->light_sw);
        }

        if(TRUE == p_favorite->light_sw) {
            //主灯开
            if((LIGHT_MODE_WHITE == p_favorite->light_mode) || (LIGHT_MODE_COLOR == p_favorite->light_mode)) {
                __app_remote_recover_paint_from_memory(p_favorite);
            } else if(LIGHT_MODE_SCENE == p_favorite->light_mode) {
                #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
                __app_remote_recover_scene_from_memory(p_favorite);
                #endif
            } else {
                TAL_PR_ERR("white mode err");
            }
        }

        #if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
        BOOL_T night_sw = FALSE;
        if(TRUE == app_light_get_night_enable()){
            night_sw = app_light_get_night_state();
            if(night_sw != p_favorite->night_sw) {
                app_light_set_night_state(p_favorite->night_sw);
            }
        }
        #endif
        #if defined(ENABLE_LIGHT_BUZZER) && (ENABLE_LIGHT_BUZZER)
        app_light_set_buzzer_short(100, 1);
        #endif
    }

    return;
}


/**
 * @brief       遥控器亮度百分比设置
 *
 * @param[in]   pct:   亮度百分比(0~100)
 * 
 * @return none
 */
VOID_T ty_app_remote_bright_set(UCHAR_T pct)
{
    LIGHT_MODE_E running_mode = app_light_get_running_mode();
    LIGHT_PAINT_T paint = {0};
    USHORT_T bright = 0;

    if(pct > 100){
        TAL_PR_ERR("bright > 100%%");
        return;
    }

    bright = (USHORT_T)((USHORT_T)pct * LIGHT_COLOR_RESOLUTION / 100);

    app_dimmer_get_paint_color(&paint);
    if(LIGHT_MODE_WHITE == running_mode){
        paint.mode = LIGHT_PAINT_MODE_WHITE;
        paint.bt.bright = bright; //设置白光亮度
        app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);
    }else if(LIGHT_MODE_COLOR == running_mode){
        paint.mode = LIGHT_PAINT_MODE_COLOR;
        paint.hsv.val = bright; //设置彩光亮度
        app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);
    }

    return;
}



/**
 * @brief       遥控器色温百分比设置
 *
 * @param[in]   pct:   色温百分比(0~100)
 * 
 * @return none
 */
VOID_T ty_app_remote_tempr_set(UCHAR_T pct)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    LIGHT_PAINT_T paint = {0};
    USHORT_T temper = 0;

    if(pct > 100){
        TAL_PR_ERR("temper > 100%%");
        return;
    }

    app_dimmer_get_paint_color(&paint);
    paint.mode = LIGHT_PAINT_MODE_WHITE;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if((tp & LIGHT_C_BIT) || (tp & LIGHT_W_BIT)){
        if(!(tp & LIGHT_W_BIT)){
            //这里判断不支持色温,只切换到白光模式
            app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);
            return;
        }
    }else{
        TAL_PR_ERR("not support");
        return;
    }


    temper = (USHORT_T)((USHORT_T)pct * LIGHT_COLOR_RESOLUTION / 100);

    paint.bt.temper = temper; //设置色温
    app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);

    return;
}


/**
 * @brief       白彩光模式切换
 *
 * @param[in]   none
 * 
 * @return none
 */
VOID_T ty_app_remote_white_color_mode_change(VOID_T)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    LIGHT_PAINT_T paint = {0};
    LIGHT_MODE_E running_mode = LIGHT_MODE_INVALID;

    running_mode = app_light_get_running_mode();

    running_mode = (running_mode == LIGHT_MODE_WHITE) ? LIGHT_MODE_COLOR : LIGHT_MODE_WHITE;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);

    //3路灯白光、1路/2路灯彩光、大于5路灯
    if(((LIGHT_RGB_BIT == tp) && (LIGHT_MODE_WHITE == running_mode)) || \
        (((LIGHT_C_BIT == tp) || (LIGHT_CW_BIT == tp)) && (LIGHT_MODE_COLOR == running_mode)) || \
        (tp > LIGHT_RGBCW_BIT)) {
        TAL_PR_ERR("mode(%d) check err", running_mode);
        return;
    }

    app_light_set_mode(running_mode);

    app_dimmer_get_paint_color(&paint);

    if(LIGHT_MODE_WHITE == running_mode){
        //白光模式
        paint.mode = LIGHT_PAINT_MODE_WHITE;
    }else{
        //彩光模式
        paint.mode = LIGHT_PAINT_MODE_COLOR;
    }
    app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);

    return;
}


//夜灯定时关闭回调
#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
STATIC VOID_T __night_off_timer_cb(TIMER_ID timer_id, PVOID_T p_arg)
{
    LIGHT_PAINT_T paint = {0};
    UCHAR_T step = 5; //夜灯关闭步进
    UCHAR_T total_cnt = 60; //夜灯调节次数 300/5=60
    USHORT_T bright = 10;

    sg_night_off.night_off_cnt++;

    if(sg_night_off.night_off_cnt > total_cnt){
        //关闭开关
        tal_sw_timer_stop(sg_night_off.night_off_timer);
        sg_night_off.night_off_timer = NULL;
        sg_night_off.night_off_cnt = 0;

        app_light_set_switch_state(FALSE); //关闭灯光
        TAL_PR_NOTICE("night off finish");
        return;
    }else{
        //夜灯关闭中

        if(sg_night_off.is_gradual) {
            app_dimmer_get_paint_color(&paint);

            if(LIGHT_PAINT_MODE_WHITE == paint.mode){
                bright = paint.bt.bright; //获取当前白光亮度
            }else{
                bright = paint.hsv.val; //获取当前彩光亮度
            }

            if(bright > (step + 10)){
                bright -= step;
            }else{
                bright = 10;
            }

            if(LIGHT_PAINT_MODE_WHITE == paint.mode){
                paint.bt.bright = bright;
            }else{
                paint.hsv.val = bright;
            }

            app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);
        }
    }
    return;
}


//夜灯关闭

STATIC VOID_T __night_off(USHORT_T second)
{
    if(NULL == sg_night_off.night_off_timer){
        tal_sw_timer_create(__night_off_timer_cb, NULL, &sg_night_off.night_off_timer);
    }

    if(sg_night_off.night_off_timer){
        UCHAR_T total_cnt = 60; //夜灯调节次数
        UCHAR_T time_s = second / total_cnt; //夜灯调节时间间隔
        sg_night_off.night_off_cnt = 0;

        if(time_s > 0){
            tal_sw_timer_start(sg_night_off.night_off_timer, time_s * 1000, TAL_TIMER_CYCLE);
            tal_sw_timer_trigger(sg_night_off.night_off_timer);
        }
    }
}
#endif
/**
 * @brief       停止夜灯定时器
 *
 * @param[in]   none
 * 
 * @return none
 */
VOID_T ty_app_night_off_timer_stop(VOID_T)
{
    if(NULL != sg_night_off.night_off_timer){
        tal_sw_timer_stop(sg_night_off.night_off_timer);
        sg_night_off.night_off_timer = NULL;
        sg_night_off.night_off_cnt = 0;
    }
}


/**
 * @brief       夜灯功能
 *
 * @param[in]   none
 * 
 * @return none
 */
#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
VOID_T ty_app_remote_night(UCHAR_T type)
{
    LIGHT_PAINT_T paint = {0};
    USHORT_T second = 0;
    IR_USER_CFG_T *p_ir_cfg = NULL;

    p_ir_cfg = app_light_ir_find_user_cfg();
    if(p_ir_cfg){
        second = p_ir_cfg->cfg.ir_strip_cfg.night_time *60;
    }

    TAL_PR_NOTICE("night second %d", second);

    switch (type){
        case LIG_IR_DIY_WHITE_NIGHT_STATIC:{
            paint.mode = LIGHT_PAINT_MODE_WHITE;
            paint.bt.bright = 300; //夜灯亮度
            paint.bt.temper = 0; //夜灯色温
        }break;
        case LIG_IR_DIY_WHITE_NIGHT_OFF:{
            paint.mode = LIGHT_PAINT_MODE_WHITE;
            paint.bt.bright = 300; //夜灯亮度
            paint.bt.temper = 0; //夜灯色温
            sg_night_off.is_gradual = 0;
            __night_off(second);
        }break;
        case LIG_IR_DIY_WHITE_NIGHT_SHADE_OFF:{
            paint.mode = LIGHT_PAINT_MODE_WHITE;
            paint.bt.bright = 300; //夜灯亮度
            paint.bt.temper = 0; //夜灯色温
            sg_night_off.is_gradual = 1;
            __night_off(second);
        }break;
        case LIG_IR_DIY_COLOR_NIGHT_STATIC:{
            paint.mode = LIGHT_PAINT_MODE_COLOR;
            paint.hsv.hue = 30;
            paint.hsv.sat = 80;
            paint.hsv.val = 300;
        }break;
        case LIG_IR_DIY_COLOR_NIGHT_OFF:{
            paint.mode = LIGHT_PAINT_MODE_COLOR;
            paint.hsv.hue = 30;
            paint.hsv.sat = 80;
            paint.hsv.val = 300;
            sg_night_off.is_gradual = 0;
            __night_off(second);
        }break;
        case LIG_IR_DIY_COLOR_NIGHT_SHADE_OFF:{
            paint.mode = LIGHT_PAINT_MODE_COLOR;
            paint.hsv.hue = 30;
            paint.hsv.sat = 80;
            paint.hsv.val = 300;
            sg_night_off.is_gradual = 1;
            __night_off(second);
        }break;
        default:{
            TAL_PR_ERR("night type %d not support", type);
            return;
        }break;
    }

    ty_app_remote_prepare(paint.mode);

    ty_app_lig_interrupt_timing();

    app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);
}
#endif

/**
 * @brief      本地场景/音乐速度调节
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_remote_dynamic_music_speed_ctrl(BOOL_T is_up)
{
    LIGHT_MODE_E mode = app_light_get_running_mode();

    if(LIGHT_MODE_SCENE == mode) {
        #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
        ty_app_remote_prepare(LIGHT_MODE_SCENE);
        return app_dimmer_scene_single_step_change_speed(is_up ? DIMMER_SCENE_SPEED_ADD : DIMMER_SCENE_SPEED_SUB);
        #endif
    } else if(LIGHT_MODE_MUSIC == mode) {
        #if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
        ty_app_lig_enter_local_music_prepare();
        return app_dimmer_local_music_change_sensi(is_up ? DIMMER_LOCAL_MUSIC_SENSI_ADD : DIMMER_LOCAL_MUSIC_SENSI_SUB);
        #endif
    }
    return OPRT_OK;
}

/**
 * @brief      静态颜色/本地场景/音乐速度调节
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_remote_paint_val_dynamic_music_speed_ctrl(BOOL_T is_up)
{
    LIGHT_MODE_E mode = app_light_get_running_mode();
    

    if(LIGHT_MODE_SCENE == mode) {
        #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
        ty_app_remote_prepare(LIGHT_MODE_SCENE);
        return app_dimmer_scene_single_step_change_speed(is_up ? DIMMER_SCENE_SPEED_ADD : DIMMER_SCENE_SPEED_SUB);
        #endif
    } else if(LIGHT_MODE_MUSIC == mode) {
        #if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
        ty_app_lig_enter_local_music_prepare();
        return app_dimmer_local_music_change_sensi(is_up ? DIMMER_LOCAL_MUSIC_SENSI_ADD : DIMMER_LOCAL_MUSIC_SENSI_SUB);
        #endif
    } else {
        #if defined(ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON)
        LIGHT_PAINT_T p_color = {0};
        app_dimmer_get_paint_color(&p_color);
        ty_app_remote_prepare(p_color.mode);
        app_paint_single_step_set_bright_no_cycle(LIGHT_BUTTON_NAME, is_up ? PAINT_STEP_DIR_ADD : PAINT_STEP_DIR_SUB);
        #endif
    }
    return OPRT_OK;
}
