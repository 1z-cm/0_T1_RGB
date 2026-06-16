/**
 * @file app_light_scene.c
 * @author www.tuya.com
 * @brief app_light_scene module is used to
 * @version 0.1
 * @date 2022-08-31
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */
#include "tuya_app_config.h"
#include "ty_sys.h"

#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
#include "tbs_math_tools.h"
#include "tbl_dimmer_scene.h"
#include "tbl_light_storage.h"

#include "app_dimmer_scene.h"
/***********************************************************
*************************micro define***********************
***********************************************************/

#if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
// scene C default scene ctrl data
#define SCENE_DATA_DEFAULT_C        "000e0d0000000000000000c803e8"
// scene CW default scene ctrl data
#define SCENE_DATA_DEFAULT_CW       "000e0d0000000000000000c80000"
// scene RGB/RGBC/RGBCW default scene ctrl data
#define SCENE_DATA_DEFAULT_RGB      "000e0d00002e03e802cc00000000"
#endif

#if defined (ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
STATIC CONST UCHAR_T MIXED_SCENE_DATA_DEFAULT_C[] = {0x00, 0x00, 0x01, 0x01, 0x02, 0x0e, 0x0d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc8, 0x03, 0xe8, 0x00, 0x00};
STATIC CONST UCHAR_T MIXED_SCENE_DATA_DEFAULT_CW[] = {0x00, 0x00, 0x01, 0x01, 0x02, 0x0e, 0x0d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc8, 0x00, 0x00, 0x00, 0x00};
STATIC CONST UCHAR_T MIXED_SCENE_DATA_DEFAULT_RGB[] = {0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x03, 0x0e, 0x0d, 0x00, 0x00, 0x2e, 0x03, 0xe8, 0x02, 0xcc, 0x00, 0x00, 0x00, 0x00};
#endif


#define STATIC_SCENE_ENTER_TIMES  800 //静态场景渐入时间

#define DIMMER_LOCAL_SCENE_MAX    12     //本地场景最大个数


#define SCENE0_DATA_DEFAULT_C_1       "000e0d0000000000000000c80000"
#define SCENE1_DATA_DEFAULT_C_1       "010e0d0000840000000003e803e8"
#define SCENE2_DATA_DEFAULT_C_1       "020e0d0000e80383000003e803e8"
#define SCENE3_DATA_DEFAULT_C_1       "030e0d00001403e8000001f403e8"

#define SCENE0_DATA_DEFAULT_CW_1      "000e0d0000000000000000c80000"
#define SCENE1_DATA_DEFAULT_CW_1      "010e0d0000000000000003e801f4"
#define SCENE2_DATA_DEFAULT_CW_1      "020e0d0000000000000003e803e8"
#define SCENE3_DATA_DEFAULT_CW_1      "030e0d0000000000000001f401f4"
#define SCENE4_DATA_DEFAULT_CW_1      "040e0d0000000000000000c80000"
#define SCENE5_DATA_DEFAULT_CW_1      "050e0d0000000000000003e801f4"
#define SCENE6_DATA_DEFAULT_CW_1      "060e0d0000000000000003e803e8"
#define SCENE7_DATA_DEFAULT_CW_1      "070e0d0000000000000001f401f4"

#define SCENE0_DATA_DEFAULT_RGB_1     "000e0d00002e03e802cc00000000"
#define SCENE1_DATA_DEFAULT_RGB_1     "010e0d000084000003e800000000"
#define SCENE2_DATA_DEFAULT_RGB_1     "020e0d00001403e803e800000000"
#define SCENE3_DATA_DEFAULT_RGB_1     "030e0d0000e80383031c00000000"
#define SCENE4_DATA_DEFAULT_RGB_1     "04464602007803e803e800000000464602007803e8000a00000000"
#define SCENE5_DATA_DEFAULT_RGB_1     "05464601000003e803e800000000464601007803e803e80000000046460100f003e803e800000000464601003d03e803e80000000046460100ae03e803e800000000464601011303e803e800000000"
#define SCENE6_DATA_DEFAULT_RGB_1     "06464601000003e803e800000000464601007803e803e80000000046460100f003e803e800000000"
#define SCENE7_DATA_DEFAULT_RGB_1     "07464602000003e803e800000000464602007803e803e80000000046460200f003e803e800000000464602003d03e803e80000000046460200ae03e803e800000000464602011303e803e800000000"

#define SCENE8_DATA_DEFAULT_RGB_1     "08000000001e0320012c00000000"
#define SCENE9_DATA_DEFAULT_RGB_1     "1446460200ae03e803e80000000046460200b4012c03e80000000046460200b4003203e800000000"
#define SCENE10_DATA_DEFAULT_RGB_1     "1532320200f003e800640000000032320200f003e803e800000000464602012703e802ee00000000555502000003e803e800000000464602001302ee03e8000000004646020032025803e800000000323202005a038403e800000000"
#define SCENE11_DATA_DEFAULT_RGB_1     "16323202005a0384006400000000323202005a038403e8000000004646020032025803e800000000505002001e02ee03e800000000323202000003e803e800000000"

#define SCENE0_DATA_DEFAULT_RGBC_1     "000e0d0000000000000000c803e8"
#define SCENE1_DATA_DEFAULT_RGBC_1     "010e0d0000000000000003e803e8"
#define SCENE2_DATA_DEFAULT_RGBC_1     "020e0d0000000000000003e803e8"
#define SCENE3_DATA_DEFAULT_RGBC_1     "030e0d0000000000000001f403e8"
#define SCENE4_DATA_DEFAULT_RGBC_1     "04464602007803e803e800000000464602007803e8000a00000000"
#define SCENE5_DATA_DEFAULT_RGBC_1     "05464601000003e803e800000000464601007803e803e80000000046460100f003e803e800000000464601003d03e803e80000000046460100ae03e803e800000000464601011303e803e800000000"
#define SCENE6_DATA_DEFAULT_RGBC_1     "06464601000003e803e800000000464601007803e803e80000000046460100f003e803e800000000"
#define SCENE7_DATA_DEFAULT_RGBC_1     "07464602000003e803e800000000464602007803e803e80000000046460200f003e803e800000000464602003d03e803e80000000046460200ae03e803e800000000464602011303e803e800000000"

#define SCENE0_DATA_DEFAULT_RGBCW_1     "000e0d0000000000000000c80000"
#define SCENE1_DATA_DEFAULT_RGBCW_1     "010e0d0000000000000003e801f4"
#define SCENE2_DATA_DEFAULT_RGBCW_1     "020e0d0000000000000003e803e8"
#define SCENE3_DATA_DEFAULT_RGBCW_1     "030e0d0000000000000001f401f4"
#define SCENE4_DATA_DEFAULT_RGBCW_1     "04464602007803e803e800000000464602007803e8000a00000000"
#define SCENE5_DATA_DEFAULT_RGBCW_1     "05464601000003e803e800000000464601007803e803e80000000046460100f003e803e800000000464601003d03e803e80000000046460100ae03e803e800000000464601011303e803e800000000"
#define SCENE6_DATA_DEFAULT_RGBCW_1     "06464601000003e803e800000000464601007803e803e80000000046460100f003e803e800000000"
#define SCENE7_DATA_DEFAULT_RGBCW_1     "07464602000003e803e800000000464602007803e803e80000000046460200f003e803e800000000464602003d03e803e80000000046460200ae03e803e800000000464602011303e803e800000000"

#if defined(ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
#define MIXED_SCENE0_DATA_DEFAULT_RGBC       "00000101010d0e0000c80000"
#define MIXED_SCENE1_DATA_DEFAULT_RGBC       "00010101010d0e0003e80000"
#define MIXED_SCENE2_DATA_DEFAULT_RGBC       "00020101010d0e0003e80000"
#define MIXED_SCENE3_DATA_DEFAULT_RGBC       "00030101010d0e0001f40000"
#define MIXED_SCENE4_DATA_DEFAULT_RGBC       "00040000010203464602007803e803e8464602007803e8000a"
#define MIXED_SCENE5_DATA_DEFAULT_RGBC       "00050000010603464601000003e803e8464601007803e803e846460100f003e803e8464601003d03e803e846460100ae03e803e8464601011303e803e8"
#define MIXED_SCENE6_DATA_DEFAULT_RGBC       "00060000010303464601000003e803e8464601007803e803e846460100f003e803e8"
#define MIXED_SCENE7_DATA_DEFAULT_RGBC       "00070000010603464602000003e803e8464602007803e803e846460200f003e803e8464602003d03e803e846460200ae03e803e8464602011303e803e8"


#define MIXED_SCENE0_DATA_DEFAULT_RGBCW       "00000101020e0d0000c800000000"
#define MIXED_SCENE1_DATA_DEFAULT_RGBCW       "00010101020e0d0003e801f40000"
#define MIXED_SCENE2_DATA_DEFAULT_RGBCW       "00020101020e0d0003e803e80000"
#define MIXED_SCENE3_DATA_DEFAULT_RGBCW       "00030101020e0d0001f401f40000"
#define MIXED_SCENE4_DATA_DEFAULT_RGBCW       "00040000010203464602007803e803e8464602007803e8000a"
#define MIXED_SCENE5_DATA_DEFAULT_RGBCW       "00050000010603464601000003e803e8464601007803e803e846460100f003e803e8464601003d03e803e846460100ae03e803e8464601011303e803e8"
#define MIXED_SCENE6_DATA_DEFAULT_RGBCW       "00060000010303464601000003e803e8464601007803e803e846460100f003e803e8"
#define MIXED_SCENE7_DATA_DEFAULT_RGBCW       "00070000010603464602000003e803e8464602007803e803e846460200f003e803e8464602003d03e803e846460200ae03e803e8464602011303e803e8"
#endif


/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef struct{
    APP_DIMMER_SCENE_MODE_E mode_id;
    DIMMER_SCENE_MODE_FUNCTION mode_func;
}APP_DIMMER_SCENE_MODE_T;

typedef struct {
    BOOL_T   is_init;
    BOOL_T   is_running;
    UINT_T   local_scene_idx;
    BOOL_T   white_color_coexist;
    #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE) || \
        defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
    TBL_SCENE_HANDLE_T scene_handle;
    APP_DIMMER_SCENE_CFG_T scene;
    #endif
    #if defined(ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
    TBL_SCENE_HANDLE_T mixed_scene_handle[MIXED_SCENE_GROUP_MAX];
    APP_DIMMER_MIXED_SCENE_CFG_T mixed_scene;
    #endif
    #if defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
    APP_DIMMER_CANDLE_SCENE_CFG_T candle_scene;
    #endif
}APP_DIMMER_SCENE_INFO_T;

/***********************************************************
***********************variable define**********************
***********************************************************/
APP_DIMMER_SCENE_INFO_T sg_scene_info = {
    #if defined(ENABLE_LIGHT_WHITE_COLOR_COEXIST) && (ENABLE_LIGHT_WHITE_COLOR_COEXIST)
    .white_color_coexist = ENABLE_LIGHT_WHITE_COLOR_COEXIST,
    #else
    .white_color_coexist = FALSE,
    #endif
};
#if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
STATIC APP_DIMMER_SCENE_CFG_T app_local_scene[DIMMER_LOCAL_SCENE_MAX] = {0};
UCHAR_T app_local_scene_max = 0;
STATIC UCHAR_T app_dimmer_scene_change_index_reset_flag = 0;
#endif

#if defined(ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
STATIC APP_DIMMER_MIXED_SCENE_CFG_T app_local_mixed_scene[DIMMER_LOCAL_SCENE_MAX] = {0};
UCHAR_T app_local_mixed_scene_max = 0;
STATIC UCHAR_T app_dimmer_mixed_scene_change_index_reset_flag = 0;
#endif
/***********************************************************
***********************function define**********************
***********************************************************/
#if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE) || \
    defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
/**
 * @brief       设置场景单元
 *
 * @param[in]   p_scene 场景参数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET __app_dimmer_scene_cfg(IN APP_DIMMER_SCENE_CFG_T *p_scene)
{
    OPERATE_RET rt = OPRT_OK;

    if (NULL == p_scene) {
        return OPRT_INVALID_PARM;
    }

    if(SCENE_UNIT_MAX < p_scene->unit_num){
        TAL_PR_INFO("scene unit > %d", SCENE_UNIT_MAX);
        return OPRT_COM_ERROR;
    }

    if(DIMMER_SCENE_STATIC == p_scene->unit[0].mode_id){
        rt = tbl_dimmer_scene_cfg(sg_scene_info.scene_handle, p_scene->unit_num, p_scene->unit, STATIC_SCENE_ENTER_TIMES);
    }else{
        rt = tbl_dimmer_scene_cfg(sg_scene_info.scene_handle, p_scene->unit_num, p_scene->unit, p_scene->unit[0].speed_ms);
    }

    if(OPRT_OK == rt){
        memset(&sg_scene_info.scene, 0, SIZEOF(APP_DIMMER_SCENE_CFG_T));
        sg_scene_info.scene.id = p_scene->id;
        sg_scene_info.scene.unit_num = p_scene->unit_num;
        memcpy(sg_scene_info.scene.unit, p_scene->unit, p_scene->unit_num * SIZEOF(UNIT_MODE_CFG_T));
    }

    return rt;
}
#endif

#if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
/**
 * @brief   场景flash数据写入
 * 
 * @param[in]   p_key
 * @param[in]   args
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC VOID_T __app_dimmer_scene_save_cb(CHAR_T *p_key, VOID_T *args)
{
    OPERATE_RET rt = OPRT_OK;
    CHAR_T *p_str = NULL;
    USHORT_T str_len = 0;

    rt = app_dimmer_scene_dp_compose(&sg_scene_info.scene, &p_str, &str_len);
    if(OPRT_OK != rt || (SCENE_STR_MAX_LENGTH+1) < str_len){
        tal_free(p_str);
        p_str = NULL;
        TAL_PR_ERR("scene dp compose err %d!", rt);
        return;
    }

    TUYA_CALL_ERR_LOG(tbl_light_write_data(LIG_KEY_DIMMER_SCENE, (UCHAR_T *)p_str, str_len));

    tal_free(p_str);
    p_str = NULL;
}
#endif

/**
 * @brief       设置默认场景
 *
 * @param[in]   none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET __app_dimmer_scene_set_default_data(VOID)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_DEV_TP_E  dev_type;
    CHAR_T *p_str = NULL;

    rt = tbs_light_get_dev_tp(LIGHT_DEV_NAME, &dev_type);
    if(OPRT_OK != rt){
        return rt;
    }

    switch (dev_type){
        case LIGHT_DEV_TP_C:
        case LIGHT_DEV_TP_RGBC:
            p_str = SCENE_DATA_DEFAULT_C;
            break;
        case LIGHT_DEV_TP_CW:
        case LIGHT_DEV_TP_RGBCW:
            p_str = SCENE_DATA_DEFAULT_CW;
            break;
        case LIGHT_DEV_TP_RGB:
            p_str = SCENE_DATA_DEFAULT_RGB;
            break;
        break;
        default:
            p_str = SCENE_DATA_DEFAULT_C;
        break;
    }

    memset(&sg_scene_info.scene, 0, SIZEOF(APP_DIMMER_SCENE_CFG_T));
    rt = app_dimmer_scene_dp_anlysis(p_str, strlen(p_str), &sg_scene_info.scene);

    return rt;
}


/**
 * @brief       进入场景
 *
 * @param[in]   p_cfg      场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_scene(IN APP_DIMMER_SCENE_CFG_T *p_cfg)
{
    OPERATE_RET rt = OPRT_OK;

    if(NULL == p_cfg){
        return OPRT_INVALID_PARM;
    }

    // stop scene
    tbl_dimmer_scene_stop(sg_scene_info.scene_handle);

    //set scene cfg
    TUYA_CALL_ERR_RETURN(__app_dimmer_scene_cfg(p_cfg));

    //start scene
    TUYA_CALL_ERR_RETURN(tbl_dimmer_scene_start(sg_scene_info.scene_handle));
    sg_scene_info.is_running = TRUE;

    //scene dp upload
    TUYA_CALL_ERR_RETURN(app_dimmer_scene_syn());

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    tbl_light_start_write_timer(LIG_KEY_DIMMER_SCENE);
#endif

    return OPRT_OK;
}

/**
 * @brief       退出标准场景
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_standard_exit_scene(VOID)
{
    OPERATE_RET rt = OPRT_OK;

    if(FALSE == sg_scene_info.is_running){
        return OPRT_OK;
    }

    TUYA_CALL_ERR_RETURN(tbl_dimmer_scene_stop(sg_scene_info.scene_handle));
    sg_scene_info.is_running = FALSE;

    TAL_PR_DEBUG("exit standard scene");

    return rt;
}


/**
 * @brief       场景数据同步
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_scene_syn(VOID)
{
    OPERATE_RET rt = OPRT_COM_ERROR;
    CHAR_T *str_dp = NULL;
    TY_OBJ_DP_S dp_obj_data;
    USHORT_T str_len = 0;
    memset(&dp_obj_data, 0, SIZEOF(TY_OBJ_DP_S) * 1);

    rt = app_dimmer_scene_dp_compose(&sg_scene_info.scene, &str_dp, &str_len);
    if (OPRT_OK != rt || (SCENE_STR_MAX_LENGTH+1) < str_len) {
        TAL_PR_ERR("scene upload rt=%d,str_len=%d",rt,str_len);
        return rt;
    }

    dp_obj_data.dpid = DIMMER_SCENE_STANDARD_DP;
    dp_obj_data.type = PROP_STR;
    dp_obj_data.value.dp_str = str_dp;
    rt = dev_report_dp_json_async(get_gw_cntl()->gw_if.id, &dp_obj_data, 1);
    if (OPRT_OK != rt) {
        TAL_PR_ERR("scene report err");
        return rt;
    }

    tal_free(str_dp);
    str_dp = NULL;

    return OPRT_OK;
}

/**
 * @brief       设置场景数据 (不会启动场景)
 *
 * @param[in]   p_cfg      场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_cfg_scene_data(IN APP_DIMMER_SCENE_CFG_T *p_cfg)
{
    OPERATE_RET rt = OPRT_OK;

    if(NULL == p_cfg){
        return OPRT_INVALID_PARM;
    }

    //set scene cfg
    TUYA_CALL_ERR_RETURN(__app_dimmer_scene_cfg(p_cfg));

    //scene dp upload
    TUYA_CALL_ERR_RETURN(app_dimmer_scene_syn());

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)  
    tbl_light_start_write_timer(LIG_KEY_DIMMER_SCENE);
#endif

    return OPRT_OK;
}

/**
 * @brief       获取场景数据
 *
 * @param[in]   p_cfg      场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_get_scene_data(IN APP_DIMMER_SCENE_CFG_T *p_cfg)
{

    if(NULL == p_cfg){
        return OPRT_INVALID_PARM;
    }

    //get scene cfg
    memcpy(p_cfg, &sg_scene_info.scene, SIZEOF(APP_DIMMER_SCENE_CFG_T));

    return OPRT_OK;
}

/**
 * @brief          设置默认本地场景
 * 
 * @param[in] :    none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET __app_dimmer_local_scene_set_default_data(VOID)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_DEV_TP_E dev_type = LIGHT_DEV_TP_RGB;
    CHAR_T *temp_scene_str = NULL;

    TUYA_CALL_ERR_LOG(tbs_light_get_dev_tp(LIGHT_DEV_NAME, &dev_type));

    TAL_PR_DEBUG("dev_type %x", dev_type);

    //幻彩灯带如果使用假5路，使用全彩控制白光的方案，三路灯方案会有问题，导致dev_type=0走default
    #if !defined(ENABLE_DIMMING_PAINT_COLOR_CONTROL)
    dev_type &= ~LIGHT_DEV_TP_RGB;
    #endif

    temp_scene_str = (CHAR_T *)tal_malloc(SCENE_STR_MAX_LENGTH + 1);
    if(NULL == temp_scene_str) {
        return OPRT_MALLOC_FAILED;
    }
    memset(temp_scene_str, 0, SCENE_STR_MAX_LENGTH + 1);
    memset(app_local_scene, 0, SIZEOF(APP_DIMMER_SCENE_CFG_T) * DIMMER_LOCAL_SCENE_MAX);

    switch (dev_type){
        case LIGHT_DEV_TP_C:
            snprintf(temp_scene_str, strlen(SCENE0_DATA_DEFAULT_C_1) + 1, "%s", SCENE0_DATA_DEFAULT_C_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[0]);
            snprintf(temp_scene_str, strlen(SCENE1_DATA_DEFAULT_C_1) + 1, "%s", SCENE1_DATA_DEFAULT_C_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[1]);
            snprintf(temp_scene_str, strlen(SCENE2_DATA_DEFAULT_C_1) + 1, "%s", SCENE2_DATA_DEFAULT_C_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[2]);
            snprintf(temp_scene_str, strlen(SCENE3_DATA_DEFAULT_C_1) + 1, "%s", SCENE3_DATA_DEFAULT_C_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[3]);
            app_local_scene_max = 4;
            break;
        case LIGHT_DEV_TP_CW:
            snprintf(temp_scene_str, strlen(SCENE0_DATA_DEFAULT_CW_1) + 1, "%s", SCENE0_DATA_DEFAULT_CW_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[0]);
            snprintf(temp_scene_str, strlen(SCENE1_DATA_DEFAULT_CW_1) + 1, "%s", SCENE1_DATA_DEFAULT_CW_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[1]);
            snprintf(temp_scene_str, strlen(SCENE2_DATA_DEFAULT_CW_1) + 1, "%s", SCENE2_DATA_DEFAULT_CW_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[2]);
            snprintf(temp_scene_str, strlen(SCENE3_DATA_DEFAULT_CW_1) + 1, "%s", SCENE3_DATA_DEFAULT_CW_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[3]);
            app_local_scene_max = 4;
            break;
        case LIGHT_DEV_TP_RGB:
            snprintf(temp_scene_str, strlen(SCENE0_DATA_DEFAULT_RGB_1) + 1, "%s", SCENE0_DATA_DEFAULT_RGB_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[0]);
            snprintf(temp_scene_str, strlen(SCENE1_DATA_DEFAULT_RGB_1) + 1, "%s", SCENE1_DATA_DEFAULT_RGB_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[1]);
            snprintf(temp_scene_str, strlen(SCENE2_DATA_DEFAULT_RGB_1) + 1, "%s", SCENE2_DATA_DEFAULT_RGB_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[2]);
            snprintf(temp_scene_str, strlen(SCENE3_DATA_DEFAULT_RGB_1) + 1, "%s", SCENE3_DATA_DEFAULT_RGB_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[3]);
            snprintf(temp_scene_str, strlen(SCENE4_DATA_DEFAULT_RGB_1) + 1, "%s", SCENE4_DATA_DEFAULT_RGB_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[4]);
            snprintf(temp_scene_str, strlen(SCENE5_DATA_DEFAULT_RGB_1) + 1, "%s", SCENE5_DATA_DEFAULT_RGB_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[5]);
            snprintf(temp_scene_str, strlen(SCENE6_DATA_DEFAULT_RGB_1) + 1, "%s", SCENE6_DATA_DEFAULT_RGB_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[6]);
            snprintf(temp_scene_str, strlen(SCENE7_DATA_DEFAULT_RGB_1) + 1, "%s", SCENE7_DATA_DEFAULT_RGB_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[7]);
            snprintf(temp_scene_str, strlen(SCENE8_DATA_DEFAULT_RGB_1) + 1, "%s", SCENE8_DATA_DEFAULT_RGB_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[8]);
            snprintf(temp_scene_str, strlen(SCENE9_DATA_DEFAULT_RGB_1) + 1, "%s", SCENE9_DATA_DEFAULT_RGB_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[9]);
            snprintf(temp_scene_str, strlen(SCENE10_DATA_DEFAULT_RGB_1) + 1, "%s", SCENE10_DATA_DEFAULT_RGB_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[10]);
            snprintf(temp_scene_str, strlen(SCENE11_DATA_DEFAULT_RGB_1) + 1, "%s", SCENE11_DATA_DEFAULT_RGB_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[11]);
            app_local_scene_max = 12;
            
            break;

        case LIGHT_DEV_TP_RGBC:
            snprintf(temp_scene_str, strlen(SCENE0_DATA_DEFAULT_RGBC_1) + 1, "%s", SCENE0_DATA_DEFAULT_RGBC_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[0]);
            snprintf(temp_scene_str, strlen(SCENE1_DATA_DEFAULT_RGBC_1) + 1, "%s", SCENE1_DATA_DEFAULT_RGBC_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[1]);
            snprintf(temp_scene_str, strlen(SCENE2_DATA_DEFAULT_RGBC_1) + 1, "%s", SCENE2_DATA_DEFAULT_RGBC_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[2]);
            snprintf(temp_scene_str, strlen(SCENE3_DATA_DEFAULT_RGBC_1) + 1, "%s", SCENE3_DATA_DEFAULT_RGBC_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[3]);
            snprintf(temp_scene_str, strlen(SCENE4_DATA_DEFAULT_RGBC_1) + 1, "%s", SCENE4_DATA_DEFAULT_RGBC_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[4]);
            snprintf(temp_scene_str, strlen(SCENE5_DATA_DEFAULT_RGBC_1) + 1, "%s", SCENE5_DATA_DEFAULT_RGBC_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[5]);
            snprintf(temp_scene_str, strlen(SCENE6_DATA_DEFAULT_RGBC_1) + 1, "%s", SCENE6_DATA_DEFAULT_RGBC_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[6]);
            snprintf(temp_scene_str, strlen(SCENE7_DATA_DEFAULT_RGBC_1) + 1, "%s", SCENE7_DATA_DEFAULT_RGBC_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[7]);
            app_local_scene_max = 8;
            break;

        case LIGHT_DEV_TP_RGBCW:
            snprintf(temp_scene_str, strlen(SCENE0_DATA_DEFAULT_RGBCW_1) + 1, "%s", SCENE0_DATA_DEFAULT_RGBCW_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[0]);
            snprintf(temp_scene_str, strlen(SCENE1_DATA_DEFAULT_RGBCW_1) + 1, "%s", SCENE1_DATA_DEFAULT_RGBCW_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[1]);
            snprintf(temp_scene_str, strlen(SCENE2_DATA_DEFAULT_RGBCW_1) + 1, "%s", SCENE2_DATA_DEFAULT_RGBCW_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[2]);
            snprintf(temp_scene_str, strlen(SCENE3_DATA_DEFAULT_RGBCW_1) + 1, "%s", SCENE3_DATA_DEFAULT_RGBCW_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[3]);
            snprintf(temp_scene_str, strlen(SCENE4_DATA_DEFAULT_RGBCW_1) + 1, "%s", SCENE4_DATA_DEFAULT_RGBCW_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[4]);
            snprintf(temp_scene_str, strlen(SCENE5_DATA_DEFAULT_RGBCW_1) + 1, "%s", SCENE5_DATA_DEFAULT_RGBCW_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[5]);
            snprintf(temp_scene_str, strlen(SCENE6_DATA_DEFAULT_RGBCW_1) + 1, "%s", SCENE6_DATA_DEFAULT_RGBCW_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[6]);
            snprintf(temp_scene_str, strlen(SCENE7_DATA_DEFAULT_RGBCW_1) + 1, "%s", SCENE7_DATA_DEFAULT_RGBCW_1);
            app_dimmer_scene_dp_anlysis(temp_scene_str, strlen(temp_scene_str), &app_local_scene[7]);
            app_local_scene_max = 8;
            break;
        default:
            break;
    }

    if(NULL != temp_scene_str) {
        tal_free(temp_scene_str);
        temp_scene_str = NULL;
    }

    return OPRT_OK;
}


/**
 * @brief          获取默认本地场景
 * 
 * @param[in] :    idx          场景id(0 ~ max-1)
 * @param[in] :    p_data       场景数据指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_get_local_scene_default(UCHAR_T idx, APP_DIMMER_SCENE_CFG_T *p_data)
{
    if(idx >= app_local_scene_max || NULL == p_data) {
        return OPRT_INVALID_PARM;
    }

    memcpy(p_data, &app_local_scene[idx], SIZEOF(APP_DIMMER_SCENE_CFG_T));

    return OPRT_OK;
}


/**
 * @brief          进入本地预设场景
 *
 * @param[in] :    scene_idx      场景id
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_def_local_scene(TY_DIMMER_LOCAL_SCENE_CTRL_T *p_ctrl)
{
    if(NULL == p_ctrl) {
        return OPRT_INVALID_PARM;
    }

    TY_APP_PARAM_CHECK(p_ctrl->scene_idx < app_local_scene_max);

    TAL_PR_NOTICE("enter local scene %d, max:%d", p_ctrl->scene_idx, app_local_scene_max);

    sg_scene_info.local_scene_idx = p_ctrl->scene_idx;
    app_dimmer_scene_change_index_reset_flag = FALSE;

    return app_dimmer_enter_scene(&app_local_scene[p_ctrl->scene_idx]);
}

/**
 * @brief          获取本地预设场景是否循环结束
 * 
 * @param[in] :    none
 * 
 * @return TRUE: 循环结束   FALSE: 未结束
 */
BOOL_T app_dimmer_scene_check_cycle_finished(VOID)
{
    return (sg_scene_info.local_scene_idx == app_local_scene_max - 1) ? TRUE : FALSE;
}

/**
 * @brief          重置本地预设场景切换序列
 * 
 * @param[in] :    none
 * 
 * @return none
 */
VOID app_dimmer_set_scene_index_cnt_reset(VOID)
{
    app_dimmer_scene_change_index_reset_flag = TRUE;
}

/**
 * @brief          切换本地预设场景
 *
 * @param[in] :    is_add     TRUE:  每切换一次，场景序列递增 
 *                            FALSE: 每切换一次，场景序列递减 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
/**
 * @brief          切换本地预设场景
 *
 * @param[in] :    is_add     TRUE:  每切换一次，场景序列递增 
 * FALSE: 每切换一次，场景序列递减 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_change_default_scene(BOOL_T is_add)
{
    UINT_T scene_idx = sg_scene_info.local_scene_idx;

    // ---------------------------------------------------------
    // 核心修改：通过判断场景是否正在运行来决定是否执行重置
    // ---------------------------------------------------------

    // 情况1：场景正在运行 (sg_scene_info.is_running == TRUE)
    // 说明这是【连续按键】，此时不管外部有没有设置重置标志，都应该忽略它，直接进行 +1
    if (TRUE == sg_scene_info.is_running) {
        // 清除标志位，防止干扰
        app_dimmer_scene_change_index_reset_flag = FALSE;

        // 执行递增/递减逻辑
        if(is_add) {
            scene_idx++;
            scene_idx = scene_idx % app_local_scene_max;
        } else {
            scene_idx = (0 == scene_idx) ? (app_local_scene_max-1) : (scene_idx-1);
        }
    }
    // 情况2：场景未运行 (sg_scene_info.is_running == FALSE)
    // 说明这是【模式切换】(例如从白光切到情景)，此时必须响应重置标志，从头开始
    else {
        if(TRUE == app_dimmer_scene_change_index_reset_flag) {
            scene_idx = 0; // 强制设为第1个场景
            app_dimmer_scene_change_index_reset_flag = FALSE;
        } else {
            // 极少见情况：没运行且没标志，按原逻辑处理
            if(is_add) {
                scene_idx++;
                scene_idx = scene_idx % app_local_scene_max;
            } else {
                scene_idx = (0 == scene_idx) ? (app_local_scene_max-1) : (scene_idx-1);
            }
        }
    }

    TY_DIMMER_LOCAL_SCENE_CTRL_T ctrl = {0};
    ctrl.scene_idx = scene_idx;
    ctrl.cmd = DIMMER_LOCAL_SCENE_DIR_DEF;
    return app_dimmer_enter_def_local_scene(&ctrl);
}

/**
 * @brief          切换本地预设场景
 *
 * @param[in] :    id:  场景id(0 ~ max-1)
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_change_default_scene_id(UCHAR_T id)
{
    OPERATE_RET rt = OPRT_OK;
    UINT_T scene_idx = 0;
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;

    TUYA_CALL_ERR_LOG(tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp));

    scene_idx = id % app_local_scene_max;

    TY_DIMMER_LOCAL_SCENE_CTRL_T ctrl = {0};
    ctrl.scene_idx = scene_idx;
    ctrl.cmd = DIMMER_LOCAL_SCENE_DIR_DEF;
    return app_dimmer_enter_def_local_scene(&ctrl);
}

#endif


#if defined(ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
/**
 * @brief   混光场景flash数据写入
 * 
 * @param[in]   p_key
 * @param[in]   args
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC VOID_T __app_dimmer_mixed_scene_save_cb(CHAR_T *p_key, VOID_T *args)
{
    OPERATE_RET rt = OPRT_OK;
    UCHAR_T *p_dp_data = NULL;
    USHORT_T dp_len = 0;

    rt = app_dimmer_mixed_scene_dp_compose(&sg_scene_info.mixed_scene, &p_dp_data, &dp_len);
    if(OPRT_OK != rt || (dp_len > MIXED_SCENE_MAX_LENGTH) || (dp_len < MIXED_SCENE_MIN_LENGTH)){
        tal_free(p_dp_data);
        p_dp_data = NULL;
        TAL_PR_ERR("scene dp compose err %d!", rt);
        return;
    }
    TAL_PR_NOTICE("scene len=%d", dp_len);
    TAL_PR_NOTICE("sizeof(cfg)=%d", SIZEOF(APP_DIMMER_MIXED_SCENE_CFG_T));
    TUYA_CALL_ERR_LOG(tbl_light_write_data(LIG_KEY_DIMMER_MIXED_SCENE, (UCHAR_T *)p_dp_data, dp_len));

    tal_free(p_dp_data);
    p_dp_data = NULL;
}
#endif  // ENABLE_LIGHT_POWER_OFF_MEMORY


/**
 * @brief       设置默认混光场景
 *
 * @param[in]   none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET __app_dimmer_mixed_scene_set_default_data(VOID)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_DEV_TP_E  dev_type;
    UCHAR_T *p_scene = NULL;
    USHORT_T scene_len = 0;

    rt = tbs_light_get_dev_tp(LIGHT_DEV_NAME, &dev_type);
    if(OPRT_OK != rt){
        return rt;
    }

    switch (dev_type){
        case LIGHT_DEV_TP_C:
        case LIGHT_DEV_TP_RGBC:
            p_scene = (UCHAR_T *)MIXED_SCENE_DATA_DEFAULT_C;
            scene_len = SIZEOF(MIXED_SCENE_DATA_DEFAULT_C);
            break;
        case LIGHT_DEV_TP_CW:
        case LIGHT_DEV_TP_RGBCW:
            p_scene = (UCHAR_T *)MIXED_SCENE_DATA_DEFAULT_CW;
            scene_len = SIZEOF(MIXED_SCENE_DATA_DEFAULT_CW);
            break;
        case LIGHT_DEV_TP_RGB:
            p_scene = (UCHAR_T *)MIXED_SCENE_DATA_DEFAULT_RGB;
            scene_len = SIZEOF(MIXED_SCENE_DATA_DEFAULT_RGB);
            break;
        break;
        default:
            p_scene = (UCHAR_T *)MIXED_SCENE_DATA_DEFAULT_C;
            scene_len = SIZEOF(MIXED_SCENE_DATA_DEFAULT_C);
        break;
    }

    memset(&sg_scene_info.mixed_scene, 0, SIZEOF(APP_DIMMER_MIXED_SCENE_CFG_T));
    rt = app_dimmer_mixed_scene_dp_anlysis(p_scene, scene_len, &sg_scene_info.mixed_scene);

    return rt;
}


/**
 * @brief       设置混光场景单元
 *
 * @param[in]   p_mixed_scene 场景参数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET __app_dimmer_mixed_scene_cfg(IN APP_DIMMER_MIXED_SCENE_CFG_T *p_mixed_scene)
{
    OPERATE_RET rt = OPRT_OK;

    if (NULL == p_mixed_scene) {
        return OPRT_INVALID_PARM;
    }

    if(SCENE_UNIT_MAX < p_mixed_scene->group[0].unit_num || SCENE_UNIT_MAX < p_mixed_scene->group[1].unit_num){
        TAL_PR_INFO("scene unit > %d", SCENE_UNIT_MAX);
        return OPRT_COM_ERROR;
    }

    if(DIMMER_SCENE_STATIC == p_mixed_scene->group[0].unit[0].mode_id){
        rt = tbl_dimmer_scene_cfg(sg_scene_info.mixed_scene_handle[0], p_mixed_scene->group[0].unit_num, p_mixed_scene->group[0].unit, STATIC_SCENE_ENTER_TIMES);
    }else{
        rt = tbl_dimmer_scene_cfg(sg_scene_info.mixed_scene_handle[0], p_mixed_scene->group[0].unit_num, p_mixed_scene->group[0].unit, p_mixed_scene->group[0].unit[0].speed_ms);
    }

    if(DIMMER_SCENE_STATIC == p_mixed_scene->group[1].unit[0].mode_id){
        rt = tbl_dimmer_scene_cfg(sg_scene_info.mixed_scene_handle[1], p_mixed_scene->group[1].unit_num, p_mixed_scene->group[1].unit, STATIC_SCENE_ENTER_TIMES);
    }else{
        rt = tbl_dimmer_scene_cfg(sg_scene_info.mixed_scene_handle[1], p_mixed_scene->group[1].unit_num, p_mixed_scene->group[1].unit, p_mixed_scene->group[1].unit[0].speed_ms);
    }
    
    if(OPRT_OK == rt){
        memset(&sg_scene_info.mixed_scene, 0, SIZEOF(APP_DIMMER_MIXED_SCENE_CFG_T));
        memcpy(&sg_scene_info.mixed_scene, p_mixed_scene, SIZEOF(APP_DIMMER_MIXED_SCENE_CFG_T));
    }

    return rt;
}

/**
 * @brief       混光场景数据同步
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_mixed_scene_syn(VOID)
{
    OPERATE_RET rt = OPRT_COM_ERROR;
    UCHAR_T *p_dp_data = NULL;
    USHORT_T dp_len = 0;

    rt = app_dimmer_mixed_scene_dp_compose(&sg_scene_info.mixed_scene, &p_dp_data, &dp_len);
    if (OPRT_OK != rt || (dp_len > MIXED_SCENE_MAX_LENGTH) || (dp_len < MIXED_SCENE_MIN_LENGTH)) {
        TAL_PR_ERR("mixed scene rt=%d,dp_len=%d", rt, dp_len);
        return rt;
    }

    rt = dev_report_dp_raw_async(NULL, DIMMER_MIXED_SCENE_DP, p_dp_data, dp_len, 5);
    if (OPRT_OK != rt) {
        TAL_PR_ERR("mixed scene report err");
    }

    tal_free(p_dp_data);
    p_dp_data = NULL;

    return OPRT_OK;
}


/**
 * @brief       进入混光场景
 *
 * @param[in]   p_cfg      场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_mixed_scene(IN APP_DIMMER_MIXED_SCENE_CFG_T *p_cfg)
{
    OPERATE_RET rt = OPRT_OK;

    if(NULL == p_cfg){
        return OPRT_INVALID_PARM;
    }

    // stop all scene
    tbl_dimmer_scene_stop_all();

    //set scene cfg
    TUYA_CALL_ERR_RETURN(__app_dimmer_mixed_scene_cfg(p_cfg));

    // //start scene
    TAL_PR_NOTICE("start group 0");
    TUYA_CALL_ERR_RETURN(tbl_dimmer_scene_start(sg_scene_info.mixed_scene_handle[0]));

    TAL_PR_NOTICE("start group 1");
    TUYA_CALL_ERR_RETURN(tbl_dimmer_scene_start(sg_scene_info.mixed_scene_handle[1]));

    sg_scene_info.is_running = TRUE;

    //scene dp upload
    TUYA_CALL_ERR_RETURN(app_dimmer_mixed_scene_syn());

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)  
    tbl_light_start_write_timer(LIG_KEY_DIMMER_MIXED_SCENE);
#endif

    return OPRT_OK;
}


/**
 * @brief       退出混光场景
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_exit_mixed_scene(VOID)
{
    OPERATE_RET rt = OPRT_OK;

    if(FALSE == sg_scene_info.is_running){
        return OPRT_OK;
    }

    TUYA_CALL_ERR_RETURN(tbl_dimmer_scene_stop(sg_scene_info.mixed_scene_handle[0]));
    TUYA_CALL_ERR_RETURN(tbl_dimmer_scene_stop(sg_scene_info.mixed_scene_handle[1]));
    sg_scene_info.is_running = FALSE;

    TAL_PR_NOTICE("exit mixed scene");

    return rt;
}

/**
 * @brief       设置混光场景数据 (不会启动场景)
 *
 * @param[in]   p_cfg      混光场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_cfg_mixed_scene_data(IN APP_DIMMER_MIXED_SCENE_CFG_T *p_cfg)
{
    OPERATE_RET rt = OPRT_OK;

    if(NULL == p_cfg){
        return OPRT_INVALID_PARM;
    }

    //set scene cfg
    TUYA_CALL_ERR_RETURN(__app_dimmer_mixed_scene_cfg(p_cfg));

    //scene dp upload
    TUYA_CALL_ERR_RETURN(app_dimmer_mixed_scene_syn());

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)  
    tbl_light_start_write_timer(LIG_KEY_DIMMER_MIXED_SCENE);
#endif

    return OPRT_OK;
}


/**
 * @brief       获取混光场景数据
 *
 * @param[in]   p_cfg      混光场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_get_mixed_scene_data(IN APP_DIMMER_MIXED_SCENE_CFG_T *p_cfg)
{

    if(NULL == p_cfg){
        return OPRT_INVALID_PARM;
    }

    //get scene cfg
    memcpy(p_cfg, &sg_scene_info.mixed_scene, SIZEOF(APP_DIMMER_MIXED_SCENE_CFG_T));

    return OPRT_OK;
}

/**
 * @brief       获取混光场景运行单元号
 * out 
 * @return idx
 */
UCHAR_T app_dimmer_get_scene_runing_idx(VOID_T)
{
    return tbl_dimmer_scene_get_running_idx();
}

/**
 * @brief          设置默认本地混光场景
 * 
 * @param[in] :    none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_set_local_mixed_scene_default(VOID)
{
    OPERATE_RET rt = OPRT_OK;
    LIGHT_DEV_TP_E dev_type = LIGHT_DEV_TP_RGB;
    UCHAR_T *p_scene_data = NULL;
    UCHAR_T scene_len = 0;

    TUYA_CALL_ERR_LOG(tbs_light_get_dev_tp(LIGHT_DEV_NAME, &dev_type));

    TAL_PR_DEBUG("dev_type %x", dev_type);

    p_scene_data = (UCHAR_T *)tal_malloc(MIXED_SCENE_MAX_LENGTH);
    if(NULL == p_scene_data) {
        return OPRT_MALLOC_FAILED;
    }
    memset(p_scene_data, 0, MIXED_SCENE_MAX_LENGTH);
    memset(app_local_mixed_scene, 0, SIZEOF(APP_DIMMER_MIXED_SCENE_CFG_T) * DIMMER_LOCAL_SCENE_MAX);

    switch (dev_type){
        case LIGHT_DEV_TP_RGBC:
            scene_len = tbs_math_str_to_hex_buf(MIXED_SCENE0_DATA_DEFAULT_RGBC, p_scene_data);
            app_dimmer_mixed_scene_dp_anlysis(p_scene_data, scene_len, &app_local_mixed_scene[0]);

            memset(p_scene_data, 0, MIXED_SCENE_MAX_LENGTH);
            scene_len = tbs_math_str_to_hex_buf(MIXED_SCENE1_DATA_DEFAULT_RGBC, p_scene_data);
            app_dimmer_mixed_scene_dp_anlysis(p_scene_data, scene_len, &app_local_mixed_scene[1]);

            memset(p_scene_data, 0, MIXED_SCENE_MAX_LENGTH);
            scene_len = tbs_math_str_to_hex_buf(MIXED_SCENE2_DATA_DEFAULT_RGBC, p_scene_data);
            app_dimmer_mixed_scene_dp_anlysis(p_scene_data, scene_len, &app_local_mixed_scene[2]);

            memset(p_scene_data, 0, MIXED_SCENE_MAX_LENGTH);
            scene_len = tbs_math_str_to_hex_buf(MIXED_SCENE3_DATA_DEFAULT_RGBC, p_scene_data);
            app_dimmer_mixed_scene_dp_anlysis(p_scene_data, scene_len, &app_local_mixed_scene[3]);

            memset(p_scene_data, 0, MIXED_SCENE_MAX_LENGTH);
            scene_len = tbs_math_str_to_hex_buf(MIXED_SCENE4_DATA_DEFAULT_RGBC, p_scene_data);
            app_dimmer_mixed_scene_dp_anlysis(p_scene_data, scene_len, &app_local_mixed_scene[4]);

            memset(p_scene_data, 0, MIXED_SCENE_MAX_LENGTH);
            scene_len = tbs_math_str_to_hex_buf(MIXED_SCENE5_DATA_DEFAULT_RGBC, p_scene_data);
            app_dimmer_mixed_scene_dp_anlysis(p_scene_data, scene_len, &app_local_mixed_scene[5]);

            memset(p_scene_data, 0, MIXED_SCENE_MAX_LENGTH);
            scene_len = tbs_math_str_to_hex_buf(MIXED_SCENE6_DATA_DEFAULT_RGBC, p_scene_data);
            app_dimmer_mixed_scene_dp_anlysis(p_scene_data, scene_len, &app_local_mixed_scene[6]);

            memset(p_scene_data, 0, MIXED_SCENE_MAX_LENGTH);
            scene_len = tbs_math_str_to_hex_buf(MIXED_SCENE7_DATA_DEFAULT_RGBC, p_scene_data);
            app_dimmer_mixed_scene_dp_anlysis(p_scene_data, scene_len, &app_local_mixed_scene[7]);
            app_local_mixed_scene_max = 8;
            break;

        case LIGHT_DEV_TP_RGBCW:
            scene_len = tbs_math_str_to_hex_buf(MIXED_SCENE0_DATA_DEFAULT_RGBCW, p_scene_data);
            rt = app_dimmer_mixed_scene_dp_anlysis(p_scene_data, scene_len, &app_local_mixed_scene[0]);

            memset(p_scene_data, 0, MIXED_SCENE_MAX_LENGTH);
            scene_len = tbs_math_str_to_hex_buf(MIXED_SCENE1_DATA_DEFAULT_RGBCW, p_scene_data);
            app_dimmer_mixed_scene_dp_anlysis(p_scene_data, scene_len, &app_local_mixed_scene[1]);

            memset(p_scene_data, 0, MIXED_SCENE_MAX_LENGTH);
            scene_len = tbs_math_str_to_hex_buf(MIXED_SCENE2_DATA_DEFAULT_RGBCW, p_scene_data);
            app_dimmer_mixed_scene_dp_anlysis(p_scene_data, scene_len, &app_local_mixed_scene[2]);

            memset(p_scene_data, 0, MIXED_SCENE_MAX_LENGTH);
            scene_len = tbs_math_str_to_hex_buf(MIXED_SCENE3_DATA_DEFAULT_RGBCW, p_scene_data);
            app_dimmer_mixed_scene_dp_anlysis(p_scene_data, scene_len, &app_local_mixed_scene[3]);

            memset(p_scene_data, 0, MIXED_SCENE_MAX_LENGTH);
            scene_len = tbs_math_str_to_hex_buf(MIXED_SCENE4_DATA_DEFAULT_RGBCW, p_scene_data);
            app_dimmer_mixed_scene_dp_anlysis(p_scene_data, scene_len, &app_local_mixed_scene[4]);

            memset(p_scene_data, 0, MIXED_SCENE_MAX_LENGTH);
            scene_len = tbs_math_str_to_hex_buf(MIXED_SCENE5_DATA_DEFAULT_RGBCW, p_scene_data);
            app_dimmer_mixed_scene_dp_anlysis(p_scene_data, scene_len, &app_local_mixed_scene[5]);

            memset(p_scene_data, 0, MIXED_SCENE_MAX_LENGTH);
            scene_len = tbs_math_str_to_hex_buf(MIXED_SCENE6_DATA_DEFAULT_RGBCW, p_scene_data);
            app_dimmer_mixed_scene_dp_anlysis(p_scene_data, scene_len, &app_local_mixed_scene[6]);

            memset(p_scene_data, 0, MIXED_SCENE_MAX_LENGTH);
            scene_len = tbs_math_str_to_hex_buf(MIXED_SCENE7_DATA_DEFAULT_RGBCW, p_scene_data);
            app_dimmer_mixed_scene_dp_anlysis(p_scene_data, scene_len, &app_local_mixed_scene[7]);

            app_local_mixed_scene_max = 8;
            break;
        default:
            break;
    }

    if(NULL != p_scene_data) {
        tal_free(p_scene_data);
        p_scene_data = NULL;
    }

    return OPRT_OK;
}


/**
 * @brief          获取默认本地混光场景
 * 
 * @param[in] :    idx          场景id(0 ~ max-1)
 * @param[in] :    p_data       场景数据指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_get_local_mixed_scene_default(UCHAR_T idx, APP_DIMMER_MIXED_SCENE_CFG_T *p_data)
{
    if(idx >= app_local_mixed_scene_max || NULL == p_data) {
        return OPRT_INVALID_PARM;
    }

    memcpy(p_data, &app_local_mixed_scene[idx], SIZEOF(APP_DIMMER_MIXED_SCENE_CFG_T));

    return OPRT_OK;
}


/**
 * @brief          进入本地预设混光场景
 *
 * @param[in] :    p_ctrl      
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_def_local_mixed_scene(TY_DIMMER_LOCAL_SCENE_CTRL_T *p_ctrl)
{
    if(NULL == p_ctrl) {
        return OPRT_INVALID_PARM;
    }

    TAL_PR_NOTICE("enter local scene %d, max:%d", p_ctrl->scene_idx, app_local_mixed_scene_max);
    TY_APP_PARAM_CHECK(p_ctrl->scene_idx < app_local_mixed_scene_max);

    sg_scene_info.local_scene_idx = p_ctrl->scene_idx;
    app_dimmer_mixed_scene_change_index_reset_flag = FALSE;

    return app_dimmer_enter_mixed_scene(&app_local_mixed_scene[p_ctrl->scene_idx]);
}


/**
 * @brief          切换本地预设混光场景
 *
 * @param[in] :    is_add     TRUE:  每切换一次，场景序列递增 
 *                            FALSE: 每切换一次，场景序列递减 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_change_default_mixed_scene(BOOL_T is_add)
{
    UINT_T scene_idx = sg_scene_info.local_scene_idx;

    if(is_add) {
        scene_idx++;
        scene_idx = scene_idx % app_local_mixed_scene_max;
    } else {
        scene_idx = (0 == scene_idx) ? (app_local_mixed_scene_max-1) : (scene_idx-1);
    }

    if(TRUE == app_dimmer_mixed_scene_change_index_reset_flag) {
        scene_idx = 0;
        app_dimmer_mixed_scene_change_index_reset_flag = FALSE;
    }

    TY_DIMMER_LOCAL_SCENE_CTRL_T ctrl = {0};
    ctrl.scene_idx = scene_idx;
    ctrl.cmd = DIMMER_LOCAL_SCENE_DIR_DEF;
    return app_dimmer_enter_def_local_mixed_scene(&ctrl);
}


/**
 * @brief          切换本地预设混光场景
 *
 * @param[in] :    id:  场景id(0 ~ max-1)
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_change_default_mixed_scene_id(UCHAR_T id)
{
    OPERATE_RET rt = OPRT_OK;
    UINT_T scene_idx = 0;
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;

    TUYA_CALL_ERR_LOG(tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp));
    TAL_PR_NOTICE("id=%d", id);
    scene_idx = id % app_local_mixed_scene_max;

    TY_DIMMER_LOCAL_SCENE_CTRL_T ctrl = {0};
    ctrl.scene_idx = scene_idx;
    ctrl.cmd = DIMMER_LOCAL_SCENE_DIR_DEF;
    return app_dimmer_enter_def_local_mixed_scene(&ctrl);
}

#endif  //ENABLE_DIMMER_MIXED_SCENE


#if defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
/**
 * @brief       设置默认烛光场景
 *
 * @param[in]   none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET __app_dimmer_candle_scene_set_default_data(VOID)
{
    TAL_PR_NOTICE("candle use default");

    sg_scene_info.candle_scene.mode = 0;
    sg_scene_info.candle_scene.max_bright = 100;
    sg_scene_info.candle_scene.min_bright = 50;
    sg_scene_info.candle_scene.speed = 50;
    sg_scene_info.candle_scene.random_h = 20;
    sg_scene_info.candle_scene.random_st = 50;

    return OPRT_OK;
}

/**
 * @brief       设置烛光场景单元
 *
 * @param[in]   p_candle_scene 烛光场景参数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET __app_dimmer_candle_scene_cfg(IN APP_DIMMER_CANDLE_SCENE_CFG_T *p_candle_scene)
{
    OPERATE_RET rt = OPRT_OK;

    if (NULL == p_candle_scene) {
        return OPRT_INVALID_PARM;
    }

    memcpy(&sg_scene_info.candle_scene, p_candle_scene, SIZEOF(APP_DIMMER_CANDLE_SCENE_CFG_T));

    rt = tbl_dimmer_candle_scene_cfg(sg_scene_info.scene_handle, (CANDLE_SCENE_CFG_T *)p_candle_scene);

    return rt;
}

/**
 * @brief       进入烛光场景
 *
 * @param[in]   p_cfg      烛光场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_enter_candle_scene(IN APP_DIMMER_CANDLE_SCENE_CTRL_T *p_cfg)
{
    OPERATE_RET rt = OPRT_OK;

    if(NULL == p_cfg){
        return OPRT_INVALID_PARM;
    }

    // stop scene
    tbl_dimmer_scene_stop(sg_scene_info.scene_handle);

    //set scene cfg
    TUYA_CALL_ERR_RETURN(__app_dimmer_scene_cfg(&p_cfg->scene_cfg));

    //set candle scene cfg
    TUYA_CALL_ERR_RETURN(__app_dimmer_candle_scene_cfg(&p_cfg->candle_cfg));

    //start scene
    TUYA_CALL_ERR_RETURN(tbl_dimmer_scene_start(sg_scene_info.scene_handle));
    sg_scene_info.is_running = TRUE;

    //scene dp upload
    TUYA_CALL_ERR_RETURN(app_dimmer_candle_scene_syn());

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    tbl_light_start_write_timer(LIG_KEY_DIMMER_CANDLE_SCENE);
#endif

return OPRT_OK;
}


/**
 * @brief       烛光场景数据同步
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_candle_scene_syn(VOID)
{
    OPERATE_RET rt = OPRT_COM_ERROR;

    #if 0
    TAL_PR_DEBUG_RAW("upload candle data len: %d\r\n", sg_scene_info.candle_scene.src_data_len);
    for(UINT_T i = 0; i < sg_scene_info.candle_scene.src_data_len; i++) {
        TAL_PR_DEBUG_RAW("%02X ", sg_scene_info.candle_scene.src_data[i]);
    }
    TAL_PR_DEBUG_RAW("\r\n");
    #endif

    if(0 == sg_scene_info.candle_scene.src_data_len) {
        TAL_PR_ERR("candle scene data len is 0");
        return OPRT_COM_ERROR;
    }

    rt = dev_report_dp_raw_async(NULL, DIMMER_CANDLE_SCENE_DP, sg_scene_info.candle_scene.src_data, \
                                                                sg_scene_info.candle_scene.src_data_len, 5);
    if (OPRT_OK != rt) {
        TAL_PR_ERR("candle scene report err");
    }

    return OPRT_OK;
}

/**
 * @brief       设置烛光场景数据 (不会启动场景)
 *
 * @param[in]   p_cfg      场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_cfg_candle_scene_data(IN APP_DIMMER_CANDLE_SCENE_CTRL_T *p_cfg)
{
    OPERATE_RET rt = OPRT_OK;

    if(NULL == p_cfg){
        return OPRT_INVALID_PARM;
    }

    //set scene cfg
    TUYA_CALL_ERR_RETURN(__app_dimmer_scene_cfg(&p_cfg->scene_cfg));

    //set scene cfg
    TUYA_CALL_ERR_RETURN(__app_dimmer_candle_scene_cfg(&p_cfg->candle_cfg));

    //scene dp upload
    TUYA_CALL_ERR_RETURN(app_dimmer_candle_scene_syn());

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
    tbl_light_start_write_timer(LIG_KEY_DIMMER_CANDLE_SCENE);
#endif

    return OPRT_OK;
}

/**
 * @brief       获取烛光场景数据
 *
 * @param[in]   p_candle_data      场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_get_candle_scene_data(IN APP_DIMMER_CANDLE_SCENE_CFG_T *p_candle_data)
{

    if(NULL == p_candle_data){
        return OPRT_INVALID_PARM;
    }

    //get scene cfg
    memcpy(p_candle_data, &sg_scene_info.candle_scene, SIZEOF(APP_DIMMER_CANDLE_SCENE_CFG_T));

    return OPRT_OK;
}

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
/**
 * @brief   烛光场景flash数据写入
 * 
 * @param[in]   p_key
 * @param[in]   args
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC VOID_T __app_dimmer_candle_scene_save_cb(CHAR_T *p_key, VOID_T *args)
{
    OPERATE_RET rt = OPRT_OK;

    TAL_PR_DEBUG("sizeof(cfg) len=%d", SIZEOF(APP_DIMMER_CANDLE_SCENE_CFG_T));
    TUYA_CALL_ERR_LOG(tbl_light_write_data(LIG_KEY_DIMMER_CANDLE_SCENE, (UCHAR_T *)&sg_scene_info.candle_scene, SIZEOF(APP_DIMMER_CANDLE_SCENE_CFG_T)));

}
#endif  //ENABLE_LIGHT_POWER_OFF_MEMORY
#endif  //ENABLE_DIMMER_CANDLE_SCENE

/**
 * @berief: 场景白光彩光互斥参数设置
 * 
 * @param is_coexist   是否共存
 * 
 * @retval: none
 */
VOID_T app_dimmer_scene_set_white_color_coexist_param(BOOL_T is_coexist)
{
    sg_scene_info.white_color_coexist = is_coexist;
    return;
}

 /**
 * @berief: 获取场景白光彩光是否共存
 * 
 * @param none   
 * 
 * @retval: TRUE: 共存   FALSE: 不共存
 */
BOOL_T app_dimmer_scene_get_white_color_coexist(VOID_T)
{
    return sg_scene_info.white_color_coexist;
}

/**
 * @brief       场景初始化
 *
 * @param[in]   VOID
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_scene_init(VOID)
{
    OPERATE_RET rt = OPRT_OK;
    APP_DIMMER_SCENE_MODE_T scene_mode[] = {
        {DIMMER_SCENE_STATIC, tbl_dimmer_scene_static},
        {DIMMER_SCENE_JUMP,   tbl_dimmer_scene_jump},
        {DIMMER_SCENE_SHADE,  tbl_dimmer_scene_shade},
#if defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
        {DIMMER_SCENE_CANDLE, tbl_dimmer_scene_candle}
#elif defined(ENABLE_DIMMER_FIRE_SCENE) && (ENABLE_DIMMER_FIRE_SCENE)
        {DIMMER_SCENE_FIRE, tbl_dimmer_scene_fire}
#endif
    };

    TUYA_CALL_ERR_RETURN(tbl_dimmer_scene_init(LIGHT_DEV_NAME, LIGHT_DEV_NAME));

    for (UCHAR_T i = 0; i < SIZEOF(scene_mode) / SIZEOF(scene_mode[0]); i++) {
        TUYA_CALL_ERR_RETURN(tbl_dimmer_scene_add_mode(scene_mode[i].mode_id, scene_mode[i].mode_func));
    }

#if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE) || \
    defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
    TUYA_CALL_ERR_RETURN(tbl_dimmer_scene_create(SCENE_UNIT_MAX, LIGHT_CTRL_TYPE_RGBCW, &sg_scene_info.scene_handle));
#endif

#if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
    TUYA_CALL_ERR_RETURN(__app_dimmer_scene_set_default_data());
    TUYA_CALL_ERR_RETURN(__app_dimmer_local_scene_set_default_data());
#endif

#if defined(ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
    TUYA_CALL_ERR_RETURN(tbl_dimmer_scene_create(SCENE_UNIT_MAX, LIGHT_CTRL_TYPE_CW, &sg_scene_info.mixed_scene_handle[0]));
    TUYA_CALL_ERR_RETURN(tbl_dimmer_scene_create(SCENE_UNIT_MAX, LIGHT_CTRL_TYPE_RGB, &sg_scene_info.mixed_scene_handle[1]));
    TUYA_CALL_ERR_RETURN(__app_dimmer_mixed_scene_set_default_data());
    app_dimmer_set_local_mixed_scene_default();
#endif

#if defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
    TUYA_CALL_ERR_RETURN(__app_dimmer_candle_scene_set_default_data());
#endif

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
#if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
    TUYA_CALL_ERR_RETURN(tbl_light_create_write_timer(LIG_KEY_DIMMER_SCENE, __app_dimmer_scene_save_cb, NULL));
#endif  //ENABLE_DIMMER_STANDARD_SCENE
#if defined(ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
    TUYA_CALL_ERR_RETURN(tbl_light_create_write_timer(LIG_KEY_DIMMER_MIXED_SCENE, __app_dimmer_mixed_scene_save_cb, NULL));
#endif  //ENABLE_DIMMER_MIXED_SCENE
#if defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
    TUYA_CALL_ERR_RETURN(tbl_light_create_write_timer(LIG_KEY_DIMMER_CANDLE_SCENE, __app_dimmer_candle_scene_save_cb, NULL));
#endif  //ENABLE_DIMMER_CANDLE_SCENE
#endif  //ENABLE_LIGHT_POWER_OFF_MEMORY

    TAL_PR_INFO("dimmer scene init ok!");
    return rt;
}


/**
 * @brief 恢复默认场景数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_scene_recover_default_data(VOID_T)
{
#if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
    __app_dimmer_scene_set_default_data();
#endif

#if defined (ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
    __app_dimmer_mixed_scene_set_default_data();
#endif

#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
#if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
    tbl_light_start_write_timer(LIG_KEY_DIMMER_SCENE);
#endif
#if defined (ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
    tbl_light_start_write_timer(LIG_KEY_DIMMER_MIXED_SCENE);
#endif
#if defined (ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
    tbl_light_start_write_timer(LIG_KEY_DIMMER_CANDLE_SCENE);
#endif
#endif

    return;
}


#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
/**
 * @brief      recover memory data 
 *
 * @param  none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_scene_recover_memory_data(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    UINT_T read_len = 0;

#if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
    CHAR_T *p_save_scene = NULL;

    p_save_scene = (CHAR_T *)tal_malloc(SCENE_STR_MAX_LENGTH + 1);
    if(NULL == p_save_scene) {
        return OPRT_MALLOC_FAILED;
    }
    memset(p_save_scene, 0x00, SCENE_STR_MAX_LENGTH + 1);

    read_len = tbl_light_read_data(LIG_KEY_DIMMER_SCENE, (UCHAR_T *)p_save_scene, SCENE_STR_MAX_LENGTH + 1);
    if(read_len > 0){
        rt = app_dimmer_scene_dp_anlysis(p_save_scene, strlen(p_save_scene), &sg_scene_info.scene);
    }else{
        TUYA_CALL_ERR_LOG(tbl_light_start_write_timer(LIG_KEY_DIMMER_SCENE));
        TAL_PR_NOTICE("read memory data failed");
        rt = OPRT_COM_ERROR;
    }

    tal_free(p_save_scene), p_save_scene = NULL;
#endif

#if defined(ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
    UCHAR_T *p_mixed_save_scene = NULL;

    p_mixed_save_scene = (UCHAR_T *)tal_malloc(MIXED_SCENE_MAX_LENGTH);
    if(NULL == p_mixed_save_scene) {
        return OPRT_MALLOC_FAILED;
    }

    memset(p_mixed_save_scene, 0x00, MIXED_SCENE_MAX_LENGTH);
    read_len = tbl_light_read_data(LIG_KEY_DIMMER_MIXED_SCENE, (UCHAR_T *)p_mixed_save_scene, MIXED_SCENE_MAX_LENGTH);
    if(read_len > 0){
        rt = app_dimmer_mixed_scene_dp_anlysis(p_mixed_save_scene, read_len, &sg_scene_info.mixed_scene);
    }else{
        TUYA_CALL_ERR_LOG(tbl_light_start_write_timer(LIG_KEY_DIMMER_MIXED_SCENE));
        TAL_PR_NOTICE("read scene data err");
        rt = OPRT_COM_ERROR;
    }

    tal_free(p_mixed_save_scene), p_mixed_save_scene = NULL;

#endif

#if defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
    UCHAR_T *p_candle_save_scene = NULL;
    APP_DIMMER_CANDLE_SCENE_CTRL_T *p_candle_ctrl = NULL;

    p_candle_save_scene = (UCHAR_T *)tal_malloc(SIZEOF(APP_DIMMER_CANDLE_SCENE_CFG_T));
    if(NULL == p_candle_save_scene) {
        return OPRT_MALLOC_FAILED;
    }

    p_candle_ctrl = (APP_DIMMER_CANDLE_SCENE_CTRL_T *)tal_malloc(SIZEOF(APP_DIMMER_CANDLE_SCENE_CTRL_T));
    if(NULL == p_candle_ctrl) {
        tal_free(p_candle_save_scene), p_candle_save_scene = NULL;
        return OPRT_MALLOC_FAILED;
    }

    memset(p_candle_save_scene, 0x00, SIZEOF(APP_DIMMER_CANDLE_SCENE_CFG_T));
    read_len = tbl_light_read_data(LIG_KEY_DIMMER_CANDLE_SCENE, (UCHAR_T *)p_candle_save_scene, SIZEOF(APP_DIMMER_CANDLE_SCENE_CFG_T));
    if(read_len > 0) {
        rt = app_dimmer_candle_scene_dp_anlysis(((APP_DIMMER_CANDLE_SCENE_CFG_T *)p_candle_save_scene)->src_data, ((APP_DIMMER_CANDLE_SCENE_CFG_T *)p_candle_save_scene)->src_data_len, p_candle_ctrl);
        if(OPRT_OK == rt){
            //set scene cfg
            __app_dimmer_scene_cfg(&p_candle_ctrl->scene_cfg);

            //set scene cfg
            __app_dimmer_candle_scene_cfg(&p_candle_ctrl->candle_cfg);
        }
    }else{
        TUYA_CALL_ERR_LOG(tbl_light_start_write_timer(LIG_KEY_DIMMER_CANDLE_SCENE));
        TAL_PR_NOTICE("read candle scene data err");
        rt = OPRT_COM_ERROR;
    }

    tal_free(p_candle_ctrl), p_candle_ctrl = NULL;
    tal_free(p_candle_save_scene), p_candle_save_scene = NULL;
#endif

    return rt;
}
#endif


/**
 * @brief       恢复场景
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_recover_scene(VOID)
{
    OPERATE_RET rt = OPRT_OK;

    if(TRUE == sg_scene_info.is_running){
        TAL_PR_INFO("scene is running");
        return OPRT_OK;
    }

    if(FALSE == sg_scene_info.white_color_coexist){
        #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE) || \
            defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
        TUYA_CALL_ERR_RETURN(tbl_dimmer_scene_cfg(sg_scene_info.scene_handle, \
                                                sg_scene_info.scene.unit_num, \
                                                sg_scene_info.scene.unit, \
                                                STATIC_SCENE_ENTER_TIMES));

        #if defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
        TUYA_CALL_ERR_RETURN(tbl_dimmer_candle_scene_cfg(sg_scene_info.scene_handle, \
                                    (CANDLE_SCENE_CFG_T *)&sg_scene_info.candle_scene));
        #endif  //ENABLE_DIMMER_CANDLE_SCENE

        //start scene
        TUYA_CALL_ERR_RETURN(tbl_dimmer_scene_start(sg_scene_info.scene_handle));

        #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
        //scene dp upload
        TUYA_CALL_ERR_LOG(app_dimmer_scene_syn());
        sg_scene_info.is_running = TRUE;
        #endif  //ENABLE_DIMMER_STANDARD_SCENE

        #if defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
        //candle scene dp upload
        TUYA_CALL_ERR_LOG(app_dimmer_candle_scene_syn());
        sg_scene_info.is_running = TRUE;
        #endif  //ENABLE_DIMMER_CANDLE_SCENE

        #endif  //ENABLE_DIMMER_STANDARD_SCENE || ENABLE_DIMMER_CANDLE_SCENE
    }else{
        #if defined(ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
        TAL_PR_NOTICE("uint0=%d, uint1=%d", sg_scene_info.mixed_scene.group[0].unit_num, sg_scene_info.mixed_scene.group[1].unit_num);
        TUYA_CALL_ERR_RETURN(tbl_dimmer_scene_cfg(sg_scene_info.mixed_scene_handle[0], \
                                                sg_scene_info.mixed_scene.group[0].unit_num, \
                                                sg_scene_info.mixed_scene.group[0].unit, \
                                                STATIC_SCENE_ENTER_TIMES));
        TUYA_CALL_ERR_RETURN(tbl_dimmer_scene_cfg(sg_scene_info.mixed_scene_handle[1], \
                                                sg_scene_info.mixed_scene.group[1].unit_num, \
                                                sg_scene_info.mixed_scene.group[1].unit, \
                                                STATIC_SCENE_ENTER_TIMES));
    
        //start scene
        TUYA_CALL_ERR_RETURN(tbl_dimmer_scene_start(sg_scene_info.mixed_scene_handle[0]));
        TUYA_CALL_ERR_RETURN(tbl_dimmer_scene_start(sg_scene_info.mixed_scene_handle[1]));
    
        sg_scene_info.is_running = TRUE;
        //scene dp upload
        TUYA_CALL_ERR_LOG(app_dimmer_mixed_scene_syn());
        #endif
    }

    return OPRT_OK;
}


/**
 * @brief       暂停场景运行
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_pause_scene(VOID_T)
{
    OPERATE_RET rt = OPRT_NOT_SUPPORTED;

    #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE) || \
        defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
    rt  = tbl_dimmer_scene_pause(sg_scene_info.scene_handle);
    #endif

    #if defined(ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
    rt = tbl_dimmer_scene_pause(sg_scene_info.mixed_scene_handle[0]);
    if(OPRT_OK == rt) {
        rt = tbl_dimmer_scene_pause(sg_scene_info.mixed_scene_handle[1]);
    }
    #endif

    return rt;
}


/**
 * @brief       继续场景运行
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_continue_scene(VOID_T)
{
    OPERATE_RET rt = OPRT_NOT_SUPPORTED;

    #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE) || \
        defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
    rt = tbl_dimmer_scene_continue(sg_scene_info.scene_handle);
    #endif

    #if defined(ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
    rt = tbl_dimmer_scene_continue(sg_scene_info.mixed_scene_handle[0]);
    if(OPRT_OK == rt) {
        rt = tbl_dimmer_scene_continue(sg_scene_info.mixed_scene_handle[1]);
    }
    #endif

    return rt;
}


/**
 * @brief       退出场景
 *
 * @param[in]   none
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_exit_scene(VOID)
{
    OPERATE_RET rt = OPRT_OK;

    if(FALSE == sg_scene_info.white_color_coexist){
        #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE) || \
            defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
        if(FALSE == sg_scene_info.is_running){
            return OPRT_OK;
        }

        TUYA_CALL_ERR_RETURN(tbl_dimmer_scene_stop(sg_scene_info.scene_handle));
        sg_scene_info.is_running = FALSE;

        TAL_PR_DEBUG("exit standard/candle scene");
        #endif

    }else{
        #if defined(ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
        rt = app_dimmer_exit_mixed_scene();
        #endif
    }

    return rt;
}

/**
 * @brief 清除场景数据
 *
 * @param none
 *
 * @return none
 */
VOID_T app_dimmer_scene_reset_data(VOID_T)
{
#if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
    app_dimmer_standard_exit_scene();
    __app_dimmer_scene_set_default_data();
#endif

#if defined (ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
    app_dimmer_exit_mixed_scene();
    __app_dimmer_mixed_scene_set_default_data();
#endif


#if defined(ENABLE_LIGHT_POWER_OFF_MEMORY) && (ENABLE_LIGHT_POWER_OFF_MEMORY)
#if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
    tbl_light_cancel_write_timer(LIG_KEY_DIMMER_SCENE);
    tbl_light_erase_data(LIG_KEY_DIMMER_SCENE);
#endif
#if defined(ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
    tbl_light_cancel_write_timer(LIG_KEY_DIMMER_MIXED_SCENE);
    tbl_light_erase_data(LIG_KEY_DIMMER_MIXED_SCENE);
#endif
#if defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
    tbl_light_cancel_write_timer(LIG_KEY_DIMMER_CANDLE_SCENE);
    tbl_light_erase_data(LIG_KEY_DIMMER_CANDLE_SCENE);
#endif
#endif

    return;
}

VOID_T app_dimmer_scene_jump_to_index(UCHAR_T index)
{
    if (index >= app_local_scene_max) {
        index = 4; // 越界保护，回到 4
    }
    
    // 1. 修改内部静态索引变量
    sg_scene_info.local_scene_idx = index;
    
    // 2. 立即解析并运行该索引对应的场景数据
    app_dimmer_enter_scene(&app_local_scene[index]);
    
    TAL_PR_NOTICE("External jump to Scene Index: %d", index);
}



/**
 * @brief       当前场景是否正在运行
 *
 * @param[in]   none
 *
 * @return  TRUE: 正在运行   FALSE: 不在运行状态
 */
BOOL_T app_dimmer_scene_is_running(VOID)
{
    return sg_scene_info.is_running;
}



#endif
