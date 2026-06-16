/**
 * @file app_light_startup_status.c
 * @author www.tuya.com
 * @brief app_light_startup_status module is used to manage device status when startup
 * @version 0.1
 * @date 2023-05-06
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#include "tuya_app_config.h"
#include "ty_sys.h"

#include "tdu_light_types.h"
#include "tbs_light_color_converter.h"

#include "app_light_startup_status.h"
/***********************************************************
*********************** macro define ***********************
***********************************************************/
#if (defined(ENABLE_LIGHT_POR_DND) && (ENABLE_LIGHT_POR_DND)) ||\
    (defined(ENABLE_LIGHT_DYNAMICALLY_CFG_STARTUP_SHOW) && (ENABLE_LIGHT_DYNAMICALLY_CFG_STARTUP_SHOW))
#define ENABLE_LIGHT_STARTSUP_MEM          1   
#endif


#define  LIG_STARTUP_NO_DISTURB_RST_CNT_MAX   2
#define  LIG_POWER_ON_CNT_TIMEOUT_MS         (5u*1000u)

#if defined(ENABLE_LIGHT_SEGMENT_DIMMING_SHOW) && (ENABLE_LIGHT_SEGMENT_DIMMING_SHOW)
#define LIG_KEY_SEGMENT_DIMMING           "segment"//分段调光
#endif

/***********************************************************
********************** typedef define **********************
***********************************************************/
typedef struct {
    BOOL_T       enable;
    TIMER_ID     clear_timer_id;
    UCHAR_T      power_on_cnt;      //上电次数：上电保持5s后清0
}APP_LIG_POR_DND_T;

#if defined(ENABLE_LIGHT_STARTSUP_MEM) && (ENABLE_LIGHT_STARTSUP_MEM)
#pragma pack(1)

typedef struct {
    UCHAR_T             por_dnd_enable; // 1:使能上电勿扰功能   0：关闭上电勿扰功能
    UCHAR_T             power_on_cnt;   //上电次数：上电保持5s后清0
    UCHAR_T             light_mode;     //灯记忆模式
    UCHAR_T             prot_version;   //版本号
    UCHAR_T             memory_mode;    //断电记忆模式
    USHORT_T            hue;            //彩光色度
    USHORT_T            sat;            //彩光明度
    USHORT_T            val;            //彩光亮度
    USHORT_T            bright;         //白光亮度
    USHORT_T            temper;         //白光色温
}APP_LIG_STARTSUP_FLASH_T;
#pragma pack()

#endif

#pragma pack(1)
typedef struct {
    UCHAR_T version;
    UCHAR_T tp;
    UCHAR_T hue_h;
    UCHAR_T hue_l;
    UCHAR_T sat_h;
    UCHAR_T sat_l;
    UCHAR_T val_h;
    UCHAR_T val_l;
    UCHAR_T bright_h;
    UCHAR_T bright_l;
    UCHAR_T temper_h;
    UCHAR_T temper_l;
}DYNAMIC_CFG_SHOW_PROT_T;
#pragma pack()

typedef struct {
    UCHAR_T                prot_version;
    LIG_STARTUP_SHOW_TP    tp;
    LIGHT_PAINT_T          custom_show;     
}APP_LIG_SHOW_INFO_T;

/***********************************************************
********************** variable define *********************
***********************************************************/
#if defined(ENABLE_LIGHT_POR_DND) && (ENABLE_LIGHT_POR_DND)
STATIC APP_LIG_POR_DND_T   sg_lig_por_dnd;
#endif

STATIC APP_LIG_SHOW_INFO_T sg_lig_startup_show = {
#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    .tp = LIG_STARTUP_SHOW_MEMORY,
#else
    .tp = LIG_STARTUP_SHOW_DEFAULT,
#endif
};

#if defined(ENABLE_LIGHT_SEGMENT_DIMMING_SHOW) && (ENABLE_LIGHT_SEGMENT_DIMMING_SHOW)
STATIC SEGMENT_DIMMING_SHOW_T sg_segment_dimming_show = {
    .version = 0,
    .state = 0,
    .segment_num = LIGHT_SEGMENT_DIMMING_NUM,
#if defined(ENABLE_LIGHT_SEGMENT_1)
    .hsvbt[0].bright = SEGMENT_1_BRIGHT * 10,
    .hsvbt[0].temper = SEGMENT_1_TEMP * 10,
#endif
#if defined(ENABLE_LIGHT_SEGMENT_2)
    .hsvbt[1].bright = SEGMENT_2_BRIGHT * 10,
    .hsvbt[1].temper = SEGMENT_2_TEMP * 10,
#endif
#if defined(ENABLE_LIGHT_SEGMENT_3)
    .hsvbt[2].bright = SEGMENT_3_BRIGHT * 10,
    .hsvbt[2].temper = SEGMENT_3_TEMP * 10,
#endif
#if defined(ENABLE_LIGHT_SEGMENT_4)
    .hsvbt[3].bright = SEGMENT_4_BRIGHT * 10,
    .hsvbt[3].temper = SEGMENT_4_TEMP * 10,
#endif
#if defined(ENABLE_LIGHT_SEGMENT_5)
    .hsvbt[4].bright = SEGMENT_5_BRIGHT * 10,
    .hsvbt[4].temper = SEGMENT_5_TEMP * 10,
#endif
};
#endif

STATIC BOOL_T              sg_is_init = FALSE;

/***********************************************************
********************** function define *********************
***********************************************************/
#if defined(ENABLE_LIGHT_STARTSUP_MEM) && (ENABLE_LIGHT_STARTSUP_MEM)

STATIC VOID_T __app_lig_save_startsup_status(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    APP_LIG_STARTSUP_FLASH_T *p_startup_save = NULL;

    p_startup_save = (APP_LIG_STARTSUP_FLASH_T *)tal_malloc(SIZEOF(APP_LIG_STARTSUP_FLASH_T));
    if(NULL == p_startup_save) {
        TAL_PR_ERR("malloc failed");
        return;
    }
    memset((UCHAR_T *)p_startup_save, 0x00, SIZEOF(APP_LIG_STARTSUP_FLASH_T));

#if defined(ENABLE_LIGHT_POR_DND) && (ENABLE_LIGHT_POR_DND) 
    p_startup_save->por_dnd_enable = (TRUE == sg_lig_por_dnd.enable) ? 1 : 0;
    p_startup_save->power_on_cnt   = sg_lig_por_dnd.power_on_cnt;
#endif

#if defined(ENABLE_LIGHT_DYNAMICALLY_CFG_STARTUP_SHOW) && (ENABLE_LIGHT_DYNAMICALLY_CFG_STARTUP_SHOW) 
    p_startup_save->prot_version = sg_lig_startup_show.prot_version;
    p_startup_save->memory_mode  = sg_lig_startup_show.tp;

    p_startup_save->light_mode  = sg_lig_startup_show.custom_show.mode;

    p_startup_save->hue = sg_lig_startup_show.custom_show.hsv.hue;
    p_startup_save->sat = sg_lig_startup_show.custom_show.hsv.sat;
    p_startup_save->val = sg_lig_startup_show.custom_show.hsv.val;

    p_startup_save->bright = sg_lig_startup_show.custom_show.bt.bright;
    p_startup_save->temper = sg_lig_startup_show.custom_show.bt.temper;
#endif

    TUYA_CALL_ERR_LOG(tbl_light_write_data(LIG_KEY_POR_STATE, (UCHAR_T *)p_startup_save, SIZEOF(APP_LIG_STARTSUP_FLASH_T)));

    tal_free(p_startup_save), p_startup_save = NULL;

    return;
}

STATIC VOID_T __app_lig_read_startsup_status(VOID_T)
{
    APP_LIG_STARTSUP_FLASH_T *p_startup_save = NULL;
    UINT_T read_len = 0;

    p_startup_save = (APP_LIG_STARTSUP_FLASH_T *)tal_malloc(SIZEOF(APP_LIG_STARTSUP_FLASH_T));
    if(NULL == p_startup_save) {
        TAL_PR_ERR("malloc failed");
        return;
    }
    memset((UCHAR_T *)p_startup_save, 0x00, SIZEOF(APP_LIG_STARTSUP_FLASH_T));

    read_len = tbl_light_read_data(LIG_KEY_POR_STATE, (UCHAR_T *)p_startup_save, SIZEOF(APP_LIG_STARTSUP_FLASH_T));
    if(read_len > 0) {
        #if defined(ENABLE_LIGHT_POR_DND) && (ENABLE_LIGHT_POR_DND) 
        sg_lig_por_dnd.enable       = (0 == p_startup_save->por_dnd_enable) ? FALSE : TRUE;
        sg_lig_por_dnd.power_on_cnt = p_startup_save->power_on_cnt;
        #endif

        #if defined(ENABLE_LIGHT_DYNAMICALLY_CFG_STARTUP_SHOW) && (ENABLE_LIGHT_DYNAMICALLY_CFG_STARTUP_SHOW) 
        sg_lig_startup_show.prot_version = p_startup_save->prot_version;

        sg_lig_startup_show.tp = p_startup_save->memory_mode;

        sg_lig_startup_show.custom_show.mode = p_startup_save->light_mode;

        sg_lig_startup_show.custom_show.hsv.hue = p_startup_save->hue;
        sg_lig_startup_show.custom_show.hsv.sat = p_startup_save->sat;
        sg_lig_startup_show.custom_show.hsv.val = p_startup_save->val;

        sg_lig_startup_show.custom_show.bt.bright = p_startup_save->bright;
        sg_lig_startup_show.custom_show.bt.temper = p_startup_save->temper;
        #endif
    }else {
        TAL_PR_NOTICE("startup default");
        tbl_light_start_write_timer(LIG_KEY_POR_STATE);
    }

    tal_free(p_startup_save), p_startup_save = NULL;

    return;
}

STATIC VOID __app_lig_startsup_status_save_cb(CHAR_T *p_key, VOID_T *args)
{
    __app_lig_save_startsup_status();

    return;
}


 #endif


#if defined(ENABLE_LIGHT_POR_DND) && (ENABLE_LIGHT_POR_DND) 
STATIC VOID_T __startsup_clear_power_on_cnt_time_cb(TIMER_ID timer_id, VOID_T *arg)
{
    if(0 == sg_lig_por_dnd.power_on_cnt) {
        return;
    }

    sg_lig_por_dnd.power_on_cnt = 0;

    __app_lig_save_startsup_status();

    return;
}

STATIC VOID __app_light_start_clear_power_on_cnt_tm(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    if(NULL == sg_lig_por_dnd.clear_timer_id) {
        TUYA_CALL_ERR_LOG(tal_sw_timer_create(__startsup_clear_power_on_cnt_time_cb, \
                                              NULL, &sg_lig_por_dnd.clear_timer_id));
        if(OPRT_OK != rt) {
            return;
        }
    }

    TUYA_CALL_ERR_LOG(tal_sw_timer_start(sg_lig_por_dnd.clear_timer_id, LIG_POWER_ON_CNT_TIMEOUT_MS, TAL_TIMER_ONCE));

    return;
}

/**
 * @brief  set default state 
 *
 * @param  enable   TRUE: enable  FALSE: disable
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_default_por_dnd_state(BOOL_T enable)
{
    if(TRUE == sg_is_init) {
        TAL_PR_ERR("please set default state before before init");
        return OPRT_COM_ERROR;
    }

    sg_lig_por_dnd.enable = enable;
    sg_lig_por_dnd.power_on_cnt = 0;

    return OPRT_OK;
}

/**
 * @brief  enable/disable do not disturb function when power on reset device
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_por_dnd(BOOL_T enable)
{
    sg_lig_por_dnd.enable = enable;

    tbl_light_start_write_timer(LIG_KEY_POR_STATE);

    app_light_por_dnd_syn();

    return OPRT_OK;
}

/**
 * @brief  upload do not disturb state
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T app_light_por_dnd_syn(VOID_T)
{
    OPERATE_RET op_ret = OPRT_OK;
    TY_OBJ_DP_S dp_obj_data = {0};

    memset((UCHAR_T*)&dp_obj_data, 0x00, SIZEOF(TY_OBJ_DP_S));

    dp_obj_data.dpid = LIGHT_POR_DND_DP;
    dp_obj_data.type = PROP_BOOL;
    dp_obj_data.value.dp_bool = sg_lig_por_dnd.enable;

    op_ret = dev_report_dp_json_async(NULL, &dp_obj_data, 1);
    if (OPRT_OK != op_ret) {
        TAL_PR_ERR("dev_report_dp_json_async err %d", op_ret);
    }

    return;    
}


/**
 * @brief  get enable/disable do not disturb function
 *
 * @param  none
 *
 * @return TRUE:enable  FALSE:disable
 */
BOOL_T app_light_get_por_dnd(VOID_T)
{
    return sg_lig_por_dnd.enable;
}

#endif


#if defined(ENABLE_LIGHT_SEGMENT_DIMMING_SHOW) && (ENABLE_LIGHT_SEGMENT_DIMMING_SHOW)
STATIC VOID __app_lig_segment_dimming_save_cb(CHAR_T *p_key, VOID_T *args)
{
    tbl_light_write_data(LIG_KEY_SEGMENT_DIMMING, (UCHAR_T *)&sg_segment_dimming_show, SIZEOF(SEGMENT_DIMMING_SHOW_T));
    return;
}


STATIC VOID_T __app_lig_read_segment_dimming_data(VOID_T)
{
    UINT_T read_len = 0;

    SEGMENT_DIMMING_SHOW_T temp_data;

    memset((UCHAR_T *)&temp_data, 0x00, SIZEOF(SEGMENT_DIMMING_SHOW_T));
    read_len = tbl_light_read_data(LIG_KEY_SEGMENT_DIMMING, (UCHAR_T *)&temp_data, SIZEOF(SEGMENT_DIMMING_SHOW_T));
    if(read_len > 0) {
        TAL_PR_DEBUG("read segment succ");
        memcpy((UCHAR_T *)&sg_segment_dimming_show, (UCHAR_T *)&temp_data, SIZEOF(SEGMENT_DIMMING_SHOW_T));
    }else {
        TAL_PR_NOTICE("segment default");
        tbl_light_start_write_timer(LIG_KEY_SEGMENT_DIMMING);
    }

    return;
}


/**
 * @brief        设置默认分段调光数据 (需要在初始化前调用)
 *               内置的默认分段调光功能为关闭
 *
 * @param[in]   state   : 0:关闭  1:开启
 * @param[in]   num     : 分段数量
 * @param[in]   p_hsvbt : 分段数据
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_set_default_segment_dimming_data(UCHAR_T state, UCHAR_T num, LIGHT_HSVBT_T *p_hsvbt)
{
    if(TRUE == sg_is_init) {
        TAL_PR_ERR("please set default segment dimming data before init");
        return OPRT_COM_ERROR;
    }
    
    memset((UCHAR_T *)&sg_segment_dimming_show, 0x00, SIZEOF(SEGMENT_DIMMING_SHOW_T));
    if(num > SEGMENT_COLOR_NUM_MAX) {
        return OPRT_OK;
    }else{
        sg_segment_dimming_show.state       = state;
        sg_segment_dimming_show.segment_num = num;
        if(p_hsvbt && (num > 0)) {
            memcpy((UCHAR_T *)&sg_segment_dimming_show.hsvbt, (UCHAR_T *)p_hsvbt, SIZEOF(LIGHT_HSVBT_T) * num);
        }
    }

    return OPRT_OK;
}


/**
 * @brief     获取分段调光是否开启
 *
 * @param[in] none
 *
 * @return TRUE:开启  FALSE:关闭
 */
BOOL_T app_light_get_segment_dimming_state(VOID_T)
{
    return (BOOL_T)sg_segment_dimming_show.state;
}


/**
 * @brief     获取分段总段数
 *
 * @param[in] none
 *
 * @return segment num
 */
UCHAR_T app_light_get_segment_dimming_num(VOID_T)
{
    return sg_segment_dimming_show.segment_num;
}


/**
 * @brief     获取分段颜色
 *
 * @param[in] num       : 分段编号
 * @param[out] p_hsvbt  : 分段颜色
 *
 * @return TRUE:开启  FALSE:关闭
 */
VOID_T app_light_get_segment_dimming_color(UCHAR_T num, LIGHT_HSVBT_T *p_hsvbt)
{
    if(num >= sg_segment_dimming_show.segment_num) {
        return;
    }

    memcpy(p_hsvbt, &sg_segment_dimming_show.hsvbt[num], SIZEOF(LIGHT_HSVBT_T));

    return;
}

#endif


/**
 * @brief        设置默认启动状态 (需要在初始化前调用)
 *               当动态设置启动状态功能（固件运行后通过可通过 dp 等方式设置启动状态）未开或者未启用时，则会选择该默认状态
 *               内置的默认启动状态为 LIG_STARTUP_SHOW_MEMORY
 *
 * @param[in]   tp     : 启动类型
 * @param[in]   p_show : 当 tp 为 LIG_STARTUP_SHOW_USER 时，该参数是用户定义参数
 *                       当 tp 为其他值时，该参数无效不会处理,可填 NULL
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
  
OPERATE_RET app_light_set_default_startup_show(LIG_STARTUP_SHOW_TP tp,  LIGHT_PAINT_T *p_show)
{
    if(TRUE == sg_is_init) {
        TAL_PR_ERR("please set default startup show before before init");
        return OPRT_COM_ERROR;
    }

    if(LIG_STARTUP_SHOW_USER == tp && NULL == p_show) {
        return OPRT_INVALID_PARM;
    }

    sg_lig_startup_show.tp = tp;

    if(LIG_STARTUP_SHOW_USER == tp) {
        memcpy((UCHAR_T *)&sg_lig_startup_show.custom_show, (UCHAR_T*)p_show, SIZEOF(LIGHT_PAINT_T));
    }

    return OPRT_OK;
}

/**
 * @brief  device starts-up status function init
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 * 
 */
OPERATE_RET app_light_startsup_status_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    if(TRUE == sg_is_init) {
        TAL_PR_WARN("startup status is already initialized");
        return OPRT_OK;
    }

#if defined(ENABLE_LIGHT_STARTSUP_MEM) && (ENABLE_LIGHT_STARTSUP_MEM)
    TUYA_CALL_ERR_RETURN(tbl_light_create_write_timer(LIG_KEY_POR_STATE, __app_lig_startsup_status_save_cb, NULL));

    __app_lig_read_startsup_status();
#endif

#if defined(ENABLE_LIGHT_SEGMENT_DIMMING_SHOW) && (ENABLE_LIGHT_SEGMENT_DIMMING_SHOW)
    TUYA_CALL_ERR_RETURN(tbl_light_create_write_timer(LIG_KEY_SEGMENT_DIMMING, __app_lig_segment_dimming_save_cb, NULL));

    __app_lig_read_segment_dimming_data();
#endif

    sg_is_init = TRUE;

    TAL_PR_INFO("light start up status init ok");

    return rt;
}

/**
 * @brief  get switch state when device start-up
 *
 * @param  memory_switch:  device memory switch state before device power off
 *
 * @return  device start-up switch state
 * 
 */
BOOL_T app_light_get_startsup_switch_state(BOOL_T memory_switch)
{
    BOOL_T startsup_switch = FALSE;

    if(FALSE == sg_is_init) {
        TAL_PR_ERR("please init first");
        return FALSE;
    }

    if (TUYA_RESET_REASON_POWERON == tal_system_get_reset_reason(NULL)) {
#if defined(ENABLE_LIGHT_POR_DND) && (ENABLE_LIGHT_POR_DND) 
        if (FALSE == sg_lig_por_dnd.enable) {
            startsup_switch = TRUE;
        } else {
            /*  read success & no distrub func enable */
            sg_lig_por_dnd.power_on_cnt++;

            /* when power up 2 times and force the switch state from off to on*/
            if (sg_lig_por_dnd.power_on_cnt >= LIG_STARTUP_NO_DISTURB_RST_CNT_MAX) {
                startsup_switch = TRUE;
                TAL_PR_NOTICE("force to turn on light.");
            }else {
                TAL_PR_DEBUG("memory_switch:%d", memory_switch);
                startsup_switch = memory_switch;

                if(FALSE == startsup_switch) {
                    //save power on cnt
                    __app_lig_save_startsup_status();
                }
            }

            __app_light_start_clear_power_on_cnt_tm();
        }
#else 
        startsup_switch = TRUE;
#endif
    }else {
        TAL_PR_NOTICE("software reboot use memory switch");
        startsup_switch = memory_switch;
    }   

    return startsup_switch;
}

/**
 * @brief       获取启动状态
 * 
 * @param[out]  p_startup_show  启动状态  tp: 启动类型
 *                                     show: 当 tp 为 LIG_STARTUP_SHOW_DEFAULT 时，该参数为默认参数
                                             当 tp 为 LIG_STARTUP_SHOW_USER 时，该参数是用户定义参数,
                                             当 tp 为 LIG_STARTUP_SHOW_MEMORY 时，该参数无效。需要使用对应功能模块里记忆的参数。
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_get_startup_show(OUT LIG_STARTUP_SHOW_T *p_startup_show)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_CTRL_HANDLE color_hdl = NULL;

    if(FALSE == sg_is_init) {
        TAL_PR_ERR("please init first");
        return OPRT_COM_ERROR;
    }

    if(NULL == p_startup_show) {
        return OPRT_INVALID_PARM;
    }

    if (TUYA_RESET_REASON_POWERON == tal_system_get_reset_reason(NULL)) {
        p_startup_show->tp = sg_lig_startup_show.tp;

        if(LIG_STARTUP_SHOW_DEFAULT == p_startup_show->tp) {
            /*get default color*/
            TUYA_CALL_ERR_RETURN(tbs_light_color_converter_find(LIGHT_DEV_NAME, &color_hdl));
            TUYA_CALL_ERR_RETURN(tbs_light_convert_get_default_hsv(color_hdl, &p_startup_show->show.hsv));
            TUYA_CALL_ERR_RETURN(tbs_light_convert_get_default_bt(color_hdl, &p_startup_show->show.bt.bright, &p_startup_show->show.bt.temper));

            p_startup_show->show.mode = (p_startup_show->show.hsv.val) ? LIGHT_PAINT_MODE_COLOR : LIGHT_PAINT_MODE_WHITE;

        }else if(LIG_STARTUP_SHOW_USER == p_startup_show->tp) {
            memcpy((UCHAR_T*)&p_startup_show->show, (UCHAR_T*)&sg_lig_startup_show.custom_show, SIZEOF(LIGHT_PAINT_T));
        }else {
            ; //使用功能模块内部记忆的状态
        }

    }else {
        p_startup_show->tp = LIG_STARTUP_SHOW_MEMORY;
    }

    return OPRT_OK;
}

/**
 * @brief 重置启动状态
 *
 * @param none
 *
 * @return none
 */
VOID_T app_light_reset_startup_show(VOID_T)
{
#if defined(ENABLE_LIGHT_POR_DND) && (ENABLE_LIGHT_POR_DND) 
    if(sg_lig_por_dnd.clear_timer_id) {
        tal_sw_timer_delete(sg_lig_por_dnd.clear_timer_id);
        sg_lig_por_dnd.clear_timer_id = NULL;
    }
    sg_lig_por_dnd.power_on_cnt = 0;
#endif

#if defined(ENABLE_LIGHT_STARTSUP_MEM) && (ENABLE_LIGHT_STARTSUP_MEM)
    tbl_light_cancel_write_timer(LIG_KEY_POR_STATE);

    tbl_light_erase_data(LIG_KEY_POR_STATE); 
#endif

#if defined(ENABLE_LIGHT_SEGMENT_DIMMING_SHOW) && (ENABLE_LIGHT_SEGMENT_DIMMING_SHOW)
    tbl_light_cancel_write_timer(LIG_KEY_SEGMENT_DIMMING);

    tbl_light_erase_data(LIG_KEY_SEGMENT_DIMMING);
#endif

    return;
}


#if defined(ENABLE_LIGHT_DYNAMICALLY_CFG_STARTUP_SHOW) && (ENABLE_LIGHT_DYNAMICALLY_CFG_STARTUP_SHOW) 
STATIC OPERATE_RET __app_light_dynamically_cfg_startup_show_dp_upload(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    DYNAMIC_CFG_SHOW_PROT_T *p_prot = NULL;

    p_prot = (DYNAMIC_CFG_SHOW_PROT_T *)tal_malloc(SIZEOF(DYNAMIC_CFG_SHOW_PROT_T));
    if(NULL == p_prot) {
        return OPRT_MALLOC_FAILED;
    }
    memset((UCHAR_T *)p_prot, 0x00, SIZEOF(DYNAMIC_CFG_SHOW_PROT_T));


    p_prot->version = sg_lig_startup_show.prot_version;

    p_prot->tp = sg_lig_startup_show.tp;

    p_prot->hue_l = sg_lig_startup_show.custom_show.hsv.hue & 0xFF;
    p_prot->hue_h = (sg_lig_startup_show.custom_show.hsv.hue>>8) & 0xFF;
    p_prot->sat_l = sg_lig_startup_show.custom_show.hsv.sat & 0xFF;
    p_prot->sat_h = (sg_lig_startup_show.custom_show.hsv.sat>>8) & 0xFF;
    p_prot->val_l = sg_lig_startup_show.custom_show.hsv.val & 0xFF;
    p_prot->val_h = (sg_lig_startup_show.custom_show.hsv.val>>8) & 0xFF;

    p_prot->bright_l = sg_lig_startup_show.custom_show.bt.bright & 0xFF;
    p_prot->bright_h = (sg_lig_startup_show.custom_show.bt.bright>>8) & 0xFF;
    p_prot->temper_l = sg_lig_startup_show.custom_show.bt.temper & 0xFF;
    p_prot->temper_h = (sg_lig_startup_show.custom_show.bt.temper>>8) & 0xFF;

    rt = dev_report_dp_raw_async(NULL, LIGHT_DYNAMICALLY_CFG_STARTUP_SHOW_DP, (UCHAR_T *)p_prot, SIZEOF(DYNAMIC_CFG_SHOW_PROT_T), 5);

    tal_free(p_prot), p_prot = NULL;

    return rt;
}


/**
 * @brief        配置启动状态
 *
 * @param[in]  p_startup_show 启动状态       tp: 启动类型
 *                                         show: 当 tp 为 LIG_STARTUP_SHOW_USER 时，该参数是用户定义参数
 *                                               当 tp 为其他值时，该参数无效不会处理
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_dynamically_cfg_startup_show(LIG_STARTUP_SHOW_T *p_startup_show)
{
    OPERATE_RET rt = OPRT_OK;

    if(FALSE == sg_is_init) {
        TAL_PR_ERR("please init first");
        return OPRT_COM_ERROR;
    }

    if(NULL == p_startup_show || p_startup_show->tp > LIG_STARTUP_SHOW_TP_MAX) {
        return OPRT_INVALID_PARM;
    }

    sg_lig_startup_show.tp =  p_startup_show->tp;

    if(LIG_STARTUP_SHOW_USER == p_startup_show->tp) {
        memcpy((UCHAR_T *)&sg_lig_startup_show.custom_show, (UCHAR_T *)&p_startup_show->show, SIZEOF(LIGHT_PAINT_T));
    }
    
    tbl_light_start_write_timer(LIG_KEY_POR_STATE);

    TUYA_CALL_ERR_LOG(__app_light_dynamically_cfg_startup_show_dp_upload());

    return OPRT_OK;
}

/**
 * @brief       解析设置启动状态的 dp
 *
 * @param[in] : p_startup_show   启动状态
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_dynamically_cfg_startup_show_dp_anlysis(IN UCHAR_T *p_dp, IN USHORT_T dp_len, \
                                                              OUT LIG_STARTUP_SHOW_T *p_startup_show)
{
    DYNAMIC_CFG_SHOW_PROT_T *p_prot = NULL;

    if(FALSE == sg_is_init) {
        TAL_PR_ERR("please init first");
        return OPRT_COM_ERROR;
    }

    if(NULL == p_dp || dp_len < SIZEOF(DYNAMIC_CFG_SHOW_PROT_T) || NULL == p_startup_show) {
        return OPRT_COM_ERROR;
    }

    p_prot = (DYNAMIC_CFG_SHOW_PROT_T *)p_dp;

    sg_lig_startup_show.prot_version = p_prot->version;

    p_startup_show->tp = p_prot->tp;

    p_startup_show->show.hsv.hue = p_prot->hue_l + ((p_prot->hue_h<<8)&0xFF00);
    p_startup_show->show.hsv.sat = p_prot->sat_l + ((p_prot->sat_h<<8)&0xFF00);
    p_startup_show->show.hsv.val = p_prot->val_l + ((p_prot->val_h<<8)&0xFF00);

    p_startup_show->show.bt.bright = p_prot->bright_l + ((p_prot->bright_h<<8)&0xFF00);
    p_startup_show->show.bt.temper = p_prot->temper_l + ((p_prot->temper_h<<8)&0xFF00);

    p_startup_show->show.mode = (p_startup_show->show.hsv.val) ? LIGHT_PAINT_MODE_COLOR : LIGHT_PAINT_MODE_WHITE;

    return OPRT_OK;
}

/**
 * @brief  同步启动状态
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_dynamically_cfg_startup_show_syn(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    if(FALSE == sg_is_init) {
        TAL_PR_ERR("please init first");
        return;
    }


    TUYA_CALL_ERR_LOG(__app_light_dynamically_cfg_startup_show_dp_upload());

    return;
}


/**
 * @brief  保存启动状态
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_save_startup_show(VOID_T)
{
    tbl_light_start_write_timer(LIG_KEY_POR_STATE);
    return;
}


/**
 * @brief  设置上电显示状态
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_set_startup_show_type(LIG_STARTUP_SHOW_TP show_type)
{
    sg_lig_startup_show.tp = show_type;
    return;
}


#endif



#if defined(ENABLE_LIGHT_SEGMENT_DIMMING_SHOW) && (ENABLE_LIGHT_SEGMENT_DIMMING_SHOW)
STATIC OPERATE_RET __app_light_segment_dimming_show_dp_upload(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    UCHAR_T i;
    BYTE_T *p_buf = NULL;
    UCHAR_T upload_len = 0;

    p_buf = (BYTE_T *)tal_malloc(SIZEOF(SEGMENT_DIMMING_SHOW_T));
    if(NULL == p_buf) {
        return OPRT_MALLOC_FAILED;
    }

    memset(p_buf, 0x00, SIZEOF(SEGMENT_DIMMING_SHOW_T));
    
    p_buf[upload_len++] = sg_segment_dimming_show.version;
    p_buf[upload_len++] = sg_segment_dimming_show.state;
    p_buf[upload_len++] = sg_segment_dimming_show.segment_num;

    for(i=0; i<sg_segment_dimming_show.segment_num; i++){
        p_buf[upload_len++] = sg_segment_dimming_show.hsvbt[i].hue >> 8;
        p_buf[upload_len++] = sg_segment_dimming_show.hsvbt[i].hue & 0xFF;
        
        p_buf[upload_len++] = sg_segment_dimming_show.hsvbt[i].sat >> 8;
        p_buf[upload_len++] = sg_segment_dimming_show.hsvbt[i].sat & 0xFF;
        
        p_buf[upload_len++] = sg_segment_dimming_show.hsvbt[i].val >> 8;
        p_buf[upload_len++] = sg_segment_dimming_show.hsvbt[i].val & 0xFF;
        
        p_buf[upload_len++] = sg_segment_dimming_show.hsvbt[i].bright >> 8;
        p_buf[upload_len++] = sg_segment_dimming_show.hsvbt[i].bright & 0xFF;
        
        p_buf[upload_len++] = sg_segment_dimming_show.hsvbt[i].temper >> 8;
        p_buf[upload_len++] = sg_segment_dimming_show.hsvbt[i].temper & 0xFF;
    }

    rt = dev_report_dp_raw_async(NULL, LIGHT_SEGMENT_DIMMING_SHOW_DP, p_buf, upload_len, 5);

    tal_free(p_buf), p_buf = NULL;

    return rt;
}


/**
 * @brief       解析分段调光的 dp
 *
 * @param[in] : p_segment_show   分段显示数据
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_segment_dimming_show_dp_anlysis(IN UCHAR_T *p_dp, IN USHORT_T dp_len, \
                                                      OUT SEGMENT_DIMMING_SHOW_T *p_segment_show)
{
    UCHAR_T i = 0;

    if(FALSE == sg_is_init) {
        TAL_PR_ERR("please init first");
        return OPRT_COM_ERROR;
    }

    if(NULL == p_dp || NULL == p_segment_show) {
        return OPRT_COM_ERROR;
    }

    p_segment_show->version = p_dp[0];

    p_segment_show->state = p_dp[1];

    p_segment_show->segment_num = p_dp[2];

    for(i = 0; i < p_segment_show->segment_num; i++) {
        p_segment_show->hsvbt[i].hue = p_dp[3+i*10]<<8 | p_dp[3+i*10+1];
        p_segment_show->hsvbt[i].sat = p_dp[3+i*10+2]<<8 | p_dp[3+i*10+3];
        p_segment_show->hsvbt[i].val = p_dp[3+i*10+4]<<8 | p_dp[3+i*10+5];
        p_segment_show->hsvbt[i].bright = p_dp[3+i*10+6]<<8 | p_dp[3+i*10+7];
        p_segment_show->hsvbt[i].temper = p_dp[3+i*10+8]<<8 | p_dp[3+i*10+9];
        TAL_PR_DEBUG("%d: %d %d %d %d %d", i, p_segment_show->hsvbt[i].hue, p_segment_show->hsvbt[i].sat, p_segment_show->hsvbt[i].val, p_segment_show->hsvbt[i].bright, p_segment_show->hsvbt[i].temper);
    }

    return OPRT_OK;
}


/**
 * @brief        配置分段调光
 *
 * @param[in]  p_segment 分段数据
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_cfg_segment_dimming_show(SEGMENT_DIMMING_SHOW_T *p_segment)
{
    OPERATE_RET rt = OPRT_OK;

    if(FALSE == sg_is_init) {
        TAL_PR_ERR("please init first");
        return OPRT_COM_ERROR;
    }

    if(NULL == p_segment) {
        return OPRT_INVALID_PARM;
    }

    memset(&sg_segment_dimming_show, 0x00, SIZEOF(SEGMENT_DIMMING_SHOW_T));
    memcpy((UCHAR_T *)&sg_segment_dimming_show, (UCHAR_T *)p_segment, SIZEOF(SEGMENT_DIMMING_SHOW_T));

    tbl_light_start_write_timer(LIG_KEY_SEGMENT_DIMMING);

    TUYA_CALL_ERR_LOG(__app_light_segment_dimming_show_dp_upload());

    return OPRT_OK;
}


/**
 * @brief  同步分段调光显示
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_segment_dimming_show_syn(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    if(FALSE == sg_is_init) {
        TAL_PR_ERR("please init first");
        return;
    }

    TUYA_CALL_ERR_LOG(__app_light_segment_dimming_show_dp_upload());

    return;
}


#endif