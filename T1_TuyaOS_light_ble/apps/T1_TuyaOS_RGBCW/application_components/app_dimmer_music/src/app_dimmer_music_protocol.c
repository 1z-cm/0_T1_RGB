/**
 * @file app_dimmer_music_protocol.c
 * @author www.tuya.com
 * @brief app_dimmer_music_protocol module is used to
 * @version 0.1
 * @date 2022-05-16
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */

#include "ty_sys.h"
#include "tuya_app_config.h"

#if defined(ENABLE_DIMMER_MUSIC) && (ENABLE_DIMMER_MUSIC)
#include "tbs_math_tools.h"
#include "tbs_color_calc.h"

#include "app_dimmer_music.h"

#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
#include "app_dimmer_local_music.h"
#endif
/***********************************************************
*************************macro define***********************
***********************************************************/

#if defined(ENABLE_DIMMER_REAL_MUSIC) && (ENABLE_DIMMER_REAL_MUSIC)
#define REAL_MUSIC_MAX_LENGTH 22 //实时音乐数据最大长度,带\0
#endif

#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)

#define MUSIC_DP_VER_MAX           0x01

typedef enum {
    LOCAL_DIMMER_MUSIC_WAY_SHADE = 0,
    LOCAL_DIMMER_MUSIC_WAY_JUMP,
    LOCAL_DIMMER_MUSIC_WAY_CLASSICAL,
    LOCAL_DIMMER_MUSIC_WAY_MAX,
} LOCAL_DIMMER_MUSIC_CHANGE_WAY_E;
#endif

/***********************************************************
***********************typedef define***********************
***********************************************************/

#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
#pragma pack(1)
typedef struct {
    UCHAR_T hue_h;
    UCHAR_T hue_l;
    UCHAR_T sat_h;
    UCHAR_T sat_l;
} COLOR_HS_T;

typedef struct{
    UCHAR_T version;
    UCHAR_T mic_switch;
    UCHAR_T mode_id;
    UCHAR_T change_way;
    UCHAR_T speed;
    UCHAR_T sensitivity;
    COLOR_HS_T color_hs[0];
}LOCAL_MUSIC_DP_T;
#pragma pack()
#endif
/***********************************************************
***********************variable define**********************
***********************************************************/

/***********************************************************
***********************function define**********************
***********************************************************/
#if defined(ENABLE_DIMMER_REAL_MUSIC) && (ENABLE_DIMMER_REAL_MUSIC)
/**
 * @brief Real-time music data analysis
 *
 * @param[in]   music_data  dp data str
 * @param[out]  p_ctrl      music control data
 * 
 * @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_real_music_dp_analyse(IN UCHAR_T *music_data, OUT DIMMER_REAL_MUSIC_CTRL_T *p_ctrl)
{
    UCHAR_T temp_buf[10] = {0};

    TY_APP_PARAM_CHECK(NULL != music_data);
    TY_APP_PARAM_CHECK(NULL != p_ctrl);
    TY_APP_PARAM_CHECK(strlen((CHAR_T *)music_data) == REAL_MUSIC_MAX_LENGTH - 1);

    p_ctrl->change_mode = tbs_math_ascii_to_hex(music_data[0]);

    tbs_math_str_to_hex_buf((CHAR_T *)&music_data[1], temp_buf);

    p_ctrl->hsvbt_data.hue      = ((USHORT_T)(temp_buf[0]) << 8) & 0xFF00;
    p_ctrl->hsvbt_data.hue      += ((USHORT_T)(temp_buf[1])) & 0x00FF;
    p_ctrl->hsvbt_data.sat      = ((USHORT_T)(temp_buf[2]) << 8) & 0xFF00;
    p_ctrl->hsvbt_data.sat      += ((USHORT_T)(temp_buf[3])) & 0x00FF;
    p_ctrl->hsvbt_data.val      = ((USHORT_T)(temp_buf[4]) << 8) & 0xFF00;
    p_ctrl->hsvbt_data.val      += ((USHORT_T)(temp_buf[5])) & 0x00FF;
    p_ctrl->hsvbt_data.bright   = ((USHORT_T)(temp_buf[6]) << 8) & 0xFF00;
    p_ctrl->hsvbt_data.bright   += ((USHORT_T)(temp_buf[7])) & 0x00FF;
    p_ctrl->hsvbt_data.temper   = ((USHORT_T)(temp_buf[8]) << 8) & 0xFF00;
    p_ctrl->hsvbt_data.temper   += ((USHORT_T)(temp_buf[9])) & 0x00FF;

    return OPRT_OK;
}
#endif



#if defined(ENABLE_DIMMER_LOCAL_MUSIC) && (ENABLE_DIMMER_LOCAL_MUSIC)
/**
 * @brief   本地音乐dp数据解析
 *
 * @param[in]   music_data  music dp data
 * @param[in]   len         dp data str len
 * @param[out]  p_ctrl      music control data
 * @param[out]  p_switch    music switch status
 * 
 * @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_local_music_dp_data_ananlyse(IN UCHAR_T *music_data, IN USHORT_T len,
                                                    OUT DIMMER_LOCAL_MUSIC_CTRL_T *p_ctrl, OUT BOOL_T *p_switch)
{
    UCHAR_T i = 0;
    LOCAL_MUSIC_DP_T *p_dp_data = NULL;
    UCHAR_T *data_buf = NULL;
    UCHAR_T data_buf_len = len / 2; //str -> hex
    //版本号 本地麦克风开关 音乐模式编号 变化方式 变化速度 灵敏度  颜色1H高位 颜色1H低位 颜色1S高位 颜色1S低位 重复颜色2-8
    //    0       1           2         3        4        5       6         7          8        9

    TY_APP_PARAM_CHECK(NULL != music_data);
    TY_APP_PARAM_CHECK(NULL != p_ctrl);
    TY_APP_PARAM_CHECK(NULL != p_switch);
    TY_APP_PARAM_CHECK(data_buf_len >= SIZEOF(LOCAL_MUSIC_DP_T) + SIZEOF(COLOR_HS_T));
    TY_APP_PARAM_CHECK(data_buf_len <= LOCAL_MUSIC_MAX_LENGTH);

    data_buf = tal_malloc(data_buf_len);
    if(NULL == data_buf){
        return OPRT_MALLOC_FAILED;
    }
    memset(data_buf, 0, data_buf_len);
    tbs_math_str_to_hex_buf((CHAR_T *)music_data, data_buf);
    p_dp_data = (LOCAL_MUSIC_DP_T *)data_buf;

    TY_APP_PARAM_CHECK(p_dp_data->version <= MUSIC_DP_VER_MAX);
    *p_switch = p_dp_data->mic_switch;

    if(p_dp_data->mode_id == 2 || p_dp_data->mode_id == 3) {
        switch (p_dp_data->mode_id) {
        case 2:
            p_ctrl->music_mode = DIMMER_LOCAL_MUSIC_MODE_CLASSIC;
            break;
        case 3:
            p_ctrl->music_mode = DIMMER_LOCAL_MUSIC_MODE_BALLGAME;
            break;
        default:
            tal_free(data_buf);
            data_buf = NULL;
            return OPRT_INVALID_PARM;
        }
    } else {
        switch (p_dp_data->change_way) {
        case LOCAL_DIMMER_MUSIC_WAY_SHADE:
            p_ctrl->music_mode = DIMMER_LOCAL_MUSIC_MODE_JAZZ;
            break;
        case LOCAL_DIMMER_MUSIC_WAY_JUMP:
            p_ctrl->music_mode = DIMMER_LOCAL_MUSIC_MODE_ROCK;
            break;
        case LOCAL_DIMMER_MUSIC_WAY_CLASSICAL:
            p_ctrl->music_mode = DIMMER_LOCAL_MUSIC_MODE_GAME;
            break;
        default:
            tal_free(data_buf);
            data_buf = NULL;
            TAL_PR_ERR("music way data err.mode_id[%d],change_way[%d]",p_dp_data->mode_id, p_dp_data->change_way);
            return OPRT_INVALID_PARM;
        }
    }
    p_ctrl->speed = (100 - p_dp_data->speed);
    p_ctrl->sensitive = (100 - p_dp_data->sensitivity);

    p_ctrl->music_unit = (data_buf_len - sizeof(LOCAL_MUSIC_DP_T)) / sizeof(COLOR_HS_T);

    for (i = 0; i < p_ctrl->music_unit; i++) { 
        p_ctrl->hsvbt_data[i].hue = (p_dp_data->color_hs[i].hue_h << 8) + p_dp_data->color_hs[i].hue_l;
        p_ctrl->hsvbt_data[i].sat = (p_dp_data->color_hs[i].sat_h << 8) + p_dp_data->color_hs[i].sat_l;
        p_ctrl->hsvbt_data[i].val = 1000;
    }

    tal_free(data_buf);
    data_buf = NULL;

    return OPRT_OK;
}

/**
 * @brief   本地音乐dp数据组合
 * 
 * @param[in]   p_ctrl          music control data
 * @param[in]   music_switch    music switch status
 * @param[out]  p_str_out       music dp str data
 * @param[out]  p_str_len       dp data str len
 * 
 * @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_local_music_dp_data_compose(IN DIMMER_LOCAL_MUSIC_CTRL_T *p_ctrl, IN BOOL_T music_switch,
                                                   OUT UCHAR_T *p_str_out, OUT USHORT_T *p_str_len)
{
    UCHAR_T i = 0;
    UINT_T dp_buf_len = 0;
    USHORT_T str_len = 0;

    //版本号 本地麦克风开关 音乐模式编号 变化方式 变化速度 灵敏度  颜色1H高位 颜色1H低位 颜色1S高位 颜色1S低位 重复颜色2-8
    //    0       1           2         3        4        5       6         7          8        9
    TY_APP_PARAM_CHECK(NULL != p_str_out);
    TY_APP_PARAM_CHECK(NULL != p_str_len);
    TY_APP_PARAM_CHECK(NULL != p_ctrl);

    dp_buf_len = SIZEOF(LOCAL_MUSIC_DP_T) + p_ctrl->music_unit * SIZEOF(COLOR_HS_T);
    UCHAR_T dp_buf[LOCAL_MUSIC_MAX_LENGTH] = {0};
    LOCAL_MUSIC_DP_T *p_dp_data = (LOCAL_MUSIC_DP_T *)dp_buf;
    str_len = dp_buf_len * 2; // str

    memset(p_str_out, 0, str_len);

    p_dp_data->version = MUSIC_DP_VER_MAX;
    if (music_switch == TRUE) {
        p_dp_data->mic_switch = 0x01;
    } else {
        p_dp_data->mic_switch = 0x00;
    }

    p_dp_data->mode_id = p_ctrl->music_mode;
    switch (p_ctrl->music_mode) {
    case DIMMER_LOCAL_MUSIC_MODE_JAZZ:
        p_dp_data->change_way = LOCAL_DIMMER_MUSIC_WAY_SHADE;
        break;
    case DIMMER_LOCAL_MUSIC_MODE_ROCK:
        p_dp_data->change_way = LOCAL_DIMMER_MUSIC_WAY_JUMP;
        break;
    case DIMMER_LOCAL_MUSIC_MODE_GAME:
        p_dp_data->change_way = LOCAL_DIMMER_MUSIC_WAY_CLASSICAL;
        break;
    case DIMMER_LOCAL_MUSIC_MODE_CLASSIC:
        p_dp_data->change_way = LOCAL_DIMMER_MUSIC_WAY_SHADE;
        break;
    case DIMMER_LOCAL_MUSIC_MODE_BALLGAME:
        p_dp_data->change_way = LOCAL_DIMMER_MUSIC_WAY_JUMP;
        break;
    default:
        TAL_PR_ERR("music_mode = %d",p_ctrl->music_mode);
        return OPRT_INVALID_PARM;
    }

    p_dp_data->speed = 100 - p_ctrl->speed;
    p_dp_data->sensitivity = 100 - p_ctrl->sensitive;

    for (i = 0; i < p_ctrl->music_unit; i++) { //颜色+饱和度 4个字节
        p_dp_data->color_hs[i].hue_h = p_ctrl->hsvbt_data[i].hue >> 8;
        p_dp_data->color_hs[i].hue_l = p_ctrl->hsvbt_data[i].hue & 0XFF;
        p_dp_data->color_hs[i].sat_h = p_ctrl->hsvbt_data[i].sat >> 8;
        p_dp_data->color_hs[i].sat_l = p_ctrl->hsvbt_data[i].sat & 0xFF;
    }

    tbs_math_hex_to_str((UCHAR_T *)p_dp_data, dp_buf_len, p_str_out);
    *p_str_len = str_len;

    return OPRT_OK;
}

#endif

#endif