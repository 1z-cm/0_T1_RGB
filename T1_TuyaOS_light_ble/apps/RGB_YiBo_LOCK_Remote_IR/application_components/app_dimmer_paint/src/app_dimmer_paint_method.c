/**
 * @file app_dimmer_paint_method.c
 * @author www.tuya.com
 * @brief app_dimmer_paint_method module is used to 管理在油漆桶模式下对灯带上色的各种方式
 * @version 0.1
 * @date 2022-07-07
 *
 * @copyright Copyright (c) tuya.inc 2022
 *
 */
#include "ty_sys.h"
#include "tuya_app_config.h"

#if defined(ENABLE_DIMMER_PAINT) && (ENABLE_DIMMER_PAINT)
#include "tdu_light_types.h"
#include "tbs_light_color_converter.h"

#include "tbs_color_calc.h"

#include "app_dimmer_private.h"
/***********************************************************
************************macro define************************
***********************************************************/  
#define LIG_COLOR_SAT_MAX             LIGHT_COLOR_RESOLUTION
#define LIG_COLOR_SAT_MIN             0

#define DIMMER_PAINT_PERIOD_MS        5000u //经历一次完整变化所需的周期时间
  
#define STEP_VALUE_PERCENT_MAX        100 //最大百分比
#define STEP_VALUE_PERCENT_MIN        1   //最小百分比
#define STEPLESS_VALUE_PERCENT_MAX    100 //最大百分比
#define STEPLESS_VALUE_PERCENT_MIN    1  //最小百分比
#define STEP_TEMPER_PERCENT_MIN       0  //色温最小百分比
  
#define STEPLESS_UPLOAD_PERIODER      500 //无极调整时 数据500ms上报一次
  
/***********************************************************
***********************typedef define***********************
***********************************************************/

typedef enum {
    LIGHT_C = 1,
    LIGHT_CW,
    LIGHT_RGB,
    LIGHT_RGBC,
    LIGHT_RGBCW,
    LIGHT_MAX,
}CTRL_LIGHT_WAY_E;

/***********************************************************
********************function declaration********************
***********************************************************/

/***********************************************************
***********************variable define**********************
***********************************************************/

typedef struct {
    CHAR_T                 name[16];        //方法名称
    PAINT_METHOD_TP_E      type;            //方法类型
    USHORT_T               step_val;        //变化步进值
    USHORT_T               val_max;         //变化最大值
    USHORT_T               val_min;         //变化最小值
    USHORT_T               stay_time;       //顶峰保留时间
    UINT_T                 interval_time;   //间隔时间
    LIG_PAINT_STEP_CYCLE_E cycle_type;      //循环类型
    LIG_PAINT_STEP_DIR_E   dir;             //变化方向
    UCHAR_T                is_bright_follow;    //亮度是否使用当前值
    LIG_STEP_SEVEN_COLOR_ORDER_E color_seven_order;     //七色颜色切换
    LIG_STEP_SIXTEEN_COLOR_ORDER_E color_sixteen_order;  //十六色颜色切换
    LIG_STEP_TWENTY_COLOR_ORDER_E color_twenty_order;    //二十色颜色切换
    LIG_STEP_WARM_COLOR_ORDER_E  white_color_order;     //白光和颜色轮流切换
    LIG_STEP_COLOR_ORDER_E color_order;       //红外颜色切换
} PAINT_METHOD_CTRL_T;

typedef struct paint_method_node {
    struct paint_method_node *next;
    CHAR_T              name[16];
    APP_PAINT_METHOD_T  method;
}PAINT_METHOD_NODE_T, PAINT_METHOD_LIST_T;

STATIC PAINT_METHOD_CTRL_T g_paint_method = {.type = PAINT_METHOD_TP_INVALID};
STATIC LIGHT_HSV_T g_def_rgb_mix_color[2] = {
    {0,0,0},
    {0,0,0},
};
STATIC BOOL_T is_paint_method_init = FALSE;
STATIC TIMER_ID g_continue_tm_id = NULL;
STATIC TIMER_ID g_stay_tm_id;
STATIC UCHAR_T g_is_allow_leave_extrenum = TRUE;//是否允许离开极值
STATIC TIMER_ID  sg_indicate_tm_id = 0;
STATIC BOOL_T    sg_indicate_init = FALSE;
#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
STATIC APP_PAINT_INDICATE_T sg_pait_indicate = {0};
#endif
STATIC PAINT_METHOD_LIST_T sg_paint_method_list = {
    .next = NULL,
};

STATIC MUTEX_HANDLE sg_paint_method_mutex = NULL;
PAINT_MODE_UPLOAD sg_paint_mode_upload = NULL;
PAINT_MODE_UPLOAD sg_paint_stepless_end = NULL;
/***********************************************************
***********************function define**********************
***********************************************************/

//根据名称查找结点
STATIC PAINT_METHOD_NODE_T *__find_paint_method_node(CHAR_T *p_name)
{
    PAINT_METHOD_NODE_T *p_node = NULL;

    if(NULL == p_name) {
        TAL_PR_ERR("Invalid param");
        return NULL;
    }

    p_node = sg_paint_method_list.next;
    while(p_node != NULL) {
        if(0 == strcmp(p_node->name, p_name)) {
            return p_node;
        }

        p_node = p_node->next;
    }

    return NULL;
}


//添加一个节点
STATIC PAINT_METHOD_NODE_T *__add_paint_method_to_list(CHAR_T *p_name)
{
    PAINT_METHOD_NODE_T *p_last_node = NULL;
    PAINT_METHOD_NODE_T *p_node = NULL;
    UCHAR_T name_len = 0;

    p_node = (PAINT_METHOD_NODE_T *)tal_malloc(SIZEOF(PAINT_METHOD_NODE_T));
    if(NULL == p_node) {
        return NULL;
    }

    memset((UCHAR_T *)p_node, 0x00, SIZEOF(PAINT_METHOD_NODE_T));

    name_len = strlen(p_name);
    if(name_len > 16) {
        name_len = 16;
    }
    memcpy(p_node->name, p_name, name_len);
    
    //find the last node
    p_last_node = &sg_paint_method_list;
    while(p_last_node->next) {
        p_last_node = p_last_node->next;
    }

    //add node
    p_last_node->next = p_node;

    return p_node;
}


//更新method数据
STATIC VOID_T __update_paint_method_to_node(PAINT_METHOD_NODE_T *p_node, PAINT_METHOD_CFG_T *p_method_cfg, PAINT_METHOD_TP_E type)
{
    if(NULL == p_node || NULL == p_method_cfg) {
        return;
    }

    switch (type){
        case SINGLE_STEP_BRIGHT:{
            memcpy(&p_node->method.single_step_bright, p_method_cfg, SIZEOF(PAINT_METHOD_CFG_T));
        }break;

        case CONTINUE_STEP_BRIGHT:{
            memcpy(&p_node->method.continue_step_bright, p_method_cfg, SIZEOF(PAINT_METHOD_CFG_T));
        }break;

        case CONTINUE_STEPLESS_BRIGHT:{
            memcpy(&p_node->method.stepless_bright, p_method_cfg, SIZEOF(PAINT_METHOD_CFG_T));
        }break;

        case SINGLE_STEP_TEMPER:{
            memcpy(&p_node->method.single_step_tempr, p_method_cfg, SIZEOF(PAINT_METHOD_CFG_T));
        }break;

        case CONTINUE_STEP_TEMPER:{
            memcpy(&p_node->method.continue_step_tempr, p_method_cfg, SIZEOF(PAINT_METHOD_CFG_T));
        }break;

        case CONTINUE_STEPLESS_TEMPER:{
            memcpy(&p_node->method.stepless_tempr, p_method_cfg, SIZEOF(PAINT_METHOD_CFG_T));
        }break;

        case SINGLE_STEP_HUE:{
            memcpy(&p_node->method.single_step_hue, p_method_cfg, SIZEOF(PAINT_METHOD_CFG_T));
        }break;

        case CONTINUE_STEP_HUE:{
            memcpy(&p_node->method.continue_step_hue, p_method_cfg, SIZEOF(PAINT_METHOD_CFG_T));
        }break;

        case CONTINUE_STEPLESS_HUE:{
            memcpy(&p_node->method.stepless_hue, p_method_cfg, SIZEOF(PAINT_METHOD_CFG_T));
        }break;

        case SINGLE_STEP_SAT:{
            memcpy(&p_node->method.single_step_sat, p_method_cfg, SIZEOF(PAINT_METHOD_CFG_T));
        }break;

        case CONTINUE_STEP_SAT:{
            memcpy(&p_node->method.continue_step_sat, p_method_cfg, SIZEOF(PAINT_METHOD_CFG_T));
        }break;

        case CONTINUE_STEPLESS_SAT:{
            memcpy(&p_node->method.stepless_sat, p_method_cfg, SIZEOF(PAINT_METHOD_CFG_T));
        }break;

        case SINGLE_STEP_COLOR:{
            memcpy(&p_node->method.single_step_color, p_method_cfg, SIZEOF(PAINT_METHOD_CFG_T));
        }break;

        case CONTINUE_STEP_COLOR:{
            memcpy(&p_node->method.continue_step_color, p_method_cfg, SIZEOF(PAINT_METHOD_CFG_T));
        }break;

        default:
            break;
    }
    return;
}

//将预设的配置参数装载到运行参数中
STATIC VOID_T __app_paint_method_load_method_cfg(CHAR_T *p_name, PAINT_METHOD_TP_E tp)
{
    PAINT_METHOD_CFG_T  *p_cfg = NULL;
    PAINT_METHOD_NODE_T *p_node = NULL;
    UINT_T timer = 0;

    tal_mutex_lock(sg_paint_method_mutex);

    //check node exist
    p_node = __find_paint_method_node(p_name);
    if(NULL == p_node) {
        TAL_PR_ERR("name %s no exist", p_name);
        tal_mutex_unlock(sg_paint_method_mutex);
        return;
    }

    switch(tp) {
        case SINGLE_STEP_TEMPER:{
            p_cfg = &p_node->method.single_step_tempr;

            g_paint_method.val_max = LIG_PERCENT_TO_INT(STEP_VALUE_PERCENT_MAX, LIGHT_COLOR_RESOLUTION);
            g_paint_method.val_min = LIG_PERCENT_TO_INT(STEP_TEMPER_PERCENT_MIN, LIGHT_COLOR_RESOLUTION);
        }
        break;

        case SINGLE_STEP_BRIGHT: {
            p_cfg = &p_node->method.single_step_bright;

            g_paint_method.val_max  = LIG_PERCENT_TO_INT(STEP_VALUE_PERCENT_MAX, LIGHT_COLOR_RESOLUTION);
            g_paint_method.val_min  = LIG_PERCENT_TO_INT(STEP_VALUE_PERCENT_MIN, LIGHT_COLOR_RESOLUTION);
        }
        break;

        case SINGLE_STEP_HUE: {
            p_cfg = &p_node->method.single_step_hue;

            g_paint_method.val_max  = LIG_PERCENT_TO_INT(STEP_VALUE_PERCENT_MAX, LIGHT_COLOR_HUE_MAX);
            g_paint_method.val_min  = LIG_PERCENT_TO_INT(0, LIGHT_COLOR_HUE_MAX);
        }
        break;

        case SINGLE_STEP_SAT: {
            p_cfg = &p_node->method.single_step_sat;

            g_paint_method.val_max  = LIG_PERCENT_TO_INT(STEP_VALUE_PERCENT_MAX, LIGHT_COLOR_RESOLUTION);
            g_paint_method.val_min  = LIG_PERCENT_TO_INT(0, LIGHT_COLOR_RESOLUTION);
        }
        break;

        case CONTINUE_STEP_TEMPER: {
            p_cfg = &p_node->method.continue_step_tempr;

            g_paint_method.interval_time = p_cfg->continue_change_time;

            g_paint_method.val_max  = LIG_PERCENT_TO_INT(STEP_VALUE_PERCENT_MAX, LIGHT_COLOR_RESOLUTION);
            g_paint_method.val_min = LIG_PERCENT_TO_INT(STEP_TEMPER_PERCENT_MIN, LIGHT_COLOR_RESOLUTION);
        }
        break;

        case CONTINUE_STEP_BRIGHT: {
            p_cfg = &p_node->method.continue_step_bright;

            g_paint_method.interval_time = p_cfg->continue_change_time;

            g_paint_method.val_max  = LIG_PERCENT_TO_INT(STEP_VALUE_PERCENT_MAX, LIGHT_COLOR_RESOLUTION);
            g_paint_method.val_min  = LIG_PERCENT_TO_INT(STEP_VALUE_PERCENT_MIN, LIGHT_COLOR_RESOLUTION);
        }
        break;

        case CONTINUE_STEP_HUE:{
            p_cfg = &p_node->method.continue_step_hue;

            g_paint_method.interval_time = p_cfg->continue_change_time;

            g_paint_method.val_max = LIGHT_COLOR_HUE_MAX;
            g_paint_method.val_min = LIGHT_COLOR_HUE_MIN;
        }
        break;

        case CONTINUE_STEP_SAT:{
            p_cfg = &p_node->method.continue_step_sat;

            g_paint_method.interval_time = p_cfg->continue_change_time;

            g_paint_method.val_max  = LIG_PERCENT_TO_INT(STEP_VALUE_PERCENT_MAX, LIGHT_COLOR_RESOLUTION);
            g_paint_method.val_min  = LIG_PERCENT_TO_INT(STEP_VALUE_PERCENT_MIN, LIGHT_COLOR_RESOLUTION);
        }
        break;

        case CONTINUE_STEPLESS_TEMPER:{
            p_cfg = &p_node->method.stepless_tempr;
            FLOAT_T step_cnt = 1;
            step_cnt = (FLOAT_T)LIGHT_COLOR_RESOLUTION / p_cfg->step_val;
            timer = (FLOAT_T)p_cfg->stepless_time / step_cnt;
            if (timer < PAINT_CONTINUE_TIMER_MIN) {
                timer = PAINT_CONTINUE_TIMER_MIN;
            }
            g_paint_method.interval_time = timer;

            g_paint_method.val_max = LIG_PERCENT_TO_INT(STEP_VALUE_PERCENT_MAX, LIGHT_COLOR_RESOLUTION);
            g_paint_method.val_min = LIG_PERCENT_TO_INT(STEP_TEMPER_PERCENT_MIN, LIGHT_COLOR_RESOLUTION);
        }
        break;

        case CONTINUE_STEPLESS_BRIGHT:{
            p_cfg = &p_node->method.stepless_bright;
            FLOAT_T step_cnt = 1;
            step_cnt = (FLOAT_T)LIGHT_COLOR_RESOLUTION / p_cfg->step_val;
            timer = (FLOAT_T)p_cfg->stepless_time / step_cnt;
            if (timer < PAINT_CONTINUE_TIMER_MIN) {
                timer = PAINT_CONTINUE_TIMER_MIN;
            }

            g_paint_method.interval_time = timer;

            g_paint_method.val_max  = LIG_PERCENT_TO_INT(STEPLESS_VALUE_PERCENT_MAX, LIGHT_COLOR_RESOLUTION);
            g_paint_method.val_min  = LIG_PERCENT_TO_INT(STEPLESS_VALUE_PERCENT_MIN, LIGHT_COLOR_RESOLUTION);
        }
        break;

        case CONTINUE_STEPLESS_HUE:{
            p_cfg = &p_node->method.stepless_hue;
            FLOAT_T step_cnt = 1;
            step_cnt = (FLOAT_T)LIGHT_COLOR_HUE_MAX / p_cfg->step_val;
            timer = (FLOAT_T)p_cfg->stepless_time / step_cnt;
            if (timer < PAINT_CONTINUE_TIMER_MIN) {
                timer = PAINT_CONTINUE_TIMER_MIN;
            }
            g_paint_method.interval_time = timer;

            g_paint_method.val_max = LIGHT_COLOR_HUE_MAX;
            g_paint_method.val_min = LIGHT_COLOR_HUE_MIN;
        }
        break;

        case CONTINUE_STEPLESS_SAT:{
            p_cfg = &p_node->method.stepless_sat;
            FLOAT_T step_cnt = 1;
            step_cnt = (FLOAT_T)LIGHT_COLOR_RESOLUTION / p_cfg->step_val;
            timer = (FLOAT_T)p_cfg->stepless_time / step_cnt;
            if (timer < PAINT_CONTINUE_TIMER_MIN) {
                timer = PAINT_CONTINUE_TIMER_MIN;
            }
            g_paint_method.interval_time = timer;

            g_paint_method.val_max  = LIG_PERCENT_TO_INT(STEPLESS_VALUE_PERCENT_MAX, LIGHT_COLOR_RESOLUTION);
            g_paint_method.val_min  = LIG_PERCENT_TO_INT(0, LIGHT_COLOR_RESOLUTION);
        }
        break;

        case SINGLE_STEP_COLOR: {
            p_cfg = &p_node->method.single_step_color;

            g_paint_method.val_max  = LIG_PERCENT_TO_INT(STEP_VALUE_PERCENT_MAX, LIGHT_COLOR_HUE_MAX);
            g_paint_method.val_min  = LIG_PERCENT_TO_INT(0, LIGHT_COLOR_HUE_MAX);
        }
        break;

        case CONTINUE_STEP_COLOR:{
            p_cfg = &p_node->method.continue_step_color;

            g_paint_method.interval_time = p_cfg->continue_change_time;

            g_paint_method.val_max = LIGHT_COLOR_HUE_MAX;
            g_paint_method.val_min = LIGHT_COLOR_HUE_MIN;
        }
        break;

        default:
        TAL_PR_NOTICE("not support type:%d", tp);
        return;
    }

    g_paint_method.stay_time        = p_cfg->stay_time;
    g_paint_method.step_val         = p_cfg->step_val;
    g_paint_method.cycle_type       = p_cfg->cycle_type;
    g_paint_method.dir              = p_cfg->dir;
    g_paint_method.is_bright_follow = p_cfg->is_bright_follow;

    TAL_PR_DEBUG("method cfg: %d %d %d %d %d %d", g_paint_method.interval_time, g_paint_method.step_val, \
                                    g_paint_method.cycle_type, g_paint_method.dir, g_paint_method.val_max, g_paint_method.val_min);

    return;
}

/**
 * @brief   调光调色方法创建
 *
 * @param[in] p_name:         方法名称
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_paint_method_create(CHAR_T *p_name)
{
    PAINT_METHOD_NODE_T *p_node = NULL;

    if (NULL == p_name) {
        return OPRT_INVALID_PARM;
    }

    tal_mutex_lock(sg_paint_method_mutex);

    //check node exist
    p_node = __find_paint_method_node(p_name);
    if(p_node) {
        TAL_PR_NOTICE("%s already exist", p_name);
        tal_mutex_unlock(sg_paint_method_mutex);
        return OPRT_OK;
    }

    p_node = __add_paint_method_to_list(p_name);
    if(NULL == p_node) {
        tal_mutex_unlock(sg_paint_method_mutex);
        return OPRT_COM_ERROR;
    }

    tal_mutex_unlock(sg_paint_method_mutex);

    return OPRT_OK;
}

/**
 * @brief   注册调光调色方法参数
 *
 * @param[in] p_name:         方法名称
 * @param[in] type:           方法类别
 * @param[in] p_method_cfg:   方法参数
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_paint_method_register(CHAR_T *p_name, PAINT_METHOD_TP_E type, PAINT_METHOD_CFG_T *p_method_cfg)
{
    PAINT_METHOD_NODE_T *p_node = NULL;

    if (NULL == p_name  || NULL == p_method_cfg) {
        return OPRT_INVALID_PARM;
    }

    tal_mutex_lock(sg_paint_method_mutex);

    //check node exist
    p_node = __find_paint_method_node(p_name);
    if(NULL == p_node) {
        TAL_PR_ERR("%s not exist", p_name);
        tal_mutex_unlock(sg_paint_method_mutex);
        return OPRT_COM_ERROR;
    }else{
        //update node
        TAL_PR_DEBUG("update method to %s %d", p_name, type);
        TAL_PR_DEBUG("cycle %d step %d dir %d stay_time %d stepless_time %d continue_time %d", p_method_cfg->cycle_type, \
            p_method_cfg->step_val,p_method_cfg->dir, p_method_cfg->stay_time, p_method_cfg->stepless_time, p_method_cfg->continue_change_time);
        __update_paint_method_to_node(p_node, p_method_cfg, type);
    }

    tal_mutex_unlock(sg_paint_method_mutex);

    return OPRT_OK;
}

/**
 * @brief   获取调光调色方法参数
 *
 * @param[in] p_name:         方法名称
 * @param[in] type:           方法类别
 * @param[in] p_method_cfg:   方法参数
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_paint_method_get_cfg(CHAR_T *p_name, PAINT_METHOD_TP_E type, PAINT_METHOD_CFG_T *p_method_cfg)
{
    PAINT_METHOD_NODE_T *p_node = NULL;

    if (NULL == p_name  || NULL == p_method_cfg) {
        return OPRT_INVALID_PARM;
    }

    tal_mutex_lock(sg_paint_method_mutex);

    //check node exist
    p_node = __find_paint_method_node(p_name);
    if(NULL == p_node) {
        TAL_PR_ERR("%s not exist", p_name);
        tal_mutex_unlock(sg_paint_method_mutex);
        return OPRT_COM_ERROR;
    }else{
        //get node
        switch (type)
        {
            case SINGLE_STEP_BRIGHT:
                memcpy(p_method_cfg, &p_node->method.single_step_bright, SIZEOF(PAINT_METHOD_CFG_T));
            break;
            case CONTINUE_STEP_BRIGHT:
                memcpy(p_method_cfg, &p_node->method.continue_step_bright, SIZEOF(PAINT_METHOD_CFG_T));
            break;
            case CONTINUE_STEPLESS_BRIGHT:
                memcpy(p_method_cfg, &p_node->method.stepless_bright, SIZEOF(PAINT_METHOD_CFG_T));
            break;
            case SINGLE_STEP_TEMPER:
                memcpy(p_method_cfg, &p_node->method.single_step_tempr, SIZEOF(PAINT_METHOD_CFG_T));
            break;
            case CONTINUE_STEP_TEMPER:
                memcpy(p_method_cfg, &p_node->method.continue_step_tempr, SIZEOF(PAINT_METHOD_CFG_T));
            break;
            case CONTINUE_STEPLESS_TEMPER:
                memcpy(p_method_cfg, &p_node->method.stepless_tempr, SIZEOF(PAINT_METHOD_CFG_T));
            break;
            case SINGLE_STEP_HUE:
                memcpy(p_method_cfg, &p_node->method.single_step_hue, SIZEOF(PAINT_METHOD_CFG_T));
            break;
            case CONTINUE_STEP_HUE:
                memcpy(p_method_cfg, &p_node->method.continue_step_hue, SIZEOF(PAINT_METHOD_CFG_T));
            break;
            case CONTINUE_STEPLESS_HUE:
                memcpy(p_method_cfg, &p_node->method.stepless_hue, SIZEOF(PAINT_METHOD_CFG_T));
            break;
            case SINGLE_STEP_SAT:
                memcpy(p_method_cfg, &p_node->method.single_step_sat, SIZEOF(PAINT_METHOD_CFG_T));
            break;
            case CONTINUE_STEP_SAT:
                memcpy(p_method_cfg, &p_node->method.continue_step_sat, SIZEOF(PAINT_METHOD_CFG_T));
            break;
            case CONTINUE_STEPLESS_SAT:
                memcpy(p_method_cfg, &p_node->method.stepless_sat, SIZEOF(PAINT_METHOD_CFG_T));
            break;
            case SINGLE_STEP_COLOR:
                memcpy(p_method_cfg, &p_node->method.single_step_color, SIZEOF(PAINT_METHOD_CFG_T));
            break;
            case CONTINUE_STEP_COLOR:
                memcpy(p_method_cfg, &p_node->method.continue_step_color, SIZEOF(PAINT_METHOD_CFG_T));
            break;
            default:
                tal_mutex_unlock(sg_paint_method_mutex);
                return OPRT_INVALID_PARM;
            break;
        }
    }

    tal_mutex_unlock(sg_paint_method_mutex);

    return OPRT_OK;
}


/**
 * @brief   设置亮度是否跟随
 *
 * @param[in] is_bright_follow: 是否跟随亮度
 * 
 * @return
 */
VOID_T app_paint_method_set_bright_follow(BOOL_T is_bright_follow)
{
    //设置亮度跟随
    if(is_bright_follow){
        g_paint_method.is_bright_follow = 1;
    }else{
        g_paint_method.is_bright_follow = 0;
    }
    return;
}


/**
 * @brief       停留时间结束定时器回调
 * 
 * @param[in]   timerID: 定时器ID
 * @param[in]   pTimerArg: 定时器参数
 * 
 * @return none
 */
STATIC VOID_T __app_paint_stay_timer_cb(TIMER_ID timerID, VOID_T *pTimerArg)
{
    g_is_allow_leave_extrenum = TRUE;

    return;
}

/**
 * @brief       获取下一个步进值
 * 
 * @param[in]   curr_val: 当前值
 * @param[in]   cfg: 步进配置
 * 
 * @return 下一个值
 */
STATIC USHORT_T __app_get_next_step_val(USHORT_T curr_val, PAINT_METHOD_CTRL_T *cfg)
{
    USHORT_T next_val = 0;

    if (NULL == cfg) {
        TAL_PR_ERR("step cfg is null");
        return 0;
    }

    // TAL_PR_NOTICE("curr_val:%d, cfg->step_val:%d, cfg->val_max:%d, cfg->val_min:%d, cfg->dir:%d, cycle_type:%d",
    //                                             curr_val, cfg->step_val, cfg->val_max, cfg->val_min, cfg->dir, cfg->cycle_type);

    //计算方向
    if (TRUE == g_is_allow_leave_extrenum) { //允许离开极值
        if(cfg->cycle_type == PAINT_STEP_CYCLE_TWO_WAY){
            if (curr_val >= cfg->val_max) {
                cfg->dir = PAINT_STEP_DIR_SUB;
            } else if (curr_val <= cfg->val_min) {
                cfg->dir = PAINT_STEP_DIR_ADD;
            }
        }
    }

    //计算下一个值
    if (PAINT_STEP_DIR_ADD == cfg->dir) { //增加
        if(g_is_allow_leave_extrenum == TRUE){
            next_val = curr_val + cfg->step_val;
            if(cfg->cycle_type == PAINT_STEP_CYCLE_ONE_WAY){//单向循环跨越
                if(curr_val == cfg->val_max){
                    next_val = cfg->val_min;
                }else{
                    next_val = ((next_val >= cfg->val_max)) ? cfg->val_max : (next_val);
                }
            }else{
                next_val = ((next_val >= cfg->val_max)) ? (cfg->val_max) : (next_val);
            }
        }else{
            next_val = curr_val;
        }
    } else {
        if(g_is_allow_leave_extrenum == TRUE){
            if (curr_val >= cfg->step_val) {
                next_val = curr_val - cfg->step_val;
            } else {
                next_val = cfg->val_min;
            }
            if(cfg->cycle_type == PAINT_STEP_CYCLE_ONE_WAY){//单向循环跨越
                if(curr_val == cfg->val_min){
                    next_val = cfg->val_max;
                }else{
                    next_val = (next_val <= cfg->val_min) ? (cfg->val_min) : (next_val);
                }
            }else{
                next_val = (next_val < cfg->val_min) ? (cfg->val_min) : (next_val);
            }

        }else{
            next_val = curr_val;
        }
    }

    //峰值需要停留
    if(cfg->stay_time != 0 ) {
        if(((next_val == cfg->val_max) || (next_val == cfg->val_min)) && \
        ((cfg->cycle_type == PAINT_STEP_CYCLE_ONE_WAY) || (cfg->cycle_type == PAINT_STEP_CYCLE_TWO_WAY))) {
            g_is_allow_leave_extrenum = FALSE;
            if(FALSE == tal_sw_timer_is_running(g_stay_tm_id)) {
                tal_sw_timer_start(g_stay_tm_id, cfg->stay_time, TAL_TIMER_ONCE);
            }
        }
    }

    TAL_PR_DEBUG("val:%d", next_val);

    return next_val;
}

/**
 * @brief       十六色循环
 * 
 * @param[in]   curr_oder: 当前颜色
 * @param[out]  newhsv: 下一个颜色
 * 
 * @return none
 */
STATIC VOID_T __app_smear_get_sixteen_step_color(LIG_STEP_SIXTEEN_COLOR_ORDER_E curr_oder, \
                                                OUT COLOR_HSV_T *newhsv)
{
    switch (curr_oder) {
        case LIG_SIXTEEN_ORDER_RED:{
            newhsv->hue = LIGHT_COLOR_HUE_RED;
            newhsv->sat = LIG_COLOR_SAT_MAX;
        }break;
        case LIG_SIXTEEN_ORDER_ORANGE:{
            newhsv->hue = LIGHT_COLOR_HUE_ORANGE;
            newhsv->sat = LIG_COLOR_SAT_MAX;
        }break;
        case LIG_SIXTEEN_ORDER_YELLOW:{
            newhsv->hue = LIGHT_COLOR_HUE_YELLOW;
            newhsv->sat = LIG_COLOR_SAT_MAX;
        }break;
        case LIG_SIXTEEN_ORDER_YELLOW_GREEN:{
            newhsv->hue = LIGHT_COLOR_HUE_YELLOW_GREEN;
            newhsv->sat = LIG_COLOR_SAT_MAX;
        }break;
        case LIG_SIXTEEN_ORDER_GREEN:{
            newhsv->hue = LIGHT_COLOR_HUE_GREEN;
            newhsv->sat = LIG_COLOR_SAT_MAX;
        }break;
        case LIG_SIXTEEN_ORDER_CYAN_GREEN:{
            newhsv->hue = LIGHT_COLOR_HUE_CYAN_GREEN;
            newhsv->sat = LIG_COLOR_SAT_MAX;
        }break;
        case LIG_SIXTEEN_ORDER_CYAN:{
            newhsv->hue = LIGHT_COLOR_HUE_CYAN;
            newhsv->sat = LIG_COLOR_SAT_MAX;
        }break;
        case LIG_SIXTEEN_ORDER_CYAN_BLUE:{
            newhsv->hue = LIGHT_COLOR_HUE_CYAN_BLUE;
            newhsv->sat = LIG_COLOR_SAT_MAX;
        }break;
        case LIG_SIXTEEN_ORDER_BLUE:{
            newhsv->hue = LIGHT_COLOR_HUE_BLUE;
            newhsv->sat = LIG_COLOR_SAT_MAX;
        }break;
        case LIG_SIXTEEN_ORDER_MAGENTA:{
            newhsv->hue = LIGHT_COLOR_HUE_MAGENTA;
            newhsv->sat = LIG_COLOR_SAT_MAX;
        }break;
        case LIG_SIXTEEN_ORDER_PURPLE:{
            newhsv->hue = LIGHT_COLOR_HUE_PURPLE;
            newhsv->sat = LIG_COLOR_SAT_MAX;
        }break;
        case LIG_SIXTEEN_ORDER_PURPLE_RED:{
            newhsv->hue = LIGHT_COLOR_HUE_PURPLE_RED;
            newhsv->sat = LIG_COLOR_SAT_MAX;
        }break;
        case LIG_SIXTEEN_ORDER_PINK_WHITE:{
            newhsv->hue = LIGHT_COLOR_HUE_PURPLE_WHITE;
            newhsv->sat = 750;
        }break;
        case LIG_SIXTEEN_ORDER_GREEN_WHITE:{
            newhsv->hue = LIGHT_COLOR_HUE_GREEN_WHITE;
            newhsv->sat = 870;
        }break;
        case LIG_SIXTEEN_ORDER_RGB_WHITE_COLD:{
            newhsv->hue = g_def_rgb_mix_color[LIG_RGB_MIX_COLD].hue;
            newhsv->sat = g_def_rgb_mix_color[LIG_RGB_MIX_COLD].sat;
        }break;
        case LIG_SIXTEEN_ORDER_RGB_WARM_COLD:{
            newhsv->hue = g_def_rgb_mix_color[LIG_RGB_MIX_WARM].hue;
            newhsv->sat = g_def_rgb_mix_color[LIG_RGB_MIX_WARM].sat;
        }break;
    default:
        TAL_PR_ERR("not support:%d", curr_oder);
        break;
    }
}

/**
 * @brief       二十色循环
 * 
 * @param[in]   curr_oder: 当前颜色
 * @param[out]  newhsv: 下一个颜色
 * 
 * @return none
 */
STATIC VOID_T __app_smear_get_color_step_hue(LIG_STEP_COLOR_ORDER_E curr_oder, \
                                            OUT COLOR_HSV_T *newhsv)
{
    switch (curr_oder) {
        case LIG_COLOR_ORDER_RED:{
            newhsv->hue = 0;
            newhsv->sat = 1000;
        }break;
        case LIG_COLOR_ORDER_GREEN:{
            newhsv->hue = 120;
            newhsv->sat = 1000;
        }break;
        case LIG_COLOR_ORDER_BLUE:{
            newhsv->hue = 240;
            newhsv->sat = 1000;
        }break;
        case LIG_COLOR_ORDER_WHITE:{
            newhsv->hue = 0;
            newhsv->sat = 0;
        }break;
        case LIG_COLOR_ORDER_ROSY:{
            newhsv->hue = 338;
            newhsv->sat = 883;
        }break;
        case LIG_COLOR_ORDER_LAWNGREEN:{
            newhsv->hue = 80;
            newhsv->sat = 750;
        }break;
        case LIG_COLOR_ORDER_SAPPHIRE:{
            newhsv->hue = 223;
            newhsv->sat = 1000;
        }break;
        case LIG_COLOR_ORDER_ORANGE:{
            newhsv->hue = 30;
            newhsv->sat = 1000;
        }break;
        case LIG_COLOR_ORDER_ULTRAMARINE:{
            newhsv->hue = 158;
            newhsv->sat = 470;
        }break;
        case LIG_COLOR_ORDER_PURPLEGREY:{
            newhsv->hue = 248;
            newhsv->sat = 565;
        }break;
        case LIG_COLOR_ORDER_LIGHTYELLOW:{
            newhsv->hue = 56;
            newhsv->sat = 502;
        }break;
        case LIG_COLOR_ORDER_SKYBLUE:{
            newhsv->hue = 182;
            newhsv->sat = 656;
        }break;
        case LIG_COLOR_ORDER_GARNET:{
            newhsv->hue = 280;
            newhsv->sat = 755;
        }break;
        case LIG_COLOR_ORDER_YELLOW:{
            newhsv->hue = 60;
            newhsv->sat = 1000;
        }break;
        case LIG_COLOR_ORDER_CYAN:{
            newhsv->hue = 180;
            newhsv->sat = 1000;
        }break;
        case LIG_COLOR_ORDER_PURPLE:{
            newhsv->hue = 300;
            newhsv->sat = 1000;
        }break;
        case LIG_COLOR_ORDER_CREAM:{
            newhsv->hue = 0;
            newhsv->sat = 50;
        }break;
        case LIG_COLOR_ORDER_PINK:{
            newhsv->hue = 340;
            newhsv->sat = 750;
        }break;
        case LIG_COLOR_ORDER_GREENWHITE:{
            newhsv->hue = 146;
            newhsv->sat = 870;
        }break;
        case LIG_COLOR_ORDER_BLUEWHITE:{
            newhsv->hue = 120;
            newhsv->sat = 500;
        }break;
        case LIG_COLOR_ORDER_ORANGERED:{
            newhsv->hue = 15;
            newhsv->sat = 1000;
        }break;
        case LIG_COLOR_ORDER_ORANGEYELLOW:{
            newhsv->hue = 45;
            newhsv->sat = 1000;
        }break;
        case LIG_COLOR_ORDER_YELLOWGREEN:{
            newhsv->hue = 90;
            newhsv->sat = 1000;
        }break;
        case LIG_COLOR_ORDER_CYANGREEN:{
            newhsv->hue = 150;
            newhsv->sat = 1000;
        }break;
        case LIG_COLOR_ORDER_BLUECYAN:{
            newhsv->hue = 210;
            newhsv->sat = 1000;
        }break;
        case LIG_COLOR_ORDER_BLUEPURPLE:{
            newhsv->hue = 270;
            newhsv->sat = 1000;
        }break;
        case LIG_COLOR_ORDER_REDPURPLE:{
            newhsv->hue = 330;
            newhsv->sat = 1000;
        }break;

    default:
        TAL_PR_ERR("not support:%d", curr_oder);
        break;
    }
}

/**
 * @brief       七色循环
 * 
 * @param[in]   cfg: 方法控制
 * @param[out]  newhsv: 下一个颜色
 * 
 * @return none
 */
STATIC LIG_STEP_SEVEN_COLOR_ORDER_E __app_dimmer_get_step_color(PAINT_METHOD_CTRL_T *ctrl, \
                                                                OUT COLOR_HSV_T *newhsv)
{
    LIG_STEP_SEVEN_COLOR_ORDER_E next_order = 0;

    switch (ctrl->color_seven_order) {
    case LIG_ORDER_RED:
        newhsv->hue = LIGHT_COLOR_HUE_RED;
        newhsv->sat = LIG_COLOR_SAT_MAX;
        break;
    case LIG_ORDER_ORANGE:
        newhsv->hue = LIGHT_COLOR_HUE_ORANGE;
        newhsv->sat = LIG_COLOR_SAT_MAX;
        break;
    case LIG_ORDER_YELLOW:
        newhsv->hue = LIGHT_COLOR_HUE_YELLOW;
        newhsv->sat = LIG_COLOR_SAT_MAX;
        break;
    case LIG_ORDER_GREEN:
        newhsv->hue = LIGHT_COLOR_HUE_GREEN;
        newhsv->sat = LIG_COLOR_SAT_MAX;
        break;
    case LIG_ORDER_CYAN:
        newhsv->hue = LIGHT_COLOR_HUE_CYAN;
        newhsv->sat = LIG_COLOR_SAT_MAX;
        break;
    case LIG_ORDER_BLUE:
        newhsv->hue = LIGHT_COLOR_HUE_BLUE;
        newhsv->sat = LIG_COLOR_SAT_MAX;
        break;
    case LIG_ORDER_PURPLE:
        newhsv->hue = LIGHT_COLOR_HUE_PURPLE;
        newhsv->sat = LIG_COLOR_SAT_MAX;
        break;
    default:
        TAL_PR_ERR("not support:%d", ctrl->color_seven_order);
        return LIG_ORDER_RED;
    }

    if(PAINT_STEP_DIR_ADD == ctrl->dir) {
        //add
        next_order = (ctrl->color_seven_order + 1) % LIG_ORDER_MAX;
    }else{
        //sub
        if(LIG_ORDER_RED == ctrl->color_seven_order){
            next_order = LIG_ORDER_PURPLE;
        }else{
            next_order = (ctrl->color_seven_order - 1) % LIG_ORDER_MAX;
        }
    }

    return next_order;
}

/**
 * @brief       暖光+七色循环
 * 
 * @param[in]   curr_oder: 当前颜色
 * @param[out]  warm_num: 暖光颜色数量
 * @param[out]  newpaint: 下一个颜色
 * 
 * @return 下一个颜色序号
 */
STATIC LIG_STEP_WARM_COLOR_ORDER_E __app_dimmer_get_step_warm_color7(LIG_STEP_WARM_COLOR_ORDER_E curr_oder, \
                                                                    IN UINT_T warm_num,  \
                                                                    OUT LIGHT_PAINT_T *newpaint)
{
    LIG_STEP_WARM_COLOR_ORDER_E next_oder = 0;

    UCHAR_T warm1_color7_order[] = {12,5,6,7,8,9,10,11};
    UCHAR_T warm3_color7_order[] = {0,2,4,5,6,7,8,9,10,11};
    UCHAR_T warm5_color7_order[] = {0,1,2,3,4,5,6,7,8,9,10,11};

    LIG_STEP_WARM_COLOR_ORDER_E state_order = 0;

    if(5 == warm_num) {
        state_order = warm5_color7_order[curr_oder];
        next_oder = (curr_oder + 1) % CNTSOF(warm5_color7_order);
    } else if(3 == warm_num) {
        state_order = warm3_color7_order[curr_oder];
        next_oder = (curr_oder + 1) % CNTSOF(warm3_color7_order);
    } else {
        state_order = warm1_color7_order[curr_oder];
        next_oder = (curr_oder + 1) % CNTSOF(warm1_color7_order);
    }

    switch (state_order) {
    case LIG_WARM_COLOR_ORDER_0_PRECENT:
        newpaint->mode = LIGHT_PAINT_MODE_WHITE;
        newpaint->bt.temper = LIG_WARM_COLOR_0_PRECENT;
        break;

    case LIG_WARM_COLOR_ORDER_25_PRECENT:
        newpaint->mode = LIGHT_PAINT_MODE_WHITE;
        newpaint->bt.temper = LIG_WARM_COLOR_25_PRECENT;
        break;

    case LIG_WARM_COLOR_ORDER_50_PRECENT:
        newpaint->mode = LIGHT_PAINT_MODE_WHITE;
        newpaint->bt.temper = LIG_WARM_COLOR_50_PRECENT;
        break;

    case LIG_WARM_COLOR_ORDER_75_PRECENT:
        newpaint->mode = LIGHT_PAINT_MODE_WHITE;
        newpaint->bt.temper = LIG_WARM_COLOR_75_PRECENT;
        break;

    case LIG_WARM_COLOR_ORDER_100_PRECENT:
        newpaint->mode = LIGHT_PAINT_MODE_WHITE;
        newpaint->bt.temper = LIG_WARM_COLOR_100_PRECENT;
        break;

    case LIG_WARM_COLOR_ORDER_RED:
        newpaint->mode = LIGHT_PAINT_MODE_COLOR;
        newpaint->hsv.hue = LIG_WARM_COLOR_RED_HUE;
        newpaint->hsv.sat = LIG_WARM_COLOR_RED_SAT;
        break;

    case LIG_WARM_COLOR_ORDER_YELLOW:
        newpaint->mode = LIGHT_PAINT_MODE_COLOR;
        newpaint->hsv.hue = LIG_WARM_COLOR_YELLOW_HUE;
        newpaint->hsv.sat = LIG_WARM_COLOR_YELLOW_SAT;
        break;

    case LIG_WARM_COLOR_ORDER_GREEN:
        newpaint->mode = LIGHT_PAINT_MODE_COLOR;
        newpaint->hsv.hue = LIG_WARM_COLOR_GREEN_HUE;
        newpaint->hsv.sat = LIG_WARM_COLOR_GREEN_SAT;
        break;

    case LIG_WARM_COLOR_ORDER_CYAN:
        newpaint->mode = LIGHT_PAINT_MODE_COLOR;
        newpaint->hsv.hue = LIG_WARM_COLOR_CYAN_HUE;
        newpaint->hsv.sat = LIG_WARM_COLOR_CYAN_SAT;
        break;

    case LIG_WARM_COLOR_ORDER_BLUE:
        newpaint->mode = LIGHT_PAINT_MODE_COLOR;
        newpaint->hsv.hue = LIG_WARM_COLOR_BLUE_HUE;
        newpaint->hsv.sat = LIG_WARM_COLOR_BLUE_SAT;
        break;

    case LIG_WARM_COLOR_ORDER_PURPLE:
        newpaint->mode = LIGHT_PAINT_MODE_COLOR;
        newpaint->hsv.hue = LIG_WARM_COLOR_PURPLE_HUE;
        newpaint->hsv.sat = LIG_WARM_COLOR_PURPLE_SAT;
        break;

    case LIG_WARM_COLOR_ORDER_WHITE:
        newpaint->mode = LIGHT_PAINT_MODE_COLOR;
        newpaint->hsv.hue = LIG_WARM_COLOR_WHITE_HUE;
        newpaint->hsv.sat = LIG_WARM_COLOR_WHITE_SAT;
        break;

    case LIG_WARM_COLOR_BRIGHT_100_PRECENT:
        newpaint->mode = LIGHT_PAINT_MODE_WHITE;
        newpaint->bt.bright = 1000;
        newpaint->bt.temper = 1000;
        break;

    default:
        TAL_PR_ERR("not support:%d", curr_oder);
        return LIG_ORDER_RED;
    }

    TAL_PR_NOTICE("curr_oder:%d, warm_num:%d", curr_oder, warm_num);

    return next_oder;
}

/**
 * @brief       二十色循环
 * 
 * @param[in]   curr_oder: 当前颜色
 * @param[out]  newhsv: 下一个颜色
 * 
 * @return none
 */
STATIC LIG_STEP_TWENTY_COLOR_ORDER_E __app_dimmer_get_step_twenty_color(LIG_STEP_TWENTY_COLOR_ORDER_E curr_oder, \
                                                                        OUT COLOR_HSV_T *newhsv)
{
    LIG_STEP_TWENTY_COLOR_ORDER_E next_oder = 0;

    switch (curr_oder) {
    case LIG_TWENTY_ORDER_RED:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_RED;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_RED;
        break;
    case LIG_TWENTY_ORDER_GREEN:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_GREEN;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_GREEN;
        break;
    case LIG_TWENTY_ORDER_BLUE:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_BLUE;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_BLUE;
        break;
    case LIG_TWENTY_ORDER_WHITE:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_WHITE;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_WHITE;
        break;
    case LIG_TWENTY_ORDER_ROSY:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_ROSY;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_ROSY;
        break;
    case LIG_TWENTY_ORDER_LAWNGREEN:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_LAWNGREEN;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_LAWNGREEN;
        break;
    case LIG_TWENTY_ORDER_SAPPHIRE:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_SAPPHIRE;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_SAPPHIRE;
        break;
    case LIG_TWENTY_ORDER_ORANGE:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_ORANGE;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_ORANGE;
        break;
    case LIG_TWENTY_ORDER_ULTRAMARINE:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_ULTRAMARINE;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_ULTRAMARINE;
        break;
    case LIG_TWENTY_ORDER_PURPLEGREY:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_PURPLEGREY;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_PURPLEGREY;
        break;
    case LIG_TWENTY_ORDER_LIGHTYELLOW:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_LIGHTYELLOW;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_LIGHTYELLOW;
        break;
    case LIG_TWENTY_ORDER_SKYBLUE:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_SKYBLUE;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_SKYBLUE;
        break;
    case LIG_TWENTY_ORDER_GARNET:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_GARNET;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_GARNET;
        break;
    case LIG_TWENTY_ORDER_YELLOW:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_YELLOW;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_YELLOW;
        break;
    case LIG_TWENTY_ORDER_CYAN:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_CYAN;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_CYAN;
        break;
    case LIG_TWENTY_ORDER_PURPLE:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_PURPLE;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_PURPLE;
        break;
    case LIG_TWENTY_ORDER_CREAM:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_CREAM;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_CREAM;
        break;
    case LIG_TWENTY_ORDER_PINK:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_PINK;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_PINK;
        break;
    case LIG_TWENTY_ORDER_GREENWHITE:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_GREENWHITE;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_GREENWHITE;
        break;
    case LIG_TWENTY_ORDER_BLUEWHITE:
        newhsv->hue = LIGHT_TWENTY_COLOR_HUE_BLUEWHITE;
        newhsv->sat = LIGHT_TWENTY_COLOR_SAT_BLUEWHITE;
        break;
    default:
        TAL_PR_ERR("not support:%d", curr_oder);
        return LIG_TWENTY_ORDER_RED;
    }

    TAL_PR_NOTICE("20 color order:%d hsv:%d %d %d", curr_oder, newhsv->hue, newhsv->sat, newhsv->val);

    next_oder = (curr_oder + 1) % LIG_TWENTY_ORDER_MAX;

    return next_oder;
}

/**
 * @brief       获取下一个亮度值
 * 
 * @param[in]   shade_time_ms: 渐变时间
 * 
 * @return TRUE:is change   FALSE: not change
 */
STATIC BOOL_T __app_paint_set_next_bright_val(UINT_T shade_time_ms)
{
    BOOL_T is_change = FALSE;

    LIGHT_PAINT_T target_color = {
                                .mode = LIGHT_PAINT_MODE_COLOR,
                                .hsv.hue = LIGHT_COLOR_HUE_RED,
                                .hsv.sat = LIGHT_COLOR_RESOLUTION,
                                .hsv.val = LIGHT_COLOR_RESOLUTION,
                                .bt.bright = LIGHT_COLOR_RESOLUTION,
                                .bt.temper = LIGHT_COLOR_RESOLUTION};
    LIGHT_PAINT_T p_color = {0};

    app_dimmer_get_paint_color(&p_color);

    #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR == 1)
    //混光方案
    MIXED_BIT_T mixed = {0};
    LIGHT_PAINT_MODE_E close_mode = LIGHT_PAINT_MODE_INVALID;
    app_dimmer_get_mixed_bit(&mixed);
    if(0 == mixed.white_on && 0 == mixed.color_on){
        close_mode = LIGHT_PAINT_MODE_WHITE_COLOR;
    }else if(0 == mixed.white_on){
        close_mode = LIGHT_PAINT_MODE_WHITE;
    }else if(0 == mixed.color_on){
        close_mode = LIGHT_PAINT_MODE_COLOR;
    }
    #endif

    if (LIGHT_PAINT_MODE_WHITE == p_color.mode) {
        target_color.mode = LIGHT_PAINT_MODE_WHITE;
        target_color.bt.bright = p_color.bt.bright;
        target_color.bt.temper = p_color.bt.temper;
        target_color.bt.bright = __app_get_next_step_val(target_color.bt.bright, &g_paint_method);
        if (target_color.bt.bright != p_color.bt.bright) {
            is_change = TRUE;
        }
        // TAL_PR_DEBUG("bright %d", target_color.bt.bright);
    } else if(LIGHT_PAINT_MODE_COLOR == p_color.mode){
        target_color.mode = LIGHT_PAINT_MODE_COLOR;
        target_color.hsv.hue = p_color.hsv.hue;
        target_color.hsv.sat = p_color.hsv.sat;
        target_color.hsv.val = p_color.hsv.val;
        target_color.hsv.val = __app_get_next_step_val(target_color.hsv.val, &g_paint_method);
        if (target_color.hsv.val != p_color.hsv.val) {
            is_change = TRUE;
        }
        // TAL_PR_DEBUG("val %d", target_color.hsv.val);
    }

    if(TRUE == app_dimmer_paint_get_white_color_coexist()){
        #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR == 1)
        app_dimmer_mixed_ctrl_paint(&target_color, close_mode, shade_time_ms, FALSE, TRUE);
        #endif
    }else{
        app_dimmer_ctrl_paint_color(&target_color, shade_time_ms, FALSE, TRUE);
    }

    return is_change;
}

/**
 * @brief       获取下一个色温值
 * 
 * @param[in]   shade_time_ms: 渐变时间
 * 
 * @return TRUE:is change   FALSE: not change
 */
STATIC BOOL_T __app_paint_set_next_temper_val(UINT_T shade_time_ms)
{
    BOOL_T is_change = FALSE;

    LIGHT_PAINT_T target_color = {
                                .mode = LIGHT_PAINT_MODE_COLOR,
                                .hsv.hue = LIGHT_COLOR_HUE_RED,
                                .hsv.sat = LIGHT_COLOR_RESOLUTION,
                                .hsv.val = LIGHT_COLOR_RESOLUTION,
                                .bt.bright = LIGHT_COLOR_RESOLUTION,
                                .bt.temper = LIGHT_COLOR_RESOLUTION};
    LIGHT_PAINT_T p_color = {0};

    app_dimmer_get_paint_color(&p_color);

    #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR == 1)
    //混光方案
    MIXED_BIT_T mixed = {0};
    LIGHT_PAINT_MODE_E close_mode = LIGHT_PAINT_MODE_INVALID;
    app_dimmer_get_mixed_bit(&mixed);
    if(0 == mixed.white_on && 0 == mixed.color_on){
        close_mode = LIGHT_PAINT_MODE_WHITE_COLOR;
    }else if(0 == mixed.white_on){
        close_mode = LIGHT_PAINT_MODE_WHITE;
    }else if(0 == mixed.color_on){
        close_mode = LIGHT_PAINT_MODE_COLOR;
    }
    #endif


    target_color.mode = LIGHT_PAINT_MODE_WHITE;
    target_color.bt.bright = (g_paint_method.is_bright_follow) ? p_color.bt.bright : LIGHT_COLOR_RESOLUTION;
    target_color.bt.temper = p_color.bt.temper;
    // TAL_PR_NOTICE("> %d", target_color.bt.temper);
    target_color.bt.temper = __app_get_next_step_val(target_color.bt.temper, &g_paint_method);
    // TAL_PR_NOTICE("< %d", target_color.bt.temper);

    if (target_color.bt.temper != p_color.bt.temper) {
        is_change = TRUE;
    }

    if(TRUE == app_dimmer_paint_get_white_color_coexist()){
        #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR == 1)
        app_dimmer_mixed_ctrl_paint(&target_color, close_mode, shade_time_ms, FALSE, TRUE);
        #endif
    }else{
        app_dimmer_ctrl_paint_color(&target_color, shade_time_ms, FALSE, TRUE);
    }

    return is_change;
}

/**
 * @brief       清除七彩循环当前颜色序号
 * 
 * @param[in]   none
 * 
 * @return none
 */
VOID app_paint_set_seven_color_order_reset(VOID)
{
    g_paint_method.color_seven_order = 0;
}

/**
 * @brief       设置下一个七彩循环颜色
 * 
 * @param[in]   shade_time_ms: 渐变时间
 * 
 * @return is_change  TRUE:hue is change  FALSE：hue not change
 */
STATIC BOOL_T __app_paint_set_next_seven_color_val(UINT_T shade_time_ms)
{
    BOOL_T is_change = FALSE;
    LIGHT_PAINT_T target_color = {
                                .mode = LIGHT_PAINT_MODE_COLOR,
                                .hsv.hue = LIGHT_COLOR_HUE_RED,
                                .hsv.sat = LIGHT_COLOR_RESOLUTION,
                                .hsv.val = LIGHT_COLOR_RESOLUTION,
                                .bt.bright = LIGHT_COLOR_RESOLUTION,
                                .bt.temper = LIGHT_COLOR_RESOLUTION};
    COLOR_HSV_T hsv = {0, 0, 0};
    LIGHT_PAINT_T p_color = {0};

    app_dimmer_get_paint_color(&p_color);

    #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR == 1)
    //混光方案
    MIXED_BIT_T mixed = {0};
    LIGHT_PAINT_MODE_E close_mode = LIGHT_PAINT_MODE_INVALID;
    app_dimmer_get_mixed_bit(&mixed);
    if(0 == mixed.white_on && 0 == mixed.color_on){
        close_mode = LIGHT_PAINT_MODE_WHITE_COLOR;
    }else if(0 == mixed.white_on){
        close_mode = LIGHT_PAINT_MODE_WHITE;
    }else if(0 == mixed.color_on){
        close_mode = LIGHT_PAINT_MODE_COLOR;
    }
    #endif

    hsv.hue = p_color.hsv.hue;
    hsv.sat = p_color.hsv.sat;
    hsv.val = (g_paint_method.is_bright_follow) ? p_color.hsv.val : LIGHT_COLOR_RESOLUTION;

    g_paint_method.color_seven_order = __app_dimmer_get_step_color(&g_paint_method, &hsv);
    TAL_PR_NOTICE("hsv:%d %d %d", hsv.hue, hsv.sat, hsv.val);
    target_color.mode = LIGHT_PAINT_MODE_COLOR;
    target_color.hsv.hue = hsv.hue;
    target_color.hsv.sat = hsv.sat;
    target_color.hsv.val = hsv.val;

    if (target_color.hsv.hue != p_color.hsv.hue) {
        is_change = TRUE;
    }

    if(TRUE == app_dimmer_paint_get_white_color_coexist()){
        #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR == 1)
        app_dimmer_mixed_ctrl_paint(&target_color, close_mode, shade_time_ms, FALSE, TRUE);
        #endif
    }else{
        app_dimmer_ctrl_paint_color(&target_color, shade_time_ms, FALSE, TRUE);
    }

    return is_change;
}

STATIC UCHAR_T g_warm_color_num = 5;

/**
 * @brief       设置色温/彩光颜色数量
 * 
 * @param[in]   warm_num: 色温/彩光数量
 * 
 * @return none
 */
VOID app_paint_set_warm_color_method(UCHAR_T warm_num)
{
    if(warm_num <= 5) {
        g_warm_color_num = warm_num;
    } else {
        TAL_PR_ERR("not support warm_num:%d", warm_num);
    }
}

/**
 * @brief       获取色温/彩光颜色当前序号
 * 
 * @param[in]   none
 * 
 * @return 白彩切换颜色序号
 */
UCHAR_T app_paint_get_warm_color_order(VOID)
{
    return g_paint_method.white_color_order;
}

/**
 * @brief       复位色温/彩光颜色序号
 * 
 * @param[in]   none
 * 
 * @return none
 */
VOID app_paint_set_warm_color_cnt_reset(VOID)
{
    g_paint_method.white_color_order = 0;
}

/**
 * @brief       设置下一个色温/彩光颜色
 * 
 * @param[in]   shade_time_ms: 渐变时间
 * 
 * @return 下一个颜色模式
 */
STATIC LIGHT_PAINT_MODE_E __app_paint_set_next_warm_color_val(UINT_T shade_time_ms)
{
    LIGHT_PAINT_T target_color = {
                                .mode = LIGHT_PAINT_MODE_COLOR,
                                .hsv.hue = LIGHT_COLOR_HUE_RED,
                                .hsv.sat = LIGHT_COLOR_RESOLUTION,
                                .hsv.val = LIGHT_COLOR_RESOLUTION,
                                .bt.bright = LIGHT_COLOR_RESOLUTION,
                                .bt.temper = LIGHT_COLOR_RESOLUTION};
    LIGHT_PAINT_T p_color = {0};

    app_dimmer_get_paint_color(&p_color);

    p_color.hsv.hue = p_color.hsv.hue;
    p_color.hsv.sat = p_color.hsv.sat;
    p_color.hsv.val = (g_paint_method.is_bright_follow) ? p_color.hsv.val : LIGHT_COLOR_RESOLUTION;
    p_color.bt.bright = (g_paint_method.is_bright_follow) ? p_color.bt.bright : LIGHT_COLOR_RESOLUTION;
    p_color.bt.temper = p_color.bt.temper;

    g_paint_method.white_color_order = __app_dimmer_get_step_warm_color7(g_paint_method.white_color_order, g_warm_color_num, &p_color);
    if(LIGHT_PAINT_MODE_WHITE == p_color.mode) {
        target_color.mode = LIGHT_PAINT_MODE_WHITE;
        target_color.bt.bright = p_color.bt.bright;
        target_color.bt.temper = p_color.bt.temper;
    } else {
        target_color.mode = LIGHT_PAINT_MODE_COLOR;
        target_color.hsv.hue = p_color.hsv.hue;
        target_color.hsv.sat = p_color.hsv.sat;
        target_color.hsv.val = p_color.hsv.val;
    }

    TAL_PR_NOTICE("order:%d mode:%d hsv:%d %d %d %d %d", g_paint_method.white_color_order, target_color.mode, target_color.hsv.hue, \
                                                        target_color.hsv.sat, target_color.hsv.val, target_color.bt.bright, target_color.bt.temper);

    app_dimmer_ctrl_paint_color(&target_color, shade_time_ms, FALSE, TRUE);

    return target_color.mode;
}

/**
 * @brief       二十彩循环序号复位
 * 
 * @param[in]   none
 * 
 * @return none
 */
VOID app_paint_set_twenty_color_hue_sat_order_reset(VOID)
{
    g_paint_method.color_twenty_order = 0;
}

/**
 * @brief       设置下一个二十彩循环颜色
 * 
 * @param[in]   shade_time_ms: 渐变时间
 * 
 * @return none
 */
STATIC VOID_T __app_paint_set_next_twenty_color_hue_sat_val(UINT_T shade_time_ms)
{
    LIGHT_PAINT_T target_color = {
                                .mode = LIGHT_PAINT_MODE_COLOR,
                                .hsv.hue = LIGHT_COLOR_HUE_RED,
                                .hsv.sat = LIGHT_COLOR_RESOLUTION,
                                .hsv.val = LIGHT_COLOR_RESOLUTION,
                                .bt.bright = LIGHT_COLOR_RESOLUTION,
                                .bt.temper = LIGHT_COLOR_RESOLUTION};
    COLOR_HSV_T hsv = {0, 0, 0};
    LIGHT_PAINT_T p_color = {0};

    app_dimmer_get_paint_color(&p_color);

    hsv.hue = p_color.hsv.hue;
    hsv.sat = p_color.hsv.sat;
    hsv.val = (g_paint_method.is_bright_follow) ? p_color.hsv.val : LIGHT_COLOR_RESOLUTION;

    g_paint_method.color_twenty_order = __app_dimmer_get_step_twenty_color(g_paint_method.color_twenty_order, &hsv);
    target_color.mode = LIGHT_PAINT_MODE_COLOR;
    target_color.hsv.hue = hsv.hue;
    target_color.hsv.sat = hsv.sat;
    target_color.hsv.val = hsv.val;
    
    app_dimmer_ctrl_paint_color(&target_color, shade_time_ms, FALSE, TRUE);

    return;
}

/**
 * @brief       设置下一个色度
 * 
 * @param[in]   shade_time_ms: 渐变时间
 * 
 * @return none
 */
STATIC BOOL_T __app_paint_set_next_hue(UINT_T shade_time_ms)
{
    LIGHT_PAINT_T target_color = {
                                .mode = LIGHT_PAINT_MODE_COLOR,
                                .hsv.hue = LIGHT_COLOR_HUE_RED,
                                .hsv.sat = LIGHT_COLOR_RESOLUTION,
                                .hsv.val = LIGHT_COLOR_RESOLUTION,
                                .bt.bright = LIGHT_COLOR_RESOLUTION,
                                .bt.temper = LIGHT_COLOR_RESOLUTION};
    LIGHT_PAINT_T p_color = {0};
    BOOL_T is_change = FALSE;
    
    app_dimmer_get_paint_color(&p_color);

    #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR == 1)
    //混光方案
    MIXED_BIT_T mixed = {0};
    LIGHT_PAINT_MODE_E close_mode = LIGHT_PAINT_MODE_INVALID;
    app_dimmer_get_mixed_bit(&mixed);
    if(0 == mixed.white_on && 0 == mixed.color_on){
        close_mode = LIGHT_PAINT_MODE_WHITE_COLOR;
    }else if(0 == mixed.white_on){
        close_mode = LIGHT_PAINT_MODE_WHITE;
    }else if(0 == mixed.color_on){
        close_mode = LIGHT_PAINT_MODE_COLOR;
    }
    #endif

    p_color.hsv.val = (g_paint_method.is_bright_follow) ? p_color.hsv.val : LIGHT_COLOR_RESOLUTION;

    target_color.hsv.hue = __app_get_next_step_val(p_color.hsv.hue, &g_paint_method);
    target_color.mode = LIGHT_PAINT_MODE_COLOR;
    target_color.hsv.sat = p_color.hsv.sat;
    target_color.hsv.val = (g_paint_method.is_bright_follow) ? p_color.hsv.val : LIGHT_COLOR_RESOLUTION;

    if(p_color.hsv.hue != target_color.hsv.hue){
        is_change = TRUE;
    }

    if(TRUE == app_dimmer_paint_get_white_color_coexist()){
        #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR == 1)
        app_dimmer_mixed_ctrl_paint(&target_color, close_mode, shade_time_ms, FALSE, TRUE);
        #endif
    }else{
        app_dimmer_ctrl_paint_color(&target_color, shade_time_ms, FALSE, TRUE);
    }

    return is_change;
}


/**
 * @brief       设置下一个饱和度
 * 
 * @param[in]   shade_time_ms: 渐变时间
 * 
 * @return none
 */
STATIC BOOL_T __app_paint_set_next_sat(UINT_T shade_time_ms)
{
    LIGHT_PAINT_T target_color = {
                                .mode = LIGHT_PAINT_MODE_COLOR,
                                .hsv.hue = LIGHT_COLOR_HUE_RED,
                                .hsv.sat = LIGHT_COLOR_RESOLUTION,
                                .hsv.val = LIGHT_COLOR_RESOLUTION,
                                .bt.bright = LIGHT_COLOR_RESOLUTION,
                                .bt.temper = LIGHT_COLOR_RESOLUTION};
    LIGHT_PAINT_T p_color = {0};
    BOOL_T is_change = FALSE;
    
    app_dimmer_get_paint_color(&p_color);

    #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR == 1)
    //混光方案
    MIXED_BIT_T mixed = {0};
    LIGHT_PAINT_MODE_E close_mode = LIGHT_PAINT_MODE_INVALID;
    app_dimmer_get_mixed_bit(&mixed);
    if(0 == mixed.white_on && 0 == mixed.color_on){
        close_mode = LIGHT_PAINT_MODE_WHITE_COLOR;
    }else if(0 == mixed.white_on){
        close_mode = LIGHT_PAINT_MODE_WHITE;
    }else if(0 == mixed.color_on){
        close_mode = LIGHT_PAINT_MODE_COLOR;
    }
    #endif

    p_color.hsv.val = (g_paint_method.is_bright_follow) ? p_color.hsv.val : LIGHT_COLOR_RESOLUTION;

    target_color.mode = LIGHT_PAINT_MODE_COLOR;
    target_color.hsv.hue = p_color.hsv.hue;
    target_color.hsv.sat = __app_get_next_step_val(p_color.hsv.sat, &g_paint_method);
    target_color.hsv.val = (g_paint_method.is_bright_follow) ? p_color.hsv.val : LIGHT_COLOR_RESOLUTION;

    if(p_color.hsv.sat != target_color.hsv.sat){
        is_change = TRUE;
    }

    if(TRUE == app_dimmer_paint_get_white_color_coexist()){
        #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR == 1)
        app_dimmer_mixed_ctrl_paint(&target_color, close_mode, shade_time_ms, FALSE, TRUE);
        #endif
    }else{
        app_dimmer_ctrl_paint_color(&target_color, shade_time_ms, FALSE, TRUE);
    }

    return is_change;
}


/**
 * @brief       注册模式上传回调
 * 
 * @param[in]   mode_upload_cb: 模式上传回调
 * 
 * @return none
 */
VOID_T app_dimmer_paint_method_mode_upload_resgister(PAINT_MODE_UPLOAD mode_upload_cb)
{
    if(NULL == mode_upload_cb) {
        TAL_PR_ERR("mode_upload_cb is NULL");
        return;
    }
    sg_paint_mode_upload = mode_upload_cb;
}

/**
 * @brief       注册无极调节到达极值处理 
 * 
 * @param[in]   stepless_end_cb: 到达极值处理回调
 * 
 * @return none
 */
VOID_T app_dimmer_paint_method_stepless_end_resgister(PAINT_STEPLESS_END stepless_end_cb)
{
    if(NULL == stepless_end_cb) {
        TAL_PR_ERR("stepless_end_cb is NULL");
        return;
    }
    sg_paint_stepless_end = stepless_end_cb;
}
/**
 * @brief       长按功能定时器回调
 * 
 * @param[in]   timerID: 定时器ID
 * @param[in]   pTimerArg: 定时器参数
 * 
 * @return none
 */
STATIC VOID_T __app_paint_countinue_set_timer_cb(TIMER_ID timerID, VOID_T *pTimerArg)
{
    // TAL_PR_NOTICE("continue set timer cb");
    BOOL_T is_change = FALSE;
    STATIC BOOL_T last_change = FALSE;
    LIGHT_PAINT_MODE_E cur_mode = LIGHT_PAINT_MODE_COLOR;

    switch (g_paint_method.type) {
    case CONTINUE_STEP_BRIGHT: {
        __app_paint_set_next_bright_val(APP_PAINT_SHADE_DEF_TIME);
        // dp upload
        app_dimmer_paint_syn();
    } break;
    case CONTINUE_STEP_TEMPER: {
        __app_paint_set_next_temper_val(APP_PAINT_SHADE_DEF_TIME);
        // dp upload
        app_dimmer_paint_syn();
    }break;
    case CONTINUE_STEP_HUE: {
    } break;
    case CONTINUE_STEP_SAT:{
    }break;
    case CONTINUE_STEPLESS_BRIGHT: {
        STATIC UINT_T s_time_bright = 0;
        BOOL_T should_stop = FALSE;

        is_change = __app_paint_set_next_bright_val(0);

        if(PAINT_STEP_NO_CYCLE_ONE_WAY == g_paint_method.cycle_type){
            //单向不循环, 亮度到达极值, 停止
            LIGHT_PAINT_T p_color = {0};

            app_dimmer_get_paint_color(&p_color);

            if (LIGHT_PAINT_MODE_WHITE == p_color.mode) {
                if ((PAINT_STEP_DIR_ADD == g_paint_method.dir) && (p_color.bt.bright >= g_paint_method.val_max)) {
                    should_stop = TRUE;
                } else if ((PAINT_STEP_DIR_SUB == g_paint_method.dir) && (p_color.bt.bright <= g_paint_method.val_min)) {
                    should_stop = TRUE;
                }
            } else if (LIGHT_PAINT_MODE_COLOR == p_color.mode) {
                if ((PAINT_STEP_DIR_ADD == g_paint_method.dir) && (p_color.hsv.val >= g_paint_method.val_max)) {
                    should_stop = TRUE;
                } else if ((PAINT_STEP_DIR_SUB == g_paint_method.dir) && (p_color.hsv.val <= g_paint_method.val_min)) {
                    should_stop = TRUE;
                }
            }

            if (should_stop) {
                tal_sw_timer_stop(timerID);
                if(sg_paint_stepless_end != NULL){
                    sg_paint_stepless_end(g_paint_method.type);
                }
                g_paint_method.type = PAINT_METHOD_TP_INVALID;
                TAL_PR_NOTICE("stepless bright stop");
            }
        }

        s_time_bright += g_paint_method.interval_time;
        if ((s_time_bright >= STEPLESS_UPLOAD_PERIODER) || should_stop) {
            if((TRUE == is_change) || (last_change != is_change)){
                s_time_bright = 0;
                // dp upload
                app_dimmer_paint_syn();
                #if defined(ENABLE_LIGHT_WHITE_COLOR_COEXIST) && (ENABLE_LIGHT_WHITE_COLOR_COEXIST == 1)
                if(TRUE == app_dimmer_paint_get_white_color_coexist()){
                    #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR)
                    app_dimmer_mixed_syn();
                    #endif
                }
                #endif
            }
            last_change = is_change;
        }

    } break;
    case CONTINUE_STEPLESS_TEMPER: {
        STATIC UINT_T s_time_temper = 0;
        BOOL_T should_stop = FALSE;

        is_change = __app_paint_set_next_temper_val(0);

        if(PAINT_STEP_NO_CYCLE_ONE_WAY == g_paint_method.cycle_type){
            //单向不循环, 亮度到达极值, 停止
            LIGHT_PAINT_T p_color = {0};

            app_dimmer_get_paint_color(&p_color);

            if (LIGHT_PAINT_MODE_WHITE == p_color.mode) {
                if ((PAINT_STEP_DIR_ADD == g_paint_method.dir) && (p_color.bt.temper >= g_paint_method.val_max)) {
                    should_stop = TRUE;
                } else if ((PAINT_STEP_DIR_SUB == g_paint_method.dir) && (p_color.bt.temper <= g_paint_method.val_min)) {
                    should_stop = TRUE;
                }
            }

            if (should_stop) {
                tal_sw_timer_stop(timerID);
                if(sg_paint_stepless_end != NULL){
                    sg_paint_stepless_end(g_paint_method.type);
                }
                g_paint_method.type = PAINT_METHOD_TP_INVALID;
                TAL_PR_NOTICE("stepless tempr stop");
            }
        }

        s_time_temper += g_paint_method.interval_time;
        if ((s_time_temper >= STEPLESS_UPLOAD_PERIODER) || should_stop) {
            if((TRUE == is_change) || (last_change != is_change)){
                s_time_temper = 0;
                // dp upload
                app_dimmer_paint_syn();
                #if defined(ENABLE_LIGHT_WHITE_COLOR_COEXIST) && (ENABLE_LIGHT_WHITE_COLOR_COEXIST == 1)
                if(TRUE == app_dimmer_paint_get_white_color_coexist()){
                    #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR)
                    app_dimmer_mixed_syn();
                    #endif
                }
                #endif
            }
            last_change = is_change;
        }
    } break;
    case CONTINUE_STEPLESS_HUE: {
        STATIC UINT_T s_time_hue = 0;
        BOOL_T should_stop = FALSE;

        is_change = __app_paint_set_next_hue(APP_PAINT_SHADE_DEF_TIME);
        
        if(PAINT_STEP_NO_CYCLE_ONE_WAY == g_paint_method.cycle_type){
            //单向不循环, 亮度到达极值, 停止
            LIGHT_PAINT_T p_color = {0};

            app_dimmer_get_paint_color(&p_color);

            if (LIGHT_PAINT_MODE_COLOR == p_color.mode) {
                if ((PAINT_STEP_DIR_ADD == g_paint_method.dir) && (p_color.hsv.hue >= g_paint_method.val_max)) {
                    should_stop = TRUE;
                } else if ((PAINT_STEP_DIR_SUB == g_paint_method.dir) && (p_color.hsv.hue <= g_paint_method.val_min)) {
                    should_stop = TRUE;
                }
            }

            if (should_stop) {
                if(sg_paint_stepless_end != NULL){
                    sg_paint_stepless_end(g_paint_method.type);
                }
                tal_sw_timer_stop(timerID);
                g_paint_method.type = PAINT_METHOD_TP_INVALID;
                TAL_PR_NOTICE("stepless hue stop");
            }
        }

        s_time_hue += g_paint_method.interval_time;
        if ((s_time_hue >= STEPLESS_UPLOAD_PERIODER) || should_stop) {
            if((TRUE == is_change) || (last_change != is_change)){
                s_time_hue = 0;
                // dp upload
                app_dimmer_paint_syn();
                #if defined(ENABLE_LIGHT_WHITE_COLOR_COEXIST) && (ENABLE_LIGHT_WHITE_COLOR_COEXIST == 1)
                if(TRUE == app_dimmer_paint_get_white_color_coexist()){
                    #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR)
                    app_dimmer_mixed_syn();
                    #endif
                }
                #endif
            }
            last_change = is_change;
        }
    } break;
    case CONTINUE_STEPLESS_SAT: {
        STATIC UINT_T s_time_sat = 0;
        BOOL_T should_stop = FALSE;

        is_change = __app_paint_set_next_sat(APP_PAINT_SHADE_DEF_TIME);

        if(PAINT_STEP_NO_CYCLE_ONE_WAY == g_paint_method.cycle_type){
            //单向不循环, 亮度到达极值, 停止
            LIGHT_PAINT_T p_color = {0};

            app_dimmer_get_paint_color(&p_color);

            if (LIGHT_PAINT_MODE_COLOR == p_color.mode) {
                if ((PAINT_STEP_DIR_ADD == g_paint_method.dir) && (p_color.hsv.sat >= g_paint_method.val_max)) {
                    should_stop = TRUE;
                } else if ((PAINT_STEP_DIR_SUB == g_paint_method.dir) && (p_color.hsv.sat <= g_paint_method.val_min)) {
                    should_stop = TRUE;
                }
            }

            if (should_stop) {
                if(sg_paint_stepless_end != NULL){
                    sg_paint_stepless_end(g_paint_method.type);
                }
                tal_sw_timer_stop(timerID);
                g_paint_method.type = PAINT_METHOD_TP_INVALID;
                TAL_PR_NOTICE("stepless sat stop");
            }
        }

        s_time_sat += g_paint_method.interval_time;
        if ((s_time_sat >= STEPLESS_UPLOAD_PERIODER) || should_stop) {
            if((TRUE == is_change) || (last_change != is_change)){
                s_time_sat = 0;
                // dp upload
                app_dimmer_paint_syn();
                #if defined(ENABLE_LIGHT_WHITE_COLOR_COEXIST) && (ENABLE_LIGHT_WHITE_COLOR_COEXIST == 1)
                if(TRUE == app_dimmer_paint_get_white_color_coexist()){
                    #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR)
                    app_dimmer_mixed_syn();
                    #endif
                }
                #endif
            }
            last_change = is_change;
        }
    } break;
    
    case CONTINUE_STEP_COLOR: {
        __app_paint_set_next_seven_color_val(APP_PAINT_SHADE_DEF_TIME);
        // dp upload
        app_dimmer_paint_syn();
    } break;

    case CONTINUE_STEP_WARM_COLOR7: {
        cur_mode = __app_paint_set_next_warm_color_val(APP_PAINT_SHADE_DEF_TIME);
        // dp upload
        if(NULL != sg_paint_mode_upload) {
            sg_paint_mode_upload(cur_mode);
        }

        app_dimmer_paint_syn();
    } break;
    
    case CONTINUE_STEP_TWENTY_HUE: {
        __app_paint_set_next_twenty_color_hue_sat_val(APP_PAINT_SHADE_DEF_TIME);
        // dp upload
        app_dimmer_paint_syn();
    } break;

    default: {
        TAL_PR_ERR("not support type:%d", g_paint_method.type);
        tal_sw_timer_stop(timerID);
    } break;

    }

    return;
}

/**
 * @brief         颜色设置方式管理初始化模式
 *
 * @param[in] : none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_dimmer_paint_method_init(VOID_T)
{
    OPERATE_RET op_ret = OPRT_OK;

    if (TRUE == is_paint_method_init) {
        return OPRT_OK;
    }

    op_ret = tal_sw_timer_create(__app_paint_countinue_set_timer_cb, NULL, &g_continue_tm_id);
    if (op_ret != OPRT_OK) {
        TAL_PR_ERR("add timer failed !!!");
        return op_ret;
    }

    op_ret = tal_sw_timer_create(__app_paint_stay_timer_cb, NULL, &g_stay_tm_id);
    if (op_ret != OPRT_OK) {
        TAL_PR_ERR("add timer failed !!!");
        return op_ret;
    }

    g_paint_method.cycle_type = PAINT_STEP_CYCLE_TWO_WAY;
    g_paint_method.dir      = PAINT_STEP_DIR_ADD;
    g_paint_method.val_max  = LIG_PERCENT_TO_INT(STEP_VALUE_PERCENT_MAX, LIGHT_COLOR_RESOLUTION);
    g_paint_method.val_min  = LIG_PERCENT_TO_INT(STEP_VALUE_PERCENT_MIN, LIGHT_COLOR_RESOLUTION);

    is_paint_method_init = TRUE;

    return OPRT_OK;
}

/**
 * @brief         退出调光调色
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_dimmer_exit_paint_method(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;

    TUYA_CALL_ERR_LOG(tal_sw_timer_stop(g_continue_tm_id));

    g_paint_method.type = PAINT_METHOD_TP_INVALID;
    g_paint_method.color_seven_order = LIG_ORDER_RED;
    g_paint_method.color_sixteen_order = LIG_SIXTEEN_ORDER_RED;
    g_paint_method.color_twenty_order = LIG_TWENTY_ORDER_RED;
    g_paint_method.white_color_order = LIG_WARM_COLOR_ORDER_0_PRECENT;

    return;
}

/**
 * @brief          设置rgb混光数据（混白光和混暖光）
 *
 * @param[in] :   tp         设置混光类型
 * @param[in] :   p_color    颜色数据，只取Hue sat
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET app_set_paint_method_rgb_mix_color(PAINT_RGB_MIX_TP_E tp, LIGHT_HSV_T *p_color)
{
    TY_APP_PARAM_CHECK(tp <= LIG_RGB_MIX_WARM);
    TY_APP_PARAM_CHECK(p_color != NULL);

    g_def_rgb_mix_color[tp].hue = p_color->hue;
    g_def_rgb_mix_color[tp].sat = p_color->sat;

    return OPRT_OK;
}

/**
 * @brief          设置调光调色方法的步进参数
 *
 * @param[in] :   step_percent    步进百分比 range:0~100
 *
 * @return none
 */
VOID_T app_set_paint_method_step(UCHAR_T step_percent)
{
    g_paint_method.step_val = LIG_PERCENT_TO_INT(step_percent, LIGHT_COLOR_RESOLUTION);
}

/**
 * @brief   设置HSV颜色
 *
 * @param[in] : color_idx: 颜色索引
 *
 * @return none
 */
VOID_T app_paint_single_set_sixteen_hsv(LIG_STEP_SIXTEEN_COLOR_ORDER_E color_idx)
{
    COLOR_HSV_T hsv = {0, 0, 0};
    LIGHT_PAINT_T target_color = {
                                .mode = LIGHT_PAINT_MODE_COLOR,
                                .hsv.hue = LIGHT_COLOR_HUE_RED,
                                .hsv.sat = LIGHT_COLOR_RESOLUTION,
                                .hsv.val = LIGHT_COLOR_RESOLUTION,
                                .bt.bright = LIGHT_COLOR_RESOLUTION,
                                .bt.temper = LIGHT_COLOR_RESOLUTION};
    LIGHT_PAINT_T p_color = {0};

    app_dimmer_get_paint_color(&p_color);

    __app_smear_get_sixteen_step_color(color_idx, &hsv);

    hsv.val = (g_paint_method.is_bright_follow) ? p_color.hsv.val : LIGHT_COLOR_RESOLUTION;

    target_color.mode = LIGHT_PAINT_MODE_COLOR;
    target_color.hsv.hue = hsv.hue;
    target_color.hsv.sat = hsv.sat;
    target_color.hsv.val = hsv.val;
    app_dimmer_ctrl_paint_color(&target_color, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);

    return;
}

/**
 * @brief   设置HSV颜色
 *
 * @param[in] : color_idx: 颜色索引
 *
 * @return none
 */
VOID_T app_paint_single_set_color_hsv(LIG_STEP_COLOR_ORDER_E color_idx)
{
    COLOR_HSV_T hsv = {0, 0, 0};
    LIGHT_PAINT_T target_color = {
                                .mode = LIGHT_PAINT_MODE_COLOR,
                                .hsv.hue = LIGHT_COLOR_HUE_RED,
                                .hsv.sat = LIGHT_COLOR_RESOLUTION,
                                .hsv.val = LIGHT_COLOR_RESOLUTION,
                                .bt.bright = LIGHT_COLOR_RESOLUTION,
                                .bt.temper = LIGHT_COLOR_RESOLUTION};
    LIGHT_PAINT_T p_color = {0};

    app_dimmer_get_paint_color(&p_color);

    __app_smear_get_color_step_hue(color_idx, &hsv);

    hsv.val = (g_paint_method.is_bright_follow) ? p_color.hsv.val : LIGHT_COLOR_RESOLUTION;

    TAL_PR_DEBUG("hsv:%d %d %d", hsv.hue, hsv.sat, hsv.val);

    target_color.mode = LIGHT_PAINT_MODE_COLOR;
    target_color.hsv.hue = hsv.hue;
    target_color.hsv.sat = hsv.sat;
    target_color.hsv.val = hsv.val;
    app_dimmer_ctrl_paint_color(&target_color, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);

    return;    
}

/**
 * @brief          单次色温步进调整
 *
 * @param[in] : p_name: handle名称
 *              dir: 调节方向
 *
 * @return none
 */
VOID_T app_paint_single_step_set_temper(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir)
{
    BOOL_T is_change = FALSE;

    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint function not init");
        return;
    }

    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (SINGLE_STEP_TEMPER != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, SINGLE_STEP_TEMPER);
        g_paint_method.type = SINGLE_STEP_TEMPER;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    if(dir < PAINT_STEP_DIR_MAX) {
        g_paint_method.dir = dir;
    }
    TAL_PR_DEBUG("temper input dir=%d, set dir:%d", dir, g_paint_method.dir);

    is_change = __app_paint_set_next_temper_val(APP_PAINT_SHADE_DEF_TIME);

    if (is_change) {
        // dp upload
        app_dimmer_paint_syn();

        #if defined(ENABLE_LIGHT_WHITE_COLOR_COEXIST) && (ENABLE_LIGHT_WHITE_COLOR_COEXIST == 1)
        if(TRUE == app_dimmer_paint_get_white_color_coexist()){
            #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR)
            app_dimmer_mixed_syn();//上报混光dp
            #endif
        }
        #endif
    }

    return;
}

/**
 * @brief          单次色温步进调整(不循环)
 *
 * @param[in] : p_name: handle名称
 *              dir: 调节方向
 *
 * @return none
 */
VOID_T app_paint_single_step_set_temper_no_cycle(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir)
{
    BOOL_T is_change = FALSE;

    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint function not init");
        return;
    }

    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (SINGLE_STEP_TEMPER != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, SINGLE_STEP_TEMPER);
        g_paint_method.type = SINGLE_STEP_TEMPER;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    if(dir < PAINT_STEP_DIR_MAX) {
        g_paint_method.dir = dir;
    }
    g_paint_method.cycle_type = PAINT_STEP_NO_CYCLE_ONE_WAY;

    is_change = __app_paint_set_next_temper_val(APP_PAINT_SHADE_DEF_TIME);

    if(is_change){
        // dp upload
        app_dimmer_paint_syn();
    }

    return;
}

/**
 * @brief          单次亮度步进调整
 *
 * @param[in] : p_name: handle名称
 *              dir: 调节方向
 *
 * @return none
 */
VOID_T app_paint_single_step_set_bright(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir)
{
    BOOL_T is_change = FALSE;

    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint function not init");
        return;
    }

    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (SINGLE_STEP_BRIGHT != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, SINGLE_STEP_BRIGHT);
        g_paint_method.type = SINGLE_STEP_BRIGHT;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    if(dir < PAINT_STEP_DIR_MAX) {
        g_paint_method.dir = dir;
    }
    TAL_PR_DEBUG("bright input dir=%d, set dir:%d", dir, g_paint_method.dir);

    is_change = __app_paint_set_next_bright_val(APP_PAINT_SHADE_DEF_TIME);

    if(is_change){
        // dp upload
        app_dimmer_paint_syn();

        #if defined(ENABLE_LIGHT_WHITE_COLOR_COEXIST) && (ENABLE_LIGHT_WHITE_COLOR_COEXIST == 1)
        if(TRUE == app_dimmer_paint_get_white_color_coexist()){
            #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR)
            app_dimmer_mixed_syn();
            #endif
        }
        #endif
    }

    return;
}

/**
 * @brief          单次亮度步进调整(不循环)
 *
 * @param[in] : p_name: handle名称
 *              dir: 调节方向
 *
 * @return none
 */
VOID_T app_paint_single_step_set_bright_no_cycle(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir)
{
    BOOL_T is_change = FALSE;

    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint function not init");
        return;
    }

    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (SINGLE_STEP_BRIGHT != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, SINGLE_STEP_BRIGHT);
        g_paint_method.type = SINGLE_STEP_BRIGHT;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    if(dir < PAINT_STEP_DIR_MAX) {
        g_paint_method.dir = dir;
    }
    g_paint_method.cycle_type = PAINT_STEP_NO_CYCLE_ONE_WAY;

    is_change = __app_paint_set_next_bright_val(APP_PAINT_SHADE_DEF_TIME);

    if(is_change){
        // dp upload
        app_dimmer_paint_syn();
    }
    return;
}


/**
 * @brief          单次色度步进调整
 *
 * @param[in] : p_name: handle名称
 * @param[in] : dir: 调节方向
 *
 * @return none
 */
VOID_T app_paint_single_step_set_hue(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir)
{
    BOOL_T is_change = FALSE;

    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint function not init");
        return;
    }

    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (SINGLE_STEP_HUE != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, SINGLE_STEP_HUE);
        g_paint_method.type = SINGLE_STEP_HUE;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    if(dir < PAINT_STEP_DIR_MAX) {
        g_paint_method.dir = dir;
    }

    is_change = __app_paint_set_next_hue(APP_PAINT_SHADE_DEF_TIME);

    // dp upload
    if(is_change){
        app_dimmer_paint_syn();
    
        #if defined(ENABLE_LIGHT_WHITE_COLOR_COEXIST) && (ENABLE_LIGHT_WHITE_COLOR_COEXIST == 1)
        if(TRUE == app_dimmer_paint_get_white_color_coexist()){
            #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR)
            app_dimmer_mixed_syn();//上报混光dp
            #endif
        }
        #endif
    }

    return;
}


/**
 * @brief          单次饱和度步进调整
 *
 * @param[in] : p_name: handle名称
 * @param[in] : dir: 调节方向
 *
 * @return none
 */
VOID_T app_paint_single_step_set_sat(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir)
{
    BOOL_T is_change = FALSE;

    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint function not init");
        return;
    }

    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (SINGLE_STEP_SAT != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, SINGLE_STEP_SAT);
        g_paint_method.type = SINGLE_STEP_SAT;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    if(dir < PAINT_STEP_DIR_MAX) {
        g_paint_method.dir = dir;
    }

    is_change = __app_paint_set_next_sat(APP_PAINT_SHADE_DEF_TIME);

    // dp upload
    if(is_change){
        app_dimmer_paint_syn();

        #if defined(ENABLE_LIGHT_WHITE_COLOR_COEXIST) && (ENABLE_LIGHT_WHITE_COLOR_COEXIST == 1)
        if(TRUE == app_dimmer_paint_get_white_color_coexist()){
            #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR)
            app_dimmer_mixed_syn();//上报混光dp
            #endif
        }
        #endif
    }

    return;
}


/**
 * @brief          单次16色步进调整
 *
 * @param[in] : dir: 调节方向
 *
 * @return none
 */
VOID_T app_paint_single_step_set_sixteen_hue(BOOL_T dir)
{
    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint function not init");
        return;
    }

    COLOR_HSV_T hsv = {0, 0, 0};

    LIGHT_PAINT_T target_color = {
                                .mode = LIGHT_PAINT_MODE_COLOR,
                                .hsv.hue = LIGHT_COLOR_HUE_RED,
                                .hsv.sat = LIGHT_COLOR_RESOLUTION,
                                .hsv.val = LIGHT_COLOR_RESOLUTION,
                                .bt.bright = LIGHT_COLOR_RESOLUTION,
                                .bt.temper = LIGHT_COLOR_RESOLUTION};
    LIGHT_PAINT_T p_color = {0};

    app_dimmer_get_paint_color(&p_color);

    if (dir) {
        g_paint_method.color_sixteen_order = (g_paint_method.color_sixteen_order + 1) % LIG_SIXTEEN_ORDER_MAX;
    } else {
        if (g_paint_method.color_sixteen_order > LIG_SIXTEEN_ORDER_RED) {
            g_paint_method.color_sixteen_order -= 1;
        } else {
            g_paint_method.color_sixteen_order = LIG_SIXTEEN_ORDER_RGB_WARM_COLD;
        }
    }

    hsv.hue = p_color.hsv.hue;
    hsv.sat = p_color.hsv.sat;
    hsv.val = (g_paint_method.is_bright_follow) ? p_color.hsv.val : LIGHT_COLOR_RESOLUTION;

    __app_smear_get_sixteen_step_color(g_paint_method.color_sixteen_order, &hsv);
    target_color.mode = LIGHT_PAINT_MODE_COLOR;
    target_color.hsv.hue = hsv.hue;
    target_color.hsv.sat = hsv.sat;
    target_color.hsv.val = hsv.val;
    // app_dimmer_paint_all(SMEAR_MODE_COLOR, &target_color, APP_PAINT_SHADE_DEF_TIME);
    app_dimmer_ctrl_paint_color(&target_color, APP_PAINT_SHADE_DEF_TIME, TRUE, TRUE);

    // dp upload
    app_dimmer_paint_syn();

    return;
}

/**
 * @brief          单次颜色步进调整（7彩）
 *
 * @param[in] : p_name: handle名称
 * @param[in] : dir: 调节方向
 *
 * @return none
 */
VOID_T app_paint_single_step_set_seven_color(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir)
{
    BOOL_T is_change = FALSE;

    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint function not init");
        return;
    }

    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (SINGLE_STEP_COLOR != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, SINGLE_STEP_COLOR);
        g_paint_method.type = SINGLE_STEP_COLOR;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    if(dir < PAINT_STEP_DIR_MAX) {
        g_paint_method.dir = dir;
    }

    is_change = __app_paint_set_next_seven_color_val(APP_PAINT_SHADE_DEF_TIME);

    // dp upload
    if(is_change){
        app_dimmer_paint_syn();
    
        #if defined(ENABLE_LIGHT_WHITE_COLOR_COEXIST) && (ENABLE_LIGHT_WHITE_COLOR_COEXIST == 1)
        if(TRUE == app_dimmer_paint_get_white_color_coexist()){
            #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR)
            app_dimmer_mixed_syn();//上报混光dp
            #endif
        }
        #endif
    }

    return;
}

/**
 * @brief          单次色温+颜色步进调整（7彩）
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_single_step_set_warm3_color7(CHAR_T *p_name)
{
    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint function not init");
        return;
    }

    //此处只使用is_bright_follow字段和white_color_order字段，其他字段不使用
    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (SINGLE_STEP_COLOR != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, SINGLE_STEP_COLOR);
        g_paint_method.type = SINGLE_STEP_COLOR;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    __app_paint_set_next_warm_color_val(APP_PAINT_SHADE_DEF_TIME);

    // dp upload
    app_dimmer_paint_syn();

    return ;
}

/**
 * @brief          单次色温+颜色步进调整（7彩）
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_single_step_set_warm5_color7(CHAR_T *p_name)
{
    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint function not init");
        return;
    }

    //此处只使用is_bright_follow字段和white_color_order字段，其他字段不使用
    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (SINGLE_STEP_COLOR != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, SINGLE_STEP_COLOR);
        g_paint_method.type = SINGLE_STEP_COLOR;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    __app_paint_set_next_warm_color_val(APP_PAINT_SHADE_DEF_TIME);

    // dp upload
    app_dimmer_paint_syn();

    return;
}

/**
 * @brief          单次颜色步进调整（20彩）
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_single_step_set_twenty_color_hue_sat(CHAR_T *p_name)
{
    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint function not init");
        return;
    }

    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (SINGLE_STEP_COLOR != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, SINGLE_STEP_COLOR);
        g_paint_method.type = SINGLE_STEP_COLOR;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    __app_paint_set_next_twenty_color_hue_sat_val(APP_PAINT_SHADE_DEF_TIME);

    // dp upload
    app_dimmer_paint_syn();

    return;
}

/**
 * @brief          持续3色温+颜色步进调整（7彩）
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_continue_step_set_warm_color7(CHAR_T *p_name)
{
    OPERATE_RET rt = OPRT_OK;

    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint method not init");
        return;
    }

    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (CONTINUE_STEP_WARM_COLOR7 != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, CONTINUE_STEP_COLOR);
        g_paint_method.type = CONTINUE_STEP_WARM_COLOR7;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    TUYA_CALL_ERR_LOG(tal_sw_timer_start(g_continue_tm_id, g_paint_method.interval_time,\
                                        TAL_TIMER_CYCLE));

    return;
}

/**
 * @brief          持续颜色步进调整（20彩）
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_continue_step_set_twenty_color_hue_sat(CHAR_T *p_name)
{
    OPERATE_RET rt = OPRT_OK;

    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint method not init");
        return;
    }

    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (CONTINUE_STEP_TWENTY_HUE != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, CONTINUE_STEP_COLOR);
        g_paint_method.type = CONTINUE_STEP_TWENTY_HUE;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    TUYA_CALL_ERR_LOG(tal_sw_timer_start(g_continue_tm_id, g_paint_method.interval_time,\
                                        TAL_TIMER_CYCLE));

    return;
}

/**
 * @brief          持续亮度步进调整
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_continue_step_set_temper(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir)
{
    OPERATE_RET rt = 0;

    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint method not init");
        return;
    }

    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (CONTINUE_STEP_TEMPER != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, CONTINUE_STEP_TEMPER);
        g_paint_method.type = CONTINUE_STEP_TEMPER;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    if(dir < PAINT_STEP_DIR_MAX) {
        g_paint_method.dir = dir;
    }

    TUYA_CALL_ERR_LOG(tal_sw_timer_start(g_continue_tm_id, g_paint_method.interval_time,\
                                        TAL_TIMER_CYCLE));

    return;
}

/**
 * @brief          持续亮度步进调整
 *
 * @param[in] : name：场景名称
 * @param[in] : dir：调整方向
 *
 * @return none
 */
VOID_T app_paint_continue_step_set_bright(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir)
{
    OPERATE_RET rt = 0;

    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint method not init");
        return;
    }

    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (CONTINUE_STEP_BRIGHT != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, CONTINUE_STEP_BRIGHT);
        g_paint_method.type = CONTINUE_STEP_BRIGHT;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    if(dir < PAINT_STEP_DIR_MAX) {
        g_paint_method.dir = dir;
    }

    TUYA_CALL_ERR_LOG(tal_sw_timer_start(g_continue_tm_id, g_paint_method.interval_time,\
                                        TAL_TIMER_CYCLE));

    return;
}

/**
 * @brief          持续hue步进调整
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_continue_step_set_hue(CHAR_T *p_name)
{
    OPERATE_RET rt = OPRT_OK;

    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint method not init");
        return;
    }

    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (CONTINUE_STEP_HUE != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, CONTINUE_STEP_HUE);
        g_paint_method.type = CONTINUE_STEP_HUE;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    TUYA_CALL_ERR_LOG(tal_sw_timer_start(g_continue_tm_id, g_paint_method.interval_time,\
                                        TAL_TIMER_CYCLE));

    return;
}

/**
 * @brief          持续七彩步进调整
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_continue_step_set_seven_color(CHAR_T *p_name)
{
    OPERATE_RET rt = OPRT_OK;

    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint method not init");
        return;
    }

    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (CONTINUE_STEP_COLOR != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, CONTINUE_STEP_COLOR);
        g_paint_method.type = CONTINUE_STEP_COLOR;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    TUYA_CALL_ERR_LOG(tal_sw_timer_start(g_continue_tm_id, g_paint_method.interval_time,\
                                        TAL_TIMER_CYCLE));

    return;
}

/**
 * @brief          持续色温无极调整
 *
 * @param[in] : name：场景名称
 * @param[in] : dir：调整方向
 *
 * @return none
 */
VOID_T app_paint_continue_stepless_set_temper(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir)
{
    OPERATE_RET rt = OPRT_OK;

    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint method not init");
        return;
    }

    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (CONTINUE_STEPLESS_TEMPER != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, CONTINUE_STEPLESS_TEMPER);
        g_paint_method.type = CONTINUE_STEPLESS_TEMPER;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    if(dir < PAINT_STEP_DIR_MAX){
        g_paint_method.dir = dir;
    }

    TUYA_CALL_ERR_LOG(tal_sw_timer_start(g_continue_tm_id, g_paint_method.interval_time,\
                                        TAL_TIMER_CYCLE));

    return;
}

/**
 * @brief          持续亮度无极调整
 *
 * @param[in] : name：场景名称
 * @param[in] : dir：调整方向
 *
 * @return none
 */
VOID_T app_paint_continue_stepless_set_bright(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir)
{
    OPERATE_RET rt = OPRT_OK;

    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint method not init");
        return;
    }

    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (CONTINUE_STEPLESS_BRIGHT != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, CONTINUE_STEPLESS_BRIGHT);
        g_paint_method.type = CONTINUE_STEPLESS_BRIGHT;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    if(dir < PAINT_STEP_DIR_MAX){
        g_paint_method.dir = dir;
    }

    TAL_PR_NOTICE("stepless continue bright start time %d", g_paint_method.interval_time);

    TUYA_CALL_ERR_LOG(tal_sw_timer_start(g_continue_tm_id, g_paint_method.interval_time,\
                                        TAL_TIMER_CYCLE));

    return;
}

/**
 * @brief       持续颜色无极调整
 *
 * @param[in]   p_name: handle名称
 * @param[in]   dir: 调节方向
 *
 * @return none
 */
VOID_T app_paint_continue_stepless_set_hue(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir)
{
    OPERATE_RET rt = OPRT_OK;

    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint method not init");
        return;
    }

    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (CONTINUE_STEPLESS_HUE != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, CONTINUE_STEPLESS_HUE);
        g_paint_method.type = CONTINUE_STEPLESS_HUE;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    if(dir < PAINT_STEP_DIR_MAX){
        g_paint_method.dir = dir;
    }

    TUYA_CALL_ERR_LOG(tal_sw_timer_start(g_continue_tm_id, g_paint_method.interval_time,\
                                        TAL_TIMER_CYCLE));

    return;
}


/**
 * @brief       持续饱和度无极调整
 *
 * @param[in]   p_name: handle名称
 * @param[in]   dir: 调节方向
 *
 * @return none
 */
VOID_T app_paint_continue_stepless_set_sat(CHAR_T *p_name, LIG_PAINT_STEP_DIR_E dir)
{
    OPERATE_RET rt = OPRT_OK;

    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint method not init");
        return;
    }

    if(0 != strncmp(g_paint_method.name, p_name, SIZEOF(g_paint_method.name)) || \
        (CONTINUE_STEPLESS_SAT != g_paint_method.type)) {
        __app_paint_method_load_method_cfg(p_name, CONTINUE_STEPLESS_SAT);
        g_paint_method.type = CONTINUE_STEPLESS_SAT;
        snprintf(g_paint_method.name, SIZEOF(g_paint_method.name), "%s", p_name);
    }

    if(dir < PAINT_STEP_DIR_MAX){
        g_paint_method.dir = dir;
    }

    TUYA_CALL_ERR_LOG(tal_sw_timer_start(g_continue_tm_id, g_paint_method.interval_time,\
                                        TAL_TIMER_CYCLE));

    return;
}


/**
 * @brief          获取当前调光调色方法
 *
 * @param[in] : none
 *
 * @return 调光调色方法
 */
PAINT_METHOD_TP_E app_paint_get_method_type(VOID_T)
{
    if (FALSE == is_paint_method_init) {
        TAL_PR_ERR("paint function not init");
        return PAINT_METHOD_TP_INVALID;
    }

    return g_paint_method.type;
}

/**
 * @brief          停止持续调整
 *
 * @param[in] : none
 *
 * @return none
 */
VOID_T app_paint_stop_continue_set(VOID_T)
{
    OPERATE_RET rt = OPRT_OK;
    TAL_PR_DEBUG("stop stepless");
    if (FALSE == tal_sw_timer_is_running(g_continue_tm_id)) {
        return;
    }

    TUYA_CALL_ERR_LOG(tal_sw_timer_stop(g_continue_tm_id));
    
    // dp upload
    app_dimmer_paint_syn();

    #if defined(ENABLE_LIGHT_WHITE_COLOR_COEXIST) && (ENABLE_LIGHT_WHITE_COLOR_COEXIST == 1)
    if(TRUE == app_dimmer_paint_get_white_color_coexist()){
        #if defined(ENABLE_DIMMING_MIXD_WHITE_COLOR) && (ENABLE_DIMMING_MIXD_WHITE_COLOR)
        app_dimmer_mixed_syn();
        #endif
    }
    #endif

    return;
}

#if defined(LIGHT_PRRODUCT_DIMMER) && (LIGHT_PRRODUCT_DIMMER)
/**
 * @brief          闪灯提示定时器回调执行函数
 * 
 * @param[in] : timerID 定时器ID
 * @param[in] : pTimerArg 定时器参数
 * 
 * @return none
 */
VOID_T __app_paint_indicate_timer_cb(TIMER_ID timerID, VOID_T *pTimerArg)
{
    STATIC UCHAR_T cnt = 0, indicate_cnt = 0;
    STATIC UCHAR_T first_in = 0;
    LIGHT_PAINT_T paint = {0};
    UINT_T half_time_ms = 0;

    cnt++;

    if(first_in == 0) {
        if(sg_pait_indicate.min_bright > 0){
            indicate_cnt = sg_pait_indicate.cnt*2;//从最高亮度开始呼吸，少一次 
        }else{
            indicate_cnt = sg_pait_indicate.cnt*2 + 1;
        }
        if(FALSE == sg_pait_indicate.sw) {
            cnt++;      //跳过第一次呼吸到灭
        }
        first_in = 1;
    }

    if(cnt > indicate_cnt) {
        first_in = 0;
        cnt = 0;
        indicate_cnt = 0;
        tal_sw_timer_stop(sg_indicate_tm_id);
        if(sg_pait_indicate.cb){
            sg_pait_indicate.cb();
        }
        return;
    }

    memcpy(&paint, &sg_pait_indicate.paint, SIZEOF(LIGHT_PAINT_T));

    if(sg_pait_indicate.type == APP_PAINT_INDICATE_TYPE_BREATH){
        half_time_ms = sg_pait_indicate.time_ms/2;
    }else{
        half_time_ms = 0;
    }

    if(cnt % 2 == 0) {
        //max
        if(LIGHT_PAINT_MODE_COLOR == sg_pait_indicate.paint.mode) {
            #if defined(ENABLE_DIMMING_PAINT_COLOR_CONTROL) && (ENABLE_DIMMING_PAINT_COLOR_CONTROL)
            app_dimmer_realtime_paint_color(&paint.hsv, half_time_ms);
            #endif
        } else if(LIGHT_PAINT_MODE_WHITE == sg_pait_indicate.paint.mode) {
            #if defined(ENABLE_DIMMING_PAINT_WHITE_CONTROL) && (ENABLE_DIMMING_PAINT_WHITE_CONTROL)
            app_dimmer_realtime_paint_white(&paint.bt, half_time_ms);
            #endif
        }
    } else {
        //min
        paint.bt.bright = sg_pait_indicate.min_bright;
        paint.hsv.val = sg_pait_indicate.min_bright;

        if(LIGHT_PAINT_MODE_COLOR == sg_pait_indicate.paint.mode) {
            #if defined(ENABLE_DIMMING_PAINT_COLOR_CONTROL) && (ENABLE_DIMMING_PAINT_COLOR_CONTROL)
            app_dimmer_realtime_paint_color(&paint.hsv, half_time_ms);
            #endif
        } else if(LIGHT_PAINT_MODE_WHITE == sg_pait_indicate.paint.mode) {
            #if defined(ENABLE_DIMMING_PAINT_WHITE_CONTROL) && (ENABLE_DIMMING_PAINT_WHITE_CONTROL)
            app_dimmer_realtime_paint_white(&paint.bt, half_time_ms);
            #endif
        }
    }
    return;
}

/**
 * @brief          调光调色提示
 *
 * @param[in] : indicate_param 提示参数
 * 
 * @return none
 */
VOID_T app_pait_indicate_start(APP_PAINT_INDICATE_T indicate_param)
{
    if(indicate_param.cnt == 0){
        return;
    }

    if(sg_indicate_init == FALSE){
        tal_sw_timer_create(__app_paint_indicate_timer_cb, NULL, &sg_indicate_tm_id);
        sg_indicate_init = TRUE;
    }

    memcpy(&sg_pait_indicate, &indicate_param, SIZEOF(APP_PAINT_INDICATE_T));

    tal_sw_timer_start(sg_indicate_tm_id, sg_pait_indicate.time_ms/2, TAL_TIMER_CYCLE);

    tal_sw_timer_trigger(sg_indicate_tm_id);

    return;
}

/**
 * @brief          退出调光调色提示
 *
 * @param[in] : indicate_param 提示参数   
 * 
 * @return none
 */
VOID_T app_pait_indicate_exit(VOID_T)
{
    tal_sw_timer_stop(sg_indicate_tm_id);
    return;
}
#endif

#endif
