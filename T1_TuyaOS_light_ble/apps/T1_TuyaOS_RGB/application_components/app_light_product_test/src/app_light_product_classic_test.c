/**
 * @file app_light_product_classic_test.c
 * @author www.tuya.com
 * @brief app_light_product_classic_test module is used to classic product function
 * @version 0.1
 * @date 2023-02-17
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#include "tuya_app_config.h"
#include "ty_sys.h"

#if defined(ENABLE_LIGHT_PRODUCT_TEST) && (ENABLE_LIGHT_PRODUCT_TEST) 

#include "tdu_light_types.h"

#include "tbs_light_color_converter.h"
#include "tbl_light_storage.h"

#include "app_light_product_test_private.h"
/***********************************************************
*********************** macro define ***********************
***********************************************************/
//timer base interval ms
#define PROD_TEST_TIME_INTERVAL               10

/// check leds 
#define PROD_CHECK_LEDS_TIME                  (120*1000)
#define PORD_CHECK_LEDS_ONE_WAY_TIME           1000

// aging test
#define AGING_PREPARE_ONE_WAY_TIME             500
#define AGING_PREPARE_LOOP_CNT                 5
#define AGING_TEST_TIME_ONE_MINUTE            (60*1000) //ms


#define PROD_COUNTINUE_ENTER_TIMEOUT           5000

/***********************************************************
********************** typedef define **********************
***********************************************************/
typedef UCHAR_T AGING_ITEM_IDX_E;                      
#define AGING_ITEM_IDX_C                       0
#define AGING_ITEM_IDX_W                       1
#define AGING_ITEM_IDX_RGB                     2
#define AGING_ITEM_NUM_MAX                     3    // 老化测试项最大数量 c/w/rgb

typedef UINT_T CLASSIC_TEST_STATUS_E;  
#define CLASSIC_TEST_READY                     0
#define CLASSIC_TEST_AGING                     1
#define CLASSIC_TEST_FINISH                    2

typedef struct {
    UCHAR_T      is_test;
    UCHAR_T      way;
    USHORT_T     value;
    USHORT_T     time;  
}AGING_ITEM_T;

typedef struct {
    UCHAR_T         is_init;
    UCHAR_T         way;        
    USHORT_T        val;        
    USHORT_T        count;        //检测时间计数
    USHORT_T        way_count;    //单路时间计数
}CHECK_LEDS_T;

typedef struct {
    UCHAR_T         is_init;
    UCHAR_T         start_way;
    UCHAR_T         loop_cnt;     //循环次数
    UCHAR_T         way;        
    USHORT_T        val;        
    USHORT_T        way_count;    //单路时间计数
}PREPARE_AGING_T;

typedef struct {
    CLASSIC_TEST_STATUS_E  state;
    USHORT_T               aging_time; 
    UCHAR_T                enter_cnt;          //连续进入产测次数
}CLASSIC_TEST_T;

#pragma pack(4)
/**
 * @brief Light prod test save structure
 */
typedef struct {
    UINT_T                   state;
    USHORT_T                 aging_time;
    UCHAR_T                  enter_cnt;
} LIG_CLASSIC_TEST_SAVE_T;

#pragma pack()

/***********************************************************
********************** variable define *********************
***********************************************************/
STATIC CLASSIC_TEST_T sg_classic_test = {0};
STATIC TIMER_ID       sg_check_led_timer = NULL;

#if defined(ENABLE_LIGHT_AGING_TEST) && (ENABLE_LIGHT_AGING_TEST) 
STATIC AGING_ITEM_T sg_aging_item_arr[AGING_ITEM_NUM_MAX] = {
{
    .is_test = 0,
    .way     = LIGHT_C_BIT,
    .time    = LIGHT_WHITE_AGING_TIME },

{
    .is_test = 0,
    .way     = LIGHT_W_BIT,
    .time    = LIGHT_WARM_AGING_TIME },

{
    .is_test = 0,
    .way     = LIGHT_R_BIT|LIGHT_G_BIT|LIGHT_B_BIT,
    .time    = LIGHT_COLORFUL_AGING_TIME },  
};

STATIC TIMER_ID sg_prepare_aging_timer = NULL;
STATIC TIMER_ID sg_aging_timer         = NULL;

STATIC BOOL_T   sg_is_enable_aging_test =  TRUE;
#endif

#if defined(ENABLE_LIGHT_REPEAT_CLASSIC_TEST) && (ENABLE_LIGHT_REPEAT_CLASSIC_TEST) 
STATIC BOOL_T    sg_is_enable_test_repeat = TRUE;
STATIC TIMER_ID  sg_enter_test_timer_cb  = NULL;
#endif

/***********************************************************
********************** function define *********************
***********************************************************/
STATIC OPERATE_RET __app_save_classic_product_test(VOID_T)
{
    LIG_CLASSIC_TEST_SAVE_T save = {0};

    memset((UCHAR_T *)&save, 0x00, SIZEOF(LIG_CLASSIC_TEST_SAVE_T));

    save.state       = sg_classic_test.state;
    save.aging_time  = sg_classic_test.aging_time;
    save.enter_cnt   = sg_classic_test.enter_cnt;

    return tbl_light_write_data(LIG_KEY_PROD_TEST, (UCHAR_T *)&save, SIZEOF(LIG_CLASSIC_TEST_SAVE_T));
}

STATIC VOID __app_read_classic_product_test(VOID_T)
{
    LIG_CLASSIC_TEST_SAVE_T save = {0};
    UINT_T read_len = 0;
    STATIC BOOL_T s_is_read = FALSE;

    if(TRUE == s_is_read) {
        return;
    }

    read_len = tbl_light_read_data(LIG_KEY_PROD_TEST, (UCHAR_T *)&save, SIZEOF(LIG_CLASSIC_TEST_SAVE_T));
    if(0 == read_len) {
        sg_classic_test.state      = CLASSIC_TEST_READY;
        sg_classic_test.aging_time = 0;
        sg_classic_test.enter_cnt  = 0;
    }else {
        sg_classic_test.state      = save.state;
        sg_classic_test.aging_time = save.aging_time;
        sg_classic_test.enter_cnt  = save.enter_cnt;        
    }

    s_is_read = TRUE;

    return;
}

#if defined(ENABLE_LIGHT_AGING_TEST) && (ENABLE_LIGHT_AGING_TEST) 
//老化测试项初始化
OPERATE_RET __app_light_aging_test_item_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_DRV_COLOR_CH_E drv_ways = 0;
    USHORT_T bri_rgb_max = 0;

    drv_ways = app_get_drv_color_ways();
    #if defined (ENABLE_COLOR_TEMPER_MIX) && (ENABLE_COLOR_TEMPER_MIX)
        LIGHT_MIX_TYPE_E mix_tp = LIGHT_MIX_TP_NONE;
        mix_tp = app_light_prod_get_mix_type();
        if(LIGHT_MIX_TP_4MIX5 == mix_tp){
            drv_ways &= ~LIGHT_W_BIT;
        }else if(LIGHT_MIX_TP_3MIX5 == mix_tp || LIGHT_MIX_TP_3MIX4 == mix_tp){
            drv_ways &= ~LIGHT_W_BIT;
            drv_ways &= ~LIGHT_C_BIT;
        }
    #endif

    if(drv_ways & (LIGHT_C_BIT|LIGHT_W_BIT)) {
        if(drv_ways & LIGHT_C_BIT) {
            sg_aging_item_arr[AGING_ITEM_IDX_C].is_test = 1;
            sg_aging_item_arr[AGING_ITEM_IDX_C].value   = LIGHT_COLOR_RESOLUTION;
        }

        if(drv_ways & LIGHT_W_BIT) {
            sg_aging_item_arr[AGING_ITEM_IDX_W].is_test = 1;
            sg_aging_item_arr[AGING_ITEM_IDX_W].value   = LIGHT_COLOR_RESOLUTION;
        }
    }

    if(drv_ways & (LIGHT_R_BIT|LIGHT_G_BIT|LIGHT_B_BIT)) {
        TUYA_CALL_ERR_RETURN(tbs_light_get_color_bright_limit(LIGHT_DEV_NAME, &bri_rgb_max, NULL));
        
        sg_aging_item_arr[AGING_ITEM_IDX_RGB].is_test = 1;
        sg_aging_item_arr[AGING_ITEM_IDX_RGB].value   = bri_rgb_max;
    }
    
    return OPRT_OK;
}

STATIC AGING_ITEM_T *__app_get_aging_test_item(USHORT_T curr_time)
{
    UCHAR_T i = 0 ;
    USHORT_T time = 0;
    AGING_ITEM_T *p_item = NULL;

    for(i = 0; i < AGING_ITEM_NUM_MAX; i++) {
        p_item = &sg_aging_item_arr[i];

        if(0 == p_item->is_test) {
            continue;
        }

        time += p_item->time;
        if(curr_time < time) {
            return p_item;
        }
    }

    return NULL;
}

STATIC VOID_T __app_aging_test_tm_cb(TIMER_ID timer_id, VOID_T *p_timer_arg)
{
    AGING_ITEM_T *p_item = NULL;
    STATIC USHORT_T s_count = 0;

    if(TRUE == app_is_response_ext_trigger()){
        return;
    }

    p_item = __app_get_aging_test_item(sg_classic_test.aging_time);

    if(p_item) {
        app_prod_test_set_color(p_item->way, p_item->value);
    }else {
        // finish 
        tal_sw_timer_stop(timer_id);
        app_light_complete_classic_test();

        return;
    }

    s_count++;
    if((s_count * PROD_TEST_TIME_INTERVAL) >= AGING_TEST_TIME_ONE_MINUTE) {
        s_count = 0;
        sg_classic_test.aging_time++;
        __app_save_classic_product_test();
    }

    return;
}

//开始老化
STATIC OPERATE_RET __app_start_aging_test(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    if(NULL == sg_aging_timer) {
        TUYA_CALL_ERR_RETURN(tal_sw_timer_create(__app_aging_test_tm_cb, NULL, &sg_aging_timer));
    }

    TUYA_CALL_ERR_RETURN(tal_sw_timer_start(sg_aging_timer, PROD_TEST_TIME_INTERVAL, TAL_TIMER_CYCLE));

    TAL_PR_NOTICE("start aging test");

    return OPRT_OK;
}

STATIC VOID_T __app_prepare_aging_test_tm_cb(TIMER_ID timer_id, VOID_T *p_timer_arg)
{
    OPERATE_RET rt = OPRT_OK;
    STATIC PREPARE_AGING_T s_prepare_aging= {.is_init = 0};

    if(TRUE == app_is_response_ext_trigger()){
        return;
    }

    if(0 == s_prepare_aging.is_init) {
        s_prepare_aging.start_way = app_get_next_color_way_val(0, &s_prepare_aging.val, NULL);
        s_prepare_aging.way = s_prepare_aging.start_way;
        s_prepare_aging.is_init = 1;
    }

    app_prod_test_set_color(s_prepare_aging.way, s_prepare_aging.val);

    s_prepare_aging.way_count++;
    if ((s_prepare_aging.way_count * PROD_TEST_TIME_INTERVAL) >= AGING_PREPARE_ONE_WAY_TIME) { 
        s_prepare_aging.way_count = 0;
        s_prepare_aging.way = app_get_next_color_way_val(s_prepare_aging.way, \
                                                        &s_prepare_aging.val, NULL);

        if(s_prepare_aging.way == s_prepare_aging.start_way) {
            s_prepare_aging.loop_cnt++;
        }

        if(s_prepare_aging.loop_cnt >= AGING_PREPARE_LOOP_CNT) {
            s_prepare_aging.loop_cnt = 0;
            tal_sw_timer_stop(timer_id); // prepare finished

            TUYA_CALL_ERR_LOG(__app_start_aging_test());
        }
    }

    return;
}

// 老化前期准备步骤
STATIC OPERATE_RET __app_prepare_aging_test(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    TUYA_CALL_ERR_RETURN(__app_light_aging_test_item_init());

#if defined(ENABLE_LIGHT_NIGHT) && (ENABLE_LIGHT_NIGHT)
    app_light_prod_ctrl_night(FALSE);
    app_light_prod_set_night_enable(FALSE);
#endif

    if(NULL == sg_prepare_aging_timer) {
        TUYA_CALL_ERR_RETURN(tal_sw_timer_create(__app_prepare_aging_test_tm_cb, NULL, &sg_prepare_aging_timer));
    }

    TUYA_CALL_ERR_RETURN(tal_sw_timer_start(sg_prepare_aging_timer, PROD_TEST_TIME_INTERVAL, TAL_TIMER_CYCLE));

    app_light_set_product_test_state(PROD_TEST_AGING_TESTING);

    TAL_PR_NOTICE("prepare aging test");

    return OPRT_OK;
}

#endif

//如果使能了老化，则进入老化测试，反之完成经典产测
STATIC VOID_T __proc_check_led_next_step(VOID_T)
{

#if defined(ENABLE_LIGHT_AGING_TEST) && (ENABLE_LIGHT_AGING_TEST) 
    OPERATE_RET rt = OPRT_OK;
    if(TRUE == sg_is_enable_aging_test) {
        //prepare aging test
        sg_classic_test.state = CLASSIC_TEST_AGING;
        sg_classic_test.aging_time = 0;
        TUYA_CALL_ERR_LOG(__app_save_classic_product_test());

        __app_prepare_aging_test();
    }else {
        app_light_complete_classic_test();
    }
#else 
    app_light_complete_classic_test();
#endif

}

STATIC VOID_T __check_led_time_cb(TIMER_ID timer_id, VOID_T *p_timer_arg)
{
    STATIC CHECK_LEDS_T s_check_led = {.is_init = 0};

    if(TRUE == app_is_response_ext_trigger()){
        return;
    }

    if(0 == s_check_led.is_init) {
        s_check_led.way = app_get_next_color_way_val(0, &s_check_led.val, NULL);
        s_check_led.is_init = 1;
    }

    app_prod_test_set_color(s_check_led.way, s_check_led.val);

    s_check_led.way_count++;
    if ((s_check_led.way_count * PROD_TEST_TIME_INTERVAL) >= PORD_CHECK_LEDS_ONE_WAY_TIME) { 
        s_check_led.way_count = 0;
        s_check_led.way = app_get_next_color_way_val(s_check_led.way, \
                                                    &s_check_led.val, NULL);
    }

    s_check_led.count++;
    if ((s_check_led.count * PROD_TEST_TIME_INTERVAL) >= PROD_CHECK_LEDS_TIME) { 
        s_check_led.count = 0;
        tal_sw_timer_stop(timer_id);

        __proc_check_led_next_step();
    }  

    return;
}

//灯珠检测
STATIC OPERATE_RET __app_prod_test_check_led(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    if(NULL == sg_check_led_timer) {
        TUYA_CALL_ERR_RETURN(tal_sw_timer_create(__check_led_time_cb, NULL, &sg_check_led_timer));
    }

    TUYA_CALL_ERR_RETURN(tal_sw_timer_start(sg_check_led_timer, PROD_TEST_TIME_INTERVAL, TAL_TIMER_CYCLE));

    app_light_set_product_test_state(PROD_TEST_CLASSIC_START);

    TAL_PR_NOTICE("product test check led");

    return OPRT_OK;
}

#if defined(ENABLE_LIGHT_REPEAT_CLASSIC_TEST) && (ENABLE_LIGHT_REPEAT_CLASSIC_TEST) 
STATIC VOID_T __enter_test_timeout_time_cb(TIMER_ID timer_id, VOID_T *p_timer_arg)
{
    TAL_PR_NOTICE("clear continue enter product test cnt!");

    sg_classic_test.enter_cnt = 0;    

    __app_save_classic_product_test();

    return;
}
#endif

/**
 * @brief   完成经典成品产测
 *
 * @param   none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_complete_classic_test(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_DRV_COLOR_CH_E drv_ways = 0;
    USHORT_T bright_min = VAL_BRIGHT_PCT_MIN * LIGHT_COLOR_RESOLUTION;
    UCHAR_T color_way = 0;

    if(CLASSIC_TEST_FINISH != sg_classic_test.state) {
        sg_classic_test.state = CLASSIC_TEST_FINISH;
        TUYA_CALL_ERR_RETURN(__app_save_classic_product_test());
    }
     
    drv_ways = app_get_drv_color_ways();
    #if defined (ENABLE_COLOR_TEMPER_MIX) && (ENABLE_COLOR_TEMPER_MIX)
        LIGHT_MIX_TYPE_E mix_tp = LIGHT_MIX_TP_NONE;
        mix_tp = app_light_prod_get_mix_type();
        if(LIGHT_MIX_TP_4MIX5 == mix_tp){
            drv_ways &= ~LIGHT_W_BIT;
        }else if(LIGHT_MIX_TP_3MIX5 == mix_tp || LIGHT_MIX_TP_3MIX4 == mix_tp){
            drv_ways &= ~LIGHT_W_BIT;
            drv_ways &= ~LIGHT_C_BIT;
        }
    #endif

    if(drv_ways & LIGHT_G_BIT) {
        color_way = LIGHT_G_BIT;
    }else if(drv_ways & (LIGHT_C_BIT|LIGHT_W_BIT)){
        color_way = (drv_ways & (LIGHT_C_BIT|LIGHT_W_BIT));
    }else {
        return OPRT_COM_ERROR;
    }

    app_prod_test_set_color(color_way, bright_min);

    app_light_set_product_test_state(PROD_TEST_CLASSIC_END);
    
    TAL_PR_NOTICE("classic product test success");

    return OPRT_OK;
}

#if defined(ENABLE_LIGHT_AGING_TEST) && (ENABLE_LIGHT_AGING_TEST) 
/**
 * @brief    去使能老化测试 (在启动经典成品产测前调用)
 *
 * @param  none
 *
 * @return none
 */
VOID_T app_light_prod_disable_aging_test(VOID_T)
{
    sg_is_enable_aging_test = FALSE;
}

/**
 * @brief        老化测试配置
 *
 * @param[in] :   p_cfg     老化测试配置
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_prod_cfg_aging_test_param(AGING_TEST_CFG_T *p_cfg)
{
    if(NULL == p_cfg) {
        return OPRT_INVALID_PARM;
    }

    sg_aging_item_arr[AGING_ITEM_IDX_C].time   = p_cfg->cold_time;
    sg_aging_item_arr[AGING_ITEM_IDX_W].time   = p_cfg->warm_time;
    sg_aging_item_arr[AGING_ITEM_IDX_RGB].time = p_cfg->rgb_time;

    TAL_PR_DEBUG("aging time :%d,%d,%d", sg_aging_item_arr[AGING_ITEM_IDX_C].time, \
                                          sg_aging_item_arr[AGING_ITEM_IDX_W].time, \
                                          sg_aging_item_arr[AGING_ITEM_IDX_RGB].time);

    return OPRT_OK;
}
#endif

/**
 * @brief   经典成品产测是否已经完成
 *
 * @param   none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
BOOL_T app_light_is_prod_classic_test_finish(VOID_T)
{
    __app_read_classic_product_test();
    TAL_PR_NOTICE("classic test state:%d", sg_classic_test.state);
    return (CLASSIC_TEST_FINISH == sg_classic_test.state) ? TRUE : FALSE;
}

/**
 * @brief              经典成品产测
 *          检测灯的基本功能-准备老化-开始老化-产测结束(常量)
 *          如果老化过程中设备断电，下次上电后再次进入产测会从准备老化开始，不过老化时间会存储，存储间隔1min
 *          该产测结束后，理论上不会重复，如果用户想要重复进入，需额外调用接口清除状态。
 * @param   none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_light_prod_start_classic_test(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    LIG_PROD_TEST_STATUS_E state = app_light_get_prod_test_state();

    if(state != PROD_TEST_READY) {
        TAL_PR_ERR("product test state:%d", state);
        return OPRT_COM_ERROR;
    }

    __app_read_classic_product_test();

    switch (sg_classic_test.state){
        case CLASSIC_TEST_READY:
            TUYA_CALL_ERR_RETURN(__app_prod_test_check_led());
        break;
    
#if defined(ENABLE_LIGHT_AGING_TEST) && (ENABLE_LIGHT_AGING_TEST) 
        case CLASSIC_TEST_AGING:
            if(TRUE == sg_is_enable_aging_test) {
                TUYA_CALL_ERR_RETURN(__app_prepare_aging_test());
            }else {
                TAL_PR_ERR("aging test is not enable");
            }
        break;
#endif
        case CLASSIC_TEST_FINISH:
            TAL_PR_ERR("classic test is finished");
        return OPRT_COM_ERROR;
        default:
            TAL_PR_ERR("not support state:%d", sg_classic_test.state);
        return OPRT_COM_ERROR;
    }

    return OPRT_OK;
}

/**
 * @brief      清除成品产测状态
 * @param   none
 *
 * @return none
 */
VOID_T app_light_prod_reset_classic_test(VOID_T)
{
    tbl_light_erase_data(LIG_KEY_PROD_TEST);
}

#if defined(ENABLE_LIGHT_REPEAT_CLASSIC_TEST) && (ENABLE_LIGHT_REPEAT_CLASSIC_TEST) 

/**
 * @brief  关闭可重复进入经典产测的入口
 *
 * @param  none
 *
 * @return none 
 */
VOID_T app_light_close_classic_test_repeat(VOID_T)
{
    sg_is_enable_test_repeat = FALSE;   
}

/**
 * @brief  累计进入产测的次数，如果进入产测次数超过 CLASSIC_REPEAT_ENTER_TEST_CNT
 *         则可重新进入经典产测。
 *
 * @param  none
 *
 * @return TRUE: 重新进入经典成品产测  FALSE: 不能重新进入经典成品产测
 */
BOOL_T app_light_is_repeat_prod_classic_test(VOID_T)
{
    BOOL_T is_repeat = FALSE;

    if(FALSE == sg_is_enable_test_repeat) {
        return FALSE;
    }

    __app_read_classic_product_test();
    
    sg_classic_test.enter_cnt++;
    TAL_PR_NOTICE("enter product test cnt:%d", sg_classic_test.enter_cnt);

    if(sg_classic_test.enter_cnt >= CLASSIC_REPEAT_ENTER_TEST_CNT) {
        sg_classic_test.state = CLASSIC_TEST_READY;
        sg_classic_test.aging_time = 0;
        is_repeat = TRUE;
    }

    __app_save_classic_product_test();

    if(NULL == sg_enter_test_timer_cb) {
        tal_sw_timer_create(__enter_test_timeout_time_cb, NULL, &sg_enter_test_timer_cb);
    }

    tal_sw_timer_start(sg_enter_test_timer_cb, PROD_COUNTINUE_ENTER_TIMEOUT, TAL_TIMER_ONCE); 

    return is_repeat;
}
#endif

#endif