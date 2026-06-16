/**
 * @file app_light_mcast.c
 * @author www.tuya.com
 * @brief app_light_mcast module is used to 
 * @version 0.1
 * @date 2022-05-31
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */
#include "tuya_app_config.h"
#include "ty_sys.h"
#include "tdu_light_types.h"

#include "tbs_light_color_converter.h"
#include "app_light_switch.h"
#include "app_light_tm_count_down.h"

#if defined(ENABLE_LIGHT_MCAST) && (ENABLE_LIGHT_MCAST)

#include "app_light_mcast.h"
#include "tfm_mcast_slave.h"

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
#include "tdl_pixel_color_manage.h"
#endif

/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef struct {
    LIGHT_CTRL_HANDLE mcast_ctrl_handle;
    APP_LIG_MCAST_FUN_CB cb;
} MCAST_PARAM_T;

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
typedef struct {
    USHORT_T h;
    UCHAR_T  s;
    UCHAR_T  v;
    UCHAR_T  b;
    UCHAR_T  t;
    UCHAR_T  mode;
    UCHAR_T  rsvd;
} DIMMER_SLAVE_MCAST_DATA_T;
#endif

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
typedef struct {
    UCHAR_T version;
    UCHAR_T color_num;
    COLOR_HSV_T *hsv;
    UCHAR_T reserve;//保留位
    UCHAR_T segment_num;
    UCHAR_T color_serial[MCAST_SLAVE_SEGM_NUM];
} PIXELS_SLAVE_MCAST_DATA_T;
#endif
/***********************************************************
********************function declaration********************
***********************************************************/

/***********************************************************
***********************variable define**********************
***********************************************************/
STATIC MCAST_PARAM_T sg_mcast_param = {0};

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
PIXELS_SLAVE_MCAST_DATA_T pixels_mcast_data = {0};
#endif
/***********************************************************
***********************function define**********************
***********************************************************/
#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
/**
 * @brief dimmer light mcast slave handle cb
 *
 * @param[NULL]
 * @return NULL
 */
STATIC OPERATE_RET __app_light_dimmer_mcast_slave_cmd_handle(BYTE_T *data, UINT_T data_len)
{
    STATIC DIMMER_SLAVE_MCAST_DATA_T cntl_data_bak = {0};
    DIMMER_SLAVE_MCAST_DATA_T *p_cntl_data = (DIMMER_SLAVE_MCAST_DATA_T *)data;
    APP_LIG_MCAST_CTRL_T hsv = {0};

    p_cntl_data->h = UNI_NTOHS(p_cntl_data->h);

    // 重复值过滤
    if (0 == memcmp(p_cntl_data, &cntl_data_bak, SIZEOF(DIMMER_SLAVE_MCAST_DATA_T))) {
        return OPRT_OK;
    }

    // // 调试
    // CHAR_T data_bak[22] = {0};
    // snprintf(data_bak, SIZEOF(data_bak), "%d%04x%04x%04x%04x%04x", p_cntl_data->mode, p_cntl_data->h, p_cntl_data->s * 10U, p_cntl_data->v * 10U, 0, 0);
    // bk_printf("data_len:%d data:",SIZEOF(data_bak));
    // bk_printf("%s", data_bak);
    // bk_printf("\r\n");

    hsv.color_hsv.hue = p_cntl_data->h;
    hsv.color_hsv.sat = p_cntl_data->s * 10U;
    hsv.color_hsv.val = p_cntl_data->v * 10U;

    sg_mcast_param.cb((APP_LIG_MCAST_CTRL_T *)&hsv);

    memcpy(&cntl_data_bak, p_cntl_data, SIZEOF(DIMMER_SLAVE_MCAST_DATA_T));

    return OPRT_OK;
}
#endif

#if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
/**
 * @brief pixels light mcast slave handle cb
 *
 * @param[NULL]
 * @return NULL
 */
STATIC OPERATE_RET __app_light_pixel_mcast_slave_cmd_handle(BYTE_T *data, UINT_T data_len)
{
    STATIC BOOL_T init = FALSE;
    UINT_T i;
    UINT_T cur_len = 0;
    APP_LIG_MCAST_CTRL_T pixels_mcast_ctrl_data = {0};
    pixels_mcast_data.version = data[cur_len++];
    pixels_mcast_data.color_num = data[cur_len++];
    if(!init){
        pixels_mcast_data.hsv = (COLOR_HSV_T *)tal_malloc(sizeof(COLOR_HSV_T) * pixels_mcast_data.color_num);
        if(!pixels_mcast_data.hsv) {
            return OPRT_MALLOC_FAILED;
        }
        memset(pixels_mcast_data.hsv, 0, sizeof(COLOR_HSV_T) * pixels_mcast_data.color_num);
        init = TRUE;
    }


    for(i=0; i<pixels_mcast_data.color_num; i++) {
        pixels_mcast_data.hsv[i].hue = (data[cur_len] << 8) + data[cur_len + 1];
        cur_len += 2;
        pixels_mcast_data.hsv[i].sat = (data[cur_len] << 8) + data[cur_len + 1];
        cur_len += 2;
        pixels_mcast_data.hsv[i].val = (data[cur_len] << 8) + data[cur_len + 1];
        cur_len += 2;
        //TAL_PR_NOTICE("HSV:%d,%d,%d,i%d", pixels_mcast_data.hsv[i].hue, pixels_mcast_data.hsv[i].sat, pixels_mcast_data.hsv[i].val,i);
    }

    pixels_mcast_data.reserve = data[cur_len++];
    pixels_mcast_data.segment_num = data[cur_len++];
    memcpy(pixels_mcast_data.color_serial, &data[cur_len], pixels_mcast_data.segment_num);
    cur_len += pixels_mcast_data.segment_num;

    if(data_len != cur_len) {
        return OPRT_INVALID_PARM;
    }
    if(pixels_mcast_data.segment_num > MCAST_SLAVE_SEGM_NUM) {
        return OPRT_COM_ERROR;
    }

    tbs_light_color_converter_find(LIGHT_DEV_NAME, &sg_mcast_param.mcast_ctrl_handle);

    for(i=0; i<pixels_mcast_data.segment_num; i++) {
        if(pixels_mcast_data.color_serial[i] > pixels_mcast_data.color_num || pixels_mcast_data.color_serial[i] == 0x00) {
            return OPRT_INVALID_PARM;
        }
        tbs_light_hsv_convert_rgbcw(sg_mcast_param.mcast_ctrl_handle, &pixels_mcast_data.hsv[pixels_mcast_data.color_serial[i]-1] ,&pixels_mcast_ctrl_data.color_rgbcw[i]);
        //TAL_PR_NOTICE("RGB:%d,%d,%d,i:%d", pixels_mcast_ctrl_data.color_rgbcw[i].red, pixels_mcast_ctrl_data.color_rgbcw[i].green, pixels_mcast_ctrl_data.color_rgbcw[i].blue,i);
    }

    pixels_mcast_ctrl_data.segment_num = pixels_mcast_data.segment_num;

    sg_mcast_param.cb(&pixels_mcast_ctrl_data);

    return OPRT_OK;
}
#endif

/**
 * @brief app mcast slave init
 *
 * @param[NULL]
 * @return NULL
 */
OPERATE_RET app_light_mcast_slave_init(APP_LIG_MCAST_FUN_CB cb)
{
    STATIC BOOL_T init_flag = FALSE;
    LIGHT_DEV_TP_E tp = LIGHT_DEV_TP_RGB;

    tbs_light_get_dev_tp(LIGHT_DEV_NAME, &tp);

    if (!(tp & LIGHT_DEV_TP_RGB)) {
        return OPRT_NOT_SUPPORTED;
    }
    sg_mcast_param.cb = cb;

    if (FALSE == init_flag) {
        #if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
        tfm_mcast_slave_init(__app_light_dimmer_mcast_slave_cmd_handle);
        #endif
        #if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
        tfm_mcast_slave_init(__app_light_pixel_mcast_slave_cmd_handle);
        #endif
    }

    init_flag = TRUE;

    return OPRT_OK;
}

#endif  //ENABLE_LIGHT_MCAST
