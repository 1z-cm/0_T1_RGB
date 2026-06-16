/**
 * @file app_dimmer_scene_method.c
 * @author www.tuya.com
 * @brief app_dimmer_scene_method module is used to 管理在油漆桶模式下对灯带上色的各种方式
 * @version 0.1
 * @date 2022-07-07
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */
#include "ty_sys.h"
#include "tuya_app_config.h"
#include "tdu_light_types.h"
#include "tbl_light_storage.h"

#if defined(ENABLE_DIMMER_SCENE) && (ENABLE_DIMMER_SCENE)
#include "app_dimmer_scene.h"
#include "app_dimmer_scene_method.h"

#if (defined (ENABLE_LIGHT_IR) && (ENABLE_LIGHT_IR)) || \
    (defined (ENABLE_LIGHT_BUTTON) && (ENABLE_LIGHT_BUTTON))

#define FLASH_KEY_LIG_SCENE_SPEED_DATA       "scene_speed"

//判断速度flash中是否有数据，如果没有，在在没有写入数据前不再读数据，直接返回失败
STATIC BOOL_T app_dimmer_scene_speed_flash_save_flag = TRUE;
STATIC TIMER_ID app_dimmer_scene_speed_auto_save_timer = NULL;

LIGHT_SCENE_SPEED_SAVE_T app_dimmer_scene_speed_save_data = {0};
STATIC SCENE_METHOD_CTRL_T sg_scene_method_ctrl = {0};

/**
 * @brief: scene data auto write cb
 * @param {none}
 * @attention: this function write scene data.
 * @retval: none
 */
STATIC VOID __app_dimmer_scene_speed_data_auto_save_cb(TIMER_ID timer_id, VOID_T *arg)
{
    LIGHT_SCENE_SPEED_SAVE_T temp_data;
    OPERATE_RET ret = -1;
    temp_data.SceneSpeed = app_dimmer_scene_speed_save_data.SceneSpeed;
    
    TAL_PR_DEBUG("------------usdata:%d",temp_data.SceneSpeed);
    
    ret = tbl_light_write_data(FLASH_KEY_LIG_SCENE_SPEED_DATA, temp_data.SceneByte, SIZEOF(USHORT_T));
    if (OPRT_OK != ret) {
        TAL_PR_ERR("light scene speed data write err %d!", ret);
    }

    app_dimmer_scene_speed_flash_save_flag = TRUE;
}

/**
 * @brief: scene speed data write
 * @param {none}
 * @attention: this function write scene speed data.
 * @retval: none
 */
OPERATE_RET app_dimmer_scene_write_speed_data(IN USHORT_T data)
{
    STATIC BOOL_T bSceneSpeedTimerInit = FALSE;

    if(!bSceneSpeedTimerInit){
        tal_sw_timer_create(__app_dimmer_scene_speed_data_auto_save_cb, NULL, &app_dimmer_scene_speed_auto_save_timer);
        bSceneSpeedTimerInit = TRUE;
    }
    TAL_PR_DEBUG("----data:%d",data);
    app_dimmer_scene_speed_save_data.SceneSpeed = data;

    tal_sw_timer_start(app_dimmer_scene_speed_auto_save_timer, 5000, TAL_TIMER_ONCE);

    return OPRT_OK;
}

/**
 * @brief: scene speed data read
 * @param {none}
 * @attention: this function read scene speed data.
 * @retval: none
 */
OPERATE_RET app_dimmer_scene_read_speed_data(OUT USHORT_T *data)
{
    INT_T ret = -1;
    LIGHT_SCENE_SPEED_SAVE_T temp_data = {0};

    if(app_dimmer_scene_speed_flash_save_flag == FALSE) {
        return OPRT_COM_ERROR;
    }

    ret = tbl_light_read_data(FLASH_KEY_LIG_SCENE_SPEED_DATA, (UCHAR_T *)&temp_data.SceneByte, SIZEOF(USHORT_T));
    if (SIZEOF(USHORT_T) != ret) {
        TAL_PR_ERR("light local scene speed read error %d!", ret);
        app_dimmer_scene_speed_flash_save_flag = FALSE;
        return OPRT_COM_ERROR;
    }

    *data = temp_data.SceneSpeed;

    TAL_PR_DEBUG("light scene speed read ok! %d", temp_data.SceneSpeed);
    return OPRT_OK;
}

/**
 * @brief: get scene speed
 * @param {none}
 * @attention: this function read scene speed data.
 * @retval: none
 */
OPERATE_RET app_dimmer_scene_method_get_current_speed(OUT USHORT_T *speed)
{
    OPERATE_RET ret = -1;
    USHORT_T cur_speed =0;

    if(NULL == speed) {
        return OPRT_INVALID_PARM;
    }

    ret = app_dimmer_scene_read_speed_data(&cur_speed);
    if(OPRT_OK != ret) {
        return OPRT_COM_ERROR;
    }

    *speed = cur_speed;

    return OPRT_OK;
}

/**
 * @brief: scene speed data earse
 * @param {none}
 * @attention: this function earse scene data.
 * @retval: none
 */
OPERATE_RET app_dimmer_scene_speed_data_erase(VOID)
{
    OPERATE_RET ret = -1;

    ret = tbl_light_erase_data(FLASH_KEY_LIG_SCENE_SPEED_DATA);
    if(OPRT_OK != ret) {
        TAL_PR_ERR("scene speed earse error:%d",ret);
        return OPRT_COM_ERROR;
    }
    return OPRT_OK;
}

/**
* @brief 场景方法初始化
*
* @param[in] mode
* @param[in] speed 
* @return 场景速度百分比
*/
VOID_T app_dimmer_scene_method_param_init(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    STATIC BOOL_T isAlreadyFlag = FALSE;
    UCHAR_T step_cnt = 0;

    if(!isAlreadyFlag) {
        sg_scene_method_ctrl.val_max =  1000 * (((12 - sg_scene_method_ctrl.scene_ratio) > 10)? 10:(12 - sg_scene_method_ctrl.scene_ratio));//max 10s
        sg_scene_method_ctrl.val_min =  150 * (((12 - sg_scene_method_ctrl.scene_ratio) > 10)? 10:(12 - sg_scene_method_ctrl.scene_ratio)); //min:1.5s
        step_cnt =  100 / sg_scene_method_ctrl.val_pct;
        sg_scene_method_ctrl.val_step =  (sg_scene_method_ctrl.val_max - sg_scene_method_ctrl.val_min)/step_cnt;

        rt = app_dimmer_scene_method_get_current_speed(&sg_scene_method_ctrl.val_cur);
        if(OPRT_OK != rt) {
            sg_scene_method_ctrl.val_cur = 0.7 * (sg_scene_method_ctrl.val_max - sg_scene_method_ctrl.val_min);        //默认值70%速度
            app_dimmer_scene_write_speed_data(sg_scene_method_ctrl.val_cur);
        }
        sg_scene_method_ctrl.step_index = (sg_scene_method_ctrl.val_cur - sg_scene_method_ctrl.val_min) / sg_scene_method_ctrl.val_step;
    }
    TAL_PR_NOTICE("val_cur:%d, val_max:%d, val_min:%d, ratio:%d, step:%d, step_cnt:%d, index:%d",
                        sg_scene_method_ctrl.val_cur, sg_scene_method_ctrl.val_max, sg_scene_method_ctrl.val_min,
                        sg_scene_method_ctrl.scene_ratio, sg_scene_method_ctrl.val_step, step_cnt, sg_scene_method_ctrl.step_index);

    isAlreadyFlag = TRUE;
}

/**
 * @brief        获取下一个步进速度
 *             1. 速度范围：1.5s ~ 10s
 * 
 * @param[in]    cmd: DIMMER_SCENE_SPEED_ADD: 加速
 * @param[in]    cmd: DIMMER_SCENE_SPEED_SET: 设置
 * 
 * @return       下一个步进速度
 */
USHORT_T app_dimmer_scene_method_get_next_step_speed(DIMMER_SCENE_SPEED_CMD cmd)
{
    if(cmd > DIMMER_SCENE_SPEED_LOOP) {
        return sg_scene_method_ctrl.val_cur;
    }

    if(DIMMER_SCENE_SPEED_LOOP == cmd) {
        if(sg_scene_method_ctrl.val_cur <= sg_scene_method_ctrl.val_min){
            sg_scene_method_ctrl.step_index = (sg_scene_method_ctrl.val_max - sg_scene_method_ctrl.val_min) / sg_scene_method_ctrl.val_step;
        }else{
            if(sg_scene_method_ctrl.step_index > 0){
                sg_scene_method_ctrl.step_index--;
            } else {
                sg_scene_method_ctrl.step_index = (sg_scene_method_ctrl.val_max - sg_scene_method_ctrl.val_min) / sg_scene_method_ctrl.val_step;
            }
        }
    } else if(DIMMER_SCENE_SPEED_ADD == cmd) {
        if(sg_scene_method_ctrl.val_cur <= sg_scene_method_ctrl.val_min){
            sg_scene_method_ctrl.step_index = 0;
        }else{
            if(sg_scene_method_ctrl.step_index > 0){
                sg_scene_method_ctrl.step_index--;
            } else {
                sg_scene_method_ctrl.step_index = 0;
            }
        }
    } else {
        if(sg_scene_method_ctrl.val_cur >= sg_scene_method_ctrl.val_max){
            sg_scene_method_ctrl.step_index = (sg_scene_method_ctrl.val_max - sg_scene_method_ctrl.val_min) / sg_scene_method_ctrl.val_step;
        }else{
            sg_scene_method_ctrl.step_index++;
        }
    }
    sg_scene_method_ctrl.val_cur = sg_scene_method_ctrl.val_min + sg_scene_method_ctrl.step_index * sg_scene_method_ctrl.val_step;

    TAL_PR_DEBUG("after cmd:%d, val_cur:%d, val_max:%d, val_min:%d, ratio:%d, step:%d, step_cnt:%d, index:%d", 
                        cmd, sg_scene_method_ctrl.val_cur, sg_scene_method_ctrl.val_max, sg_scene_method_ctrl.val_min, 
                        sg_scene_method_ctrl.scene_ratio, sg_scene_method_ctrl.val_step, 
                        (sg_scene_method_ctrl.val_max - sg_scene_method_ctrl.val_min)/sg_scene_method_ctrl.val_step, sg_scene_method_ctrl.step_index);

    return sg_scene_method_ctrl.val_cur;
}

/**
 * @brief        获取当前速度百分比
 * 
 * @param[in]    null
 * 
 * @return       当前速度百分比
 */
UCHAR_T app_dimmer_scene_method_get_current_speed_precent(VOID_T)
{
    return (sg_scene_method_ctrl.val_cur - sg_scene_method_ctrl.val_min) * 100 / (sg_scene_method_ctrl.val_max - sg_scene_method_ctrl.val_min);
}

/**
 * @brief            红外本地场景运行速度调节
 *
 * @param[in] : cmd      设置命令字
 * @param[in] : para    refer to cmd type
 *                      cmd:DIMMER_SCENE_SPEED_ADD/ DIMMER_SCENE_SPEED_SUB
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
// OPERATE_RET app_dimmer_scene_single_step_change_speed(DIMMER_SCENE_SPEED_CMD cmd)
// {
//     APP_DIMMER_SCENE_CFG_T *p_scene_cfg = NULL;
//     STATIC BOOL_T bFuncRunEndFlag = TRUE;
//     USHORT_T cur_speed = 0;

//     TY_APP_PARAM_CHECK(cmd < DIMMER_SCENE_SPEED_LOOP);

//     if(bFuncRunEndFlag != TRUE) {
//         return OPRT_COM_ERROR;
//     }
//     bFuncRunEndFlag = FALSE;

//     p_scene_cfg = (APP_DIMMER_SCENE_CFG_T *)tal_malloc(SIZEOF(APP_DIMMER_SCENE_CFG_T));
//     if(NULL == p_scene_cfg) {
//         return OPRT_MALLOC_FAILED;
//     }

//     memset(p_scene_cfg, 0, SIZEOF(APP_DIMMER_SCENE_CFG_T));
//     #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
//     app_dimmer_get_scene_data(p_scene_cfg);
//     #endif

//     if(0 == sg_scene_method_ctrl.scene_type) {
//         TAL_PR_NOTICE("local scene index:%d", p_scene_cfg->id);
//         if(p_scene_cfg->id < 0x08 || p_scene_cfg->id > 0x0b) {
//             TAL_PR_ERR("not remote scene");
//             bFuncRunEndFlag = TRUE;
//             tal_free(p_scene_cfg);
//             p_scene_cfg = NULL;
//             return OPRT_COM_ERROR;
//         }
//     } else {
//         if(p_scene_cfg->id != 0xc7) {
//             TAL_PR_ERR("not remote scene");
//             bFuncRunEndFlag = TRUE;
//             tal_free(p_scene_cfg);
//             p_scene_cfg = NULL;
//             return OPRT_COM_ERROR;
//         }
//     }

//     cur_speed = app_dimmer_scene_method_get_next_step_speed(cmd);
//     TAL_PR_NOTICE("cur_speed:%d", cur_speed);

//     app_dimmer_scene_write_speed_data(cur_speed);

//     // 0静态、1跳变、2呼吸, 0x00-0x02
//     for(UCHAR_T i = 0; i < p_scene_cfg->unit_num; i++){
//         if((DIMMER_SCENE_JUMP == p_scene_cfg->unit[i].mode_id) || \
//             (DIMMER_SCENE_SHADE == p_scene_cfg->unit[i].mode_id)) {
//             p_scene_cfg->unit[i].speed_ms = cur_speed;
//             p_scene_cfg->unit[i].unit_times = cur_speed;
//         }
//     }
//     #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
//     app_dimmer_enter_scene(p_scene_cfg);
//     #endif

//     tal_free(p_scene_cfg);
//     p_scene_cfg = NULL;

//     bFuncRunEndFlag = TRUE;

//     return OPRT_OK;
// }

/**
 * @brief       参照原厂十进制逻辑换算速度 (40级为低速/10s，100级为高速/1.5s)
 * @param[in]   cmd: 调节指令
 */
OPERATE_RET app_dimmer_scene_single_step_change_speed(DIMMER_SCENE_SPEED_CMD cmd)
{
    APP_DIMMER_SCENE_CFG_T *p_scene_cfg = NULL;
    STATIC BOOL_T bFuncRunEndFlag = TRUE;
    USHORT_T cur_level = 0;
    UINT_T factory_ms = 0;
    
    // 1. 参照原厂初始化公式计算当前的动态区间
    // 根据 scene_ratio 动态计算 v_max (约10000) 和 v_min (约1500)
    UINT_T v_max = 1000 * (((12 - sg_scene_method_ctrl.scene_ratio) > 10)? 10:(12 - sg_scene_method_ctrl.scene_ratio));
    UINT_T v_min = 150 * (((12 - sg_scene_method_ctrl.scene_ratio) > 10)? 10:(12 - sg_scene_method_ctrl.scene_ratio));
    UINT_T v_range = v_max - v_min;

    if(bFuncRunEndFlag != TRUE) return OPRT_COM_ERROR;
    bFuncRunEndFlag = FALSE;

    p_scene_cfg = (APP_DIMMER_SCENE_CFG_T *)tal_malloc(SIZEOF(APP_DIMMER_SCENE_CFG_T));
    if(NULL == p_scene_cfg) {
        bFuncRunEndFlag = TRUE;
        return OPRT_MALLOC_FAILED;
    }
    memset(p_scene_cfg, 0, SIZEOF(APP_DIMMER_SCENE_CFG_T));
    
    #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
    app_dimmer_get_scene_data(p_scene_cfg);
    #endif

    // 2. 获取当前等级 (40-100)
    cur_level = app_dimmer_scene_speed_save_data.SceneSpeed;
    if (cur_level < 40 || cur_level > 100) {
        cur_level = 70; // 默认值
    }

    // 3. 处理按键步进
    if (cmd == DIMMER_SCENE_SPEED_ADD) {
        if (cur_level < 100) cur_level += 10;
    } else {
        if (cur_level > 40) cur_level -= 10;
    }

    // 保存等级
    app_dimmer_scene_speed_save_data.SceneSpeed = cur_level;
    app_dimmer_scene_write_speed_data(cur_level);
    // 4. 【核心十进制换算】
    // 你的等级区间长度为 60 (100 - 40)
    // 我们要计算当前等级在区间中的“偏移比例”，并映射到原厂的毫秒区间
    // 公式：factory_ms = v_max - ( (cur_level - 40) * v_range / 60 )
    // 这样 100级减去全部 range 得到 v_min (快)，40级减去 0 得到 v_max (慢)
    factory_ms = v_max - ((cur_level - 40) * v_range / 60);

    TAL_PR_NOTICE("Level:%d, Max:%d, Min:%d, CalcMS:%d", cur_level, v_max, v_min, factory_ms);

    // 5. 应用到灯光驱动单元
    for(UCHAR_T i = 0; i < p_scene_cfg->unit_num; i++){
        // 参照原厂，仅对非静态模式赋值
        if(p_scene_cfg->unit[i].mode_id == DIMMER_SCENE_JUMP || \
           p_scene_cfg->unit[i].mode_id == DIMMER_SCENE_SHADE) {
            p_scene_cfg->unit[i].speed_ms = (USHORT_T)factory_ms;
            p_scene_cfg->unit[i].unit_times = (USHORT_T)factory_ms;
        }
    }

    #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
    app_dimmer_enter_scene(p_scene_cfg);
    #endif

    tal_free(p_scene_cfg);
    p_scene_cfg = NULL;
    bFuncRunEndFlag = TRUE;
    return OPRT_OK;
}

/**
 * @brief            红外本地场景运行速度循环调节
 *
 * @param[in] : cmd      设置命令字
 * @param[in] : para    refer to cmd type
 *                      cmd:DIMMER_SCENE_SPEED_ADD/ DIMMER_SCENE_SPEED_SUB
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_scene_single_step_change_speed_loop(VOID_T)
{
    APP_DIMMER_SCENE_CFG_T *p_scene_cfg = NULL;
    STATIC BOOL_T bFuncRunEndFlag = TRUE;
    USHORT_T cur_speed = 0;

    if(bFuncRunEndFlag != TRUE) {
        return OPRT_COM_ERROR;
    }
    bFuncRunEndFlag = FALSE;

    p_scene_cfg = (APP_DIMMER_SCENE_CFG_T *)tal_malloc(SIZEOF(APP_DIMMER_SCENE_CFG_T));
    if(NULL == p_scene_cfg) {
        return OPRT_MALLOC_FAILED;
    }

    memset(p_scene_cfg, 0, SIZEOF(APP_DIMMER_SCENE_CFG_T));
    #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
    app_dimmer_get_scene_data(p_scene_cfg);
    #endif

    if(0 == sg_scene_method_ctrl.scene_type) {
        TAL_PR_NOTICE("lcoal scene index:%d", p_scene_cfg->id);
        if(p_scene_cfg->id < 0x08 || p_scene_cfg->id > 0x0b) {
            TAL_PR_ERR("[%s]:Not Scene Mode Or is not local scene !",__FUNCTION__);
            bFuncRunEndFlag = TRUE;
            tal_free(p_scene_cfg);
            p_scene_cfg = NULL;
            return OPRT_COM_ERROR;
        }
    } else {
        if(p_scene_cfg->id != 0xc7) {
            TAL_PR_ERR("[%s]:Not Scene Mode Or is not local scene !",__FUNCTION__);
            bFuncRunEndFlag = TRUE;
            tal_free(p_scene_cfg);
            p_scene_cfg = NULL;
            return OPRT_COM_ERROR;
        }
    }

    cur_speed = app_dimmer_scene_method_get_next_step_speed(DIMMER_SCENE_SPEED_LOOP);
    TAL_PR_NOTICE("cur_speed:%d", cur_speed);

    app_dimmer_scene_write_speed_data(cur_speed);

    // 0静态、1跳变、2呼吸, 0x00-0x02
    for(UCHAR_T i = 0; i < p_scene_cfg->unit_num; i++){
        if((DIMMER_SCENE_JUMP == p_scene_cfg->unit[i].mode_id) || \
            (DIMMER_SCENE_SHADE == p_scene_cfg->unit[i].mode_id)) {
            p_scene_cfg->unit[i].speed_ms = cur_speed;
            p_scene_cfg->unit[i].unit_times = cur_speed;
        }
    }
    #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
    app_dimmer_enter_scene(p_scene_cfg);
    #endif
    tal_free(p_scene_cfg);
    p_scene_cfg = NULL;

    bFuncRunEndFlag = TRUE;

    return OPRT_OK;
}

/**
 * @brief       设置场景变换参数
 *
 * @param[in]   cfg      场景参数指针
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_scene_method_set_param(SCENE_METHOD_CTRL_T *cfg)
{
    sg_scene_method_ctrl.scene_ratio = cfg->scene_ratio;
    sg_scene_method_ctrl.val_pct = cfg->val_pct;
    sg_scene_method_ctrl.scene_type = cfg->scene_type;

    app_dimmer_scene_method_param_init();

    return OPRT_OK;
}

/**
 * @brief            红外校验是否支持速度调节
 *
 * @param[in] : null
 *
 * @return TRUE: support    FALSE: unsupport
 */
BOOL_T app_dimmer_scene_support_speed_change_check(VOID_T)
{
    // APP_DIMMER_SCENE_CFG_T *p_scene_cfg = NULL;

    // p_scene_cfg = (APP_DIMMER_SCENE_CFG_T *)tal_malloc(SIZEOF(APP_DIMMER_SCENE_CFG_T));
    // if(NULL == p_scene_cfg) {
    //     return FALSE;
    // }

    // memset(p_scene_cfg, 0, SIZEOF(APP_DIMMER_SCENE_CFG_T));
    // #if defined(ENABLE_DIMMER_STANDARD_SCENE) && (ENABLE_DIMMER_STANDARD_SCENE)
    // app_dimmer_get_scene_data(p_scene_cfg);
    // #endif

    // if(0 == sg_scene_method_ctrl.scene_type) {
    //     if(p_scene_cfg->id < 0x08 || p_scene_cfg->id > 0x0b) {
    //         tal_free(p_scene_cfg);
    //         p_scene_cfg = NULL;
    //         return FALSE;
    //     }
    // } else {
    //     if(p_scene_cfg->id != 0xc7) {
    //         tal_free(p_scene_cfg);
    //         p_scene_cfg = NULL;
    //         return FALSE;
    //     }
    // }
    return TRUE;
}

#endif

#endif
