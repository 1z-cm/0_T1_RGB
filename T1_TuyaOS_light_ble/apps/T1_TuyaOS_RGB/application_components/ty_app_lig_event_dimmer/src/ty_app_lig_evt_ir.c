/**
 * @file ty_app_lig_evt_music.c
 * @author www.tuya.com
 * @brief ty_app_lig_evt_music module is used to process light music event
 * @version 0.1
 * @date 2023-01-29
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#include "tuya_app_config.h"
#include "tuya_cloud_types.h"
#include "ty_sys.h"
#include "uni_log.h"
#include "tbs_color_calc.h"

#include "ty_app_lig_event_code.h"

#include "ty_app_lig_module.h"
#include "ty_app_lig_event.h"
#include "ty_app_lig_trigger.h"
#include "ty_app_lig_remote_private.h"
#include "ty_app_lig_evt_timer.h"
#include "ty_app_lig_evt_dev_ctrl.h"
#include "app_light_ir.h"
#include "app_dimmer_music.h"
#include "app_dimmer_scene_method.h"
#include "app_dimmer_scene.h"
#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)

/***********************************************************
************************macro define************************
***********************************************************/
#define IR_DIY_COLOR_MAX_NUM  6

#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)

#define SCENE8_FLASH_DEFAULT_RGB            "08464601000003e803e800000000464601007803e803e80000000046460100f003e803e800000000"
#define SCENE9_STROBE_DEFAULT_RGB           "09464602000003e803e800000000464602007803e803e80000000046460200f003e803e800000000"
#define SCENE10_FADE_DEFAULT_RGB            "0a464602000003e803e800000000464602007803e803e80000000046460200f003e803e800000000464602003d03e803e80000000046460200ae03e803e800000000464602011303e803e800000000"
#define SCENE11_SMOOTH_DEFAULT_RGB          "0b464601000003e803e800000000464601007803e803e80000000046460100f003e803e800000000464601003d03e803e80000000046460100ae03e803e800000000464601011303e803e800000000"

#define SCENE8_FLASH_DEFAULT_CW             "0864640100000000000000c8000064640100000000000000c803e8"
#define SCENE9_FADE_DEFAULT_CW              "0964640100000000000003e80000696902000000000000000a0000646401000000000000000a03e869690200000000000003e803e8"
#define SCENE10_QUICK_DEFAULT_CW            "0a4b4b0100000000000000c800004b4b0100000000000000c803e8"
#define SCENE11_SLOW_DEFAULT_CW             "0b4b4b0100000000000003e80000505002000000000000000a00004b4b01000000000000000a03e850500200000000000003e803e8"

/*单色色温渐明渐暗*/
#define DIY_SCENE4_BREATH_DEFAULT_W         "C76B6B0200000000000003e800006B6B02000000000000000a0000"
/*单色冷光渐明渐暗*/
#define DIY_SCENE4_BREATH_DEFAULT_C         "C76B6B0200000000000003e803e86B6B02000000000000000a03e8"
/*单色冷光频闪*/
#define DIY_SCENE4_FLASH_DEFAULT_C          "C767670100000000000003e803e8676701000000000000000003e8"
/*单色色温频闪*/
#define DIY_SCENE4_FLASH_DEFAULT_W          "C767670100000000000003e8000067670100000000000000000000"
/*冷暖渐变*/
#define DIY_SCENE4_GRADUL_DEFAULT_CW        "C76B6B0200000000000003e803e86B6B0200000000000003e80000"
/*冷暖跳变*/
#define DIY_SCENE4_JUMP_DEFAULT_CW          "C767670100000000000003e803e867670100000000000003e80000"
/*RGB三色渐变*/
#define DIY_SCENE8_GRADUL_DEFAULT_COLOR3    "C7646402000003e803e800000000646402007803e803e80000000064640200f003e803e800000000"
/*RGB三色跳变*/
#define DIY_SCENE8_JUMP_DEFAULT_COLOR3      "C75F5F01000003e803e8000000005F5F01007803e803e8000000005F5F0100f003e803e800000000"
/*RGB三色频闪 */
#define DIY_SCENE8_FLASH_DEFAULT_COLOR3     "C75F5F01000003e803e8000000005F5F01000000000000000000005F5F01007803e803e8000000005F5F01000000000000000000005F5F0100f003e803e8000000005F5F0100000000000000000000"
/*RGB三色渐明渐暗*/
#define DIY_SCENE8_BREATH_DEFAULT_COLOR3    "C7646402000003e803e800000000646402000003e8000a00000000646402007803e803e800000000646402007803e8000a0000000064640200f003e803e80000000064640200f003e8000a00000000"
/*7色渐变*/
#define DIY_SCENE8_GRADUL_DEFAULT_COLOR7    "C7646402000003e803e800000000646402007803e803e80000000064640200f003e803e800000000646402003d03e803e80000000064640200ae03e803e800000000646402011303e803e8000000006464020000000003e800000000"
/*7色跳变*/
#define DIY_SCENE8_JUMP_DEFAULT_COLOR7      "C75F5F01000003e803e8000000005F5F01007803e803e8000000005F5F0100f003e803e8000000005F5F01003d03e803e8000000005F5F0100ae03e803e8000000005F5F01011303e803e8000000005F5F010000000003e800000000"
/* 单色彩光频闪 */
#define DIY_SCENE8_FLASH_DEFAULT_RED        "C75F5F01000003e803e8000000005F5F0100000000000000000000"
#define DIY_SCENE8_FLASH_DEFAULT_GREEN      "C75F5F01007803e803e8000000005F5F01007803e8000000000000"
#define DIY_SCENE8_FLASH_DEFAULT_BLUE       "C75F5F0100f003e803e8000000005F5F0100f003e8000000000000"
#define DIY_SCENE8_FLASH_DEFAULT_YELLOW     "C75F5F01003d03e803e8000000005F5F01003d03e8000000000000"
#define DIY_SCENE8_FLASH_DEFAULT_CYAN       "C75F5F0100ae03e803e8000000005F5F0100ae03e8000000000000"
#define DIY_SCENE8_FLASH_DEFAULT_PURPLE     "C75F5F01011303e803e8000000005F5F01011303e8000000000000"
#define DIY_SCENE8_FLASH_DEFAULT_WHITE      "C75F5F010000000003e8000000005F5F0100000000000000000000"
/* 单色彩光渐明渐暗 */
#define DIY_SCENE8_BREATH_DEFAULT_RED       "C7646402000003e803e800000000646402000003e8000a00000000"
#define DIY_SCENE8_BREATH_DEFAULT_GREEN     "C7646402007803e803e800000000646402007803e8000a00000000"
#define DIY_SCENE8_BREATH_DEFAULT_BLUE      "C764640200f003e803e80000000064640200f003e8000a00000000"
#define DIY_SCENE8_BREATH_DEFAULT_YELLOW    "C7646402003d03e803e800000000646402003d03e8000a00000000"
#define DIY_SCENE8_BREATH_DEFAULT_CYAN      "C764640200ae03e803e80000000064640200ae03e8000a00000000"
#define DIY_SCENE8_BREATH_DEFAULT_PURPLE    "C7646402011303e803e800000000646402011303e8000a00000000"
#define DIY_SCENE8_BREATH_DEFAULT_WHITE     "C76464020000000003e80000000064640200000000000a00000000"

#define REMOTE_SCENE_AUTO_LOOP_SPEED_MIN 10000  // MS  10S
#define REMOTE_SCENE_AUTO_LOOP_SPEED_MAX 100000 // MS  100S

#endif // ENABLE_LIGHT_IR

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef UCHAR_T IR_TEMPR_POLLING_E;
#define  IR_TEMPR_POLLING_3   3
#define  IR_TEMPR_POLLING_5   5

typedef struct{
    UCHAR_T is_running;//是否正在运行
    UCHAR_T cur_idx; //当前索引
    COLOR_RGB_T cur_rgb; //当前RGB值
    COLOR_RGB_T diy_rgb[IR_DIY_COLOR_MAX_NUM]; //DIY颜色值
}IR_DIY_CFG_T;


STATIC IR_FLAG_T ir_scene_enable_flag = {0};                    //红外遥控器支持的场景标志位
// STATIC BOOL_T bCheckAlreadyFlag = FALSE;                        //场景数量是否已统计标志位

STATIC BOOL_T app_remote_seven_color_change_index_reset_flag = FALSE; //静态七彩循环切换索引复位标志

STATIC TIMER_ID __ty_remote_scene_loop_change_timer = NULL;     // 情景自动切换定时器


/***********************************************************
********************function declaration********************
***********************************************************/
//动态场景
VOID_T __ty_ir_set_remote_dynamic_scene(UCHAR_T type);

/***********************************************************
***********************variable define**********************
***********************************************************/
STATIC IR_DIY_CFG_T sg_ir_diy_cfg = {
    .is_running = FALSE,
    .cur_idx = IR_DIY_COLOR_MAX_NUM,
    .diy_rgb[0] = {1000, 0, 0},
    .diy_rgb[1] = {0, 1000, 0},
    .diy_rgb[2] = {0, 0, 1000},
    .diy_rgb[3] = {1000, 0, 0},
    .diy_rgb[4] = {0, 1000, 0},
    .diy_rgb[5] = {0, 0, 1000},
};

/***********************************************************
***********************function define**********************
***********************************************************/
STATIC VOID_T __ty_app_lig_enter_paint_prepare(LIGHT_MODE_E mode)
{
    app_light_set_mode(mode);

    if(TRUE == app_dimmer_paint_is_running()) {
        TAL_PR_DEBUG("now is painting");
        return;
    }
 
#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE) 
    app_dimmer_exit_scene();
#endif

#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC) 
    app_dimmer_exit_music();
#endif

  return;
}

STATIC VOID_T __ty_app_lig_enter_scene_prepare(VOID_T)
{

    #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
    if(TRUE  == app_dimmer_scene_is_running()) {
        return;
    }
    #endif

    app_light_set_mode(LIGHT_MODE_SCENE);

#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT)
    app_dimmer_exit_paint();
#endif


#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
    app_dimmer_exit_scene();
#endif


#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
    app_dimmer_exit_music();
#endif

    return;
}

USHORT_T app_dimmer_ir_get_color_val(void)
{
    USHORT_T usBright = 0;
    STATIC UCHAR_T is_already_init = 0;
    STATIC UCHAR_T is_bright_memory = 0;

    if(!is_already_init) {
        IR_USER_CFG_T *p_ir_data_cfg = NULL;
        p_ir_data_cfg = app_light_ir_find_user_cfg();
        if(NULL == p_ir_data_cfg) {
            TAL_PR_ERR("ir_cfg is NULL");
            usBright = 1000;
            return usBright;
        }
        is_bright_memory = p_ir_data_cfg->cfg.ir_strip_cfg.bright_mem;
        is_already_init = 1;
    }

    if(is_bright_memory){
        LIGHT_PAINT_T p_color = {0};
        app_dimmer_get_paint_color(&p_color);
        usBright = p_color.hsv.val;
    } else {
        usBright = 1000;
    }
    return usBright;
}
 #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
VOID ir_set_light_scene(IN CHAR_T *p_scene)
{
    OPERATE_RET rt = OPRT_OK;
    APP_DIMMER_SCENE_CFG_T *p_scene_cfg = NULL;
    USHORT_T scene_speed = 0;

    p_scene_cfg = (APP_DIMMER_SCENE_CFG_T *)tal_malloc(SIZEOF(APP_DIMMER_SCENE_CFG_T));
    if(NULL == p_scene_cfg) {
        return;
    }
    memset((UCHAR_T *)p_scene_cfg, 0x00, SIZEOF(APP_DIMMER_SCENE_CFG_T));
    rt = app_dimmer_scene_dp_anlysis(p_scene, strlen(p_scene), p_scene_cfg);
    if(OPRT_OK != rt) {
        tal_free(p_scene_cfg);
        p_scene_cfg = NULL;
        return;
    }

    rt = app_dimmer_scene_method_get_current_speed(&scene_speed);
    if(OPRT_OK != rt) {
        scene_speed = p_scene_cfg->unit[0].speed_ms;
        app_dimmer_scene_write_speed_data(scene_speed);
    } else {
        // 0静态、1跳变、2呼吸, 0x00-0x02
        for(UCHAR_T i = 0; i < p_scene_cfg->unit_num; i++) {
            if((DIMMER_SCENE_JUMP == p_scene_cfg->unit[i].mode_id) || \
                (DIMMER_SCENE_SHADE == p_scene_cfg->unit[i].mode_id)) {
                p_scene_cfg->unit[i].speed_ms = scene_speed;
                p_scene_cfg->unit[i].unit_times = scene_speed;
            }
        }
    }

    //打断定时
    ty_app_lig_interrupt_timing();

    if(TRUE == app_light_get_switch_state()) {
        __ty_app_lig_enter_scene_prepare();
        app_dimmer_enter_scene(p_scene_cfg);
    }else {
        app_dimmer_cfg_scene_data(p_scene_cfg);
    }

    tal_free(p_scene_cfg), p_scene_cfg = NULL;
}


VOID ir_set_light_scene_flash_rgb(VOID_T)
{
    CHAR_T *tmpbuf = NULL;
    tmpbuf = (CHAR_T *)Malloc(strlen(SCENE8_FLASH_DEFAULT_RGB) + 1);

    memcpy(tmpbuf, SCENE8_FLASH_DEFAULT_RGB, strlen(SCENE8_FLASH_DEFAULT_RGB));

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL;
}

VOID ir_set_light_scene_strobe_rgb(VOID_T)
{
    CHAR_T *tmpbuf = NULL;
    tmpbuf = (CHAR_T *)Malloc(strlen(SCENE9_STROBE_DEFAULT_RGB) + 1);

    memcpy(tmpbuf, SCENE9_STROBE_DEFAULT_RGB, strlen(SCENE9_STROBE_DEFAULT_RGB));

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL;
}

VOID ir_set_light_scene_shade_rgb(VOID_T)
{
    CHAR_T *tmpbuf = NULL;
    tmpbuf = (CHAR_T *)Malloc(strlen(SCENE10_FADE_DEFAULT_RGB) + 1);

    memcpy(tmpbuf, SCENE10_FADE_DEFAULT_RGB, strlen(SCENE10_FADE_DEFAULT_RGB));

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL;
}

VOID ir_set_light_scene_smooth_rgb(VOID_T)
{
    CHAR_T *tmpbuf = NULL;
    tmpbuf = (CHAR_T *)Malloc(strlen(SCENE11_SMOOTH_DEFAULT_RGB) + 1);

    memcpy(tmpbuf, SCENE11_SMOOTH_DEFAULT_RGB, strlen(SCENE11_SMOOTH_DEFAULT_RGB));

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL;
}

VOID ir_set_light_scene_flash_cw(VOID_T)
{
    CHAR_T *tmpbuf = NULL;
    tmpbuf = (CHAR_T *)Malloc(strlen(SCENE8_FLASH_DEFAULT_CW) + 1);

    memcpy(tmpbuf, SCENE8_FLASH_DEFAULT_CW, strlen(SCENE8_FLASH_DEFAULT_CW));

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL;
}

VOID ir_set_light_scene_shade_cw(VOID_T)
{
    CHAR_T *tmpbuf = NULL;
    tmpbuf = (CHAR_T *)Malloc(strlen(SCENE9_FADE_DEFAULT_CW) + 1);

    memcpy(tmpbuf, SCENE9_FADE_DEFAULT_CW, strlen(SCENE9_FADE_DEFAULT_CW));

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL;
}

VOID ir_set_light_scene_quick_cw(VOID_T)
{
    CHAR_T *tmpbuf = NULL;
    tmpbuf = (CHAR_T *)Malloc(strlen(SCENE10_QUICK_DEFAULT_CW) + 1);

    memcpy(tmpbuf, SCENE10_QUICK_DEFAULT_CW, strlen(SCENE10_QUICK_DEFAULT_CW));

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL;
}

VOID ir_set_light_scene_slow_cw(VOID_T)
{
    CHAR_T *tmpbuf = NULL;
    tmpbuf = (CHAR_T *)Malloc(strlen(SCENE11_SLOW_DEFAULT_CW) + 1);

    memcpy(tmpbuf, SCENE11_SLOW_DEFAULT_CW, strlen(SCENE11_SLOW_DEFAULT_CW));

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL; 
}
#endif

VOID_T app_dimmer_ir_set_white_color(LIGHT_PAINT_T paint_color)
{
    //打断所有定时
    ty_app_lig_interrupt_timing();

    __ty_app_lig_enter_paint_prepare(paint_color.mode);

    if(TRUE == app_light_get_switch_state()) {
        if(LIGHT_PAINT_MODE_WHITE == paint_color.mode) {
            #if defined(ENABLE_DIMMING_PAINT_WHITE_CONTROL) && (ENABLE_DIMMING_PAINT_WHITE_CONTROL)
            app_dimmer_paint_white(paint_color.bt.bright, paint_color.bt.temper);
            TAL_PR_NOTICE("white: %d %d", paint_color.bt.bright, paint_color.bt.temper);
            #endif
        } else {
            #if defined(ENABLE_DIMMING_PAINT_COLOR_CONTROL) && (ENABLE_DIMMING_PAINT_COLOR_CONTROL)
            app_dimmer_paint_color(&paint_color.hsv);
            TAL_PR_NOTICE("color: %d %d %d", paint_color.hsv.hue, paint_color.hsv.sat, paint_color.hsv.val);
            #endif
        }
    } else {
        app_dimmer_set_cache_paint(&paint_color, TRUE, TRUE);
    }
}

VOID app_dimmer_ir_set_white_change(VOID)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGBCW;
    USHORT_T usTempArr[3] = {0, 500, 1000};
    USHORT_T usCurTemp = 1000;
    INT_T i = 0;
    USHORT_T usTemp = 0;
    LIGHT_PAINT_T p_color = {0};

    TUYA_CALL_ERR_LOG(tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp));

    app_dimmer_get_paint_color(&p_color);

    usCurTemp = p_color.bt.temper;

    switch(tp) {
        case LIGHT_DEV_TP_RGBCW:
            if (p_color.bt.bright == 1000u) {
                for (i = 0; i < 3; i++) {
                    if (usCurTemp == usTempArr[i]) {
                        i++;
                        i = (i > 2) ? (0) : (i);
                        usTemp = usTempArr[i];
                        break;
                    }
                }
            } else {
                p_color.bt.bright = 1000u;
            }

            p_color.bt.temper = usTemp;
            p_color.mode = LIGHT_MODE_WHITE;
            __ty_app_lig_enter_paint_prepare(p_color.mode);
            app_dimmer_ctrl_paint_color(&p_color, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);
            break;

        case LIGHT_DEV_TP_RGBC:
        case LIGHT_DEV_TP_RGBW:
            p_color.mode = LIGHT_MODE_WHITE;
            p_color.bt.temper = 1000;
            __ty_app_lig_enter_paint_prepare(p_color.mode);
            app_dimmer_ctrl_paint_color(&p_color, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);
            break;

        case LIGHT_DEV_TP_CW:
        case LIGHT_DEV_TP_C:
                if(FALSE == app_light_get_switch_state()) {
                    TAL_PR_NOTICE("lig is off");
                    break;
                }
                __ty_app_lig_enter_paint_prepare(LIGHT_MODE_WHITE);
                app_paint_single_step_set_temper_no_cycle(LIGHT_IR_NAME, PAINT_STEP_DIR_ADD);
            break;

        case LIGHT_DEV_TP_RGB:
            p_color.mode = LIGHT_MODE_COLOR;
            p_color.hsv.hue = 0;
            p_color.hsv.sat = 0;
            __ty_app_lig_enter_paint_prepare(p_color.mode);
            app_dimmer_ctrl_paint_color(&p_color, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);

            break;
        default:
            break;
    }
}


/**
 * @brief       遥控器开关控制
 *
 * @param[in]   type:   开关类型
 * 
 * @return none
 */
VOID_T __ty_ir_set_switch(LIG_STEP_ONOFF_E type)
{
    if(LIG_SWITCH_ON == type) {
        ty_app_lig_ctrl_switch(TRUE);
    } else if(LIG_SWITCH_OFF == type) {
        ty_app_lig_ctrl_switch(FALSE);
    } else if(LIG_SWITCH_TOGGLE == type) {
        ty_app_lig_ctrl_switch(!app_light_get_switch_state());
    } else {
        ty_app_lig_ctrl_switch(TRUE);
        TAL_PR_ERR("switch type is invalid");
    }
}

/**
 * @brief       遥控器静态彩光颜色调节
 *
 * @param[in]   type:   颜色种类
 * 
 * @return none
 */
VOID_T __ty_app_ir_static_color_set(LIG_STEP_COLOR_ORDER_E type)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    IR_USER_CFG_T *p_ir_cfg = NULL;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_R_BIT) && !(tp & LIGHT_G_BIT) && !(tp & LIGHT_B_BIT)){
        TAL_PR_ERR("color is not support");
        return;
    }

    p_ir_cfg = app_light_ir_find_user_cfg();
    if(p_ir_cfg){
        //亮度记忆判断
        if(1 == p_ir_cfg->cfg.ir_strip_cfg.bright_mem){
            app_paint_method_set_bright_follow(TRUE);
        }else{
            app_paint_method_set_bright_follow(FALSE);
        }
    }else{
        app_paint_method_set_bright_follow(FALSE);
    }

    ty_app_remote_prepare(LIGHT_MODE_COLOR);

    ty_app_lig_interrupt_timing();

    app_paint_single_set_color_hsv(type);//设置单色静态彩光颜色
}


//亮度百分比调节
STATIC VOID_T __ty_ir_set_bright_pct(UCHAR_T pct)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    LIGHT_MODE_E set_mode = LIGHT_MODE_INVALID, cur_mode = LIGHT_MODE_INVALID;

    cur_mode = app_light_get_running_mode();

    TUYA_CALL_ERR_LOG(tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp));

    if((LIGHT_MODE_SCENE == cur_mode) || (LIGHT_MODE_MUSIC == cur_mode)) {
        if(LIGHT_DEV_TP_RGB == tp){
            //三路灯只能切换到彩光模式
            set_mode = LIGHT_MODE_COLOR;
        }else{
            //其他模式下，默认切换到白光模式
            set_mode = LIGHT_MODE_WHITE;
        } 
    }else{
        set_mode = cur_mode;
    }

    ty_app_remote_prepare(set_mode);
    //打断高级定时任务
    ty_app_lig_interrupt_timing();

    ty_app_remote_bright_set(pct);

    return;
}


//色温百分比调节
STATIC VOID_T __ty_ir_set_tempr_pct(UCHAR_T pct)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    LIGHT_MODE_E cur_mode = LIGHT_MODE_INVALID;

    cur_mode = app_light_get_running_mode();

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_W_BIT)){
        //不支持色温
        TAL_PR_ERR("not support");
        return;
    }

    ty_app_remote_prepare(LIGHT_MODE_WHITE);
    //打断高级定时任务
    ty_app_lig_interrupt_timing();

    ty_app_remote_tempr_set(pct);

    return;
}


//亮度步进调节
STATIC VOID_T __ty_ir_set_bright_step(REMOTE_PAINT_STYLE_E style)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    LIGHT_MODE_E set_mode = LIGHT_MODE_INVALID, cur_mode = LIGHT_MODE_INVALID;
    LIGHT_PAINT_T paint = {0};
    UCHAR_T percent = 10;
    IR_USER_CFG_T *p_ir_cfg = NULL;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);

    cur_mode = app_light_get_running_mode();
    if((LIGHT_MODE_SCENE == cur_mode) || (LIGHT_MODE_MUSIC == cur_mode)) {
        if(LIGHT_DEV_TP_RGB == tp){
            //三路灯只能切换到彩光模式
            set_mode = LIGHT_MODE_COLOR;
        }else{
            //其他模式下，默认切换到白光模式
            set_mode = LIGHT_MODE_WHITE;
        }
    }else{
        set_mode = cur_mode;
    }

    ty_app_remote_prepare(set_mode);
    //打断定时
    ty_app_lig_interrupt_timing();

    //同步调光模式
    app_dimmer_get_paint_color(&paint);
    if(LIGHT_MODE_WHITE == set_mode){
        paint.mode = LIGHT_PAINT_MODE_WHITE;
    }else{
        paint.mode = LIGHT_PAINT_MODE_COLOR;
    }
    app_dimmer_set_cache_paint(&paint, FALSE, FALSE);

    p_ir_cfg = app_light_ir_find_user_cfg();
    if(p_ir_cfg){
        percent = p_ir_cfg->cfg.ir_strip_cfg.step_val;
    }

    PAINT_METHOD_CFG_T method_cfg = {0};
    app_paint_method_get_cfg(BLE_REMOTE_NAME, SINGLE_STEP_BRIGHT, &method_cfg);
    method_cfg.step_val = LIG_PERCENT_TO_INT(percent, LIGHT_COLOR_RESOLUTION);
    method_cfg.cycle_type = PAINT_STEP_NO_CYCLE_ONE_WAY;//单向不循环
    method_cfg.is_bright_follow = 1;
    ty_app_remote_hsvbt_step(LIGHT_IR_NAME, SINGLE_STEP_BRIGHT, style, &method_cfg);
    
    return;
}


//色温步进调节
STATIC VOID_T __ty_ir_set_tempr_step(REMOTE_PAINT_STYLE_E style)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    LIGHT_PAINT_T paint = {0};
    UCHAR_T percent = 10;
    IR_USER_CFG_T *p_ir_cfg = NULL;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_W_BIT)){
        //不支持色温
        TAL_PR_ERR("not support");
        return;
    }

    ty_app_remote_prepare(LIGHT_MODE_WHITE);
    //打断定时
    ty_app_lig_interrupt_timing();

    //同步调光模式
    app_dimmer_get_paint_color(&paint);
    paint.mode = LIGHT_PAINT_MODE_WHITE;
    app_dimmer_set_cache_paint(&paint, FALSE, FALSE);

    p_ir_cfg = app_light_ir_find_user_cfg();
    if(p_ir_cfg){
        percent = p_ir_cfg->cfg.ir_strip_cfg.step_val;
    }

    PAINT_METHOD_CFG_T method_cfg = {0};
    app_paint_method_get_cfg(BLE_REMOTE_NAME, SINGLE_STEP_TEMPER, &method_cfg);
    method_cfg.step_val = LIG_PERCENT_TO_INT(percent, LIGHT_COLOR_RESOLUTION);
    method_cfg.cycle_type = PAINT_STEP_NO_CYCLE_ONE_WAY;//单向不循环
    method_cfg.is_bright_follow = 1;
    ty_app_remote_hsvbt_step(LIGHT_IR_NAME, SINGLE_STEP_TEMPER, style, &method_cfg);
    
    return;
}

/**
 * @brief       音乐模式下，速度调节
 *
 * @param[in]   style:  调节方式
 * 
 * @return none
 */
STATIC VOID_T __ty_ir_set_speed(REMOTE_PAINT_STYLE_E style)
{
    app_dimmer_remote_paint_val_dynamic_music_speed_ctrl((PAINT_STYLE_ADD == style) ? TRUE : FALSE);
}

/**
 * @brief       色温3/5档轮询
 *
 * @param[in]   type:   3/5档
 * 
 * @return none
 */
STATIC VOID_T __ty_ir_set_tempr_polling(IR_TEMPR_POLLING_E type)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    LIGHT_PAINT_T paint = {0};

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_W_BIT)){
        //不支持色温
        TAL_PR_ERR("not support");
        return;
    }

    app_dimmer_get_paint_color(&paint);
    paint.mode = LIGHT_PAINT_MODE_WHITE;

    if(IR_TEMPR_POLLING_3 == type){
        //色温三档轮询
        if(paint.bt.temper <= 200){
            paint.bt.temper = 500;
        }else if(paint.bt.temper <= 500){
            paint.bt.temper = 1000;
        }else if(paint.bt.temper <= 1000){
            paint.bt.temper = 200;
        }
    }else if(IR_TEMPR_POLLING_5 == type){
        //色温五档轮询
        if(paint.bt.temper <= 200){
            paint.bt.temper = 400;
        }else if(paint.bt.temper <= 400){
            paint.bt.temper = 600;
        }else if(paint.bt.temper <= 600){
            paint.bt.temper = 800;
        }else if(paint.bt.temper <= 800){
            paint.bt.temper = 1000;
        }else if(paint.bt.temper <= 1000){
            paint.bt.temper = 200;
        }
    }else{
        return;
    }

    ty_app_remote_prepare(LIGHT_MODE_WHITE);
    //打断定时
    ty_app_lig_interrupt_timing();

    app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);
    return;
}


typedef struct{
    BOOL_T bDiyFlag;
    BOOL_T bAlreadyFlag[6];
    UCHAR_T eDiyType;
    // USHORT_T usRedVal;
    // USHORT_T usGreenVal;
    // USHORT_T usBlueVal;
    // USHORT_T usRed[6];
    // USHORT_T usGreen[6];
    // USHORT_T usBlue[6];
    COLOR_RGB_T cur_rgb;
    COLOR_RGB_T rgb[6];
}LIGHT_COLOR_DIY;

// STATIC LIGHT_COLOR_DIY light_color_diy;

/**
 * @brief       R/G/B步进调节
 *
 * @param[in]   color: 颜色类型
 * @param[in]   style: 调节方式
 * 
 * @return none
 */
STATIC VOID_T __ty_ir_rgb_step(LIG_STEP_COLOR_ORDER_E color, REMOTE_PAINT_STYLE_E style)
{
    LIGHT_PAINT_T paint = {0};
    COLOR_HSV_T hsv = {0};
    USHORT_T step = 100; //步进值

    if(PAINT_STYLE_ADD == style){
        //step++
        if(LIG_COLOR_ORDER_RED == color){
            if((sg_ir_diy_cfg.cur_rgb.red + step) <= LIGHT_COLOR_RESOLUTION){
                sg_ir_diy_cfg.cur_rgb.red += step;
            }else{
                sg_ir_diy_cfg.cur_rgb.red = LIGHT_COLOR_RESOLUTION; //最大值
            }
        }

        if(LIG_COLOR_ORDER_GREEN == color){
            if((sg_ir_diy_cfg.cur_rgb.green + step) <= LIGHT_COLOR_RESOLUTION){
                sg_ir_diy_cfg.cur_rgb.green += step;
            }else{
                sg_ir_diy_cfg.cur_rgb.green = LIGHT_COLOR_RESOLUTION; //最大值
            }
        }

        if(LIG_COLOR_ORDER_BLUE == color){
            if((sg_ir_diy_cfg.cur_rgb.blue + step) <= LIGHT_COLOR_RESOLUTION){
                sg_ir_diy_cfg.cur_rgb.blue += step;
            }else{
                sg_ir_diy_cfg.cur_rgb.blue = LIGHT_COLOR_RESOLUTION; //最大值
            }
        }
    }else{
        //step--
        if(LIG_COLOR_ORDER_RED == color){
            if(sg_ir_diy_cfg.cur_rgb.red >= step){
                sg_ir_diy_cfg.cur_rgb.red -= step;
            }else{
                sg_ir_diy_cfg.cur_rgb.red = 0; //最小值
            }
        }

        if(LIG_COLOR_ORDER_GREEN == color){
            if(sg_ir_diy_cfg.cur_rgb.green >= step){
                sg_ir_diy_cfg.cur_rgb.green -= step;
            }else{
                sg_ir_diy_cfg.cur_rgb.green = 0; //最小值
            }
        }

        if(LIG_COLOR_ORDER_BLUE == color){
            if(sg_ir_diy_cfg.cur_rgb.blue >= step){
                sg_ir_diy_cfg.cur_rgb.blue -= step;
            }else{
                sg_ir_diy_cfg.cur_rgb.blue = 0; //最小值
            }
        }
    }

    TAL_PR_NOTICE("rgb(%d, %d, %d)", sg_ir_diy_cfg.cur_rgb.red, sg_ir_diy_cfg.cur_rgb.green, sg_ir_diy_cfg.cur_rgb.blue);

    tbs_rgb_to_hsv(sg_ir_diy_cfg.cur_rgb.red, sg_ir_diy_cfg.cur_rgb.green, sg_ir_diy_cfg.cur_rgb.blue, \
                    &hsv.hue, &hsv.sat, &hsv.val);

    app_dimmer_get_paint_color(&paint);
    paint.mode = LIGHT_PAINT_MODE_COLOR;
    memcpy(&paint.hsv, &hsv, SIZEOF(COLOR_HSV_T));
    app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);

    return;
}

//rgb步进调节
STATIC VOID_T __ty_ir_set_rgb_step(LIG_STEP_COLOR_ORDER_E color, REMOTE_PAINT_STYLE_E style)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    // 检查是否同时支持R、G、B三个颜色通道
    if(!(tp & LIGHT_R_BIT) || !(tp & LIGHT_G_BIT) || !(tp & LIGHT_B_BIT)){
        TAL_PR_ERR("color not support, tp=0x%02x", tp);
        return;
    }

    if(FALSE == sg_ir_diy_cfg.is_running){
        PR_ERR("diy is start");
        return;
    }

    ty_app_remote_prepare(LIGHT_MODE_COLOR);
    //打断定时
    ty_app_lig_interrupt_timing();

    __ty_ir_rgb_step(color, style);
    
    return;
}


//diy颜色
VOID_T __ty_ir_set_rgb_diy(UCHAR_T idx)
{
    LIGHT_PAINT_T paint = {0};

    if(idx >= IR_DIY_COLOR_MAX_NUM) {
        TAL_PR_ERR("diy idx is invalid");
        return;
    }

    if(sg_ir_diy_cfg.cur_idx == idx) {
        sg_ir_diy_cfg.is_running = FALSE;
        sg_ir_diy_cfg.cur_idx = IR_DIY_COLOR_MAX_NUM;
        sg_ir_diy_cfg.diy_rgb[idx].red = sg_ir_diy_cfg.cur_rgb.red;
        sg_ir_diy_cfg.diy_rgb[idx].green = sg_ir_diy_cfg.cur_rgb.green;
        sg_ir_diy_cfg.diy_rgb[idx].blue = sg_ir_diy_cfg.cur_rgb.blue;
    }else{
        sg_ir_diy_cfg.is_running = TRUE;
        sg_ir_diy_cfg.cur_idx = idx;
        sg_ir_diy_cfg.cur_rgb.red = sg_ir_diy_cfg.diy_rgb[idx].red;
        sg_ir_diy_cfg.cur_rgb.green = sg_ir_diy_cfg.diy_rgb[idx].green;
        sg_ir_diy_cfg.cur_rgb.blue = sg_ir_diy_cfg.diy_rgb[idx].blue;

        paint.mode = LIGHT_PAINT_MODE_COLOR;
        tbs_rgb_to_hsv(sg_ir_diy_cfg.cur_rgb.red, sg_ir_diy_cfg.cur_rgb.green, sg_ir_diy_cfg.cur_rgb.blue, \
                        &paint.hsv.hue, &paint.hsv.sat, &paint.hsv.val);

        TAL_PR_NOTICE("rgb(%d, %d, %d)", sg_ir_diy_cfg.diy_rgb[idx].red, sg_ir_diy_cfg.diy_rgb[idx].green, sg_ir_diy_cfg.diy_rgb[idx].blue);

        ty_app_remote_prepare(paint.mode);

        ty_app_lig_interrupt_timing();

        app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);
    }

    return;
}

//停止diy颜色
VOID_T __ty_ir_diy_stop(VOID_T)
{
    sg_ir_diy_cfg.is_running = FALSE;
    sg_ir_diy_cfg.cur_idx = IR_DIY_COLOR_MAX_NUM;
}


//app场景循环
VOID_T __ty_ir_app_scene_loop(VOID_T)
{
    ty_app_remote_prepare(LIGHT_MODE_SCENE);

    //打断定时
    ty_app_lig_interrupt_timing();
    #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
    app_dimmer_change_default_scene(TRUE);
    #endif
}




/**
* @brief 注册红外情景功能
*
* @param[in] func 红外功能id
*
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET app_light_ir_func_ext_scene_register(UCHAR_T func)
{
    if(func > 126) {
        return OPRT_INVALID_PARM;
    }

    if(86 == func){
        ir_scene_enable_flag.exist_scene_white_gradu = TRUE;
    }else if(87 == func){
        ir_scene_enable_flag.exist_scene_white_flash = TRUE;
    }else if(88 == func){
        ir_scene_enable_flag.exist_scene_cw_gradu = TRUE;
    }else if(89 == func){
        ir_scene_enable_flag.exist_scene_cw_jump = TRUE;
    }else if(90 == func){
        ir_scene_enable_flag.exist_scene_rgb_gradu = TRUE;
    }else if(91 == func){
        ir_scene_enable_flag.exist_scene_rgb_jump = TRUE;
    }else if(92 == func){
        ir_scene_enable_flag.exist_scene_color_gradu = TRUE;
    }else if(93 == func){
        ir_scene_enable_flag.exist_scene_color_jump = TRUE;
    }else if(94 == func){
        ir_scene_enable_flag.exist_scene_rgb_flash = TRUE;
    }else if(95 == func){
        ir_scene_enable_flag.exist_scene_signle_flash = TRUE;
    }else if(96 == func){
        ir_scene_enable_flag.exist_scene_rgb_shade = TRUE;
    }else if(97 == func){
        ir_scene_enable_flag.exist_scene_signle_shade  = TRUE;
    } else {
        return OPRT_NOT_FOUND;
    }

    ir_scene_enable_flag.exist_scene_list[ir_scene_enable_flag.exist_scene_max] = func;
    ir_scene_enable_flag.exist_scene_max++;

    return OPRT_OK;
}

/**
 * @brief             获取扩展场景列表
 * 
 * @param scene_list     红外场景列表
 * @param scene_num      红外场景数量
 * 
 * @return OPERATE_RET   OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_ir_func_ext_scene_get(UCHAR_T *scene_list, UCHAR_T *scene_num)
{
    TUYA_CHECK_NULL_RETURN(scene_list, OPRT_INVALID_PARM);
    TUYA_CHECK_NULL_RETURN(scene_num, OPRT_INVALID_PARM);

    *scene_num = ir_scene_enable_flag.exist_scene_max;
    memcpy(scene_list, ir_scene_enable_flag.exist_scene_list, ir_scene_enable_flag.exist_scene_max);

    return OPRT_OK;
}

// /**
// * @brief 获取扩展场景列表
// *
// * @param[out] scene_list 场景ID列表，调用者需要保证数组足够大
// * @param[out] scene_num 场景数量
// *
// * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
// */
// OPERATE_RET app_light_ir_get_ext_scene_list(UCHAR_T *scene_list, UCHAR_T *scene_num)
// {
//     TUYA_CHECK_NULL_RETURN(scene_list, OPRT_INVALID_PARM);
//     TUYA_CHECK_NULL_RETURN(scene_num, OPRT_INVALID_PARM);

//     *scene_num = ir_scene_enable_flag.exist_scene_max;
//     memcpy(scene_list, ir_scene_enable_flag.exist_scene_list, ir_scene_enable_flag.exist_scene_max);

//     return OPRT_OK;
// }



// STATIC OPERATE_RET app_dimmer_enter_remote_scene(UCHAR_T ext_scene_num)
// {
//     UCHAR_T *tmpbuf = NULL;

//     PR_NOTICE("remote scene num: %d", ext_scene_num);

//     switch (ext_scene_num) {
//         case IR_SCENE_WHITE_BREATH:
//             tmpbuf = (UCHAR_T *)Malloc(strlen(DIY_SCENE4_BREATH_DEFAULT_C) + 1);
//             memset(tmpbuf, 0x00, strlen(DIY_SCENE4_BREATH_DEFAULT_C) + 1);
//             memcpy(tmpbuf, DIY_SCENE4_BREATH_DEFAULT_C, strlen(DIY_SCENE4_BREATH_DEFAULT_C));
//             break;
//         case IR_SCENE_WHITE_FLASH:
//             tmpbuf = (UCHAR_T *)Malloc(strlen(DIY_SCENE4_FLASH_DEFAULT_C) + 1);
//             memset(tmpbuf, 0x00, strlen(DIY_SCENE4_FLASH_DEFAULT_C) + 1);
//             memcpy(tmpbuf, DIY_SCENE4_FLASH_DEFAULT_C, strlen(DIY_SCENE4_FLASH_DEFAULT_C));
//             break;
//         case IR_SCENE_CW_SHADE:
//             tmpbuf = (UCHAR_T *)Malloc(strlen(DIY_SCENE4_GRADUL_DEFAULT_CW) + 1);
//             memset(tmpbuf, 0x00, strlen(DIY_SCENE4_GRADUL_DEFAULT_CW) + 1);
//             memcpy(tmpbuf, DIY_SCENE4_GRADUL_DEFAULT_CW, strlen(DIY_SCENE4_GRADUL_DEFAULT_CW));
//             break;
//         case IR_SCENE_CW_JUMP:
//             tmpbuf = (UCHAR_T *)Malloc(strlen(DIY_SCENE4_JUMP_DEFAULT_CW) + 1);
//             memset(tmpbuf, 0x00, strlen(DIY_SCENE4_JUMP_DEFAULT_CW) + 1);
//             memcpy(tmpbuf, DIY_SCENE4_JUMP_DEFAULT_CW, strlen(DIY_SCENE4_JUMP_DEFAULT_CW));
//             break;
//         case IR_SCENE_COLOR_3_SHADE:
//             tmpbuf = (UCHAR_T *)Malloc(strlen(DIY_SCENE8_GRADUL_DEFAULT_COLOR3) + 1);
//             memset(tmpbuf, 0x00, strlen(DIY_SCENE8_GRADUL_DEFAULT_COLOR3) + 1);
//             memcpy(tmpbuf, DIY_SCENE8_GRADUL_DEFAULT_COLOR3, strlen(DIY_SCENE8_GRADUL_DEFAULT_COLOR3));
//             break;
//         case IR_SCENE_COLOR_3_JUMP:
//             tmpbuf = (UCHAR_T *)Malloc(strlen(DIY_SCENE8_JUMP_DEFAULT_COLOR3) + 1);
//             memset(tmpbuf, 0x00, strlen(DIY_SCENE8_JUMP_DEFAULT_COLOR3) + 1);
//             memcpy(tmpbuf, DIY_SCENE8_JUMP_DEFAULT_COLOR3, strlen(DIY_SCENE8_JUMP_DEFAULT_COLOR3));
//             break;
//         case IR_SCENE_COLOR_7_SHADE:
//             tmpbuf = (UCHAR_T *)Malloc(strlen(DIY_SCENE8_GRADUL_DEFAULT_COLOR7) + 1);
//             memset(tmpbuf, 0x00, strlen(DIY_SCENE8_GRADUL_DEFAULT_COLOR7) + 1);
//             memcpy(tmpbuf, DIY_SCENE8_GRADUL_DEFAULT_COLOR7, strlen(DIY_SCENE8_GRADUL_DEFAULT_COLOR7));
//             break;
//         case IR_SCENE_COLOR_7_JUMP:
//             tmpbuf = (UCHAR_T *)Malloc(strlen(DIY_SCENE8_JUMP_DEFAULT_COLOR7) + 1);
//             memset(tmpbuf, 0x00, strlen(DIY_SCENE8_JUMP_DEFAULT_COLOR7) + 1);
//             memcpy(tmpbuf, DIY_SCENE8_JUMP_DEFAULT_COLOR7, strlen(DIY_SCENE8_JUMP_DEFAULT_COLOR7));
//             break;
//         case IR_SCENE_COLOR_3_FLASH:
//             tmpbuf = (UCHAR_T *)Malloc(strlen(DIY_SCENE8_FLASH_DEFAULT_COLOR3) + 1);
//             memset(tmpbuf, 0x00, strlen(DIY_SCENE8_FLASH_DEFAULT_COLOR3) + 1);
//             memcpy(tmpbuf, DIY_SCENE8_FLASH_DEFAULT_COLOR3, strlen(DIY_SCENE8_FLASH_DEFAULT_COLOR3));
//             break;
//         case IR_SCENE_COLOR_1_FLASH:
//             tmpbuf = (UCHAR_T *)Malloc(strlen(DIY_SCENE8_FLASH_DEFAULT_RED) + 1);
//             memset(tmpbuf, 0x00, strlen(DIY_SCENE8_FLASH_DEFAULT_RED) + 1);
//             memcpy(tmpbuf, DIY_SCENE8_FLASH_DEFAULT_RED, strlen(DIY_SCENE8_FLASH_DEFAULT_RED));
//             break;
//         case IR_SCENE_COLOR_3_BREATH:
//             tmpbuf = (UCHAR_T *)Malloc(strlen(DIY_SCENE8_BREATH_DEFAULT_COLOR3) + 1);
//             memset(tmpbuf, 0x00, strlen(DIY_SCENE8_BREATH_DEFAULT_COLOR3) + 1);
//             memcpy(tmpbuf, DIY_SCENE8_BREATH_DEFAULT_COLOR3, strlen(DIY_SCENE8_BREATH_DEFAULT_COLOR3));
//             break;
//         case IR_SCENE_COLOR_1_BREATH:
//             tmpbuf = (UCHAR_T *)Malloc(strlen(DIY_SCENE8_BREATH_DEFAULT_RED) + 1);
//             memset(tmpbuf, 0x00, strlen(DIY_SCENE8_BREATH_DEFAULT_RED) + 1);
//             memcpy(tmpbuf, DIY_SCENE8_BREATH_DEFAULT_RED, strlen(DIY_SCENE8_BREATH_DEFAULT_RED));
//             break;
//         default:
//             break;
//     }

//     ir_set_light_scene(tmpbuf);

//     PR_NOTICE("tmpbuf:%s", tmpbuf);

//     tal_free(tmpbuf); tmpbuf = NULL;

//     return OPRT_OK;
// }

CONST STATIC UCHAR_T remote_scene_map[] = {
    IR_SCENE_WHITE_BREATH,   // 86
    IR_SCENE_WHITE_FLASH,    // 87
    IR_SCENE_CW_SHADE,       // 88
    IR_SCENE_CW_JUMP,        // 89
    IR_SCENE_COLOR_3_SHADE,  // 90
    IR_SCENE_COLOR_3_JUMP,   // 91
    IR_SCENE_COLOR_7_SHADE,  // 92
    IR_SCENE_COLOR_7_JUMP,   // 93
    IR_SCENE_COLOR_3_FLASH,   // 94
    IR_SCENE_COLOR_1_FLASH,   // 95
    IR_SCENE_COLOR_3_BREATH,  // 96
    IR_SCENE_COLOR_1_BREATH,  // 97
};

UCHAR_T __ty_ir_dynamic_scene_get_idx(UCHAR_T scene_id)
{
    for (UCHAR_T i = 0; i < SIZEOF(remote_scene_map); i++) {
        if (remote_scene_map[i] == scene_id) {
            return i;
        }
    }
    return 0xFF; // 未找到对应的场景ID
}

/**
 * @brief          切换红外遥控器预设场景
 *
 * @param[in] :    is_add     TRUE:  每切换一次，场景序列递增 
 *                            FALSE: 每切换一次，场景序列递减 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_change_remote_scene_loop(BOOL_T is_add)
{
    STATIC BOOL_T is_first_flag = FALSE;
    UINT_T scene_idx = ir_scene_enable_flag.exist_scene_current_idx;

    for (UCHAR_T i = 0; i < ir_scene_enable_flag.exist_scene_max; i++) {
        PR_DEBUG("---[%d]:%d", i, ir_scene_enable_flag.exist_scene_list[i]);
    }

    if(is_add) {
        scene_idx++;
        scene_idx = scene_idx % ir_scene_enable_flag.exist_scene_max;
    } else {
        scene_idx = (0 == scene_idx) ? (ir_scene_enable_flag.exist_scene_max-1) : (scene_idx-1);
    }

    if(!is_first_flag) {
        is_first_flag = TRUE;
        //第一次进入，直接设置为第一个场景
        scene_idx = 0;
    }

    ir_scene_enable_flag.exist_scene_current_idx = scene_idx;

    // if(TRUE == app_dimmer_scene_change_index_reset_flag) {
    //     scene_idx = 0;
    //     app_dimmer_scene_change_index_reset_flag = FALSE;
    // }

    UCHAR_T idx = __ty_ir_dynamic_scene_get_idx(ir_scene_enable_flag.exist_scene_list[scene_idx]);
    if(0xFF == idx) {
        PR_ERR("Invalid scene ID: %d", ir_scene_enable_flag.exist_scene_list[scene_idx]);
        return OPRT_INVALID_PARM;
    }
    #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
    __ty_ir_set_remote_dynamic_scene(idx);
    #endif

    return OPRT_OK;
}


/**
 * @brief          切换红外遥控器预设场景
 *
 * @param[in] :    is_add     TRUE:  每切换一次，场景序列递增 
 *                            FALSE: 每切换一次，场景序列递减 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_change_remote_scene(BOOL_T is_add)
{
    STATIC BOOL_T is_first_flag = FALSE;
    UCHAR_T scene_idx = ir_scene_enable_flag.exist_scene_current_idx;

    for (UCHAR_T i = 0; i < ir_scene_enable_flag.exist_scene_max; i++) {
        PR_DEBUG("---[%d]:%d", i, ir_scene_enable_flag.exist_scene_list[i]);
    }

    if(is_add) {
        scene_idx++;
        if(scene_idx >= ir_scene_enable_flag.exist_scene_max - 1) {
            scene_idx = ir_scene_enable_flag.exist_scene_max - 1;
        }
    } else {
        if(scene_idx > 0) {
            scene_idx--;
        } else {
            scene_idx = 0;
        }
    }

    if(!is_first_flag) {
        is_first_flag = TRUE;
        //第一次进入，直接设置为第一个场景
        scene_idx = 0;
    }

    ir_scene_enable_flag.exist_scene_current_idx = scene_idx;

    // if(TRUE == app_dimmer_scene_change_index_reset_flag) {
    //     scene_idx = 0;
    //     app_dimmer_scene_change_index_reset_flag = FALSE;
    // }

    // return app_dimmer_enter_remote_scene(ir_scene_enable_flag.exist_scene_list[scene_idx]);

    UCHAR_T idx = __ty_ir_dynamic_scene_get_idx(ir_scene_enable_flag.exist_scene_list[scene_idx]);
    if(0xFF == idx) {
        PR_ERR("Invalid scene ID: %d", ir_scene_enable_flag.exist_scene_list[scene_idx]);
        return OPRT_INVALID_PARM;
    }
    #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
    __ty_ir_set_remote_dynamic_scene(idx);
    #endif

    return OPRT_OK;
}

//单色白光渐明渐暗(暖光/冷光)
 #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
VOID __ty_ir_set_scene_single_white_breath(VOID_T)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    CHAR_T *tmpbuf = NULL;
    STATIC UCHAR_T cold_flag = 0;//0-暖光/1-冷光

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_W_BIT)){
        cold_flag = 1; //不支持色温
    }

    if(0 == cold_flag){
        tmpbuf = (CHAR_T *)Malloc(strlen(DIY_SCENE4_BREATH_DEFAULT_W) + 1);
        if(NULL == tmpbuf) {
            TAL_PR_ERR("malloc failed");
            return;
        }
        memcpy(tmpbuf, DIY_SCENE4_BREATH_DEFAULT_W, strlen(DIY_SCENE4_BREATH_DEFAULT_W));
        cold_flag = 1;
    }else{
        tmpbuf = (CHAR_T *)Malloc(strlen(DIY_SCENE4_BREATH_DEFAULT_C) + 1);
        if(NULL == tmpbuf) {
            TAL_PR_ERR("malloc failed");
            return;
        }
        memcpy(tmpbuf, DIY_SCENE4_BREATH_DEFAULT_C, strlen(DIY_SCENE4_BREATH_DEFAULT_C));
        cold_flag = 0;
    }

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL;
}


//单色白光光频闪(暖光/冷光)
VOID __ty_ir_set_scene_single_white_flash(VOID_T)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    CHAR_T *tmpbuf = NULL;
    STATIC UCHAR_T cold_flag = 0;//0-暖光/1-冷光

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_W_BIT)){
        cold_flag = 1; //不支持色温
    }

    if(0 == cold_flag){
        tmpbuf = (CHAR_T *)Malloc(strlen(DIY_SCENE4_FLASH_DEFAULT_W) + 1);
        if(NULL == tmpbuf) {
            TAL_PR_ERR("malloc failed");
            return;
        }
        memcpy(tmpbuf, DIY_SCENE4_FLASH_DEFAULT_W, strlen(DIY_SCENE4_FLASH_DEFAULT_W));
        cold_flag = 1;
    }else{
        tmpbuf = (CHAR_T *)Malloc(strlen(DIY_SCENE4_FLASH_DEFAULT_C) + 1);
        if(NULL == tmpbuf) {
            TAL_PR_ERR("malloc failed");
            return;
        }
        memcpy(tmpbuf, DIY_SCENE4_FLASH_DEFAULT_C, strlen(DIY_SCENE4_FLASH_DEFAULT_C));
        cold_flag = 0;
    }

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL; 
}

//冷暖渐变
VOID __ty_ir_set_scene_cw_shade(VOID_T)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    CHAR_T *tmpbuf = NULL;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_W_BIT)){
        TAL_PR_ERR("not support");
        return; //不支持色温
    }

    tmpbuf = (CHAR_T *)Malloc(strlen(DIY_SCENE4_GRADUL_DEFAULT_CW) + 1);
    if(NULL == tmpbuf) {
        TAL_PR_ERR("malloc failed");
        return;
    }
    memcpy(tmpbuf, DIY_SCENE4_GRADUL_DEFAULT_CW, strlen(DIY_SCENE4_GRADUL_DEFAULT_CW));

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL; 
}


//冷暖跳变
VOID __ty_ir_set_scene_cw_jump(VOID_T)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    CHAR_T *tmpbuf = NULL;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_W_BIT)){
        TAL_PR_ERR("not support");
        return; //不支持色温
    }

    tmpbuf = (CHAR_T *)Malloc(strlen(DIY_SCENE4_JUMP_DEFAULT_CW) + 1);
    if(NULL == tmpbuf) {
        TAL_PR_ERR("malloc failed");
        return;
    }
    memcpy(tmpbuf, DIY_SCENE4_JUMP_DEFAULT_CW, strlen(DIY_SCENE4_JUMP_DEFAULT_CW));

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL; 
}


//rgb三色渐变
VOID __ty_ir_set_scene_rgb_shade(VOID_T)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    CHAR_T *tmpbuf = NULL;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_R_BIT) || !(tp & LIGHT_G_BIT) || !(tp & LIGHT_B_BIT)){
        TAL_PR_ERR("color not support");
        return;
    }

    tmpbuf = (CHAR_T *)Malloc(strlen(DIY_SCENE8_GRADUL_DEFAULT_COLOR3) + 1);
    if(NULL == tmpbuf) {
        TAL_PR_ERR("malloc failed");
        return;
    }
    memcpy(tmpbuf, DIY_SCENE8_GRADUL_DEFAULT_COLOR3, strlen(DIY_SCENE8_GRADUL_DEFAULT_COLOR3));

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL; 
}


//rgb三色跳变
VOID __ty_ir_set_scene_rgb_jump(VOID_T)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    CHAR_T *tmpbuf = NULL;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_R_BIT) || !(tp & LIGHT_G_BIT) || !(tp & LIGHT_B_BIT)){
        TAL_PR_ERR("color not support");
        return;
    }

    tmpbuf = (CHAR_T *)Malloc(strlen(DIY_SCENE8_JUMP_DEFAULT_COLOR3) + 1);
    if(NULL == tmpbuf) {
        TAL_PR_ERR("malloc failed");
        return;
    }
    memcpy(tmpbuf, DIY_SCENE8_JUMP_DEFAULT_COLOR3, strlen(DIY_SCENE8_JUMP_DEFAULT_COLOR3));

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL; 
}


//rgb三色频闪
VOID __ty_ir_set_scene_rgb_flash(VOID_T)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    CHAR_T *tmpbuf = NULL;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_R_BIT) || !(tp & LIGHT_G_BIT) || !(tp & LIGHT_B_BIT)){
        TAL_PR_ERR("color not support");
        return;
    }

    tmpbuf = (CHAR_T *)Malloc(strlen(DIY_SCENE8_FLASH_DEFAULT_COLOR3) + 1);
    if(NULL == tmpbuf) {
        TAL_PR_ERR("malloc failed");
        return;
    }
    memcpy(tmpbuf, DIY_SCENE8_FLASH_DEFAULT_COLOR3, strlen(DIY_SCENE8_FLASH_DEFAULT_COLOR3));

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL; 
}


//rgb三色渐明渐暗
VOID __ty_ir_set_scene_rgb_breath(VOID_T)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    CHAR_T *tmpbuf = NULL;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_R_BIT) || !(tp & LIGHT_G_BIT) || !(tp & LIGHT_B_BIT)){
        TAL_PR_ERR("color not support");
        return;
    }

    tmpbuf = (CHAR_T *)Malloc(strlen(DIY_SCENE8_BREATH_DEFAULT_COLOR3) + 1);
    if(NULL == tmpbuf) {
        TAL_PR_ERR("malloc failed");
        return;
    }
    memcpy(tmpbuf, DIY_SCENE8_BREATH_DEFAULT_COLOR3, strlen(DIY_SCENE8_BREATH_DEFAULT_COLOR3));

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL; 
}

//七色渐变
VOID __ty_ir_set_scene_seven_shade(VOID_T)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    CHAR_T *tmpbuf = NULL;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_R_BIT) || !(tp & LIGHT_G_BIT) || !(tp & LIGHT_B_BIT)){
        TAL_PR_ERR("color not support");
        return;
    }

    tmpbuf = (CHAR_T *)Malloc(strlen(DIY_SCENE8_GRADUL_DEFAULT_COLOR7) + 1);
    if(NULL == tmpbuf) {
        TAL_PR_ERR("malloc failed");
        return;
    }
    memcpy(tmpbuf, DIY_SCENE8_GRADUL_DEFAULT_COLOR7, strlen(DIY_SCENE8_GRADUL_DEFAULT_COLOR7));

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL; 
}


//七色跳变
VOID __ty_ir_set_scene_seven_jump(VOID_T)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    CHAR_T *tmpbuf = NULL;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_R_BIT) || !(tp & LIGHT_G_BIT) || !(tp & LIGHT_B_BIT)){
        TAL_PR_ERR("color not support");
        return;
    }

    tmpbuf = (CHAR_T *)Malloc(strlen(DIY_SCENE8_JUMP_DEFAULT_COLOR7) + 1);
    if(NULL == tmpbuf) {
        TAL_PR_ERR("malloc failed");
        return;
    }
    memcpy(tmpbuf, DIY_SCENE8_JUMP_DEFAULT_COLOR7, strlen(DIY_SCENE8_JUMP_DEFAULT_COLOR7));

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL; 
}


//单色彩光频闪(7色)
VOID_T __ty_ir_set_scene_single_color_flash(VOID_T)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    CHAR_T *tmpbuf = NULL;
    STATIC UCHAR_T idx = 0; //0-红色/1-绿色/2-蓝色/3-黄色/4-紫色/5-青色/6-白色

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_R_BIT) || !(tp & LIGHT_G_BIT) || !(tp & LIGHT_B_BIT)){
        TAL_PR_ERR("color not support");
        return;
    }

    tmpbuf = (CHAR_T *)Malloc(strlen(DIY_SCENE8_FLASH_DEFAULT_RED) + 1);
    if(NULL == tmpbuf) {
        TAL_PR_ERR("malloc failed");
        return;
    }

    if(0 == idx){
        memcpy(tmpbuf, DIY_SCENE8_FLASH_DEFAULT_RED, strlen(DIY_SCENE8_FLASH_DEFAULT_RED));
    }else if(1 == idx){
        memcpy(tmpbuf, DIY_SCENE8_FLASH_DEFAULT_GREEN, strlen(DIY_SCENE8_FLASH_DEFAULT_RED));
    }else if(2 == idx){
        memcpy(tmpbuf, DIY_SCENE8_FLASH_DEFAULT_BLUE, strlen(DIY_SCENE8_FLASH_DEFAULT_GREEN));
    }else if(3 == idx){
        memcpy(tmpbuf, DIY_SCENE8_FLASH_DEFAULT_YELLOW, strlen(DIY_SCENE8_FLASH_DEFAULT_BLUE));
    }else if(4 == idx){
        memcpy(tmpbuf, DIY_SCENE8_FLASH_DEFAULT_CYAN, strlen(DIY_SCENE8_FLASH_DEFAULT_YELLOW));
    }else if(5 == idx){
        memcpy(tmpbuf, DIY_SCENE8_FLASH_DEFAULT_PURPLE, strlen(DIY_SCENE8_FLASH_DEFAULT_PURPLE));
    }else if(6 == idx){
        memcpy(tmpbuf, DIY_SCENE8_FLASH_DEFAULT_WHITE, strlen(DIY_SCENE8_FLASH_DEFAULT_CYAN));
    }else{
        TAL_PR_ERR("idx is invalid");
        if(tmpbuf){
            tal_free(tmpbuf);
            tmpbuf = NULL;
        }
        return;
    }

    idx = (idx + 1)%7;

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL;
    return;
}


//单色频闪(白光/彩光)
VOID_T __ty_ir_set_scene_single_flash(VOID_T)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);

    if((LIGHT_DEV_TP_CW == tp) || (LIGHT_DEV_TP_C == tp)){
        //1路灯/2路灯
        __ty_ir_set_scene_single_white_flash();
        return;
    }

    if(LIGHT_DEV_TP_RGB == tp || LIGHT_DEV_TP_RGBC == tp || LIGHT_DEV_TP_RGBCW == tp){
        //3路灯/4路灯/5路灯
        __ty_ir_set_scene_single_color_flash();
        return;
    }
}

//单色彩光频闪(7色)
VOID_T __ty_ir_set_scene_single_color_breath(VOID_T)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    CHAR_T *tmpbuf = NULL;
    STATIC UCHAR_T idx = 0; //0-红色/1-绿色/2-蓝色/3-黄色/4-紫色/5-青色/6-白色

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_R_BIT) || !(tp & LIGHT_G_BIT) || !(tp & LIGHT_B_BIT)){
        TAL_PR_ERR("color not support");
        return;
    }

    tmpbuf = (CHAR_T *)Malloc(strlen(DIY_SCENE8_BREATH_DEFAULT_RED) + 1);
    if(NULL == tmpbuf) {
        TAL_PR_ERR("malloc failed");
        return;
    }

    if(0 == idx){
        memcpy(tmpbuf, DIY_SCENE8_BREATH_DEFAULT_RED, strlen(DIY_SCENE8_BREATH_DEFAULT_RED));
    }else if(1 == idx){
        memcpy(tmpbuf, DIY_SCENE8_BREATH_DEFAULT_GREEN, strlen(DIY_SCENE8_BREATH_DEFAULT_GREEN));
    }else if(2 == idx){
        memcpy(tmpbuf, DIY_SCENE8_BREATH_DEFAULT_BLUE, strlen(DIY_SCENE8_BREATH_DEFAULT_BLUE));
    }else if(3 == idx){
        memcpy(tmpbuf, DIY_SCENE8_BREATH_DEFAULT_YELLOW, strlen(DIY_SCENE8_BREATH_DEFAULT_YELLOW));
    }else if(4 == idx){
        memcpy(tmpbuf, DIY_SCENE8_BREATH_DEFAULT_CYAN, strlen(DIY_SCENE8_BREATH_DEFAULT_CYAN));
    }else if(5 == idx){
        memcpy(tmpbuf, DIY_SCENE8_BREATH_DEFAULT_PURPLE, strlen(DIY_SCENE8_BREATH_DEFAULT_PURPLE));
    }else if(6 == idx){
        memcpy(tmpbuf, DIY_SCENE8_BREATH_DEFAULT_WHITE, strlen(DIY_SCENE8_BREATH_DEFAULT_WHITE));
    }else{
        TAL_PR_ERR("idx is invalid");
        if(tmpbuf){
            tal_free(tmpbuf);
            tmpbuf = NULL;
        }
        return;
    }

    idx = (idx + 1)%7;

    ir_set_light_scene(tmpbuf);

    tal_free(tmpbuf);
    tmpbuf = NULL;
    return;
}

//单色渐明渐暗(白光/彩光)
VOID_T __ty_ir_set_scene_single_breath(VOID_T)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);

    if((LIGHT_DEV_TP_CW == tp) || (LIGHT_DEV_TP_C == tp)){
        //1路灯/2路灯
        __ty_ir_set_scene_single_white_breath();
        return;
    }

    if(LIGHT_DEV_TP_RGB == tp || LIGHT_DEV_TP_RGBC == tp || LIGHT_DEV_TP_RGBCW == tp){
        //3路灯/4路灯/5路灯
        __ty_ir_set_scene_single_color_breath();
        return;
    }
}
#endif

//动态场景
VOID_T __ty_ir_set_remote_dynamic_scene(UCHAR_T type)
{
    #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
    PR_NOTICE("remote scene:%d", type);

    switch (type){
        case LIG_IR_DIY_SCENE_WHITE_BREATH:{
            __ty_ir_set_scene_single_white_breath();
        }break;
        case LIG_IR_DIY_SCENE_WHITE_FLASH:{
            __ty_ir_set_scene_single_white_flash();
        }break;
        case LIG_IR_DIY_SCENE_CW_SHADE:{
            __ty_ir_set_scene_cw_shade();
        }break;
        case LIG_IR_DIY_SCENE_CW_JUMP:{
            __ty_ir_set_scene_cw_jump();
        }break;
        case LIG_IR_DIY_SCENE_COLOR_3_SHADE:{
            __ty_ir_set_scene_rgb_shade();
        }break;
        case LIG_IR_DIY_SCENE_COLOR_3_JUMP:{
            __ty_ir_set_scene_rgb_jump();
        }break;
        case LIG_IR_DIY_SCENE_COLOR_7_SHADE:{
            __ty_ir_set_scene_seven_shade();
        }break;
        case LIG_IR_DIY_SCENE_COLOR_7_JUMP:{
            __ty_ir_set_scene_seven_jump();
        }break;
        case LIG_IR_DIY_SCENE_COLOR_3_FLASH:{
            __ty_ir_set_scene_rgb_flash();
        }break;
        case LIG_IR_DIY_SCENE_COLOR_1_FLASH:{
            __ty_ir_set_scene_single_flash();
        }break;
        case LIG_IR_DIY_SCENE_COLOR_3_BREATH:{
            __ty_ir_set_scene_rgb_breath();
        }break;
        case LIG_IR_DIY_SCENE_COLOR_1_BREATH:{
            __ty_ir_set_scene_single_breath();
        }break;
        default:
        break;
    }
    #endif
}



//遥控器场景循环
STATIC VOID_T __ty_ir_remote_scene_loop(VOID_T)
{
    ty_app_remote_prepare(LIGHT_MODE_SCENE);

    ty_app_lig_interrupt_timing();

    app_dimmer_change_remote_scene_loop(TRUE);

}

//遥控器场景上一个
STATIC VOID_T __ty_ir_remote_scene_prev(VOID_T)
{
    __ty_app_lig_enter_scene_prepare();

    ty_app_lig_interrupt_timing();

    app_dimmer_change_remote_scene(FALSE); // FALSE表示向后循环
}

//遥控器场景下一个
STATIC VOID_T __ty_ir_remote_scene_next(VOID_T)
{
    __ty_app_lig_enter_scene_prepare();

    ty_app_lig_interrupt_timing();

    app_dimmer_change_remote_scene(TRUE); // TRUE表示向前循环
}

STATIC VOID __ty_ir_remote_scene_loop_cb(TIMER_ID timerID, VOID_T *arg)
{
    __ty_ir_remote_scene_loop();
}

VOID __ty_ir_remote_scene_loop_change_timer_init(VOID)
{
    OPERATE_RET opRet = -1;
    STATIC UCHAR_T init_flag = FALSE;

    if(FALSE == init_flag) {
        opRet = tal_sw_timer_create(__ty_ir_remote_scene_loop_cb, NULL, &__ty_remote_scene_loop_change_timer);
        if (opRet != OPRT_OK) {
            PR_ERR("sys_add_timer err !!!");
            return;
        }
        init_flag = TRUE;
    }
}

/**
 * @berief: remote control scene auto loop change stop
 * @param {bAutoFlag TRUE/FALSE}
 * @param {VOID}
 * @retval: VOID
 */
VOID __ty_ir_remote_scene_change_loop_stop(VOID)
{
    __ty_ir_remote_scene_loop_change_timer_init();

    if (tal_sw_timer_is_running(__ty_remote_scene_loop_change_timer)) {
        tal_sw_timer_stop(__ty_remote_scene_loop_change_timer);
    }
}


/**
 * @berief: remote control scene auto loop change start
 * @param {bAutoFlag TRUE/FALSE}
 * @param {VOID}
 * @retval: VOID
 */
VOID __ty_ir_remote_scene_change_auto_loop_start(VOID)
{
    UINT_T scene_auto_change_time_ms = 0;
    USHORT_T scene_speed_precent = 0;

    __ty_ir_remote_scene_loop_change_timer_init();

    scene_speed_precent = app_dimmer_scene_method_get_current_speed_precent();
    scene_auto_change_time_ms = (UINT_T)((REMOTE_SCENE_AUTO_LOOP_SPEED_MAX - REMOTE_SCENE_AUTO_LOOP_SPEED_MIN) * \
                                    (FLOAT_T)scene_speed_precent / 100.0 + REMOTE_SCENE_AUTO_LOOP_SPEED_MIN);

    PR_NOTICE("scene_speed:%d,scene_auto_change_time_ms:%d", scene_speed_precent, scene_auto_change_time_ms);

    tal_sw_timer_start(__ty_remote_scene_loop_change_timer, scene_auto_change_time_ms, TAL_TIMER_CYCLE);
    tal_sw_timer_trigger(__ty_remote_scene_loop_change_timer);
}


//遥控器场景自动循环
STATIC VOID_T __ty_ir_remote_scene_auto_loop(VOID_T)
{
    __ty_app_lig_enter_scene_prepare();

    ty_app_lig_interrupt_timing();

    __ty_ir_remote_scene_change_auto_loop_start();
}

//红外场景自动循环
STATIC VOID_T __ty_ir_remote_scene_speed_loop(VOID_T)
{
    __ty_app_lig_enter_scene_prepare();

    ty_app_lig_interrupt_timing();

    app_dimmer_scene_single_step_change_speed_loop();
}

//红外场景增减
STATIC VOID_T __ty_ir_remote_scene_speed_step(DIMMER_SCENE_SPEED_CMD is_add)
{
    __ty_app_lig_enter_scene_prepare();

    ty_app_lig_interrupt_timing();

    if(DIMMER_SCENE_SPEED_ADD == is_add) {
        app_dimmer_scene_single_step_change_speed(DIMMER_SCENE_SPEED_ADD);
    } else if(DIMMER_SCENE_SPEED_SUB == is_add) {
        app_dimmer_scene_single_step_change_speed(DIMMER_SCENE_SPEED_SUB);
    }
}

#endif


#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
//本地音乐模式
VOID_T __ty_ir_set_local_music(DIMMER_LOCAL_MUSIC_MODE_E mode_id)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;

    if(mode_id > DIMMER_LOCAL_MUSIC_MODE_MAX){
        TAL_PR_ERR("not support");
    }
    
    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_R_BIT) || !(tp & LIGHT_G_BIT) || !(tp & LIGHT_B_BIT)){
        TAL_PR_ERR("music not support");
        return;
    }

    app_light_set_mode(LIGHT_MODE_MUSIC);

    //打断定时
    ty_app_lig_interrupt_timing();

    app_dimmer_enter_selected_music_mode(LOCAL_MUSIC_TYPE, mode_id);

}


//设置本地音乐灵敏度
VOID_T __ty_ir_set_local_music_sensitivity(REMOTE_PAINT_STYLE_E style)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    UCHAR_T step = 5;
    DIMMER_LOCAL_MUSIC_SENSI_CMD cmd = DIMMER_LOCAL_MUSIC_SENSI_ADD;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_R_BIT) || !(tp & LIGHT_G_BIT) || !(tp & LIGHT_B_BIT)){
        TAL_PR_ERR("music not support");
        return;
    }

    app_dimmer_local_music_method_param(step);
    if(PAINT_STYLE_ADD == style){
        cmd = DIMMER_LOCAL_MUSIC_SENSI_ADD;
    }else if(PAINT_STYLE_SUB == style){
        cmd = DIMMER_LOCAL_MUSIC_SENSI_SUB;
    }else{
        TAL_PR_ERR("style is invalid");
        return;
    }

    app_dimmer_local_music_change_sensi(cmd);
    return;
}

typedef struct {
    BOOL_T local_music_loop_reset_flag; //本地音乐模式循环切换计数器复位标志
    BOOL_T light_night_mode_reset_flag; //灯光夜间模式计数器复位标志
} IR_FUNC_CNT_RESET_FLAG_T;

STATIC IR_FUNC_CNT_RESET_FLAG_T ir_func_cnt_reset_flag = {FALSE, FALSE}; //红外功能计数器复位标志

BOOL_T __ty_ir_local_music_loop_func_cnt_reset_flag_get(VOID_T)
{
    return ir_func_cnt_reset_flag.local_music_loop_reset_flag;
}

VOID_T __ty_ir_local_music_loop_func_cnt_reset_flag_set(IN BOOL_T flag)
{
    ir_func_cnt_reset_flag.local_music_loop_reset_flag = flag;
}

VOID_T ty_app_remote_local_music_loop_func_cnt_reset_flag_release(VOID_T)
{
    //本地音乐模式循环切换计数器复位标志
    ir_func_cnt_reset_flag.local_music_loop_reset_flag = TRUE;
}

//本地音乐模式循环切换
VOID_T __ty_ir_set_local_music_loop(VOID_T)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    BOOL_T cur_switch = FALSE;
    STATIC DIMMER_LOCAL_MUSIC_MODE_E mode_id = DIMMER_LOCAL_MUSIC_MODE_ROCK;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_R_BIT) || !(tp & LIGHT_G_BIT) || !(tp & LIGHT_B_BIT)){
        TAL_PR_ERR("music not support");
        return;
    }

    cur_switch = app_light_get_switch_state();
    if(FALSE == cur_switch){
        //打开开关
        app_light_set_switch_state(TRUE);
    }

    app_light_set_mode(LIGHT_MODE_MUSIC);

    //打断定时
    ty_app_lig_interrupt_timing();

    if(TRUE == __ty_ir_local_music_loop_func_cnt_reset_flag_get()) {
        mode_id = DIMMER_LOCAL_MUSIC_MODE_ROCK;
        PR_NOTICE("local music loop reset");
        __ty_ir_local_music_loop_func_cnt_reset_flag_set(FALSE);
    }

    app_dimmer_enter_selected_music_mode(LOCAL_MUSIC_TYPE, mode_id);

    mode_id = (mode_id + 1) % DIMMER_LOCAL_MUSIC_MODE_MAX;

    return;
}


//本地音乐模式下一个/上一个
VOID_T __ty_ir_set_local_music_prev_next(REMOTE_PAINT_STYLE_E style)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    DIMMER_LOCAL_MUSIC_MODE_E mode_id = DIMMER_LOCAL_MUSIC_MODE_ROCK;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_R_BIT) || !(tp & LIGHT_G_BIT) || !(tp & LIGHT_B_BIT)){
        TAL_PR_ERR("music not support");
        return;
    }

    mode_id = app_dimmer_get_music_mode();
    if(PAINT_STYLE_ADD == style){
        mode_id = (mode_id + 1) % DIMMER_LOCAL_MUSIC_MODE_MAX;
    }else if(PAINT_STYLE_SUB == style){
        mode_id = (mode_id > 0) ? (mode_id - 1) : (DIMMER_LOCAL_MUSIC_MODE_MAX - 1);
    }else{
        TAL_PR_ERR("style is invalid");
        return;
    }

    app_light_set_mode(LIGHT_MODE_MUSIC);

    //打断定时
    ty_app_lig_interrupt_timing();

    app_dimmer_enter_selected_music_mode(LOCAL_MUSIC_TYPE, mode_id);

    return;
}


//设置静态白光
VOID_T __ty_ir_set_static_white(VOID_T)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    LIGHT_PAINT_T paint = {0};
    IR_USER_CFG_T *p_ir_cfg = NULL;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!((tp & LIGHT_C_BIT) || (tp & LIGHT_W_BIT))){
        TAL_PR_ERR("white not support");
        return;
    }

    app_dimmer_get_paint_color(&paint);
    paint.mode = LIGHT_PAINT_MODE_WHITE;
    paint.bt.temper = LIGHT_COLOR_RESOLUTION;

    p_ir_cfg = app_light_ir_find_user_cfg();
    if(p_ir_cfg){
        //亮度记忆判断
        if(0 == p_ir_cfg->cfg.ir_strip_cfg.bright_mem){
            paint.bt.bright = LIGHT_COLOR_RESOLUTION;
        }
    }

    app_light_set_mode(LIGHT_MODE_WHITE);

    //打断定时
    ty_app_lig_interrupt_timing();

    app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);
}

VOID_T __ty_app_remote_seven_color_change_func_index_reset_flag_set(IN BOOL_T flag)
{
    app_remote_seven_color_change_index_reset_flag = flag; //复位标志
}

BOOL_T __ty_app_remote_seven_color_change_index_reset_flag_get(VOID_T)
{
    return app_remote_seven_color_change_index_reset_flag;
}

//静态七彩循环切换
VOID_T __ty_ir_set_static_seven_color(VOID_T)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    BOOL_T cur_switch = FALSE;
    LIGHT_PAINT_T paint = {0};
    STATIC UCHAR_T idx = 0;
    CONST USHORT_T color_hue[] = {
        LIGHT_COLOR_HUE_RED,
        LIGHT_COLOR_HUE_YELLOW,
        LIGHT_COLOR_HUE_GREEN,
        LIGHT_COLOR_HUE_CYAN,
        LIGHT_COLOR_HUE_BLUE,
        LIGHT_COLOR_HUE_PURPLE,
        LIGHT_COLOR_HUE_WHITE   //混白
    };

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_R_BIT) || !(tp & LIGHT_G_BIT) || !(tp & LIGHT_B_BIT)){
        TAL_PR_ERR("white not support");
        return;
    }  

    cur_switch = app_light_get_switch_state();
    if(FALSE == cur_switch){
        //打开开关
        app_light_set_switch_state(TRUE);
    }

    if(TRUE == __ty_app_remote_seven_color_change_index_reset_flag_get()) {
        idx = 0; //复位
        __ty_app_remote_seven_color_change_func_index_reset_flag_set(FALSE); //复位标志
    }

    app_dimmer_get_paint_color(&paint);
    paint.mode = LIGHT_PAINT_MODE_COLOR;
    paint.hsv.hue = color_hue[idx];
    if(6 == idx){
        paint.hsv.sat = 0; //混白
    }else{
        paint.hsv.sat = LIGHT_COLOR_RESOLUTION; //纯色
    }
    paint.hsv.val = LIGHT_COLOR_RESOLUTION;

    app_light_set_mode(LIGHT_MODE_COLOR);

    //打断定时
    ty_app_lig_interrupt_timing();

    app_dimmer_ctrl_paint_color(&paint, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);

    idx = (idx + 1) % (SIZEOF(color_hue) / SIZEOF(color_hue[0]));
    return;
}


//静态二十彩循环切换
VOID_T __ty_ir_set_static_twenty_color(VOID_T)
{
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;
    BOOL_T cur_switch = FALSE;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);
    if(!(tp & LIGHT_R_BIT) || !(tp & LIGHT_G_BIT) || !(tp & LIGHT_B_BIT)){
        TAL_PR_ERR("white not support");
        return;
    }

    cur_switch = app_light_get_switch_state();
    if(FALSE == cur_switch){
        //打开开关
        app_light_set_switch_state(TRUE);
    }

    app_light_set_mode(LIGHT_MODE_COLOR);

    //打断定时
    ty_app_lig_interrupt_timing();

    app_paint_single_step_set_twenty_color_hue_sat(LIGHT_IR_NAME);//里面的LIGHT_TWENTY_COLOR_SAT_CREAM 乳白的sat与老代码对不上lxj

    return;
}





/**
 * @brief         处理红外标准24键事件
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC VOID_T ty_app_lig_event_std_ir(APP_EVENT_MSG_S *event)
{
    if(NULL == event) {
        return;
    }
    OPERATE_RET rt = OPRT_OK;
    BOOL_T switch_status = FALSE;
    LIGHT_MODE_E eMode = LIGHT_MODE_WHITE;
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGBCW;
    LIGHT_PAINT_T paint_color = {0};
    UINT32_T event_id = event->event_id;
    LIGHT_PAINT_T p_color = {0};

    if(0 == event_id) {
        return;
    }

    switch_status = app_light_get_switch_state();
    eMode = app_light_get_running_mode();

    if (switch_status == FALSE && event_id != EVT_LIG_IR_STD_SWITCH_ON) {     // if light off, do not handle other message
        TAL_PR_NOTICE("off, can't ctrl");
        return;
    }

#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
        app_dimmer_exit_music();
#endif

#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
    if(event_id != EVT_LIG_IR_STD_BRIGHT_SPEED_UP && event_id != EVT_LIG_IR_STD_BRIGHT_SPEED_DOWN) {
        app_dimmer_exit_scene();
    }
#endif

    TUYA_CALL_ERR_LOG(tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp));

    app_dimmer_get_paint_color(&p_color);

    switch(event_id) {
        case EVT_LIG_IR_STD_BRIGHT_SPEED_UP:{
            if(LIGHT_MODE_SCENE == eMode) {
                app_dimmer_remote_dynamic_music_speed_ctrl(TRUE);
            } else {
                __ty_app_lig_enter_paint_prepare(p_color.mode);
                app_paint_single_step_set_bright(LIGHT_IR_NAME, PAINT_STEP_DIR_ADD);
            }
        }break;

        case EVT_LIG_IR_STD_BRIGHT_SPEED_DOWN:
            if(LIGHT_MODE_SCENE == eMode) {
                app_dimmer_remote_dynamic_music_speed_ctrl(FALSE);
            } else {
                __ty_app_lig_enter_paint_prepare(p_color.mode);
                app_paint_single_step_set_bright(LIGHT_IR_NAME, PAINT_STEP_DIR_SUB);
            }
        break;

        case EVT_LIG_IR_STD_RED:
            if(LIGHT_DEV_TP_C == tp || LIGHT_DEV_TP_CW == tp) {
                __ty_app_lig_enter_paint_prepare(LIGHT_MODE_WHITE);
                app_paint_single_step_set_temper_no_cycle(LIGHT_IR_NAME, PAINT_STEP_DIR_ADD);
            } else {
                paint_color.mode = LIGHT_PAINT_MODE_COLOR;
                paint_color.hsv.hue = 0;
                paint_color.hsv.sat = 1000;
                paint_color.hsv.val = app_dimmer_ir_get_color_val();
                app_dimmer_ir_set_white_color(paint_color);
            }
        break;

        case EVT_LIG_IR_STD_GREEN:
            if(LIGHT_DEV_TP_C == tp || LIGHT_DEV_TP_CW == tp) {
                __ty_app_lig_enter_paint_prepare(LIGHT_MODE_WHITE);
                app_paint_single_step_set_temper_no_cycle(LIGHT_IR_NAME, PAINT_STEP_DIR_SUB);
            } else {
                paint_color.mode = LIGHT_PAINT_MODE_COLOR;
                paint_color.hsv.hue = 120;
                paint_color.hsv.sat = 1000;
                paint_color.hsv.val = app_dimmer_ir_get_color_val();
                app_dimmer_ir_set_white_color(paint_color);
            }
        break;

        case EVT_LIG_IR_STD_WHITE:
            app_dimmer_ir_set_white_change();
        break;

        case EVT_LIG_IR_STD_BLUE:
            if(LIGHT_DEV_TP_C == tp || LIGHT_DEV_TP_CW == tp) {
                __ty_app_lig_enter_paint_prepare(LIGHT_MODE_WHITE);
                app_paint_single_step_set_temper_no_cycle(LIGHT_IR_NAME, PAINT_STEP_DIR_SUB);
            } else {
                paint_color.mode = LIGHT_PAINT_MODE_COLOR;
                paint_color.hsv.hue = 240;
                paint_color.hsv.sat = 1000;
                paint_color.hsv.val = app_dimmer_ir_get_color_val();
                app_dimmer_ir_set_white_color(paint_color);
            }
        break;

        case EVT_LIG_IR_STD_ROSY:
            if(LIGHT_DEV_TP_C == tp || LIGHT_DEV_TP_CW == tp) {
                paint_color.mode = LIGHT_PAINT_MODE_WHITE;
                paint_color.bt.bright = 1000;
                paint_color.bt.temper = 1000;
            } else {
                paint_color.mode = LIGHT_PAINT_MODE_COLOR;
                paint_color.hsv.hue = 338;
                paint_color.hsv.sat = 883;
                paint_color.hsv.val = app_dimmer_ir_get_color_val();
            }
            app_dimmer_ir_set_white_color(paint_color);
        break;

        case EVT_LIG_IR_STD_LAWNGREEN:
            if(LIGHT_DEV_TP_C == tp || LIGHT_DEV_TP_CW == tp) {
                paint_color.mode = LIGHT_PAINT_MODE_WHITE;
                paint_color.bt.bright = 1000;
                paint_color.bt.temper = 800;
            } else {
                paint_color.mode = LIGHT_PAINT_MODE_COLOR;
                paint_color.hsv.hue = 80;
                paint_color.hsv.sat = 750;
                paint_color.hsv.val = app_dimmer_ir_get_color_val();
            }
            app_dimmer_ir_set_white_color(paint_color);
        break;

        case EVT_LIG_IR_STD_SAPPHIRE:
            if(LIGHT_DEV_TP_C == tp || LIGHT_DEV_TP_CW == tp) {
                paint_color.mode = LIGHT_PAINT_MODE_WHITE;
                paint_color.bt.bright = 1000;
                paint_color.bt.temper = 740;
            } else {
                paint_color.mode = LIGHT_PAINT_MODE_COLOR;
                paint_color.hsv.hue = 223;
                paint_color.hsv.sat = 1000;
                paint_color.hsv.val = app_dimmer_ir_get_color_val();
            }
            app_dimmer_ir_set_white_color(paint_color);
        break;

        case EVT_LIG_IR_STD_ORANGE:
            if(LIGHT_DEV_TP_C == tp || LIGHT_DEV_TP_CW == tp) {
                paint_color.mode = LIGHT_PAINT_MODE_WHITE;
                paint_color.bt.bright = 1000;
                paint_color.bt.temper = 670;
            } else {
                paint_color.mode = LIGHT_PAINT_MODE_COLOR;
                paint_color.hsv.hue = 30;
                paint_color.hsv.sat = 1000;
                paint_color.hsv.val = app_dimmer_ir_get_color_val();
            }
            app_dimmer_ir_set_white_color(paint_color);
        break;

        case EVT_LIG_IR_STD_ULTRAMARINE:
            if(LIGHT_DEV_TP_C == tp || LIGHT_DEV_TP_CW == tp) {
                paint_color.mode = LIGHT_PAINT_MODE_WHITE;
                paint_color.bt.bright = 1000;
                paint_color.bt.temper = 610;
            } else {
                paint_color.mode = LIGHT_PAINT_MODE_COLOR;
                paint_color.hsv.hue = 158;
                paint_color.hsv.sat = 470;
                paint_color.hsv.val = app_dimmer_ir_get_color_val();
            }
            app_dimmer_ir_set_white_color(paint_color);
        break;

        case EVT_LIG_IR_STD_PURPLEGREY:
            if(LIGHT_DEV_TP_C == tp || LIGHT_DEV_TP_CW == tp) {
                paint_color.mode = LIGHT_PAINT_MODE_WHITE;
                paint_color.bt.bright = 1000;
                paint_color.bt.temper = 540;
            } else {
                paint_color.mode = LIGHT_PAINT_MODE_COLOR;
                paint_color.hsv.hue = 248;
                paint_color.hsv.sat = 565;
                paint_color.hsv.val = app_dimmer_ir_get_color_val();
            }
            app_dimmer_ir_set_white_color(paint_color);
        break;

        case EVT_LIG_IR_STD_LIGHTYELLOW:
            if(LIGHT_DEV_TP_C == tp || LIGHT_DEV_TP_CW == tp) {
                paint_color.mode = LIGHT_PAINT_MODE_WHITE;
                paint_color.bt.bright = 1000;
                paint_color.bt.temper = 470;
            } else {
                paint_color.mode = LIGHT_PAINT_MODE_COLOR;
                paint_color.hsv.hue = 56;
                paint_color.hsv.sat = 502;
                paint_color.hsv.val = app_dimmer_ir_get_color_val();
            }
            app_dimmer_ir_set_white_color(paint_color);
        break;

        case EVT_LIG_IR_STD_SKYBLUE:
            if(LIGHT_DEV_TP_C == tp || LIGHT_DEV_TP_CW == tp) {
                paint_color.mode = LIGHT_PAINT_MODE_WHITE;
                paint_color.bt.bright = 1000;
                paint_color.bt.temper = 410;
            } else {
                paint_color.mode = LIGHT_PAINT_MODE_COLOR;
                paint_color.hsv.hue = 182;
                paint_color.hsv.sat = 656;
                paint_color.hsv.val = app_dimmer_ir_get_color_val();
            }
            app_dimmer_ir_set_white_color(paint_color);
        break;

        case EVT_LIG_IR_STD_GARNET:
            if(LIGHT_DEV_TP_C == tp || LIGHT_DEV_TP_CW == tp) {
                paint_color.mode = LIGHT_PAINT_MODE_WHITE;
                paint_color.bt.bright = 1000;
                paint_color.bt.temper = 340;
            } else {
                paint_color.mode = LIGHT_PAINT_MODE_COLOR;
                paint_color.hsv.hue = 280;
                paint_color.hsv.sat = 755;
                paint_color.hsv.val = app_dimmer_ir_get_color_val();
            }
            app_dimmer_ir_set_white_color(paint_color);
        break;

        case EVT_LIG_IR_STD_YELLOW:
            if(LIGHT_DEV_TP_C == tp || LIGHT_DEV_TP_CW == tp) {
                paint_color.mode = LIGHT_PAINT_MODE_WHITE;
                paint_color.bt.bright = 1000;
                paint_color.bt.temper = 280;
            } else {
                paint_color.mode = LIGHT_PAINT_MODE_COLOR;
                paint_color.hsv.hue = 60;
                paint_color.hsv.sat = 1000;
                paint_color.hsv.val = app_dimmer_ir_get_color_val();
            }
            app_dimmer_ir_set_white_color(paint_color);
        break;

        case EVT_LIG_IR_STD_CYAN:
            if(LIGHT_DEV_TP_C == tp || LIGHT_DEV_TP_CW == tp) {
                paint_color.mode = LIGHT_PAINT_MODE_WHITE;
                paint_color.bt.bright = 1000;
                paint_color.bt.temper = 210;
            } else {
                paint_color.mode = LIGHT_PAINT_MODE_COLOR;
                paint_color.hsv.hue = 180;
                paint_color.hsv.sat = 1000;
                paint_color.hsv.val = app_dimmer_ir_get_color_val();
            }
            app_dimmer_ir_set_white_color(paint_color);
        break;

        case EVT_LIG_IR_STD_PURPLE:
            if(LIGHT_DEV_TP_C == tp || LIGHT_DEV_TP_CW == tp) {
                paint_color.mode = LIGHT_PAINT_MODE_WHITE;
                paint_color.bt.bright = 1000;
                paint_color.bt.temper = 140;
            } else {
                paint_color.mode = LIGHT_PAINT_MODE_COLOR;
                paint_color.hsv.hue = 300;
                paint_color.hsv.sat = 1000;
                paint_color.hsv.val = app_dimmer_ir_get_color_val();
            }
            app_dimmer_ir_set_white_color(paint_color);
        break;
        case EVT_LIG_IR_STD_FLASH:
             #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
            if(LIGHT_DEV_TP_C == tp || LIGHT_DEV_TP_CW == tp) {
                ir_set_light_scene_flash_cw();
            } else {
                ir_set_light_scene_flash_rgb();
            }
            #endif
        break;

        case EVT_LIG_IR_STD_STROBE:
             #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
            if(LIGHT_DEV_TP_C == tp || LIGHT_DEV_TP_CW == tp) {
                ir_set_light_scene_shade_cw();
            } else {
                ir_set_light_scene_strobe_rgb();
            }
            #endif
        break;

        case EVT_LIG_IR_STD_FADE:
             #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
            if(LIGHT_DEV_TP_C == tp || LIGHT_DEV_TP_CW == tp) {
                ir_set_light_scene_quick_cw();
            } else {
                ir_set_light_scene_shade_rgb();
            }
            #endif
        break;

        case EVT_LIG_IR_STD_SMOOTH:
             #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
            if(LIGHT_DEV_TP_C == tp || LIGHT_DEV_TP_CW == tp) {
                ir_set_light_scene_slow_cw();
            } else {
                ir_set_light_scene_smooth_rgb();
            }
            #endif
        break;
        default:
            TAL_PR_ERR("ir event id not support 0x%X", event->event_id);
        break;
    }

    return;
}

/**
 * @brief         处理红外diy-126键事件
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC VOID_T ty_app_lig_event_diy_ir(APP_EVENT_MSG_S *event)
{
    IR_TRIGGER_PARAM_T *p_ir_param;
    BOOL_T onoff = FALSE;
    STATIC UINT32_T last_event_id = 0;

    if(NULL == event) {
        return;
    }

    p_ir_param = (IR_TRIGGER_PARAM_T *)event->data;

    if ((event->event_id > EVT_LIG_IR_DIY_LOCK_UNLOCK) || (event->event_id < EVT_LIG_IR_DIY_LOCK)) {

        if(ty_app_remote_get_lock()) {
            TAL_PR_NOTICE("ir locked");
            return;
        }

        onoff = app_light_get_switch_state();

        if ((onoff == FALSE) && (event->event_id != EVT_LIG_IR_DIY_SWITCH)) {     // if light off, do not handle other message
            TAL_PR_NOTICE("off, can't ctrl");
            return;
        }

        //判断模式非情景，则跳过情景速度调节
        if((event->event_id == EVT_LIG_IR_DIY_REMOTE_SCENE_SPEED_LOOP) || \
            (event->event_id == EVT_LIG_IR_DIY_REMOTE_SCENE_SPEED_ADD) || \
            (event->event_id == EVT_LIG_IR_DIY_REMOTE_SCENE_SPEED_SUB)) {
            #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
            // 如果当前不是情景模式，或者情景模式不支持速度调节，则跳过速度调节
            if((app_light_get_running_mode() != LIGHT_MODE_SCENE) || \
                (TRUE != app_dimmer_scene_support_speed_change_check())) {
                TAL_PR_NOTICE("unsupport speed change");
                return;
            }
            #endif
        }

        // 判断情景模式不支持速度调节，跳过情景速度调节
        if((event->event_id == EVT_LIG_IR_DIY_SPEED_ADD) || (event->event_id == EVT_LIG_IR_DIY_SPEED_SUB)) {
            #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
            if((app_light_get_running_mode() == LIGHT_MODE_SCENE) && \
                (TRUE != app_dimmer_scene_support_speed_change_check())) {
                TAL_PR_NOTICE("unsupport speed change");
                return;
            }
            #endif
        }

        if((event->event_id != EVT_LIG_IR_DIY_SWITCH) && \
            (event->event_id != EVT_LIG_IR_DIY_SPEED_ADD) && (event->event_id != EVT_LIG_IR_DIY_SPEED_SUB) && \
            ((event->event_id < EVT_LIG_IR_DIY_LOCAL_MUSIC) || (event->event_id > EVT_LIG_IR_DIY_LOCAL_MUSIC_NEXT)) && \
            (event->event_id != EVT_LIG_IR_DIY_COUNTDOWM)) {
            //非本地音乐事件及时停止本地音乐
            #if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
            app_dimmer_exit_music();
            #endif
        }

        if((event->event_id != EVT_LIG_IR_DIY_SWITCH) && (event->event_id != EVT_LIG_IR_DIY_COUNTDOWM)) {
            __ty_ir_remote_scene_change_loop_stop();
            if(event->event_id != EVT_LIG_IR_DIY_PAUSE_START && \
                event->event_id != EVT_LIG_IR_DIY_REMOTE_SCENE_SPEED_LOOP && event->event_id != EVT_LIG_IR_DIY_REMOTE_SCENE_SPEED_ADD && \
                event->event_id != EVT_LIG_IR_DIY_REMOTE_SCENE_SPEED_SUB && \
                (event->event_id < EVT_LIG_IR_DIY_R_ADD || event->event_id > EVT_LIG_IR_DIY_B_SUB)) {
                #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
                app_dimmer_exit_scene();
                #endif
            }
        }

        if(event->event_id != EVT_LIG_IR_DIY_LOCAL_MUSIC_LOOP && (event->event_id != EVT_LIG_IR_DIY_COUNTDOWM)) {
            ty_app_remote_local_music_loop_func_cnt_reset_flag_release();
        }

        if(event->event_id != EVT_LIG_IR_DIY_PAUSE_START && (event->event_id != EVT_LIG_IR_DIY_COUNTDOWM) && \
                            (event->event_id < EVT_LIG_IR_DIY_REMOTE_SCENE_SPEED_LOOP || event->event_id > EVT_LIG_IR_DIY_REMOTE_SCENE_SPEED_SUB)) {
            ty_app_remote_pause_continue_scene_flag_release();
        }

        if((event->event_id == EVT_LIG_IR_DIY_COLOR_7_LOOP) || (event->event_id == EVT_LIG_IR_DIY_COLOR_20_LOOP)) {
            if(last_event_id != event->event_id){
                __ty_app_remote_seven_color_change_func_index_reset_flag_set(TRUE);
                app_paint_set_twenty_color_hue_sat_order_reset();
            }
        } else {
            if(event->event_id != EVT_LIG_IR_DIY_COUNTDOWM) {
                __ty_app_remote_seven_color_change_func_index_reset_flag_set(TRUE);
                app_paint_set_twenty_color_hue_sat_order_reset();
            }
        }

        // ButtonFuncSourceRelease();

        /* night light stop shade timer */
        ty_app_night_off_timer_stop();

        last_event_id = event->event_id;
    }

    if(event->event_id < EVT_LIG_IR_DIY_R_ADD || event->event_id > EVT_LIG_IR_DIY_DIY) {
        //非diy事件及时停止diy功能
        __ty_ir_diy_stop();
    }

    switch (event->event_id){
        case EVT_LIG_IR_DIY_SWITCH:{
            __ty_ir_set_switch(*(CONST LIG_STEP_ONOFF_E *)p_ir_param->p_arg);
        }break;
        case EVT_LIG_IR_DIY_PAUSE_START:{
            #if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
            ty_app_remote_pause_continue_scene();
            #endif
        }break;
        case EVT_LIG_IR_DIY_LOCK:{
            ty_app_remote_set_lock();
        }break;
        case EVT_LIG_IR_DIY_UNLOCK:{
            ty_app_remote_set_unlock();
        }break;
        case EVT_LIG_IR_DIY_LOCK_UNLOCK:{
            ty_app_remote_set_lock_unlock();
        }break;
        case EVT_LIG_IR_DIY_STATIC_COLOR:{
            __ty_app_ir_static_color_set(*(CONST LIG_STEP_COLOR_ORDER_E *)p_ir_param->p_arg);
        }break;
        case EVT_LIG_IR_DIY_BRIGHT:{
            __ty_ir_set_bright_pct(*(CONST UCHAR_T *)p_ir_param->p_arg);
        }break;
        case EVT_LIG_IR_DIY_TEMPER:{
            __ty_ir_set_tempr_pct(*(CONST UCHAR_T *)p_ir_param->p_arg);
        }break;
        case EVT_LIG_IR_DIY_WHITE_COLOR_CHANGE:{
            ty_app_remote_white_color_mode_change();
        }break;
        case EVT_LIG_IR_DIY_NIGHT:{
            ty_app_remote_night(*(CONST UCHAR_T *)p_ir_param->p_arg);
        }break;
        case EVT_LIG_IR_DIY_BRIGHT_ADD:{
            __ty_ir_set_bright_step(PAINT_STYLE_ADD);
        }break;
        case EVT_LIG_IR_DIY_BRIGHT_SUB:{
            __ty_ir_set_bright_step(PAINT_STYLE_SUB);
        }break;
        case EVT_LIG_IR_DIY_SPEED_ADD:{
            __ty_ir_set_speed(PAINT_STYLE_ADD);
        }break;
        case EVT_LIG_IR_DIY_SPEED_SUB:{
            __ty_ir_set_speed(PAINT_STYLE_SUB);
        }break;
        case EVT_LIG_IR_DIY_TEMPR_ADD:{
            __ty_ir_set_tempr_step(PAINT_STYLE_ADD);
        }break;
        case EVT_LIG_IR_DIY_TEMPR_SUB:{
            __ty_ir_set_tempr_step(PAINT_STYLE_SUB);
        }break;
        case EVT_LIG_IR_DIY_TEMPR_3_STEP:{
            __ty_ir_set_tempr_polling(IR_TEMPR_POLLING_3);
        }break;
        case EVT_LIG_IR_DIY_TEMPR_5_STEP:{
            __ty_ir_set_tempr_polling(IR_TEMPR_POLLING_5);
        }break;
        case EVT_LIG_IR_DIY_R_ADD:{
            __ty_ir_set_rgb_step(LIG_COLOR_ORDER_RED, PAINT_STYLE_ADD);
        }break;
        case EVT_LIG_IR_DIY_R_SUB:{
            __ty_ir_set_rgb_step(LIG_COLOR_ORDER_RED, PAINT_STYLE_SUB);
        }break;
        case EVT_LIG_IR_DIY_G_ADD:{
            __ty_ir_set_rgb_step(LIG_COLOR_ORDER_GREEN, PAINT_STYLE_ADD);
        }break;
        case EVT_LIG_IR_DIY_G_SUB:{
            __ty_ir_set_rgb_step(LIG_COLOR_ORDER_GREEN, PAINT_STYLE_SUB);
        }break;
        case EVT_LIG_IR_DIY_B_ADD:{
            __ty_ir_set_rgb_step(LIG_COLOR_ORDER_BLUE, PAINT_STYLE_ADD);
        }break;
        case EVT_LIG_IR_DIY_B_SUB:{
            __ty_ir_set_rgb_step(LIG_COLOR_ORDER_BLUE, PAINT_STYLE_SUB);
        }break;
        case EVT_LIG_IR_DIY_DIY:{
            __ty_ir_set_rgb_diy(*(CONST UCHAR_T *)p_ir_param->p_arg);
        }break;

#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
        case EVT_LIG_IR_DIY_APP_SCENE_LOOP:{
            __ty_ir_app_scene_loop();
        }break;
        case EVT_LIG_IR_DIY_REMOTE_SCENE_LOOP:{
            __ty_ir_remote_scene_loop();
        }break;
        case EVT_LIG_IR_DIY_REMOTE_SCENE_PREV:{
            __ty_ir_remote_scene_prev();
        }break;
        case EVT_LIG_IR_DIY_REMOTE_SCENE_NEXT:{
            __ty_ir_remote_scene_next();
        }break;
        case EVT_LIG_IR_DIY_REMOTE_SCENE_AUTO_LOOP:{
            __ty_ir_remote_scene_auto_loop();
        }break;
        case EVT_LIG_IR_DIY_REMOTE_SCENE_SPEED_LOOP:{
            __ty_ir_remote_scene_speed_loop();
        }break;
        case EVT_LIG_IR_DIY_REMOTE_SCENE_SPEED_ADD:{
            __ty_ir_remote_scene_speed_step(PAINT_STYLE_ADD);
        }break;
        case EVT_LIG_IR_DIY_REMOTE_SCENE_SPEED_SUB:{
            __ty_ir_remote_scene_speed_step(PAINT_STYLE_SUB);
        }break;
        case EVT_LIG_IR_DIY_REMOTE_DYNAMIC_SCENE:{
            __ty_ir_set_remote_dynamic_scene(*(CONST UCHAR_T *)p_ir_param->p_arg);
        }break;
#endif

#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
        case EVT_LIG_IR_DIY_LOCAL_MUSIC:{
            __ty_ir_set_local_music(*(CONST DIMMER_LOCAL_MUSIC_MODE_E *)p_ir_param->p_arg);//老代码用的是本地的宏,现在用音乐组件要对比一下lxj
        }break;
        case EVT_LIG_IR_DIY_LOCAL_MUSIC_SENS_ADD:{
            __ty_ir_set_local_music_sensitivity(PAINT_STYLE_ADD);
        }break;
        case EVT_LIG_IR_DIY_LOCAL_MUSIC_SENS_SUB:{
            __ty_ir_set_local_music_sensitivity(PAINT_STYLE_SUB);
        }break;
        case EVT_LIG_IR_DIY_LOCAL_MUSIC_LOOP:{
            __ty_ir_set_local_music_loop();
        }break;
        case EVT_LIG_IR_DIY_LOCAL_MUSIC_PREVIOUS:{
            __ty_ir_set_local_music_prev_next(PAINT_STYLE_SUB);
        }break;
        case EVT_LIG_IR_DIY_LOCAL_MUSIC_NEXT:{
            __ty_ir_set_local_music_prev_next(PAINT_STYLE_ADD);
        }break;
#endif
        case EVT_LIG_IR_DIY_COUNTDOWM:{
            ty_app_remote_count_down(*(CONST UINT_T *)p_ir_param->p_arg);
        }break;
        case EVT_LIG_IR_DIY_STATIC_WHITE:{
            __ty_ir_set_static_white();
        }break;
        case EVT_LIG_IR_DIY_COLOR_7_LOOP:{
            __ty_ir_set_static_seven_color();
        }break;
        case EVT_LIG_IR_DIY_COLOR_20_LOOP:{
            __ty_ir_set_static_twenty_color();
        }break;

    default:
        break;
    }
}
#endif

#if defined(ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)
/**
 * @brief         处理红外事件
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_ir(APP_EVENT_MSG_S *event)
{
    if(NULL == event) {
        return;
    }
    UINT32_T event_id = event->event_id;
    
#if defined(ENABLE_LIGHT_IR_STRIP_FUN) && (ENABLE_LIGHT_IR_STRIP_FUN)
    if((event_id >= LIG_IR_STD_EVT_START) && (event_id <= LIG_IR_STD_EVT_END)){
        ty_app_lig_event_std_ir(event);
    }else if ((event_id >= LIG_IR_DIY_EVT_START) && (event_id <= LIG_IR_DIY_EVT_END)) {
        ty_app_lig_event_diy_ir(event);
    }else{
        TAL_PR_ERR("ir event not support 0x%x", event->event_id);
    }
    
#endif

    return;
}

#else

/**
 * @brief         处理红外事件
 *
 * @param[in] :   event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T ty_app_lig_event_ir(APP_EVENT_MSG_S *event)
{
    TAL_PR_ERR("light ir event not support!");

    return;
}

#endif
