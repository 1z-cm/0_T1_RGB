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
#include "app_dimmer_scene.h"
/***********************************************************
*************************micro define***********************
***********************************************************/
#if defined(ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
#define MIXED_SCENE_SWITCH_POS      0
#define MIXED_SCENE_UNIT_NUM_POS    1
#define MIXED_SCENE_COLOR_MODE_POS  2
#endif

#if defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)
#define SCENE_CANDLE_MODE_CLOSE     0
#define SCENE_CANDLE_MODE_COLOR     1
#define SCENE_CANDLE_MODE_WHITE     2
#define SCENE_CANDLE_MODE_NEW       3
#endif

/***********************************************************
***********************typedef define***********************
***********************************************************/

/***********************************************************
***********************variable define**********************
***********************************************************/

/***********************************************************
***********************function define**********************
***********************************************************/
/**
 * @brief       解析场景dp数据
 *
 * @param[in]   p_scene_str
 * @param[in]   str_len
 * @param[out]  p_scene_cfg
 * 
 * @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_scene_dp_anlysis(IN CHAR_T *p_scene_str, IN USHORT_T str_len, OUT APP_DIMMER_SCENE_CFG_T *p_scene_cfg)
{
    //scene dp:   id  (time  speed  mode_id  h  s  v  b  t) * n   (n = 1~8)
    //dp len:     1      1     1       1     2  2  2  2  2 

    UCHAR_T i = 0;
    UCHAR_T buf_len = 0;
    UCHAR_T *data_buf = NULL;

    if (NULL == p_scene_str || NULL == p_scene_cfg) {
        return OPRT_INVALID_PARM;
    }
    
    if ((str_len < SCENE_STR_MIN_LENGTH) || (str_len > SCENE_STR_MAX_LENGTH)) {
        return OPRT_INVALID_PARM;
    }

    buf_len = str_len / 2;
    p_scene_cfg->unit_num = (buf_len - SCNE_HEAD_BYTE) / SCENE_UNIT_BYTE;

    data_buf = tal_malloc(buf_len);
    if(NULL == data_buf){
        return OPRT_MALLOC_FAILED;
    }

    memset(data_buf, 0, buf_len);
    buf_len = tbs_math_str_to_hex_buf(p_scene_str, data_buf);
    //16进制协议解析
    TAL_PR_HEXDUMP_NOTICE("SCENE_STR_HEX", data_buf, buf_len);
    p_scene_cfg->id = data_buf[0];

    for (i = 0; i < p_scene_cfg->unit_num; i++) {
        /* APP setting in constrast ,APP data is rang from 40~ 100 */
        /* attention:(105 - x) is attentin to make when the APP send the fastest speed 100, ucTimes isn't equal to
         * zeoro! */
        /* attention: APP send the times is equal to speed set ! */
        /* attention: times and speed unit:ms ! */
        p_scene_cfg->unit[i].unit_times = data_buf[SCENE_UNIT_BYTE * i + 1];
        p_scene_cfg->unit[i].speed_ms = data_buf[SCENE_UNIT_BYTE * i + 2];
        p_scene_cfg->unit[i].mode_id = data_buf[SCENE_UNIT_BYTE * i + 3];

        if (p_scene_cfg->unit[i].mode_id == DIMMER_SCENE_STATIC ||
            p_scene_cfg->unit[i].mode_id == DIMMER_SCENE_JUMP) {
            p_scene_cfg->unit[i].unit_times = (105 - p_scene_cfg->unit[i].unit_times) * 100;
            p_scene_cfg->unit[i].speed_ms = (105 - p_scene_cfg->unit[i].speed_ms) * 100;
        } else if (p_scene_cfg->unit[i].mode_id == DIMMER_SCENE_SHADE) {
            p_scene_cfg->unit[i].unit_times = (110 - p_scene_cfg->unit[i].unit_times) * 100;
            p_scene_cfg->unit[i].speed_ms = p_scene_cfg->unit[i].unit_times / 2;
#if defined(ENABLE_DIMMER_FIRE_SCENE) && (ENABLE_DIMMER_FIRE_SCENE)
        } else if (p_scene_cfg->unit[i].mode_id == DIMMER_SCENE_FIRE) {
            p_scene_cfg->unit[i].speed_ms = p_scene_cfg->unit[i].unit_times;
            p_scene_cfg->unit[i].unit_times = 20;
#endif
        } else {
            p_scene_cfg->unit[i].unit_times = (100 - p_scene_cfg->unit[i].unit_times) * 49 + 100;
            p_scene_cfg->unit[i].speed_ms = p_scene_cfg->unit[i].unit_times / 2;
        }

        p_scene_cfg->unit[i].hsvbt.hue = ((USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 4]) << 8) & 0xff00;
        p_scene_cfg->unit[i].hsvbt.hue += (USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 5]) & 0x00ff;
        p_scene_cfg->unit[i].hsvbt.sat = ((USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 6]) << 8) & 0xff00;
        p_scene_cfg->unit[i].hsvbt.sat += (USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 7]) & 0x00ff;
        p_scene_cfg->unit[i].hsvbt.val = ((USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 8]) << 8) & 0xff00;
        p_scene_cfg->unit[i].hsvbt.val += (USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 9]) & 0x00ff;
        p_scene_cfg->unit[i].hsvbt.bright = ((USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 10]) << 8) & 0xff00;
        p_scene_cfg->unit[i].hsvbt.bright += (USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 11]) & 0x00ff;
        p_scene_cfg->unit[i].hsvbt.temper = ((USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 12]) << 8) & 0xff00;
        p_scene_cfg->unit[i].hsvbt.temper += (USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 13]) & 0x00ff;

        TAL_PR_DEBUG("scene analyse times[%d]:%d,speed:%d", i, p_scene_cfg->unit[i].unit_times, p_scene_cfg->unit[i].speed_ms);
        TAL_PR_DEBUG("hsvbt %d %d %d %d %d", p_scene_cfg->unit[i].hsvbt.hue, p_scene_cfg->unit[i].hsvbt.sat, \
                        p_scene_cfg->unit[i].hsvbt.val, p_scene_cfg->unit[i].hsvbt.bright,p_scene_cfg->unit[i].hsvbt.temper);
    }

    tal_free(data_buf);
    data_buf = NULL;

    return OPRT_OK;
}


/**
 * @brief       反解场景数据为dp内容
 *
 * @param[in]   p_scene_cfg
 * @param[out]  str_dp
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_scene_dp_compose(IN APP_DIMMER_SCENE_CFG_T *p_scene_cfg, OUT CHAR_T **str_dp, OUT USHORT_T *dp_str_len)
{
    UCHAR_T i = 0;
    UCHAR_T times = 0;
    UCHAR_T speed = 0;
    USHORT_T cur_len = 0;
    USHORT_T str_len = SCNE_STR_HRAD_LENGTH + SCENE_STR_UNIT_LENGTH * p_scene_cfg->unit_num + 1; // str + \0

    if (NULL == p_scene_cfg || NULL == str_dp) {
        return OPRT_INVALID_PARM;
    }

    *str_dp = (CHAR_T *)tal_malloc(str_len);
    if(NULL == *str_dp){
        return OPRT_MALLOC_FAILED;
    }
    memset(*str_dp, 0, str_len);

    cur_len += sprintf(*str_dp + cur_len, "%02x", p_scene_cfg->id);
    for (i = 0; i < p_scene_cfg->unit_num; i++) {
        //使用 app_light_scene_data_anlysis 的关系，反解DP
        if (p_scene_cfg->unit[i].mode_id == DIMMER_SCENE_STATIC ||
            p_scene_cfg->unit[i].mode_id == DIMMER_SCENE_JUMP) {
            times = 105 - p_scene_cfg->unit[i].unit_times / 100;
            speed = 105 - p_scene_cfg->unit[i].speed_ms / 100;
        } else if (p_scene_cfg->unit[i].mode_id == DIMMER_SCENE_SHADE) {
            times = 110 - p_scene_cfg->unit[i].unit_times / 100;
            speed = times;
#if defined(ENABLE_DIMMER_FIRE_SCENE) && (ENABLE_DIMMER_FIRE_SCENE)
        } else if (p_scene_cfg->unit[i].mode_id == DIMMER_SCENE_FIRE) {
            times = p_scene_cfg->unit[i].speed_ms;
            speed = times;
#endif
        } else {
            times = 100 - (p_scene_cfg->unit[i].unit_times - 100) / 49;
            speed = times;
        }
        // TAL_PR_NOTICE("times[%d]: %d, %d",i, times, speed);
        cur_len += sprintf(*str_dp + cur_len, "%02x", times);
        cur_len += sprintf(*str_dp + cur_len, "%02x", speed);
        cur_len += sprintf(*str_dp + cur_len, "%02x", p_scene_cfg->unit[i].mode_id);
        cur_len += sprintf(*str_dp + cur_len, "%04x", p_scene_cfg->unit[i].hsvbt.hue);
        cur_len += sprintf(*str_dp + cur_len, "%04x", p_scene_cfg->unit[i].hsvbt.sat);
        cur_len += sprintf(*str_dp + cur_len, "%04x", p_scene_cfg->unit[i].hsvbt.val);
        cur_len += sprintf(*str_dp + cur_len, "%04x", p_scene_cfg->unit[i].hsvbt.bright);
        cur_len += sprintf(*str_dp + cur_len, "%04x", p_scene_cfg->unit[i].hsvbt.temper);
    }
    *dp_str_len = str_len;
    TAL_PR_DEBUG("scene_dp_compose str_dp:%s", *str_dp);
    return OPRT_OK;
}

#if defined(ENABLE_DIMMER_MIXED_SCENE) && (ENABLE_DIMMER_MIXED_SCENE)
/**
 * @brief       解析混光场景dp数据
 *
 * @param[in]   p_data
 * @param[in]   len
 * @param[out]  p_scene_cfg
 * 
 * @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_mixed_scene_dp_anlysis(IN UCHAR_T *p_data, IN USHORT_T len, OUT APP_DIMMER_MIXED_SCENE_CFG_T *p_scene_cfg)
{

    //scene dp:  ver  id  [(sw  unit_num  color_mode)  (time  speed  mode_id  h  s  v  b  t) * n   (n = 1~8)] * m  (m = 1~2)
    //dp len:    1    1     1        1        1           1     1       1     2  2  2  2  2 (hsvbt根据color_mode变长)

    UCHAR_T idx = 0, i = 0;
    UCHAR_T *p_scene = NULL;

    if (NULL == p_data || NULL == p_scene_cfg) {
        return OPRT_INVALID_PARM;
    }
    
    if ((len < MIXED_SCENE_MIN_LENGTH) || (len > MIXED_SCENE_MAX_LENGTH)) {
        return OPRT_INVALID_PARM;
    }

    p_scene = p_data;
    p_scene_cfg->version = p_scene[0];
    p_scene_cfg->id = p_scene[1];
    p_scene += MIXED_SCNE_HEAD_BYTE;//byte: version  id

    for(idx = 0; idx < MIXED_SCENE_GROUP_MAX; idx++){
        p_scene_cfg->group[idx].sw = p_scene[MIXED_SCENE_SWITCH_POS];
        p_scene_cfg->group[idx].unit_num = p_scene[MIXED_SCENE_UNIT_NUM_POS];
        if(TRUE == p_scene_cfg->group[idx].sw){
            p_scene_cfg->group[idx].color_type = p_scene[MIXED_SCENE_COLOR_MODE_POS];
            p_scene += MIXED_SCENE_INFO_BYTE; //byte: sw  unit_num  color_type
            for (i = 0; i < p_scene_cfg->group[idx].unit_num; i++) {
                p_scene_cfg->group[idx].unit[i].unit_times = p_scene[0];
                p_scene_cfg->group[idx].unit[i].speed_ms = p_scene[1];
                p_scene_cfg->group[idx].unit[i].mode_id = p_scene[2]; 
                if (p_scene_cfg->group[idx].unit[i].mode_id == DIMMER_SCENE_STATIC ||
                    p_scene_cfg->group[idx].unit[i].mode_id == DIMMER_SCENE_JUMP) {
                    p_scene_cfg->group[idx].unit[i].unit_times = (105 - p_scene_cfg->group[idx].unit[i].unit_times) * 100;
                    p_scene_cfg->group[idx].unit[i].speed_ms = (105 - p_scene_cfg->group[idx].unit[i].speed_ms) * 100;
                } else if (p_scene_cfg->group[idx].unit[i].mode_id == DIMMER_SCENE_SHADE) {
                    p_scene_cfg->group[idx].unit[i].unit_times = (110 - p_scene_cfg->group[idx].unit[i].unit_times) * 100;
                    p_scene_cfg->group[idx].unit[i].speed_ms = p_scene_cfg->group[idx].unit[i].unit_times / 2;
                } else {
                    p_scene_cfg->group[idx].unit[i].unit_times = (100 - p_scene_cfg->group[idx].unit[i].unit_times) * 49 + 100;
                    p_scene_cfg->group[idx].unit[i].speed_ms = p_scene_cfg->group[idx].unit[i].unit_times / 2;
                }
                // TAL_PR_NOTICE("dp time=%d,speed=%d",p_scene[0], p_scene[1]);
                // TAL_PR_NOTICE("time=%d, speed=%d", p_scene_cfg->group[idx].unit[i].unit_times, p_scene_cfg->group[idx].unit[i].speed_ms);

                if(DIMMER_CTRL_SCENE_WHITE_B == p_scene_cfg->group[idx].color_type){
                    //white b
                    p_scene_cfg->group[idx].unit[i].hsvbt.bright = ((USHORT_T)(p_scene[3] << 8) & 0xFF00);
                    p_scene_cfg->group[idx].unit[i].hsvbt.bright |= p_scene[4];
                    p_scene += MIXED_SCENE_B_UNIT_BYTE; //byte: 3: time, speed, mode_id; 2: bright
                }else if(DIMMER_CTRL_SCENE_WHITE_BT == p_scene_cfg->group[idx].color_type){
                    //white b t
                    p_scene_cfg->group[idx].unit[i].hsvbt.bright = ((USHORT_T)(p_scene[3] << 8) & 0xFF00);
                    p_scene_cfg->group[idx].unit[i].hsvbt.bright |= p_scene[4];
                    p_scene_cfg->group[idx].unit[i].hsvbt.temper = ((USHORT_T)(p_scene[5] << 8) & 0xFF00);
                    p_scene_cfg->group[idx].unit[i].hsvbt.temper |= p_scene[6];
                    p_scene += MIXED_SCENE_BT_UNIT_BYTE; //byte: 3: time, speed, mode_id; 2: bright tempr
                }else if(DIMMER_CTRL_SCENE_COLOR_HSV == p_scene_cfg->group[idx].color_type){
                    //color hsv
                    p_scene_cfg->group[idx].unit[i].hsvbt.hue = (USHORT_T)((p_scene[3] << 8) & 0xFF00);
                    p_scene_cfg->group[idx].unit[i].hsvbt.hue |= p_scene[4];
                    p_scene_cfg->group[idx].unit[i].hsvbt.sat = (USHORT_T)((p_scene[5] << 8) & 0xFF00);
                    p_scene_cfg->group[idx].unit[i].hsvbt.sat |= p_scene[6];
                    p_scene_cfg->group[idx].unit[i].hsvbt.val = (USHORT_T)((p_scene[7] << 8) & 0xFF00);
                    p_scene_cfg->group[idx].unit[i].hsvbt.val |= p_scene[8];
                    p_scene += MIXED_SCENE_HSV_UNIT_BYTE;//byte: 3: time, speed, mode_id; 6: hue, sat, val
                }
            }
        }else{
            p_scene += (MIXED_SCENE_INFO_BYTE - 1);// byte: sw  unit_num
        }
    }

    return OPRT_OK;
}


/**
 * @brief       反解混光场景数据为dp内容
 *
 * @param[in]   p_scene_cfg
 * @param[out]  dp_data
 * @param[out]  dp_len
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_mixed_scene_dp_compose(IN APP_DIMMER_MIXED_SCENE_CFG_T *p_scene_cfg, OUT UCHAR_T **dp_data, OUT USHORT_T *dp_len)
{
    UCHAR_T idx = 0, i = 0;
    UCHAR_T *p_scene = NULL;
    USHORT_T cur_len = 0;
    UCHAR_T times = 0;
    UCHAR_T speed = 0;
    USHORT_T group1_len = 0, group2_len = 0, len = 0;

    if (NULL == p_scene_cfg || NULL == dp_data) {
        return OPRT_INVALID_PARM;
    }

    if(p_scene_cfg->group[0].sw != 0){
        if(DIMMER_CTRL_SCENE_WHITE_B == p_scene_cfg->group[0].color_type){
            group1_len = MIXED_SCENE_INFO_BYTE + MIXED_SCENE_B_UNIT_BYTE * p_scene_cfg->group[0].unit_num;
        }else if(DIMMER_CTRL_SCENE_WHITE_BT == p_scene_cfg->group[0].color_type){
            group1_len = MIXED_SCENE_INFO_BYTE + MIXED_SCENE_BT_UNIT_BYTE * p_scene_cfg->group[0].unit_num;
        }else if(DIMMER_CTRL_SCENE_COLOR_HSV == p_scene_cfg->group[0].color_type){
            group1_len = MIXED_SCENE_INFO_BYTE + MIXED_SCENE_HSV_UNIT_BYTE * p_scene_cfg->group[0].unit_num;
        }
    }else{
        group1_len = MIXED_SCENE_INFO_BYTE - 1;
    }

    if(p_scene_cfg->group[1].sw != 0){
        if(DIMMER_CTRL_SCENE_WHITE_B == p_scene_cfg->group[1].color_type){
            group2_len = MIXED_SCENE_INFO_BYTE + MIXED_SCENE_B_UNIT_BYTE * p_scene_cfg->group[1].unit_num;
        }else if (DIMMER_CTRL_SCENE_WHITE_BT == p_scene_cfg->group[1].color_type){
            group2_len = MIXED_SCENE_INFO_BYTE + MIXED_SCENE_BT_UNIT_BYTE * p_scene_cfg->group[1].unit_num;
        }else if (DIMMER_CTRL_SCENE_COLOR_HSV == p_scene_cfg->group[1].color_type){
            group2_len = MIXED_SCENE_INFO_BYTE + MIXED_SCENE_HSV_UNIT_BYTE * p_scene_cfg->group[1].unit_num;
        }
    }else{
        group2_len = MIXED_SCENE_INFO_BYTE - 1;
    }

    len = MIXED_SCNE_HEAD_BYTE + group1_len + group2_len;
    TAL_PR_NOTICE("scene compose len=%d", len);
    *dp_data = (UCHAR_T *)tal_malloc(len);
    if(NULL == *dp_data){
        return OPRT_MALLOC_FAILED;
    }
    memset(*dp_data, 0, len);
    p_scene = *dp_data;

    p_scene[cur_len++] = p_scene_cfg->version;
    p_scene[cur_len++] = p_scene_cfg->id;

    for(idx = 0; idx < MIXED_SCENE_GROUP_MAX; idx++){
        if(cur_len > len){ //长度可能没超,但是不够下面赋值,导致下面赋值越界lxj
            tal_free(*dp_data);
            *dp_data = NULL;
            return OPRT_COM_ERROR;
        }
        if(p_scene_cfg->group[idx].sw != 0){
            p_scene[cur_len++] = p_scene_cfg->group[idx].sw;
            p_scene[cur_len++] = p_scene_cfg->group[idx].unit_num;
            p_scene[cur_len++] = p_scene_cfg->group[idx].color_type;
            for (i = 0; i < p_scene_cfg->group[idx].unit_num; i++) {
                // 使用 app_dimmer_mixed_scene_dp_anlysis 的关系, 反解DP
                if (p_scene_cfg->group[idx].unit[i].mode_id == DIMMER_SCENE_STATIC ||
                    p_scene_cfg->group[idx].unit[i].mode_id == DIMMER_SCENE_JUMP) {
                    times = 105 - p_scene_cfg->group[idx].unit[i].unit_times / 100;
                    speed = 105 - p_scene_cfg->group[idx].unit[i].speed_ms / 100;
                } else if (p_scene_cfg->group[idx].unit[i].mode_id == DIMMER_SCENE_SHADE) {
                    times = 110 - p_scene_cfg->group[idx].unit[i].unit_times / 100;
                    speed = times;
                } else {
                    times = 100 - (p_scene_cfg->group[idx].unit[i].unit_times - 100) / 49;
                    speed = times;
                }
                // TAL_PR_NOTICE("com time:%d,sp:%d", p_scene_cfg->group[idx].unit[i].unit_times, p_scene_cfg->group[idx].unit[i].speed_ms);
                // TAL_PR_NOTICE("cur_len=%d, times:%d, speed:%d",cur_len, times, speed);
                p_scene[cur_len++] = times;
                p_scene[cur_len++] = speed;
                p_scene[cur_len++] = p_scene_cfg->group[idx].unit[i].mode_id;
                if(DIMMER_CTRL_SCENE_WHITE_B == p_scene_cfg->group[idx].color_type){
                    //white b
                    p_scene[cur_len++] = (p_scene_cfg->group[idx].unit[i].hsvbt.bright >> 8) & 0xFF;
                    p_scene[cur_len++] = p_scene_cfg->group[idx].unit[i].hsvbt.bright & 0xFF;
                }else if(DIMMER_CTRL_SCENE_WHITE_BT == p_scene_cfg->group[idx].color_type){
                    //white b t
                    p_scene[cur_len++] = (p_scene_cfg->group[idx].unit[i].hsvbt.bright >> 8) & 0xFF;
                    p_scene[cur_len++] = p_scene_cfg->group[idx].unit[i].hsvbt.bright & 0xFF;
                    p_scene[cur_len++] = (p_scene_cfg->group[idx].unit[i].hsvbt.temper >> 8) & 0xFF;
                    p_scene[cur_len++] = p_scene_cfg->group[idx].unit[i].hsvbt.temper & 0xFF;
                }else if(DIMMER_CTRL_SCENE_COLOR_HSV == p_scene_cfg->group[idx].color_type){
                    //color
                    p_scene[cur_len++] = (p_scene_cfg->group[idx].unit[i].hsvbt.hue >> 8) & 0xFF;
                    p_scene[cur_len++] = p_scene_cfg->group[idx].unit[i].hsvbt.hue & 0xFF;
                    p_scene[cur_len++] = (p_scene_cfg->group[idx].unit[i].hsvbt.sat >> 8) & 0xFF;
                    p_scene[cur_len++] = p_scene_cfg->group[idx].unit[i].hsvbt.sat & 0xFF;
                    p_scene[cur_len++] = (p_scene_cfg->group[idx].unit[i].hsvbt.val >> 8) & 0xFF;
                    p_scene[cur_len++] = p_scene_cfg->group[idx].unit[i].hsvbt.val & 0xFF;
                }
            }
        }else{
            p_scene[cur_len++] = p_scene_cfg->group[idx].sw;
            p_scene[cur_len++] = p_scene_cfg->group[idx].unit_num;
        }
    }

    *dp_len = len;
    TAL_PR_NOTICE("scene_dp_compose dp_len:%d", len);
    return OPRT_OK;
}

#endif

#if defined(ENABLE_DIMMER_CANDLE_SCENE) && (ENABLE_DIMMER_CANDLE_SCENE)

/**
 * @brief       解析烛光场景dp数据
 *
 * @param[in]   p_dp
 * @param[in]   dp_len
 * @param[out]  p_scene_cfg
 * 
 * @return success OPRT_OK, other error codes refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_candle_scene_dp_anlysis(IN UCHAR_T *p_dp, IN UINT_T dp_len, OUT APP_DIMMER_CANDLE_SCENE_CTRL_T *p_candle_scene_cfg)
{
    //scene dp:   mode_id  max_bight    min_bright     speed   h  s  v  b  t) * n   (n = 1~8)
    //dp len:       1           1           1            1     2  1  1  2  2 

    CHAR_T SceneData[SCENE_STR_MAX_LENGTH + 1] = {0};
    CHAR_T *pSceneData = NULL;
    UCHAR_T *p_dp_buf = NULL;
    CHAR_T unit = 0;
    USHORT_T temp_h = 0;
    USHORT_T temp_s = 0;
    USHORT_T temp_v = 0;
    USHORT_T temp_b = 0;
    USHORT_T temp_t = 0;
    UCHAR_T last_mode = 0;
    UCHAR_T temp_buf[CANDLE_SCENE_MAX_LENGTH] = {0};

    UCHAR_T i = 0;
    UCHAR_T buf_len = 0;
    UCHAR_T *data_buf = NULL;

    UCHAR_T *p_candle_src = NULL;

    if (NULL == p_dp || NULL == p_candle_scene_cfg) {
        return OPRT_INVALID_PARM;
    }

    if ((dp_len < CANDLE_SCENE_MIN_LENGTH) || (dp_len > CANDLE_SCENE_MAX_LENGTH)) {
        return OPRT_INVALID_PARM;
    }

    APP_DIMMER_CANDLE_SCENE_CFG_T *p_candle_cfg = (APP_DIMMER_CANDLE_SCENE_CFG_T *)&p_candle_scene_cfg->candle_cfg;
    APP_DIMMER_SCENE_CFG_T *p_scene_cfg = (APP_DIMMER_SCENE_CFG_T *)&p_candle_scene_cfg->scene_cfg;

    APP_DIMMER_CANDLE_SCENE_CFG_T *p_last_candle_cfg = (APP_DIMMER_CANDLE_SCENE_CFG_T *)tal_malloc(sizeof(APP_DIMMER_CANDLE_SCENE_CFG_T));
    if(NULL == p_last_candle_cfg){
        return OPRT_MALLOC_FAILED;
    }
    memset(p_last_candle_cfg, 0, sizeof(APP_DIMMER_CANDLE_SCENE_CFG_T));

    app_dimmer_get_candle_scene_data(p_last_candle_cfg);

    memset(temp_buf, 0, CANDLE_SCENE_MAX_LENGTH);
    memcpy(temp_buf, p_last_candle_cfg->src_data, CANDLE_SCENE_MAX_LENGTH);

    memcpy(p_candle_cfg, p_last_candle_cfg, sizeof(APP_DIMMER_CANDLE_SCENE_CFG_T));
    memset(p_candle_cfg->src_data, 0, CANDLE_SCENE_MAX_LENGTH);
    memcpy(p_candle_cfg->src_data, p_dp, dp_len);
    p_candle_cfg->src_data_len = dp_len;

    last_mode = p_last_candle_cfg->mode;
    tal_free(p_last_candle_cfg);
    p_last_candle_cfg = NULL;

    p_candle_cfg->mode = p_dp[0];
    if (p_candle_cfg->mode == SCENE_CANDLE_MODE_CLOSE && last_mode != SCENE_CANDLE_MODE_CLOSE){
        if(last_mode == SCENE_CANDLE_MODE_NEW){
            memset(temp_buf, 0, CANDLE_SCENE_MAX_LENGTH);
            memcpy(temp_buf, p_dp, dp_len);
        }
        sprintf(SceneData,"%02x%02x%02x%02x",250,temp_buf[3],temp_buf[3],DIMMER_SCENE_STATIC);
        if (last_mode == SCENE_CANDLE_MODE_COLOR) {
            temp_h = (temp_buf[4] << 8) + temp_buf[5];
            temp_s = temp_buf[6] * 10;
            if(p_candle_cfg->max_bright == 0){
                p_candle_cfg->max_bright = 1;
            }
            temp_v = p_candle_cfg->max_bright*10;
        } else {
            if(p_candle_cfg->max_bright == 0){
                p_candle_cfg->max_bright = 1;
            }
            temp_b = p_candle_cfg->max_bright*10;
            temp_t = temp_buf[7]*10;
        }
        sprintf(SceneData+8,"%04x%04x%04x%04x%04x",temp_h,temp_s,temp_v,temp_b,temp_t);
    } else if (p_candle_cfg->mode != SCENE_CANDLE_MODE_CLOSE) {
        if(p_candle_cfg->mode != SCENE_CANDLE_MODE_NEW){
            memset(temp_buf, 0, CANDLE_SCENE_MAX_LENGTH);
            memcpy(temp_buf, p_dp, dp_len);
            sprintf(SceneData,"%02x%02x%02x%02x",250,temp_buf[3],temp_buf[3],DIMMER_SCENE_CANDLE);
            if (p_candle_cfg->mode == 1) {
                temp_h = (temp_buf[4] << 8) + temp_buf[5];
                temp_s = temp_buf[6] * 10;
                temp_v = p_candle_cfg->min_bright*10;
            } else {
                temp_b = p_candle_cfg->min_bright*10;
                temp_t = temp_buf[7]*10;
            }
            sprintf(SceneData+8,"%04x%04x%04x%04x%04x",temp_h,temp_s,temp_v,temp_b,temp_t);
        }else{
            memset(temp_buf, 0, CANDLE_SCENE_MAX_LENGTH);
            memcpy(temp_buf, p_dp, dp_len);
            if((dp_len - 1 - 1) % 13 != 0){
                return OPRT_INVALID_PARM;
            }
            unit = (dp_len - 1 - 1) / 13; //dp_len = 1 + 1 + 13*unit
            pSceneData = SceneData;
            sprintf(pSceneData, "%02x", temp_buf[1]);
            pSceneData = pSceneData + 2;//跳过场景号
            p_dp_buf = &temp_buf[2];//跳过烛光模式和场景号
            for(int j=0; j < unit; j++){
                sprintf(pSceneData, "%02x%02x%02x", p_dp_buf[j*13], p_dp_buf[1+j*13], DIMMER_SCENE_CANDLE); // time_H, time_L, mode
                pSceneData = pSceneData + 6;
                temp_h = (p_dp_buf[3+j*13] << 8) + p_dp_buf[4+j*13];
                temp_s = (p_dp_buf[5+j*13] << 8) + p_dp_buf[6+j*13];
                temp_v = (p_dp_buf[7+j*13] << 8) + p_dp_buf[8+j*13];
                temp_b = (p_dp_buf[9+j*13] << 8) + p_dp_buf[10+j*13];
                temp_t = (p_dp_buf[11+j*13] << 8) + p_dp_buf[12+j*13];
                sprintf(pSceneData,"%04x%04x%04x%04x%04x",temp_h,temp_s,temp_v,temp_b,temp_t);
                pSceneData = pSceneData + 20;
            }
        }
    } else {
        return OPRT_COM_ERROR;
    }

    if(p_candle_cfg->mode != SCENE_CANDLE_MODE_NEW){
        p_candle_cfg->max_bright = temp_buf[1];
        p_candle_cfg->min_bright = temp_buf[2];
        p_candle_cfg->speed      = temp_buf[3];
        p_candle_cfg->random_h   = temp_buf[8];
        p_candle_cfg->random_st  = temp_buf[9]*10;
    }

    // 解析转化的场景数据
    if (NULL == SceneData || NULL == p_scene_cfg) {
        return OPRT_INVALID_PARM;
    }

    if ((strlen(SceneData) < SCENE_STR_MIN_LENGTH) || (strlen(SceneData) > SCENE_STR_MAX_LENGTH)) {
        return OPRT_INVALID_PARM;
    }

    buf_len = strlen(SceneData) / 2;
    p_scene_cfg->unit_num = (buf_len - SCNE_HEAD_BYTE) / SCENE_UNIT_BYTE;

    data_buf = tal_malloc(buf_len);
    if(NULL == data_buf){
        return OPRT_MALLOC_FAILED;
    }

    memset(data_buf, 0, buf_len);
    buf_len = tbs_math_str_to_hex_buf(SceneData, data_buf);
    p_scene_cfg->id = data_buf[0];

    for (i = 0; i < p_scene_cfg->unit_num; i++) {
        /* APP setting in constrast ,APP data is rang from 40~ 100 */
        /* attention:(105 - x) is attentin to make when the APP send the fastest speed 100, ucTimes isn't equal to
         * zeoro! */
        /* attention: APP send the times is equal to speed set ! */
        /* attention: times and speed unit:ms ! */
        p_scene_cfg->unit[i].unit_times = data_buf[SCENE_UNIT_BYTE * i + 1];
        p_scene_cfg->unit[i].speed_ms = data_buf[SCENE_UNIT_BYTE * i + 2];
        p_scene_cfg->unit[i].mode_id = data_buf[SCENE_UNIT_BYTE * i + 3];

        if (p_scene_cfg->unit[i].mode_id == DIMMER_SCENE_STATIC ||
            p_scene_cfg->unit[i].mode_id == DIMMER_SCENE_JUMP) {
            p_scene_cfg->unit[i].unit_times = (105 - p_scene_cfg->unit[i].unit_times) * 100;
            p_scene_cfg->unit[i].speed_ms = (105 - p_scene_cfg->unit[i].speed_ms) * 100;
        } else if (p_scene_cfg->unit[i].mode_id == DIMMER_SCENE_SHADE) {
            p_scene_cfg->unit[i].unit_times = (110 - p_scene_cfg->unit[i].unit_times) * 100;
            p_scene_cfg->unit[i].speed_ms = p_scene_cfg->unit[i].unit_times / 2;
        } else {
            p_scene_cfg->unit[i].unit_times = (100 - p_scene_cfg->unit[i].unit_times) * 49 + 100;
            p_scene_cfg->unit[i].speed_ms = p_scene_cfg->unit[i].unit_times / 2;
        }

        p_scene_cfg->unit[i].hsvbt.hue = ((USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 4]) << 8) & 0xff00;
        p_scene_cfg->unit[i].hsvbt.hue += (USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 5]) & 0x00ff;
        p_scene_cfg->unit[i].hsvbt.sat = ((USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 6]) << 8) & 0xff00;
        p_scene_cfg->unit[i].hsvbt.sat += (USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 7]) & 0x00ff;
        p_scene_cfg->unit[i].hsvbt.val = ((USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 8]) << 8) & 0xff00;
        p_scene_cfg->unit[i].hsvbt.val += (USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 9]) & 0x00ff;
        p_scene_cfg->unit[i].hsvbt.bright = ((USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 10]) << 8) & 0xff00;
        p_scene_cfg->unit[i].hsvbt.bright += (USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 11]) & 0x00ff;
        p_scene_cfg->unit[i].hsvbt.temper = ((USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 12]) << 8) & 0xff00;
        p_scene_cfg->unit[i].hsvbt.temper += (USHORT_T)(data_buf[SCENE_UNIT_BYTE * i + 13]) & 0x00ff;

        // 特殊处理：烛光的模式3，变化时间是2个字节，需要使用数据重组
        if (p_scene_cfg->unit[i].mode_id == DIMMER_SCENE_CANDLE) {
            if(p_candle_cfg->mode == SCENE_CANDLE_MODE_NEW) {
                p_candle_src = p_candle_cfg->src_data + 2;
                p_scene_cfg->unit[i].unit_times = (p_candle_src[i*13] << 8) + p_candle_src[1+i*13];
                if(p_scene_cfg->unit[i].unit_times < 50) {
                    p_scene_cfg->unit[i].unit_times = 50;
                }
                p_scene_cfg->unit[i].speed_ms = p_scene_cfg->unit[i].unit_times;
                p_scene_cfg->unit[i].mode_id = p_candle_src[2+i*13];
                if(p_scene_cfg->unit[i].mode_id >= DIMMER_SCENE_CANDLE) {
                    p_scene_cfg->unit[i].mode_id = DIMMER_SCENE_STATIC;
                }
            }
        }

        TAL_PR_DEBUG("scene analyse times[%d]:%d,speed:%d", i, p_scene_cfg->unit[i].unit_times, p_scene_cfg->unit[i].speed_ms);
        TAL_PR_DEBUG("hsvbt %d %d %d %d %d", p_scene_cfg->unit[i].hsvbt.hue, p_scene_cfg->unit[i].hsvbt.sat, \
                        p_scene_cfg->unit[i].hsvbt.val, p_scene_cfg->unit[i].hsvbt.bright,p_scene_cfg->unit[i].hsvbt.temper);
    }

    tal_free(data_buf);
    data_buf = NULL;

    return OPRT_OK;
}

#endif  // ENABLE_DIMMER_CANDLE_SCENE
#endif  // ENABLE_DIMMER_SCENE
