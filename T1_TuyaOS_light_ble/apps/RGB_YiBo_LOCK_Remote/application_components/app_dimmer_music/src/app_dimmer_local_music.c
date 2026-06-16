/**
 * @file app_dimmer_local_music.c
 * @version 0.1
 * @date 2022-09-26
 */

#include "ty_sys.h"
#include "tuya_app_config.h"

#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
#include "tdd_sound_adc.h"
#include "tdl_sound_sample.h"
#include "tbl_dimmer_music.h"
#include "tbl_dimmer_music_mode.h"

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
#include "tbl_light_storage.h"
#endif

#include "app_dimmer_music.h"
#include "app_dimmer_local_music.h"
// ... 其他头文件包含 ...
#include "tal_sw_timer.h" // 确保包含延时或定时器头文件
/***********************************************************
************************macro define************************
***********************************************************/
#define MUSIC_MODE_DEF_COLOR_NUM                    7u

#define MUSIC_MODE_DEF_REFRESH                      10u
#define MUSIC_MODE_DEF_SENSITIVE                    50u

#define LOCAL_MUSIC_MODE_MAX_COUNT                  6  // local mode max count

#define MIC_PROD_TEST_SAMPLE_CNT                    3 //单次ADC取值采样个数
#define MIC_PROD_TEST_ADC_DIFF                      12 //50/4096*1000

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef struct {
    UCHAR_T                        num;                           //颜色个数,也即段数
    LIGHT_HSVBT_T                  arr[LOCAL_MUSIC_UNIT_MAX_SUM]; //当前的hsv数据.最多可设置8段，因此数组大小为8
} M_COLOR_CONFIG_T;
//（修改时请关注flash，前后兼容）

typedef struct{
    DIMMER_LOCAL_MUSIC_MODE_E      music_mode;                             //当前本地音乐模式
    DIMMER_LOCAL_MUSIC_CTRL_T      ctrl_data[LOCAL_MUSIC_MODE_MAX_COUNT];  //所有音乐模式的控制数据
    UCHAR_T                        mic_vth_max_percent;                    //麦克风最大阈值电压(%)
    UCHAR_T                        mic_vth_min_percent;                    //麦克风最小阈值电压(%)
    USHORT_T                       mic_prod_voltage_percent;               //麦克风产测阈值电压(%)
    TDL_DIMMER_HANDLE              dimmer_handle;
    LIGHT_CTRL_HANDLE              light_ctrl_handle;
    BOOL_T                         is_running;
    BOOL_T                         is_open;
    BOOL_T                         is_init;
}MUSIC_PARAM_T;

//save 
#pragma pack(1)
typedef struct {
    UCHAR_T                        data[(LOCAL_MUSIC_MAX_LENGTH * 2) + 1];   //strlen + \0
} LOCAL_MUSIC_MODE_STRING_INFO_T;

typedef struct {
    UCHAR_T                        music_mode; /* 音乐模式 */
    LOCAL_MUSIC_MODE_STRING_INFO_T mode_info[LOCAL_MUSIC_MODE_MAX_COUNT];
} MUSIC_SAVE_INFO_T;

#pragma pack()

/***********************************************************
********************function declaration********************
***********************************************************/


/***********************************************************
***********************variable define**********************
***********************************************************/
STATIC MUSIC_PARAM_T sg_music_param = {
    .mic_vth_max_percent      = LIGHT_MIC_VTH_MAX,
    .mic_vth_min_percent      = LIGHT_MIC_VTH_MIN,
    .mic_prod_voltage_percent = LIGHT_MIC_VPROD,

    .is_running = FALSE,
    .is_init    = FALSE
};

STATIC LOCAL_MUSIC_METHOD_CTRL_T sg_local_music_method_ctrl = {0};
STATIC BOOL_T app_dimmer_local_music_change_index_reset_flag = FALSE;

// #if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
// STATIC BOOL_T sg_is_music_memory = TRUE;
// #endif

STATIC CONST M_COLOR_CONFIG_T MODE_DEFAULT_COLOR = {
    .num = MUSIC_MODE_DEF_COLOR_NUM,
    .arr = {
        {.hue = 0,   .sat = 1000, .val = 1000, .bright = 0, .temper = 0},
        {.hue = 120, .sat = 1000, .val = 1000, .bright = 0, .temper = 0},
        {.hue = 240, .sat = 1000, .val = 1000, .bright = 0, .temper = 0},
        {.hue = 60,  .sat = 1000, .val = 500,  .bright = 0, .temper = 0},
        {.hue = 180, .sat = 1000, .val = 500,  .bright = 0, .temper = 0},
        {.hue = 300, .sat = 1000, .val = 500,  .bright = 0, .temper = 0},
        {.hue = 3000, .sat = 0,    .val = 333,  .bright = 0, .temper = 0},
    },
};

CONST STATIC MUSIC_DIMMER_MODE_FUNCTION LOCAL_MUSIC_TABLE[] = {
    tbl_dimmer_music_mode_rock,
    tbl_dimmer_music_mode_jazz,
    tbl_dimmer_music_mode_classic,
    tbl_dimmer_music_mode_ballgame,
    tbl_dimmer_music_mode_game,
};

/***********************************************************
***********************function define**********************
***********************************************************/
// STATIC USHORT_T __local_music_convert_sensitive(USHORT_T val_percent)
// {

//     USHORT_T sensitive_min = 0;
//     USHORT_T sensitive_max = 0;
//     USHORT_T sensitive;

//     sensitive_min = LIGHT_ADC_MAX * sg_music_param.mic_vth_min_percent / 100;
//     sensitive_max = LIGHT_ADC_MAX * sg_music_param.mic_vth_max_percent / 100;

//     sensitive = (sensitive_max - sensitive_min) * ((FLOAT_T)val_percent / 100.0) + sensitive_min;
//     sensitive = sensitive * 1000 / LIGHT_ADC_MAX; //转化千分比
//     if (sensitive == 0) {
//         sensitive = MUSIC_MODE_DEF_SENSITIVE;
//     }
//     return sensitive;
// }

STATIC USHORT_T __local_music_convert_sensitive(USHORT_T val_percent)
{
    USHORT_T sensitive_min = 0;
    USHORT_T sensitive_max = 0;
    USHORT_T sensitive;
    USHORT_T mapped_val;
    USHORT_T user_value;
    
    // 转换为用户看到的值（100 - val_percent）
    user_value = 100 - val_percent;
    
    // 定义用户输入范围 [0-100] 和实际输出范围 [20-60]
    const USHORT_T USER_MIN = 0;
    const USHORT_T USER_MAX = 100;
    const USHORT_T OUTPUT_MIN = 35;
    const USHORT_T OUTPUT_MAX = 63;

    // 确保用户值在 [0-100] 范围内
    if (user_value < USER_MIN) {
        user_value = USER_MIN;
    } else if (user_value > USER_MAX) {
        user_value = USER_MAX;
    }

    // 核心线性映射算法：将用户看到的 [0-100] 映射到实际的 [20-60]
    // 计算公式：mapped_val = 20 + (60-20) * (user_value/100)
    mapped_val = OUTPUT_MIN + ((user_value * (OUTPUT_MAX - OUTPUT_MIN)) / 100);

    // 确保映射值在 [20-60] 范围内
    if (mapped_val < OUTPUT_MIN) {
        mapped_val = OUTPUT_MIN;
    } else if (mapped_val > OUTPUT_MAX) {
        mapped_val = OUTPUT_MAX;
    }

    // 实时预览：通过日志看用户值对应到了哪个实际值
    //TAL_PR_NOTICE("Sensi Log -> User Input: %d%% | Real Value: %d%%", user_value, mapped_val);

    // 底层阈值换算 - 注意：这里使用100 - mapped_val来反转映射，确保灵敏度调节方向正确
    sensitive_min = LIGHT_ADC_MAX * sg_music_param.mic_vth_min_percent / 100;
    sensitive_max = LIGHT_ADC_MAX * sg_music_param.mic_vth_max_percent / 100;

    // 将映射后的百分比转换为具体的 ADC 阈值（反转映射以确保灵敏度调节方向正确）
    sensitive = (sensitive_max - sensitive_min) * ((FLOAT_T)(100 - mapped_val) / 100.0) + sensitive_min;
    sensitive = sensitive * 1000 / LIGHT_ADC_MAX; //转化千分比
    
    // 确保最终值不为0
    if (sensitive == 0) {
        sensitive = MUSIC_MODE_DEF_SENSITIVE;
    }
    
    return sensitive;
}



STATIC OPERATE_RET __app_local_music_mode_cfg(DIMMER_LOCAL_MUSIC_CTRL_T *p_ctrl)
{
    OPERATE_RET rt = OPRT_OK;
    UINT_T i = 0;
    DIMMER_MUSIC_CFG_T *p_cfg = NULL;
    LIGHT_HSVBT_T *p_hsv_color = NULL;
    COLOR_HSV_T tmp_hsv = {0,0,0};
    
    TY_APP_PARAM_CHECK(p_ctrl != NULL);
    TY_APP_PARAM_CHECK(p_ctrl->music_unit != 0);

    p_cfg = (DIMMER_MUSIC_CFG_T *)tal_malloc(SIZEOF(DIMMER_MUSIC_CFG_T));
    if(NULL == p_cfg) {
        return OPRT_MALLOC_FAILED;
    } 

    memset(p_cfg, 0, SIZEOF(DIMMER_MUSIC_CFG_T));

    p_cfg->refresh_time = (p_ctrl->speed < MUSIC_MODE_DEF_REFRESH) ?  MUSIC_MODE_DEF_REFRESH : p_ctrl->speed;
    p_cfg->sensitive    = __local_music_convert_sensitive(p_ctrl->sensitive);

    TAL_PR_DEBUG("refresh_time:%d, sensitive :%d",  p_cfg->refresh_time,  p_cfg->sensitive);

    p_cfg->color.num = p_ctrl->music_unit;
    p_hsv_color      = p_ctrl->hsvbt_data;

    for (i = 0; i < p_cfg->color.num; i++) {
        tmp_hsv.hue = p_hsv_color[i].hue;
        tmp_hsv.sat = p_hsv_color[i].sat;
        tmp_hsv.val = p_hsv_color[i].val;

        rt = tbs_light_hsv_convert_rgbcw(sg_music_param.light_ctrl_handle, 
                                         &tmp_hsv, &p_cfg->color.arr[i]);
        if (OPRT_OK != rt) {
            tal_free(p_cfg), p_cfg = NULL;
            return rt;
        }
    }

    rt = tbl_dimmer_music_mode_config(p_ctrl->music_mode, p_cfg);

    tal_free(p_cfg), p_cfg = NULL;

    return rt;
}

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
/**
 * @brief   本地音乐flash数据写入
 * 
 * @param[in]   p_key
 * @param[in]   args
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID __app_dimmer_local_music_save_cb(CHAR_T *p_key, VOID_T *args)
{
    UCHAR_T i = 0;
    OPERATE_RET rt = OPRT_OK;
    MUSIC_SAVE_INFO_T *p_save = NULL;
    BOOL_T music_switch = FALSE;
    USHORT_T temp_strlen = 0;

    p_save = (MUSIC_SAVE_INFO_T *)tal_malloc(sizeof(MUSIC_SAVE_INFO_T));
    if (NULL == p_save) {
        TAL_PR_ERR("music malloc err");
        return;
    }
    memset(p_save, 0, sizeof(MUSIC_SAVE_INFO_T));

    p_save->music_mode = sg_music_param.music_mode;

    for (i = 0; i < DIMMER_LOCAL_MUSIC_MODE_MAX; i++) {
        music_switch = (i == sg_music_param.music_mode) ? sg_music_param.is_running : FALSE;

        app_dimmer_local_music_dp_data_compose(&sg_music_param.ctrl_data[i], music_switch, (UCHAR_T *)&p_save->mode_info[i], &temp_strlen);
    }

    TUYA_CALL_ERR_LOG(tbl_light_write_data(LIG_KEY_DIMMER_LOCAL_MUSIC, (UCHAR_T *)p_save, SIZEOF(MUSIC_SAVE_INFO_T)));

    tal_free(p_save);
    p_save = NULL;

    return;
}

/**
 * @brief    recover memory data
 * 
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_local_music_recover_memory_data(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    UCHAR_T i = 0;
    MUSIC_SAVE_INFO_T *p_save = NULL;
    INT_T read_len = 0;
    BOOL_T switch_state = FALSE;

    p_save = (MUSIC_SAVE_INFO_T *)tal_malloc(SIZEOF(MUSIC_SAVE_INFO_T));
    if (NULL == p_save) {
        TAL_PR_ERR("music read malloc err");
        return OPRT_MALLOC_FAILED;
    }
    memset(p_save, 0, SIZEOF(MUSIC_SAVE_INFO_T));

    read_len = tbl_light_read_data(LIG_KEY_DIMMER_LOCAL_MUSIC, (UCHAR_T *)p_save, SIZEOF(MUSIC_SAVE_INFO_T));
    if(read_len > 0){
        sg_music_param.music_mode = p_save->music_mode;

        for (i = 0; i < DIMMER_LOCAL_MUSIC_MODE_MAX; i++) {
            rt = app_dimmer_local_music_dp_data_ananlyse(p_save->mode_info[i].data, \
                                                         strlen((CHAR_T *)p_save->mode_info[i].data), \
                                                         &sg_music_param.ctrl_data[i], \
                                                         &switch_state);
            if(rt !=  OPRT_OK) {
                TAL_PR_ERR("dp analysis failed rt:%d", rt);
                continue;
            } 

            if(i == sg_music_param.music_mode){
                sg_music_param.is_open = switch_state;
            }
        }       
    }else {
        tbl_light_start_write_timer(LIG_KEY_DIMMER_LOCAL_MUSIC);
    }

    tal_free(p_save), p_save = NULL;

    return OPRT_OK;
}

#endif

/**
 * @brief    设置默认参数
 *
 * @param none
 *
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC VOID __app_dimmer_music_set_default_param(VOID)
{
    UINT_T i = 0;
    
    sg_music_param.is_open    = FALSE;
    sg_music_param.music_mode = DIMMER_LOCAL_MUSIC_MODE_ROCK;
    
    for (i = 0; i < DIMMER_LOCAL_MUSIC_MODE_MAX; i++) {
        sg_music_param.ctrl_data[i].sensitive  = MUSIC_MODE_DEF_SENSITIVE;
        sg_music_param.ctrl_data[i].speed      = MUSIC_MODE_DEF_REFRESH;
        sg_music_param.ctrl_data[i].music_mode = i;
        sg_music_param.ctrl_data[i].music_unit = MODE_DEFAULT_COLOR.num;

        memcpy(sg_music_param.ctrl_data[i].hsvbt_data, MODE_DEFAULT_COLOR.arr, \
               MODE_DEFAULT_COLOR.num * SIZEOF(LIGHT_HSVBT_T));
    }

    return;
}

/**
 * @brief 全彩本地音乐初始化
 *
 * @param none
 *
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_local_music_init(VOID)
{
    OPERATE_RET rt = OPRT_OK;

    TUYA_CALL_ERR_RETURN(tbl_dimmer_music_init(LIGHT_MIC_NAME, LIGHT_DEV_NAME));
    TUYA_CALL_ERR_RETURN(tdl_dimmer_find(LIGHT_DEV_NAME, &sg_music_param.dimmer_handle));
    TUYA_CALL_ERR_RETURN(tbs_light_color_converter_find(LIGHT_DEV_NAME, &sg_music_param.light_ctrl_handle));

    for (UCHAR_T i = 0; i < SIZEOF(LOCAL_MUSIC_TABLE) / SIZEOF(LOCAL_MUSIC_TABLE[0]); i++) {
        TUYA_CALL_ERR_RETURN(tbl_dimmer_music_add_mode(i, LOCAL_MUSIC_TABLE[i]));
    }

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    TUYA_CALL_ERR_RETURN(tbl_light_create_write_timer(LIG_KEY_DIMMER_LOCAL_MUSIC, __app_dimmer_local_music_save_cb, NULL));
#endif

    __app_dimmer_music_set_default_param();

    sg_music_param.is_init = TRUE;

    TAL_PR_INFO("dimmer music init ok!");

    return OPRT_OK;
}

/**
 * @brief   进入本地音乐
 *
 * @param[in]   p_ctrl  本地音乐控制参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_local_music(DIMMER_LOCAL_MUSIC_CTRL_T *p_ctrl)
{
    OPERATE_RET rt = OPRT_OK;

    TY_APP_PARAM_CHECK(sg_music_param.is_init == TRUE);
    TY_APP_PARAM_CHECK(NULL != p_ctrl);

    tbl_dimmer_music_stop();

    TUYA_CALL_ERR_RETURN(__app_local_music_mode_cfg(p_ctrl));

    sg_music_param.music_mode = p_ctrl->music_mode;

    /* save music config*/
    memcpy(&sg_music_param.ctrl_data[p_ctrl->music_mode], p_ctrl, 
                SIZEOF(DIMMER_LOCAL_MUSIC_CTRL_T));

    TUYA_CALL_ERR_RETURN(tbl_dimmer_music_start(p_ctrl->music_mode));

    sg_music_param.is_open    = TRUE;
    sg_music_param.is_running = TRUE;

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    tbl_light_start_write_timer(LIG_KEY_DIMMER_LOCAL_MUSIC);
#endif

    /* upload newest state */
    TUYA_CALL_ERR_RETURN(app_dimmer_local_music_syn());

    return OPRT_OK;
}

/**
 * @brief   退出本地音乐
 *
 * @param[in]   none      
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_exit_local_music(VOID_T)
{
    TY_APP_PARAM_CHECK(sg_music_param.is_init == TRUE);

    if(FALSE == sg_music_param.is_running) {
        return OPRT_OK;
    }

    /* stop local_music*/
    tbl_dimmer_music_stop();
    sg_music_param.is_running = FALSE;

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    tbl_light_start_write_timer(LIG_KEY_DIMMER_LOCAL_MUSIC);
#endif

    /* upload newest state */
    app_dimmer_local_music_syn();

    return OPRT_OK;
}

/**
 * @brief   暂停本地音乐
 *
 * @param[in]   none      
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_pause_local_music(VOID_T)
{
    TY_APP_PARAM_CHECK(sg_music_param.is_init == TRUE);

    if(FALSE == sg_music_param.is_running) {
        return OPRT_OK;
    }

    /* stop local_music*/
    tbl_dimmer_music_stop();

    sg_music_param.is_running = FALSE;

    return OPRT_OK;
}

/**
* @brief 设置本地音乐灵敏度调整步进值
*
* @param[in] sensitive_step
* @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
*/
OPERATE_RET app_dimmer_local_music_method_param(UCHAR_T sensitive_step)
{
    sg_local_music_method_ctrl.sensi_step = sensitive_step;

    return OPRT_OK;
}

/**
 * @brief   恢复本地音乐
 *
 * @param[in]   none      
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_recover_local_music(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    TY_APP_PARAM_CHECK(sg_music_param.is_init == TRUE);

    if(TRUE == sg_music_param.is_running) {
        TAL_PR_INFO("local music is running");
        return OPRT_OK;
    }

    /* use cur mode config local music*/
    TUYA_CALL_ERR_RETURN(__app_local_music_mode_cfg(&sg_music_param.ctrl_data[sg_music_param.music_mode]));

    TUYA_CALL_ERR_RETURN(tbl_dimmer_music_start(sg_music_param.music_mode));

    sg_music_param.is_open    = TRUE;
    sg_music_param.is_running = TRUE;

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    tbl_light_start_write_timer(LIG_KEY_DIMMER_LOCAL_MUSIC);
#endif

    /* upload newest state */
    TUYA_CALL_ERR_RETURN(app_dimmer_local_music_syn());

    return OPRT_OK;
}

/**
 * @brief   当前本地音乐是否打开
 *
 * @param[in]   none
 *
 * @return TRUE: 本地音乐打开   FALSE: 本地音乐关闭
 */
BOOL_T app_dimmer_is_local_music_open(VOID_T)
{
    return sg_music_param.is_open;
}

/**
 * @brief   设置当前运行模式本地音乐或者APP音乐
 *
 * @param[in]   none
 *
 * @return TRUE: 本地音乐打开   FALSE: 本地音乐关闭
 */
VOID_T app_dimmer_set_local_music_state(BOOL_T state)
{
    sg_music_param.is_open = state;
}

/**
 * @brief        当前本地音乐是否正在运行
 *
 * @param    none
 *
 * @return TRUE: 正在运行   FALSE: 不在运行状态
 */
BOOL_T app_dimmer_local_music_is_running(VOID_T)
{
    return sg_music_param.is_running;
}

#if defined(ENABLE_LIGHT_LOCAL_MUSIC) && (ENABLE_LIGHT_LOCAL_MUSIC) 

/**
 * @brief 本地音乐上报
 *
 * @param[in] VOID
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_local_music_upload(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    USHORT_T out_len = 0;
    UCHAR_T *p_temp_buf = NULL;

    if (FALSE == sg_music_param.is_init) {
        return OPRT_COM_ERROR;
    }

    p_temp_buf = (UCHAR_T *)tal_malloc(LOCAL_MUSIC_MAX_LENGTH);

    TUYA_CALL_ERR_RETURN(app_dimmer_local_music_dp_compose(&sg_music_param.ctrl_data[sg_music_param.music_mode], 
                            sg_music_param.is_running, p_temp_buf, &out_len));
                
    TAL_PR_NOTICE("local music upload:%d", out_len);

    rt = dev_report_dp_raw_async(NULL, LIGHT_LOCAL_MUSIC_DP, p_temp_buf, out_len, 5);
    if (rt != OPRT_OK) {
        TAL_PR_ERR("dev_report_dp_raw_async err:%d", rt);
    }
#if defined (ENABLE_TY_MATTER) && (ENABLE_TY_MATTER)
    UCHAR_T *p_matter_buf = NULL;
    p_matter_buf = (UCHAR_T *)tal_malloc(LOCAL_MUSIC_MAX_LENGTH + 2);
    memset(p_matter_buf, 0, (LOCAL_MUSIC_MAX_LENGTH + 2));
    p_matter_buf[0] = out_len;
    memcpy(&p_matter_buf[1], p_temp_buf, out_len);
    TBL_MATTER_ATTR_S attr_arry[1] = {0};

    attr_arry[0].cluster_id = ZCL_LIGHT_CUSTOM_CLUSTER_ID;
    attr_arry[0].attr_id = LIGHT_LOCAL_MUSIC_DP;
    attr_arry[0].p_data = p_matter_buf;
    attr_arry[0].data_size = (LOCAL_MUSIC_MAX_LENGTH + 2);
    
    tbl_light_matter_report_attr(MATTER_ENDPOINT, attr_arry, 1);
    tal_free(p_matter_buf);
#endif

    tal_free(p_temp_buf);

    return rt;
}

#endif

/**
 * @brief   本地音乐上报同步
 *
 * @param[in]   none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_local_music_syn(VOID)
{
    OPERATE_RET op_ret = OPRT_COM_ERROR;
    USHORT_T str_dp_len = 0;
    UCHAR_T *p_str_dp = NULL;
    TY_OBJ_DP_S dp_obj_data;

    TY_APP_PARAM_CHECK(sg_music_param.is_init == TRUE);

    memset(&dp_obj_data, 0, SIZEOF(TY_OBJ_DP_S) * 1);
    p_str_dp = (UCHAR_T *)tal_malloc((LOCAL_MUSIC_MAX_LENGTH * 2) + 1); //max strlen + \0
    if(NULL == p_str_dp) {
        return OPRT_MALLOC_FAILED;
    }
    memset(p_str_dp, 0x00, (LOCAL_MUSIC_MAX_LENGTH * 2) + 1);

    op_ret = app_dimmer_local_music_dp_data_compose(&sg_music_param.ctrl_data[sg_music_param.music_mode],\
                                                    sg_music_param.is_running,\
                                                    p_str_dp, &str_dp_len);
    if (OPRT_OK != op_ret) {
        tal_free(p_str_dp), p_str_dp = NULL;
        return op_ret;
    }

    dp_obj_data.dpid = DIMMER_LOCAL_MUSIC_DP;
    dp_obj_data.type = PROP_STR;
    dp_obj_data.value.dp_str = (CHAR_T *)p_str_dp;

    op_ret = dev_report_dp_json_async(NULL, &dp_obj_data, 1);
    if (OPRT_OK != op_ret) {
        TAL_PR_ERR("scene report err");
    }

    tal_free(p_str_dp), p_str_dp = NULL;

    return op_ret;
}

/**
 * @brief 清除本地音乐数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_local_music_reset_data(VOID_T)
{
    app_dimmer_exit_local_music();

    __app_dimmer_music_set_default_param();

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    tbl_light_cancel_write_timer(LIG_KEY_DIMMER_LOCAL_MUSIC);
    tbl_light_erase_data(LIG_KEY_DIMMER_LOCAL_MUSIC);
#endif

    return;
}

/**
 * @brief 恢复本地音乐默认数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_local_music_recover_default_data(VOID_T)
{
    __app_dimmer_music_set_default_param();

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    tbl_light_start_write_timer(LIG_KEY_DIMMER_LOCAL_MUSIC);
#endif

    return;
}


/**
 * @brief          获取本地音乐模式是否循环结束
 * 
 * @param[in] :    none
 * 
 * @return TRUE: 循环结束   FALSE: 未结束
 */
BOOL_T app_dimmer_local_music_check_cycle_finished(VOID)
{
    return ((DIMMER_LOCAL_MUSIC_MODE_MAX - 1) == sg_music_param.music_mode) ? TRUE : FALSE;
}

/**
 * @brief   进入指定本地音乐模式
 *
 * @param[in]   mode_idx    音乐模式id
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_selected_local_music_mode(DIMMER_LOCAL_MUSIC_MODE_E mode_idx)
{
    OPERATE_RET rt = OPRT_OK;

    TY_APP_PARAM_CHECK(sg_music_param.is_init == TRUE);
    TY_APP_PARAM_CHECK(mode_idx < DIMMER_LOCAL_MUSIC_MODE_MAX);

    if(TRUE == sg_music_param.is_running) {
        tbl_dimmer_music_stop();
        sg_music_param.is_running = FALSE;
    }

    sg_music_param.music_mode = mode_idx;
    app_dimmer_local_music_change_index_reset_flag = FALSE;

    TAL_PR_NOTICE("cur music index:%d", sg_music_param.music_mode);

    /* use new mode config local music*/
    TUYA_CALL_ERR_RETURN(__app_local_music_mode_cfg(&sg_music_param.ctrl_data[mode_idx]));

    TUYA_CALL_ERR_RETURN(tbl_dimmer_music_start(mode_idx));

    sg_music_param.is_running = TRUE;
    sg_music_param.is_open    = TRUE;

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    tbl_light_start_write_timer(LIG_KEY_DIMMER_LOCAL_MUSIC);
#endif

    /* upload newest state */
    TUYA_CALL_ERR_RETURN(app_dimmer_local_music_syn());

    return OPRT_OK;
}

/**
 * @brief   设置本地音乐模式灵敏度
 *
 * @param[in]   sensi    灵敏度
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_set_local_music_sensi(USHORT_T sensi)
{
    OPERATE_RET rt = OPRT_OK;

    TY_APP_PARAM_CHECK(sg_music_param.is_init == TRUE);
    TY_APP_PARAM_CHECK(sensi <= 99);

    if(TRUE == sg_music_param.is_running) {
        tbl_dimmer_music_stop();
        sg_music_param.is_running = FALSE;
    }

    // sg_music_param.music_mode = mode_idx;
    sg_music_param.ctrl_data[sg_music_param.music_mode].sensitive = sensi;

    /* use new mode config local music*/
    TUYA_CALL_ERR_RETURN(__app_local_music_mode_cfg(&sg_music_param.ctrl_data[sg_music_param.music_mode]));

    TUYA_CALL_ERR_RETURN(tbl_dimmer_music_start(sg_music_param.music_mode));

    sg_music_param.is_running = TRUE;
    sg_music_param.is_open    = TRUE;

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    tbl_light_start_write_timer(LIG_KEY_DIMMER_LOCAL_MUSIC);
#endif

    /* upload newest state */
    TUYA_CALL_ERR_RETURN(app_dimmer_local_music_syn());

    return OPRT_OK;
}

/**
 * @brief       重置本地音乐索引计数
 * 
 * @param[in]   none
 * 
 * @return none
 */
VOID app_dimmer_set_music_index_cnt_reset(VOID)
{
    app_dimmer_local_music_change_index_reset_flag = TRUE;
}

/**
 * @brief   顺序切换本地音乐模式
 *
 * @param[in]   is_add     TRUE:  每切换一次,本地音乐序列递增 
 *                         FALSE: 每切换一次,本地音乐序列递减 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_change_local_music_mode(BOOL_T is_add)
{
    UINT_T cur_mod = app_dimmer_get_music_mode();

    TY_APP_PARAM_CHECK(sg_music_param.is_init == TRUE);

    TAL_PR_NOTICE("cur mode:%d", cur_mod);

    if(is_add) {
        cur_mod++;
        cur_mod = cur_mod % DIMMER_LOCAL_MUSIC_MODE_MAX;
    }else {
        cur_mod = (0 == cur_mod) ? (DIMMER_LOCAL_MUSIC_MODE_MAX-1) : (cur_mod-1);
    }
    
    if(TRUE == app_dimmer_local_music_change_index_reset_flag) {
        cur_mod = 0;
        app_dimmer_local_music_change_index_reset_flag = FALSE;
    }

    TAL_PR_NOTICE("add mode:%d, cur mode:%d", is_add, cur_mod);

    return app_dimmer_enter_selected_local_music_mode(cur_mod);
}

/**
 * @brief          设置音乐类型
 *
 * @param[in] :    NONE
 *
 * @return APP_MUSIC_TYPE_E
 */
DIMMER_LOCAL_MUSIC_MODE_E app_dimmer_get_music_mode(VOID_T)
{
    return sg_music_param.music_mode;
}

/**
 * @brief   设置麦克风参数
 *
 * @param[in]   p_cfg
 *
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_set_local_music_mic_param(LOCAL_MUSIC_MIC_PARAM_T *p_cfg)
{
    TY_APP_PARAM_CHECK(p_cfg != NULL);

    sg_music_param.mic_vth_max_percent = p_cfg->mic_vth_max_percent;
    sg_music_param.mic_vth_min_percent = p_cfg->mic_vth_min_percent;
    sg_music_param.mic_prod_voltage_percent = p_cfg->mic_prod_voltage_percent;

    return OPRT_OK;
}



// --- 新增：RGB 混白闪烁功能 ---
// --- 修改后：使用 LIGHT_PAINT_T 实现的 RGB 混白闪烁功能 ---
STATIC VOID_T __trigger_rgb_white_flash(VOID_T)
{
    TAL_PR_NOTICE("<<< Local Music Sensitivity Boundary: RGB White Flash >>>");

    // 1. 暂停当前本地音乐律动，防止光效被高频刷新覆盖
    app_dimmer_pause_local_music();

    // 2. 构造纯白光数据
    // 参考 HSV 模型：当 Saturation（饱和度）为 0 时，无论 Hue（色调）为何值，输出均为白光
    LIGHT_PAINT_T paint = {0};
    paint.mode = LIGHT_PAINT_MODE_COLOR;
    paint.hsv.hue = 0;
    paint.hsv.sat = 0;    // S=0 实现混白
    paint.hsv.val = 1000; // V=1000 达到最大亮度

    // 3. 调用 dimmer 接口下发数据
    // 参数说明：
    // &paint: 灯光数据
    // 0: 渐变时间 (Shade Time)。这里设为 0 是为了实现“瞬闪”效果，不使用默认渐变
    // TRUE: 是否立即更新
    // TRUE: 是否存储（闪烁通常不建议存储，如果是临时效果可考虑设为 FALSE）
    app_dimmer_ctrl_paint_color(&paint, 0, TRUE, TRUE);

    // 4. 延时保持白光 (约150ms)
    tal_system_sleep(150);

    // 5. 恢复音乐律动
    // 注意：请确保 app_dimmer_recover_music() 在你的 music 模块中已正确实现
    app_dimmer_recover_music(); 
}

/**
 * @brief            设置本地音乐模式灵敏度
 *
 * @param[in] : cmd      设置命令字
 * @param[in] : para    refer to cmd type
 *                      cmd:DIMMER_LOCAL_MUSIC_SENSI_ADD/ DIMMER_LOCAL_MUSIC_SENSI_SUB
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
// OPERATE_RET app_dimmer_local_music_change_sensi(DIMMER_LOCAL_MUSIC_SENSI_CMD cmd)
// {
//     // OPERATE_RET rt = OPRT_OK;
//     USHORT_T sensi = 0;

//     TY_APP_PARAM_CHECK(cmd < DIMMER_LOCAL_MUSIC_SENSI_SET);

//     // 【新增】: 检查步进值，如果是0则赋予默认值 10
//     if (sg_local_music_method_ctrl.sensi_step == 0) {
//         sg_local_music_method_ctrl.sensi_step = 10; // 默认每次调节 10%
//     }

//     sensi = sg_music_param.ctrl_data[sg_music_param.music_mode].sensitive;

//     if (DIMMER_LOCAL_MUSIC_SENSI_ADD == cmd) {
//         if ((sensi - sg_local_music_method_ctrl.sensi_step) >= sg_local_music_method_ctrl.sensi_step) {
//             sensi -= sg_local_music_method_ctrl.sensi_step;
//         } else {
//             sensi = 0;
//         }
//     } else {
//         sensi += sg_local_music_method_ctrl.sensi_step;
//         if (sensi >= 99) {
//             sensi = 99;
//         }
//     }

//     TAL_PR_DEBUG("change local music sensi %d, step:%d", 100 - sensi, sg_local_music_method_ctrl.sensi_step);

//     app_dimmer_set_local_music_sensi(sensi);

//     return OPRT_OK;
// }

/**
 * @brief  设置本地音乐模式灵敏度并进行边界检测
 *
 * @param[in] : cmd       设置命令字 (ADD 增加灵敏度 / SUB 减小灵敏度)
 *
 * @return OPRT_OK on success.
 */
OPERATE_RET app_dimmer_local_music_change_sensi(DIMMER_LOCAL_MUSIC_SENSI_CMD cmd)
{
    USHORT_T sensi = 0;
    BOOL_T is_boundary = FALSE; // 用于标记是否触发了边界

    TY_APP_PARAM_CHECK(cmd < DIMMER_LOCAL_MUSIC_SENSI_SET);

    // 1. 检查步进值
    if (sg_local_music_method_ctrl.sensi_step == 0) {
        sg_local_music_method_ctrl.sensi_step = 10; // 默认每次调节 10%
    }

    // 2. 获取当前灵敏度 (注意：sensi 值越小，灵敏度越高)
    sensi = sg_music_param.ctrl_data[sg_music_param.music_mode].sensitive;

    if (DIMMER_LOCAL_MUSIC_SENSI_ADD == cmd) {
        // --- 增加灵敏度逻辑 (减小阈值 sensi) ---
        if (sensi == 0) {
            // 已经是最高灵敏度
            is_boundary = TRUE;
        } else if (sensi <= sg_local_music_method_ctrl.sensi_step) {
            // 减去步进后将到达或超过最高边界
            sensi = 0;
            is_boundary = TRUE; 
        } else {
            sensi -= sg_local_music_method_ctrl.sensi_step;
        }
    } else {
        // --- 减小灵敏度逻辑 (增加阈值 sensi) ---
        if (sensi >= 99) {
            // 已经是最低灵敏度
            is_boundary = TRUE;
        } else if (sensi + sg_local_music_method_ctrl.sensi_step >= 99) {
            // 加上步进后将到达或超过最低边界
            sensi = 99;
            is_boundary = TRUE;
        } else {
            sensi += sg_local_music_method_ctrl.sensi_step;
        }
    }

    // 3. 边界反馈：如果触碰边界，触发闪烁
    if (is_boundary) {
        __trigger_rgb_white_flash();
    }

    TAL_PR_DEBUG("change local music sensi %d, step:%d", 100 - sensi, sg_local_music_method_ctrl.sensi_step);

    // 4. 应用设置
    app_dimmer_set_local_music_sensi(sensi);

    return OPRT_OK;
}

/**
 * @brief   进入麦克风产测
 * 
 * @param[in]   none
 * 
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_mic_prod_test(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    SOUND_HANDLE_T sound_handle = NULL;
    UINT_T adc_data = 0, last_adc_data = 0, threshold = 0, voice_invalid_times = 0;
    LIGHT_RGBCW_T default_color = {0,0,0,0,0};
    BOOL_T is_open_mic_drv = FALSE;
    USHORT_T bri_rgb_min = 0;

    TY_APP_PARAM_CHECK(sg_music_param.is_init == TRUE);

    threshold = sg_music_param.mic_prod_voltage_percent * 1000 / 100;

    tbl_dimmer_music_stop();

    TAL_PR_NOTICE(">start mic test<");

    TUYA_CALL_ERR_RETURN(tdl_sound_dev_find(LIGHT_MIC_NAME, &sound_handle));

    tbs_light_get_color_bright_limit(LIGHT_DEV_NAME, NULL, &bri_rgb_min);
    default_color.red = bri_rgb_min;

    TUYA_CALL_ERR_RETURN(tdl_dimmer_output(sg_music_param.dimmer_handle, &default_color));

    while(voice_invalid_times < 10) {
        if(FALSE == is_open_mic_drv) {
            TUYA_CALL_ERR_LOG(tdl_sound_dev_open(sound_handle, S_VAL_AVG, MIC_PROD_TEST_SAMPLE_CNT));
            if(OPRT_OK == rt) {
                is_open_mic_drv = TRUE;
            }
        }

        tdl_sound_dev_sample(sound_handle, S_DATA_PERCENT, 1, &adc_data);

        if(adc_data >= threshold) {
            //|adc_data - last_adc_data| > MIC_PROD_TEST_ADC_DIFF
            if(last_adc_data > MIC_PROD_TEST_ADC_DIFF) {
                if((adc_data < last_adc_data -MIC_PROD_TEST_ADC_DIFF) || (adc_data > last_adc_data + MIC_PROD_TEST_ADC_DIFF)) {
                    voice_invalid_times++;
                }
            }else {
                if(adc_data > last_adc_data + MIC_PROD_TEST_ADC_DIFF) {
                    voice_invalid_times++;
                }
            }
        }

        last_adc_data = adc_data;
        TAL_PR_DEBUG("adc_value[%d] limit[%d]", adc_data, threshold);

        tal_system_sleep(10);
    }

    TAL_PR_NOTICE(">mic test complate<");

    return OPRT_OK;
}

/**
 * @brief   获取本地音乐配置
 * 
 * @param[in]   p_cfg 本地音乐配置
 * 
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_get_local_music(DIMMER_LOCAL_MUSIC_CTRL_T *p_cfg)
{
    if(NULL == p_cfg) {
        return OPRT_INVALID_PARM;
    }

    memcpy(p_cfg, &sg_music_param.ctrl_data[sg_music_param.music_mode], SIZEOF(DIMMER_LOCAL_MUSIC_CTRL_T));

    return OPRT_OK;
}

#endif  //(ENABLE_DIMMER_LOCAL_MUSIC == 1)
