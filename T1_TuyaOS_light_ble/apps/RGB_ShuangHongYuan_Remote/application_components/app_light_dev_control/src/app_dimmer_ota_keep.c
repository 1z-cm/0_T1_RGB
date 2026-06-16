/**
 * @file app_dimmer_ota_keep.c
 * @author www.tuya.com
 * @version 0.1
 * @date 2023-04-20
 *
 * @copyright Copyright (c) tuya.inc 2023
 *
 */

#include "tal_log.h"
#include "tuya_app_config.h"
#include "tuya_cloud_types.h"
#include "ty_sys.h"
#include "tbs_light_color_converter.h"

#if (defined(ENABLE_DIMMER_OTA_KEEP) && (ENABLE_DIMMER_OTA_KEEP)) || \
    (defined(ENABLE_PIXELS_OTA_KEEP) && (ENABLE_PIXELS_OTA_KEEP))
#include "tkl_flash.h"
#include "tkl_pwm.h"
#include "tkl_pinmux.h"

#if defined(ENABLE_DIMMER_OTA_KEEP) && (ENABLE_DIMMER_OTA_KEEP)
#include "tdl_dimmer_manage.h"
#endif

#if defined(ENABLE_PIXELS_OTA_KEEP) && (ENABLE_PIXELS_OTA_KEEP)
#include "tdl_pixel_color_manage.h"
#include "tdd_pixel_type.h"
#endif

#include "app_dimmer_ota_keep.h"

/***********************************************************
************************macro define************************
***********************************************************/
#define OTA_KEEP_SAVE_MAGIC_CODE                0xA55A        // 0xA55A
#define OTA_KEEP_SAVE_MAGIC_CODE_V2             0x5459424C    // "TYBL"

#define OTA_BL_PWM_NUM_MAX                    5  //bootload 结构体定义谨慎修改

#if defined(ENABLE_PIXELS_OTA_KEEP) && (ENABLE_PIXELS_OTA_KEEP)
#define OTA_PWM_ID_INVALID            PIXEL_PWM_ID_INVALID
#elif defined(ENABLE_DIMMER_OTA_KEEP) && (ENABLE_DIMMER_OTA_KEEP)
#define OTA_PWM_ID_INVALID            DIMMER_PWM_ID_INVALID
#endif


#if defined(ENABLE_PIXELS_OTA_KEEP) && (ENABLE_PIXELS_OTA_KEEP)
#define OTA_PWM_NUM_MAX   PIXEL_PWM_NUM_MAX
#else
#define OTA_PWM_NUM_MAX   DIMMER_PWM_NUM_MAX
#endif

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef enum {
    LEVEL_LOW = 0,
    LEVEL_HIGH
}PWM_LEVEL_E;

typedef enum {
    TYPE_CW = 0,
    TYPE_CCT 
}OTA_CW_TYPE_E;

typedef struct{
    USHORT_T frequency;
    UCHAR_T channel_num;
    UCHAR_T pwm_channel_list[OTA_BL_PWM_NUM_MAX];
}OTA_PWM_INIT_T;

typedef struct{
    USHORT_T frequency;
    UCHAR_T channel_num;
    UCHAR_T active_level;
    UCHAR_T pwm_pin_list[OTA_BL_PWM_NUM_MAX];
}OTA_PWM_CFG_T;

typedef struct {
    UCHAR_T sda_pin;
    UCHAR_T scl_pin;
}OTA_I2C_PIN_T;

typedef union {
    OTA_PWM_CFG_T pwm_cfg;
    OTA_I2C_PIN_T  i2c_cfg;
} OTA_HARDWARE_CFG_U;

#pragma pack(1)
typedef struct {
    USHORT_T       magic_code;      //0xA55A
    UCHAR_T        chip_tp;                   
    UCHAR_T        ctrl_pin;                   
    UCHAR_T        ctrl_lv;                    
    UCHAR_T        ctrl_en;                     
    USHORT_T       duty_arr[OTA_BL_PWM_NUM_MAX];   // 占空比
    OTA_PWM_INIT_T pwm_init;        
    OTA_I2C_PIN_T  i2c_pin;        
    OTA_CW_TYPE_E  cw_type;         
    USHORT_T       dead_band;       // 死区
}OTA_KEEP_SAVE_T;
#pragma pack()

#pragma pack(push)
#pragma pack(4)

/* PWM */
typedef enum {
    PWM_MODE_NORMAL = 0,
    PWM_MODE_MUTEX
}PWM_MODE;

typedef struct {
    UCHAR_T io;
    UCHAR_T duty;
    UINT_T freq;
}PWM_NORMAL;

typedef struct {
    UCHAR_T  io;
    UCHAR_T  duty;
    UINT_T freq;
    UINT_T dead_band;
}PWM_MUTEX;

typedef struct {
    PWM_MODE mode;
    union {
        PWM_NORMAL normal;
        PWM_MUTEX mut;
    };
}PWM_ONGOING;

/* GPIO */
typedef enum  {
    BL_GPIO_OUTPUT,
    BL_GPIO_OUTPUT_PP,
    BL_GPIO_OUTPUT_OD,
}GPIO_OUTPUT_MODE;

/* Should be output mode */
typedef struct  {
    UCHAR_T io;
    UCHAR_T level;
    UCHAR_T output_mode;    /* @ref: enum gpio_output_mode */
    UCHAR_T padding;
}GPIO_ONGOING;

typedef struct  {
    UINT_T magic;         /* Magic: "TYBL" */
    UINT_T pwm_data_len;
    UINT_T gpio_data_len;
}PERIP_HEADER;

#pragma pack(pop)

typedef UCHAR_T OTA_DRIVER_TYPE_E;
#define OTA_DRIVER_PWM_CW   0
#define OTA_DRIVER_PWM_CCT  1
#define OTA_DRIVER_IIC      2

/***********************************************************
********************function declaration********************
***********************************************************/
#if defined(ENABLE_DIMMER_OTA_KEEP) && (ENABLE_DIMMER_OTA_KEEP)
STATIC DIMMER_CHIP_TYPE_E     sg_chip_type  = DIMMER_CHIP_PWM;
#endif
STATIC OTA_DRIVER_TYPE_E  sg_drv_type = OTA_DRIVER_PWM_CW;
STATIC OTA_HARDWARE_CFG_U  sg_hard_cfg; 
STATIC LIGHT_SWITCH_PIN_CFG_T sg_ctrl_pin;
STATIC BOOL_T sg_is_init = FALSE;

/***********************************************************
***********************variable define**********************
***********************************************************/

STATIC TUYA_PWM_NUM_E __app_ota_find_pwm_channel_id(UCHAR_T pin)
{
    INT32_T pwm_id = OPRT_NOT_SUPPORTED;

    pwm_id = tkl_io_pin_to_func((UINT32_T)pin, TUYA_IO_TYPE_PWM);
    if(OPRT_NOT_SUPPORTED == pwm_id) {
        #if defined(LIGHT_PRRODUCT_PIXELS) && (LIGHT_PRRODUCT_PIXELS)
        return PIXEL_PWM_ID_INVALID;
        #else
        return DIMMER_PWM_ID_INVALID;
        #endif
    }

    return pwm_id;
}

STATIC VOID_T __app_ota_keep_get_pwm_init_infor(IN UCHAR_T *p_pwm_pin, UCHAR_T num, OUT OTA_PWM_CFG_T *p_keep_pwm_cfg)
{
    UCHAR_T i = 0, cnt = 0; 

    if(NULL == p_pwm_pin || 0 == num || NULL == p_keep_pwm_cfg) {
        return;
    }

    for(i = 0; i< num; i++) {
        if(OTA_PWM_ID_INVALID != p_pwm_pin[i]) {
            p_keep_pwm_cfg->pwm_pin_list[cnt] = p_pwm_pin[i];
            cnt++;
        }
    }

    p_keep_pwm_cfg->channel_num = cnt;

    return;
}

STATIC OPERATE_RET __app_ota_keep_get_curr_pwm_duty(OUT USHORT_T *p_duty_arr)
{
    OPERATE_RET rt = OPRT_OK;  
    TUYA_PWM_BASE_CFG_T pwm_cfg;
    UCHAR_T i = 0, cnt = 0; 
    UCHAR_T pwm_channel = OTA_PWM_ID_INVALID;

    if(NULL == p_duty_arr) {
        return OPRT_INVALID_PARM;
    }

    for(i = 0; i< OTA_PWM_NUM_MAX; i++) {
        if(OTA_PWM_ID_INVALID != sg_hard_cfg.pwm_cfg.pwm_pin_list[i]) {
            pwm_cfg.duty = 0;
            pwm_channel = __app_ota_find_pwm_channel_id(sg_hard_cfg.pwm_cfg.pwm_pin_list[i]);
            TUYA_CALL_ERR_LOG(tkl_pwm_info_get(pwm_channel, &pwm_cfg));
            //bootloader的占空比是0-1000，这里转换一下占空比
            p_duty_arr[cnt] = pwm_cfg.duty / 10;
            cnt++;
        }
    }

    return OPRT_OK;
}

STATIC OPERATE_RET __app_dimmer_ota_keep_get_save_infor(BOOL_T switch_state, OUT OTA_KEEP_SAVE_T *p_save)
{
    if(NULL == p_save) {
        return OPRT_INVALID_PARM;
    }

    p_save->magic_code = OTA_KEEP_SAVE_MAGIC_CODE;

    p_save->ctrl_en    = sg_ctrl_pin.enable;
    p_save->ctrl_pin   = sg_ctrl_pin.pin;
    if(p_save->ctrl_en) {
        p_save->ctrl_lv = (TRUE == switch_state) ? (sg_ctrl_pin.active_lv) : (!sg_ctrl_pin.active_lv);
    }
#if defined(ENABLE_DIMMER_OTA_KEEP) && (ENABLE_DIMMER_OTA_KEEP)
    p_save->chip_tp    = sg_chip_type;
#else 
    p_save->chip_tp    = 0; //只有PWM
#endif

    if(OTA_DRIVER_PWM_CW == sg_drv_type || OTA_DRIVER_PWM_CCT == sg_drv_type) {
        p_save->cw_type = (OTA_DRIVER_PWM_CCT == sg_drv_type) ? TYPE_CCT : TYPE_CW;
        p_save->pwm_init.frequency = sg_hard_cfg.pwm_cfg.frequency;
        p_save->pwm_init.channel_num = sg_hard_cfg.pwm_cfg.channel_num;
        for(UCHAR_T i = 0; i < OTA_PWM_NUM_MAX; i++) {
            p_save->pwm_init.pwm_channel_list[i] = __app_ota_find_pwm_channel_id(sg_hard_cfg.pwm_cfg.pwm_pin_list[i]);
        }
        __app_ota_keep_get_curr_pwm_duty(p_save->duty_arr);
    }else if(OTA_DRIVER_IIC == sg_drv_type){
        p_save->i2c_pin.scl_pin = sg_hard_cfg.i2c_cfg.scl_pin;
        p_save->i2c_pin.sda_pin = sg_hard_cfg.i2c_cfg.sda_pin;
    }else {
        return OPRT_COM_ERROR;
    }

    return OPRT_OK;
}

/**
 * @brief    全彩灯光保持功能所需的数据写入
 *
 * @param[out] pwm_data : pwm数据
 * @param[out] cnt : pwm数据个数
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET __ota_pwm_vaild_data_get(PWM_ONGOING *pwm_data, UCHAR_T *cnt)
{
    OPERATE_RET rt = OPRT_OK;
    UCHAR_T i = 0;
    LIGHT_DEV_TP_E dev_type = LIGHT_RGBCW_BIT;
    TUYA_PWM_BASE_CFG_T pwm_base_cfg = {0};
    UCHAR_T pwm_valid_cnt = 0;
    BOOL_T is_ch_valid = FALSE;
    BOOL_T is_active_level = FALSE;
    BOOL_T is_cw_way = FALSE;
    BOOL_T is_cw_driver = FALSE;
    BOOL_T is_cw_ch = FALSE;
    UCHAR_T pwm_channel = OTA_PWM_ID_INVALID;

    if((NULL == pwm_data) || (NULL == cnt)) {
        return OPRT_INVALID_PARM;
    }

    TUYA_CALL_ERR_RETURN(tbs_light_get_dev_tp(LIGHT_DEV_NAME, &dev_type));

    for(i = 0; i < OTA_PWM_NUM_MAX; i++) {
        is_ch_valid = (OTA_PWM_ID_INVALID != sg_hard_cfg.pwm_cfg.pwm_pin_list[i]);
        if(is_ch_valid) {
            is_active_level = sg_hard_cfg.pwm_cfg.active_level;
            is_cw_way = ((dev_type & LIGHT_CW_BIT) || (dev_type & LIGHT_RGBCW_BIT));
            is_cw_driver = (OTA_DRIVER_PWM_CW == sg_drv_type);
            is_cw_ch = ((COLOR_CH_IDX_COLD == i) || (COLOR_CH_IDX_WARM == i));
            pwm_channel = __app_ota_find_pwm_channel_id(sg_hard_cfg.pwm_cfg.pwm_pin_list[i]);
            tkl_pwm_info_get(pwm_channel, &pwm_base_cfg);

            if(is_active_level && is_cw_way && is_cw_driver && is_cw_ch) {
                pwm_data[pwm_valid_cnt].mode = PWM_MODE_MUTEX;
            } else {
                pwm_data[pwm_valid_cnt].mode = PWM_MODE_NORMAL;
            }
            pwm_data[pwm_valid_cnt].normal.io = sg_hard_cfg.pwm_cfg.pwm_pin_list[i];
            pwm_data[pwm_valid_cnt].normal.duty = (UCHAR_T)((pwm_base_cfg.duty + 50) / 100.0);        //万分度转化为百分度，带四舍五入
            pwm_data[pwm_valid_cnt].normal.freq = pwm_base_cfg.frequency;
            pwm_valid_cnt++;
        }
    }

    *cnt = pwm_valid_cnt;
   
    return OPRT_OK;
}

/**
 * @brief    全彩灯光保持功能所需的数据写入(新结构)
 *
 * @param[in] : switch_state : 总控开关
 * @param[out] : p_save : 保存的数据
 * @param[out] : data_len : 保存数据的长度
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
STATIC OPERATE_RET __app_dimmer_ota_keep_get_save_infor_v2(BOOL_T switch_state, OUT UCHAR_T **p_save, OUT UCHAR_T *data_len)
{
    OPERATE_RET rt = OPRT_OK;
    UCHAR_T i = 0;
    PERIP_HEADER header = {0};
    UINT_T logic_sum = 0;
    UINT_T data_size = 0;
    UCHAR_T pwm_valid_cnt = 0;
    PWM_ONGOING pwm_data[OTA_BL_PWM_NUM_MAX] = {0};
    GPIO_ONGOING gpio_data = {0};

    if(NULL == data_len) {
        return OPRT_INVALID_PARM;
    }

    header.magic= OTA_KEEP_SAVE_MAGIC_CODE_V2;

    if(OTA_DRIVER_PWM_CW == sg_drv_type || OTA_DRIVER_PWM_CCT == sg_drv_type) {
        // pwm data
        TUYA_CALL_ERR_RETURN(__ota_pwm_vaild_data_get(pwm_data, &pwm_valid_cnt));

        header.pwm_data_len = pwm_valid_cnt * SIZEOF(PWM_ONGOING);
        
        // gpio data
        if(sg_ctrl_pin.enable) {
            header.gpio_data_len = 1 * SIZEOF(GPIO_ONGOING);
            gpio_data.io = sg_ctrl_pin.pin;
            gpio_data.level = (TRUE == switch_state) ? (sg_ctrl_pin.active_lv) : (!sg_ctrl_pin.active_lv);
            gpio_data.output_mode = BL_GPIO_OUTPUT_PP;
        } else {
            header.gpio_data_len = 0;
        }

        // total data
        data_size = SIZEOF(PERIP_HEADER) + header.pwm_data_len + header.gpio_data_len + SIZEOF(UINT_T);

        *p_save = (UCHAR_T *)malloc(data_size);
        if(NULL == *p_save) {
            return OPRT_MALLOC_FAILED;
        }

        memset(*p_save, 0, data_size);
        memcpy(*p_save, &header, SIZEOF(PERIP_HEADER));
        if(header.pwm_data_len > 0) {
            memcpy(*p_save + SIZEOF(PERIP_HEADER), pwm_data, header.pwm_data_len);
        }
        if(header.gpio_data_len > 0) {
            memcpy(*p_save + SIZEOF(PERIP_HEADER) + header.pwm_data_len, (UCHAR_T *)&gpio_data, header.gpio_data_len);
        }

        for(i = 0; i < data_size - SIZEOF(UINT_T); i++) {
            logic_sum += (*p_save)[i];
        }

        (*p_save)[data_size - 4] = logic_sum & 0xFF;
        (*p_save)[data_size - 3] = (logic_sum >> 8) & 0xFF;
        (*p_save)[data_size - 2] = (logic_sum >> 16) & 0xFF;
        (*p_save)[data_size - 1] = (logic_sum >> 24) & 0xFF;
        
        *data_len = data_size;
    } else {
        return OPRT_COM_ERROR;
    }

    return OPRT_OK;
}

/**
 * @brief    固件升级时全彩灯光保持功能初始化
 *
 * @param[in] : p_switch_pin : 总控引脚配置
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_ota_keep_init(LIGHT_SWITCH_PIN_CFG_T *p_switch_pin)
{
    OPERATE_RET rt = OPRT_OK;
#if defined(ENABLE_DIMMER_OTA_KEEP) && (ENABLE_DIMMER_OTA_KEEP)
    TDL_DIMMER_HANDLE drv_hdl = NULL;
#endif

#if defined(ENABLE_PIXELS_OTA_KEEP) && (ENABLE_PIXELS_OTA_KEEP)
    PIXEL_HANDLE_T  drv_hdl = NULL;
#endif

    if(TRUE == sg_is_init) {
        TAL_PR_NOTICE("is init already");
        return OPRT_OK;
    }

    memset(&sg_hard_cfg.pwm_cfg.pwm_pin_list, OTA_PWM_ID_INVALID, SIZEOF(sg_hard_cfg.pwm_cfg.pwm_pin_list));
#if defined(ENABLE_DIMMER_OTA_KEEP) && (ENABLE_DIMMER_OTA_KEEP)
    TUYA_CALL_ERR_RETURN(tdl_dimmer_find(LIGHT_DEV_NAME, &drv_hdl));
    TUYA_CALL_ERR_RETURN(tdl_dimmer_config(drv_hdl, DIMMER_CMD_GET_CHIP_TYPE, &sg_chip_type));
    TUYA_CALL_ERR_RETURN(tdl_dimmer_config(drv_hdl, DIMMER_CMD_GET_DRV_TYPE, &sg_drv_type));
    if (DIMMER_DRIVER_PWM_CW == sg_drv_type ) {
        sg_drv_type = OTA_DRIVER_PWM_CW;
    } else if (DIMMER_DRIVER_PWM_CCT == sg_drv_type) {
        sg_drv_type = OTA_DRIVER_PWM_CCT;
    } else if (DIMMER_DRIVER_IIC == sg_drv_type) {
        sg_drv_type = OTA_DRIVER_IIC;
    }
    DIMMER_HARDWARE_CFG_U hard_cfg = {0};
    TUYA_CALL_ERR_RETURN(tdl_dimmer_config(drv_hdl, DIMMER_CMD_GET_HARDWARE_CFG, &hard_cfg));
    if (OTA_DRIVER_PWM_CW == sg_drv_type || OTA_DRIVER_PWM_CCT == sg_drv_type) {
        sg_hard_cfg.pwm_cfg.frequency = hard_cfg.pwm_cfg.pwm_freq;
        sg_hard_cfg.pwm_cfg.active_level = hard_cfg.pwm_cfg.active_level;
        __app_ota_keep_get_pwm_init_infor((UCHAR_T *)&hard_cfg.pwm_cfg.pwm_pin_arr, OTA_PWM_NUM_MAX, &sg_hard_cfg.pwm_cfg);
    } else if (OTA_DRIVER_IIC == sg_drv_type) {
        sg_hard_cfg.i2c_cfg.scl_pin = hard_cfg.i2c_cfg.scl;
        sg_hard_cfg.i2c_cfg.sda_pin = hard_cfg.i2c_cfg.sda;
    } else {
        TAL_PR_ERR("not support %d", sg_drv_type);
        return OPRT_COM_ERROR;
    }
#endif

#if defined(ENABLE_PIXELS_OTA_KEEP) && (ENABLE_PIXELS_OTA_KEEP)
    TUYA_CALL_ERR_RETURN(tdl_pixel_dev_find(LIGHT_DEV_NAME, &drv_hdl));
    sg_drv_type = OTA_DRIVER_PWM_CW;
    PIXEL_PWM_CFG_T hard_cfg = {0};
    rt = tdl_pixel_dev_config(drv_hdl, PIXEL_DEV_CMD_GET_PWM_HARDWARE_CFG, &hard_cfg);
    if (OPRT_OK != rt) {
        TAL_PR_NOTICE("pixel not get pwm cfg");
    } else {
        sg_hard_cfg.pwm_cfg.frequency = hard_cfg.pwm_freq;
        __app_ota_keep_get_pwm_init_infor((UCHAR_T *)&hard_cfg.pwm_pin_arr, OTA_PWM_NUM_MAX, &sg_hard_cfg.pwm_cfg);
    }
    
#endif

    if(p_switch_pin) {
        memcpy(&sg_ctrl_pin, p_switch_pin, SIZEOF(LIGHT_SWITCH_PIN_CFG_T));
    }else {
        sg_ctrl_pin.enable = 0;
        sg_ctrl_pin.pin   = OTA_KEEP_PIN_INVALID;
    }

    sg_is_init = TRUE;

    return OPRT_OK;
}

/**
 * @brief    全彩灯光保持功能所需的数据写入
 *
 * @param[in] : switch_state : 总控开关
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_ota_keep_save_infor(BOOL_T switch_state)
{
    OPERATE_RET rt = OPRT_OK;
    UCHAR_T data_len = 0;
    UCHAR_T *p_save_infor = NULL;

    if((!strcmp(TARGET_PLATFORM, "T1")) || (!strcmp(TARGET_PLATFORM, "T3"))) {
        rt = __app_dimmer_ota_keep_get_save_infor_v2(switch_state, &p_save_infor, &data_len);
        if(OPRT_OK != rt) {
            tal_free(p_save_infor), p_save_infor = NULL;
            return rt;
        }
    } else {
        data_len = SIZEOF(OTA_KEEP_SAVE_T);
        p_save_infor = tal_malloc(data_len);
        if(NULL == p_save_infor) {
            return OPRT_MALLOC_FAILED;
        }
        memset(p_save_infor, 0x00, data_len);

        rt = __app_dimmer_ota_keep_get_save_infor(switch_state, (OTA_KEEP_SAVE_T *)p_save_infor);
        if(OPRT_OK != rt) {
            tal_free(p_save_infor), p_save_infor = NULL;
            return rt;
        }
    }

    rt = tkl_flash_erase(LIGHT_OTA_KEEP_SAVE_ADDR, DIMMER_OTA_KEEP_SAVE_SIZE);
    if(OPRT_OK != rt) {
        tal_free(p_save_infor), p_save_infor = NULL;
        return rt;
    }
    rt = tkl_flash_write(LIGHT_OTA_KEEP_SAVE_ADDR, (UCHAR_T *)p_save_infor, data_len);
    tal_free(p_save_infor), p_save_infor = NULL;
    return rt;
}

#endif