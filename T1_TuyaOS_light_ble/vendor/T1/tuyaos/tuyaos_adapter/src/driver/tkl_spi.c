#include "tkl_spi.h"

#include "drv_model_pub.h"
#include "spi_pub.h"
#include "tkl_mutex.h"

#define SPI_CS_PIN 15
#define SPI_BAUDRATE_SUPPORT_MAX (26 * 1000 * 1000)
static UINT32_T tkl_spi_mode = 0;
static UINT32_T tkl_spi_rate = 0;
static UINT8_T dma_is_enable = 0;
static UINT32_T tkl_spi_cs_mode = 0;
#define TKL_SPI_MAX_LEN (SPI_TX_LENGTH_MAX - 1)

#define SPI_SET_CS(a) do { \
    if (tkl_spi_cs_mode) { \
        tkl_gpio_write(SPI_CS_PIN, (a)); \
    } \
} while (0)

TKL_MUTEX_HANDLE spi_lock = NULL;

/**
 * @brief spi init
 * 
 * @param[in] port: spi port
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tkl_spi_init(TUYA_SPI_NUM_E port, CONST TUYA_SPI_BASE_CFG_T *cfg)
{
    UINT32_T rate;
    UINT32_T mode = 0;
    UINT32_T ret = OPRT_OK;
#if CFG_GENERAL_DMA
    //struct spi_message spi_msg;
#endif
    TUYA_GPIO_BASE_CFG_T gpio_cfg;
    if (tkl_spi_mode) {
        bk_printf("[SPI]%s: spi already init\r\n", __func__);
        return OPRT_OK;
    }

    ret = tkl_mutex_create_init(&spi_lock);
    if (OPRT_OK != ret) {
        bk_printf("%s: call tkl_mutex_create_init failed\r\n", __func__);
        return OPRT_COM_ERROR;
    }
    
    if (NULL == spi_lock) {
        bk_printf("%s: create spi_lock failed\r\n", __func__);
        return OPRT_COM_ERROR;
    }

    tkl_mutex_lock(spi_lock);

    rate = cfg->freq_hz;

    if (rate > SPI_BAUDRATE_SUPPORT_MAX) {
        return OPRT_INVALID_PARM;
    }

    switch (cfg->mode) {
    case TUYA_SPI_MODE0:
        mode = SPI_MODE_0;
        break;
    case TUYA_SPI_MODE1:
        mode = SPI_MODE_1;
        break;
    case TUYA_SPI_MODE2:
        mode = SPI_MODE_2;
        break;
    case TUYA_SPI_MODE3:
        mode = SPI_MODE_3;
        break;
    default:
        tkl_mutex_unlock(spi_lock);
        return OPRT_INVALID_PARM;
    }

    //if (TUYA_SPI_ROLE_SLAVE == cfg->role) {
    //    mode |= SPI_SLAVE;
    //} else {
        mode |= SPI_MASTER;
    //}

    if (TUYA_SPI_ORDER_LSB2MSB == cfg->bitorder) {
        mode |= SPI_LSB;
    } else {
        mode |= SPI_MSB;
    }

    if (TUYA_SPI_SOFT_TYPE == cfg->type) {
        gpio_cfg.direct = TUYA_GPIO_OUTPUT;
        gpio_cfg.mode = TUYA_GPIO_PUSH_PULL;
        gpio_cfg.level = TUYA_GPIO_LEVEL_HIGH;
        ret = tkl_gpio_init(SPI_CS_PIN, &gpio_cfg);
        if (OPRT_OK != ret) {
            tkl_mutex_unlock(spi_lock);
            bk_printf("%s: call tkl_gpio_init failed(ret=%d)", __func__, ret);
            return OPRT_COM_ERROR;
        }
        tkl_spi_cs_mode = 1;
    } else {
        tkl_spi_cs_mode = 0;
    }

#if CFG_GENERAL_DMA
    if (cfg->spi_dma_flags) {
        dma_is_enable = 1;
        ret = bk_spi_master_dma_init(mode, rate, NULL);
    } else {
#endif       
        ret = bk_spi_master_init(rate, mode);
#if CFG_GENERAL_DMA
    } /* end if (cfg->spi_dma_flags) { */
#endif

    tkl_spi_mode = mode;
    tkl_spi_rate = rate;
    tkl_mutex_unlock(spi_lock);

    //bk_printf("%s: spi_mode 0x%x spi_rate %u dma_is_enable %d cs_mode %d ret %d\r\n",
    //    __func__, tkl_spi_mode, tkl_spi_rate, dma_is_enable, tkl_spi_cs_mode, ret);

    return ret;
}

/**
 * @brief spi deinit
 * 
 * @param[in] port: spi port
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tkl_spi_deinit(TUYA_SPI_NUM_E port)
{
    tkl_mutex_lock(spi_lock);
#if CFG_GENERAL_DMA
    if (dma_is_enable) {
        bk_spi_master_deinit();
    } else
#endif
    bk_spi_master_deinit();
    if (tkl_spi_cs_mode) {
        tkl_gpio_write(SPI_CS_PIN, 0); 
        tkl_gpio_deinit(SPI_CS_PIN);
    }

    tkl_spi_mode = 0;
    tkl_spi_rate = 0;
    dma_is_enable = 0;
    tkl_spi_cs_mode = 0;
    tkl_mutex_unlock(spi_lock);
    tkl_mutex_release(spi_lock);
    spi_lock = NULL;

    return OPRT_OK;
}

/**
 * @brief spi transfer
 * 
 * @param[in] port: spi port
 * @param[in] send_buf: spi send buf
 * @param[out] send_buf:spi recv buf
 * @param[in] length: spi msg length
 * 
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tkl_spi_xfer(TUYA_SPI_NUM_E port, VOID_T* send_buf, VOID_T* receive_buf, UINT32_T length)
{
    UINT32_T ret;
    struct spi_message msg;
    msg.send_buf = send_buf;
    msg.recv_buf = receive_buf;

    msg.recv_len = length; 
    msg.send_len = length;
    tkl_mutex_lock(spi_lock);
#if CFG_GENERAL_DMA
    if (dma_is_enable) {
        SPI_SET_CS(0);
        ret = bk_spi_master_dma_transfer(&msg);
        SPI_SET_CS(1);
        if (OPRT_OK != ret) {
            tkl_mutex_unlock(spi_lock);
            return OPRT_COM_ERROR;
        }
    } else {
#endif
    SPI_SET_CS(0);
    ret = bk_spi_master_xfer(&msg);
    SPI_SET_CS(1);
#if CFG_GENERAL_DMA
    } /* if (dma_is_enable) { */
#endif
    tkl_mutex_unlock(spi_lock);
    return ret;
}

/**
 * Spi send
 *
 * @param[in]  port      the spi device
 * @param[in]  data     spi send data
 * @param[in]  size     spi send data size
 *
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tkl_spi_send(TUYA_SPI_NUM_E port, VOID_T *data, UINT16_T size)
{
    UINT32_T ret;
    struct spi_message msg;
    UINT16_T buf_size = size;
    UINT8_T *ptr = (UINT8_T *)data;

    msg.recv_buf = NULL;
    msg.recv_len = 0;
    //msg.send_buf = data;
    //msg.send_len = size;

    tkl_mutex_lock(spi_lock);

    while (buf_size) {
        msg.send_buf = ptr;    
        if (buf_size > TKL_SPI_MAX_LEN) {
            msg.send_len = TKL_SPI_MAX_LEN;
        } else {
            msg.send_len = buf_size;
        }
#if CFG_GENERAL_DMA
        if (dma_is_enable) {
            SPI_SET_CS(0);
            ret =  bk_spi_master_dma_send(&msg);
            SPI_SET_CS(1);
            if (OPRT_OK != ret) {
                tkl_mutex_unlock(spi_lock);
                return OPRT_COM_ERROR;
            }
        } else {
#endif
        SPI_SET_CS(0);
        ret = bk_spi_master_xfer(&msg);
        SPI_SET_CS(1);
#if CFG_GENERAL_DMA
        } /* end  if (dma_is_enable) { */
#endif
        buf_size -= msg.send_len;
        ptr += msg.send_len;
    } /* end while (msg.send_len) { */

    tkl_mutex_unlock(spi_lock);
    return ret;
}

/**
 * spi_recv
 *
 * @param[in]   port      the spi device
 * @param[out]  data     spi recv data
 * @param[in]   size     spi recv data size
 *
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tkl_spi_recv(TUYA_SPI_NUM_E port, VOID_T *data, UINT16_T size)
{
    UINT32_T ret;
    struct spi_message msg;

    msg.recv_buf = data;
    msg.recv_len = size;
    msg.send_buf = NULL;
    msg.send_len = 0;

    tkl_mutex_lock(spi_lock);
#if CFG_GENERAL_DMA
    if (dma_is_enable) {
        SPI_SET_CS(0);
        ret = bk_spi_master_dma_recv(&msg);
        SPI_SET_CS(1);
        if (OPRT_OK != ret) {
            tkl_mutex_unlock(spi_lock);
            return OPRT_COM_ERROR;
        }
    } else {
#endif
    SPI_SET_CS(0);
    ret = bk_spi_master_xfer(&msg);
    SPI_SET_CS(1);
#if CFG_GENERAL_DMA
    } /* end if (dma_is_enable) { */
#endif

    tkl_mutex_unlock(spi_lock);
    return ret;
}

#if 0
#include "tal_log.h"
#define TKL_SPI_BUFF_LEN 1024
UINT8_T s[TKL_SPI_BUFF_LEN];
VOID_T tkl_spi_unit_test(void)
{
    OPERATE_RET ret;
    TUYA_SPI_BASE_CFG_T cfg;

    cfg.bitorder = TUYA_SPI_ORDER_MSB2LSB;
    cfg.databits = 8;
    cfg.freq_hz = 10000000;
    cfg.role = TUYA_SPI_ROLE_MASTER;
    cfg.mode = TUYA_SPI_MODE0;
    cfg.spi_dma_flags = 1;
    //cfg.type = TUYA_SPI_SOFT_TYPE;
    cfg.type = TUYA_SPI_AUTO_TYPE;

    ret = tkl_spi_init(0, &cfg);
    if (ret < 0) {
        bk_printf("%s: call tkl_spi_init failed\r\n", __func__);
        return;
    } 

    //for (int j = 0; j < 10; j++) {
    for (int i = 0; i < TKL_SPI_BUFF_LEN; i++) {
        s[i] = i % 256;
    }
    //bk_printf("%s: s %p\r\n", __func__, s);
    TAL_PR_HEXDUMP_ERR("dump buffer:", s, TKL_SPI_BUFF_LEN);

    ret = tkl_spi_send(0, s, TKL_SPI_BUFF_LEN);
    if (ret < 0) {
        bk_printf("%s: call tkl_spi_send failed\r\n", __func__);
        return;
    }
    //}

    tkl_spi_deinit(0);
}
#endif
