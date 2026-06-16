#include "tkl_gpio.h"

#include "BkDriverGpio.h"
#include "gpio_pub.h"

typedef struct {
    bk_gpio_t           gpio;
    TUYA_GPIO_IRQ_CB     cb;
    void                *args;
} pin_dev_map_t;

static pin_dev_map_t pinmap[] = {
    {GPIO0,  NULL, NULL}, {GPIO1,  NULL, NULL}, {GPIO2,  NULL, NULL}, {GPIO3,  NULL, NULL},
    {GPIO4,  NULL, NULL}, {GPIO5,  NULL, NULL}, {GPIO6,  NULL, NULL}, {GPIO7,  NULL, NULL},
    {GPIO8,  NULL, NULL}, {GPIO9,  NULL, NULL}, {GPIO10, NULL, NULL}, {GPIO11, NULL, NULL},
    {GPIO12, NULL, NULL}, {GPIO13, NULL, NULL}, {GPIO14, NULL, NULL}, {GPIO15, NULL, NULL},
    {GPIO16, NULL, NULL}, {GPIO17, NULL, NULL}, {GPIO18, NULL, NULL}, {GPIO19, NULL, NULL},
    {GPIO20, NULL, NULL}, {GPIO21, NULL, NULL}, {GPIO22, NULL, NULL}, {GPIO23, NULL, NULL},
    {GPIO24, NULL, NULL}, {GPIO25, NULL, NULL}, {GPIO26, NULL, NULL}, {GPIO27, NULL, NULL},
    {GPIO28, NULL, NULL}, {GPIO29, NULL, NULL}, {GPIO30, NULL, NULL}, {GPIO31, NULL, NULL},
    {GPIO32,  NULL, NULL}, {GPIO33,  NULL, NULL}, {GPIO34,  NULL, NULL}, {GPIO35,  NULL, NULL},
    {GPIO36,  NULL, NULL}, {GPIO37,  NULL, NULL}, {GPIO38,  NULL, NULL}, {GPIO39,  NULL, NULL}
};

#define PIN_DEV_CHECK_ERROR_RETURN(__PIN, __ERROR)                          \
    if (__PIN >= sizeof(pinmap)/sizeof(pinmap[0])) {                        \
        return __ERROR;                                                     \
    }

/**
 * @brief gpio cb
 * 
 * @param[in] args: gpio id
 *
 * @return none
 */
static void __tkl_gpio_irq_cb(void *args)
{
    TUYA_GPIO_NUM_E pin_id = (TUYA_GPIO_NUM_E)args;
    if(pinmap[pin_id].cb){
        pinmap[pin_id].cb(pinmap[pin_id].args);
    }
    return;
}

/**
 * @brief gpio init
 * 
 * @param[in] pin_id: gpio pin id
 * @param[in] cfg:  gpio config
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tkl_gpio_init(TUYA_GPIO_NUM_E pin_id, CONST TUYA_GPIO_BASE_CFG_T *cfg)
{
    bk_gpio_config_t   bk_gpio_cfg;

    //! set pin direction
    switch (cfg->direct)
    {
        case TUYA_GPIO_INPUT:
            if(cfg->mode == TUYA_GPIO_PULLUP)
            {
                bk_gpio_cfg = INPUT_PULL_UP;
            }
            else if(cfg->mode == TUYA_GPIO_PULLDOWN)
            {
                bk_gpio_cfg = INPUT_PULL_DOWN;
            }
            else 
            {
                bk_gpio_cfg = INPUT_NORMAL;
            }
            break;
        case TUYA_GPIO_OUTPUT:
            bk_gpio_cfg = OUTPUT_NORMAL;
            break;
        default:
            return OPRT_NOT_SUPPORTED;
    }
    BkGpioInitialize(pinmap[pin_id].gpio, bk_gpio_cfg);

    //! set pin init level
    if (TUYA_GPIO_OUTPUT == cfg->direct) {
        if(TUYA_GPIO_LEVEL_LOW == cfg->level)
        {
            BkGpioOutputLow(pinmap[pin_id].gpio);
        }
        else
        {
            BkGpioOutputHigh(pinmap[pin_id].gpio);
        }
    }

    return OPRT_OK;
}

/**
 * @brief gpio deinit
 * 
 * @param[in] pin_id: gpio pin id
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tkl_gpio_deinit(TUYA_GPIO_NUM_E pin_id)
{
    return OPRT_OK;
}

/**
 * @brief gpio write
 * 
 * @param[in] pin_id: gpio pin id
 * @param[in] level: gpio output level value
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tkl_gpio_write(TUYA_GPIO_NUM_E pin_id, TUYA_GPIO_LEVEL_E level)
{
    PIN_DEV_CHECK_ERROR_RETURN(pin_id, OPRT_INVALID_PARM);

    if (level == TUYA_GPIO_LEVEL_HIGH) {
        BkGpioOutputHigh(pinmap[pin_id].gpio);
    } else {
        BkGpioOutputLow(pinmap[pin_id].gpio);
    }

    return OPRT_OK;
}

/**
 * @brief gpio read
 * 
 * @param[in] pin_id: gpio pin id
 * @param[out] level: gpio output level
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tkl_gpio_read(TUYA_GPIO_NUM_E pin_id, TUYA_GPIO_LEVEL_E *level)
{
    PIN_DEV_CHECK_ERROR_RETURN(pin_id, OPRT_INVALID_PARM);

    if( BkGpioInputGet(pinmap[pin_id].gpio) )
    {
        *level = TUYA_GPIO_LEVEL_HIGH;
    }
    else
    {
        *level = TUYA_GPIO_LEVEL_LOW;
    }
    return OPRT_OK;
}

/**
 * @brief gpio irq init
 * NOTE: call this API will not enable interrupt
 * 
 * @param[in] pin_id: gpio pin id
 * @param[in] cfg:  gpio irq config
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tkl_gpio_irq_init(TUYA_GPIO_NUM_E pin_id, CONST TUYA_GPIO_IRQ_T *cfg)
{
    bk_gpio_irq_trigger_t trigger;

    switch (cfg->mode)
    {
        case TUYA_GPIO_IRQ_RISE:
            trigger = IRQ_TRIGGER_RISING_EDGE;
            break;
        case TUYA_GPIO_IRQ_FALL:
            trigger = IRQ_TRIGGER_FALLING_EDGE;
            break;
        case TUYA_GPIO_IRQ_LOW:
            trigger = IRQ_TRIGGER_LOW_LEVEL;
            break;
        case TUYA_GPIO_IRQ_HIGH:
            trigger = IRQ_TRIGGER_HGIH_LEVEL;
            break;
        default:
            return OPRT_NOT_SUPPORTED;
    }

    pinmap[pin_id].cb = cfg->cb;
    pinmap[pin_id].args = cfg->arg;
    BkGpioEnableIRQ(pinmap[pin_id].gpio, trigger, __tkl_gpio_irq_cb, NULL);

    return OPRT_OK;
}

/**
 * @brief gpio irq enable
 * 
 * @param[in] pin_id: gpio pin id
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tkl_gpio_irq_enable(TUYA_GPIO_NUM_E pin_id)
{
    PIN_DEV_CHECK_ERROR_RETURN(pin_id, OPRT_INVALID_PARM);
    return OPRT_OK;
}

/**
 * @brief gpio irq disable
 * 
 * @param[in] pin_id: gpio pin id
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tkl_gpio_irq_disable(TUYA_GPIO_NUM_E pin_id)
{
    PIN_DEV_CHECK_ERROR_RETURN(pin_id, OPRT_INVALID_PARM);
    BkGpioDisableIRQ(pinmap[pin_id].gpio);
    return OPRT_OK;
}
