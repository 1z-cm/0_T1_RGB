// Copyright 2015-2024 Beken
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "include.h"
#include "arm_arch.h"
#include "typedef.h"
#include "arm_arch.h"
#include "sys_config.h"

#if(CFG_SOC_NAME == SOC_BK7231N) || (CFG_SOC_NAME == SOC_BK7238) || (CFG_SOC_NAME == SOC_BK7252N)
#include "icu_pub.h"
#include "spi_pub.h"
#include "sys_ctrl_pub.h"
#include "drv_model_pub.h"
#include "mem_pub.h"
#include "error.h"
#include "rtos_pub.h"
#include "general_dma_pub.h"
#include "general_dma.h"
#include "spi_struct.h"
#include "spi_bk7231n.h"

extern struct spi_mdev *spi_master_dev;

#if ((CFG_USE_SPI_MASTER) && (CFG_USE_SPI) && (CFG_USE_SPI_DMA))
#define SPI_TEST_POART1        0
#define SPI_TEST_POART2        1
#define SPI_TX_BUFFER_SIZE     30*24
#define SPI_RX_BUFFER_SIZE     30*24
#define SPI_RX_DMA_CHANNEL     GDMA_CHANNEL_1
#define SPI_TX_DMA_CHANNEL     GDMA_CHANNEL_3

void spi_txfifo_clr(void);
void spi_rxfifo_clr(void);
void spi_debug_prt(UINT32 dma_channel);
void spi_dma_tx_enable(UINT8 enable);
void spi_dma_rx_enable(UINT8 enable);
void spi_dma_tx_half_handler(UINT32 param);
void spi_dma_rx_half_handler(UINT32 param);
void bk_master_dma_rx_disable(void);
void spi_master_rx_callback(int is_rx_end, void *param);
void spi_master_tx_need_write_callback(int port, void *param);
void spi_master_tx_finish_callback(int port, void *param);

void bk_spi_dma_rx_finish_callback(UINT32 param)
{
    rtos_set_semaphore(&spi_master_dev->rx_sem);

    BK_SPI_PRT("spi_dma master rx finish handler\r\n");
}

void bk_spi_dma_tx_finish_handler(UINT32 param)
{
    if ((spi_master_dev->flag & TX_FINISH_FLAG) == 0)
    {
        spi_master_dev->flag |= TX_FINISH_FLAG;
        rtos_set_semaphore(&spi_master_dev->tx_sem);
    }

    BK_SPI_PRT("spi_dma master tx finish handler\r\n");
}

static void spi_dma_master_tx_finish_callback(int port, void *param)
{
    if ((spi_master_dev->flag & TX_FINISH_FLAG) == 0)
    {
        spi_master_dev->flag |= TX_FINISH_FLAG;
        rtos_set_semaphore(&spi_master_dev->tx_sem);
    }

    BK_SPI_PRT("spi_dma master tx finish handler\r\n");
}

void bk_spi_dma_tx_loop_finish_callback(UINT32 param)
{
    GDMA_CFG_ST en_cfg;
    if ((spi_master_dev->flag & TX_FINISH_FLAG) == 0)
    {
        en_cfg.channel = SPI_TX_DMA_CHANNEL;
        en_cfg.param = 0;
        sddev_control(GDMA_DEV_NAME, CMD_GDMA_SET_DMA_ENABLE, (void *)&en_cfg);

        spi_master_dev->flag |= TX_FINISH_FLAG;
        rtos_set_semaphore(&spi_master_dev->tx_sem);
    }

}

int spi_dma_master_tx_init(struct spi_message *spi_msg)
{
    GDMACFG_TPYES_ST init_cfg;
    GDMA_CFG_ST en_cfg;
    struct spi_callback_des spi_dev_cb;

    BK_SPI_PRT("spi dma tx init\r\n");
    os_memset(&init_cfg, 0, sizeof(GDMACFG_TPYES_ST));
    os_memset(&en_cfg, 0, sizeof(GDMA_CFG_ST));

    init_cfg.dstdat_width = 8;
    init_cfg.srcdat_width = 32;
    init_cfg.dstptr_incr =  0;
    init_cfg.srcptr_incr =  1;

    init_cfg.src_start_addr = spi_msg->send_buf;
    init_cfg.dst_start_addr = (void *)SPI_DAT;

    init_cfg.channel = SPI_TX_DMA_CHANNEL ;
    init_cfg.prio = 0;
    init_cfg.u.type4.src_loop_start_addr = spi_msg->send_buf;
    init_cfg.u.type4.src_loop_end_addr = spi_msg->send_buf + spi_msg->send_len;

    init_cfg.half_fin_handler = spi_dma_tx_half_handler;
    init_cfg.fin_handler = NULL;

    //change spi_slave tx callback
    if (spi_msg->send_len < SPI_TX_LENGTH_MAX) {
        spi_dev_cb.callback = spi_dma_master_tx_finish_callback;
        spi_dev_cb.param = NULL;
        spi_ctrl(CMD_SPI_SET_TX_FINISH_INT_CALLBACK, (void *)&spi_dev_cb);

        //enable tx finish int
        UINT32 param = 1;
        spi_ctrl(CMD_SPI_TXFINISH_EN, (void *)&param);
    } else {
        // may lost data, beacause dma fin earier than spi tx finish
        // but if len large than 4096, spi finish int will nerve happend.
        init_cfg.fin_handler = bk_spi_dma_tx_finish_handler;

        //disable tx finish int
        UINT32 param = 0;
        spi_ctrl(CMD_SPI_TXFINISH_EN, (void *)&param);
    }
    init_cfg.src_module = GDMA_X_SRC_DTCM_RD_REQ;
    init_cfg.dst_module = GDMA_X_DST_GSPI_TX_REQ;

    sddev_control(GDMA_DEV_NAME, CMD_GDMA_CFG_TYPE4, (void *)&init_cfg);

    en_cfg.channel = SPI_TX_DMA_CHANNEL;
    en_cfg.param = spi_msg->send_len;	// dma translen
    sddev_control(GDMA_DEV_NAME, CMD_GDMA_SET_TRANS_LENGTH, (void *)&en_cfg);

    en_cfg.channel = SPI_TX_DMA_CHANNEL;
    en_cfg.param = 0;					// 0:not repeat 1:repeat
    sddev_control(GDMA_DEV_NAME, CMD_GDMA_CFG_WORK_MODE, (void *)&en_cfg);

    en_cfg.channel = SPI_TX_DMA_CHANNEL;


    en_cfg.param = 0; // src no loop
    sddev_control(GDMA_DEV_NAME, CMD_GDMA_CFG_SRCADDR_LOOP, &en_cfg);

    return 0;
}

int spi_dma_master_rx_init(struct spi_message *spi_msg)
{
    GDMACFG_TPYES_ST init_cfg;
    GDMA_CFG_ST en_cfg;

    BK_SPI_PRT("spi dma rx init\r\n");
    os_memset(&init_cfg, 0, sizeof(GDMACFG_TPYES_ST));
    os_memset(&en_cfg, 0, sizeof(GDMA_CFG_ST));

    init_cfg.dstdat_width = 32;
    init_cfg.srcdat_width = 8;
    init_cfg.dstptr_incr =  1;
    init_cfg.srcptr_incr =  0;

    init_cfg.src_start_addr = (void *)SPI_DAT;
    init_cfg.dst_start_addr = spi_msg->recv_buf;

    init_cfg.channel = SPI_RX_DMA_CHANNEL;
    init_cfg.prio = 0;
    init_cfg.u.type5.dst_loop_start_addr = spi_msg->recv_buf;
    init_cfg.u.type5.dst_loop_end_addr = spi_msg->recv_buf + spi_msg->recv_len;

    init_cfg.half_fin_handler = spi_dma_rx_half_handler;
    init_cfg.fin_handler = bk_spi_dma_rx_finish_callback;

    init_cfg.src_module = GDMA_X_SRC_GSPI_RX_REQ;
    init_cfg.dst_module = GDMA_X_DST_DTCM_WR_REQ;

    sddev_control(GDMA_DEV_NAME, CMD_GDMA_CFG_TYPE5, (void *)&init_cfg);

    en_cfg.channel = SPI_RX_DMA_CHANNEL;
    en_cfg.param   = spi_msg->recv_len;		// dma translen
    sddev_control(GDMA_DEV_NAME, CMD_GDMA_SET_TRANS_LENGTH, (void *)&en_cfg);


    en_cfg.channel = SPI_RX_DMA_CHANNEL;
    en_cfg.param = 0;						// 0:not repeat 1:repeat
    sddev_control(GDMA_DEV_NAME, CMD_GDMA_CFG_WORK_MODE, (void *)&en_cfg);

    return 0;
}

static void spi_master_dma_unconfigure(void)
{
    spi_ctrl(CMD_SPI_DEINIT_MSTEN, NULL);
}

static void spi_master_configure(UINT32 rate, UINT32 mode)
{
    UINT32 param;
    struct spi_callback_des spi_dev_cb;

    /* data bit width */
    param = 0;
    spi_ctrl(CMD_SPI_SET_BITWIDTH, (void *)&param);

    /* baudrate */
    BK_SPI_PRT("max_hz = %d \n", rate);
    spi_ctrl(CMD_SPI_SET_CKR, (void *)&rate);

    /* mode */
    if (mode & BK_SPI_CPOL)
        param = 1;
    else
        param = 0;
    spi_ctrl(CMD_SPI_SET_CKPOL, (void *)&param);

    /* CPHA */
    if (mode & BK_SPI_CPHA)
        param = 1;
    else
        param = 0;
    spi_ctrl(CMD_SPI_SET_CKPHA, (void *)&param);

    /* Master */
    param = 1;
    spi_ctrl(CMD_SPI_SET_MSTEN, (void *)&param);

    // 4line :7231N nssms is 0
    #if (SPI_LINE_MODE == SPI_USE_4_LINE)
    param = 0;
    #else
    param = 1;
    #endif
    spi_ctrl(CMD_SPI_SET_LINE_MODE, (void *)&param);

    param = 0;
    spi_ctrl(CMD_SPI_INIT_MSTEN, (void *)&param);

    /*spi data port has a default data, hardware issue*/
    spi_txfifo_clr();
    spi_rxfifo_clr();

    /* set call back func */
    spi_dev_cb.callback = spi_master_rx_callback;
    spi_dev_cb.param = NULL;
    spi_ctrl(CMD_SPI_SET_RX_CALLBACK, (void *)&spi_dev_cb);

    spi_dev_cb.callback = spi_master_tx_need_write_callback;
    spi_dev_cb.param = NULL;
    spi_ctrl(CMD_SPI_SET_TX_NEED_WRITE_CALLBACK, (void *)&spi_dev_cb);

    spi_dev_cb.callback = spi_master_tx_finish_callback;
    spi_dev_cb.param = NULL;
    spi_ctrl(CMD_SPI_SET_TX_FINISH_CALLBACK, (void *)&spi_dev_cb);

    /* enable spi */
    param = 1;
    spi_ctrl(CMD_SPI_UNIT_ENABLE, (void *)&param);

    BK_SPI_PRT("spi_master:[CTRL]:0x%08x \n", REG_READ(SPI_CTRL));
}

void bk_spi_master_dma_config(UINT32 mode, UINT32 rate)
{
    UINT32 param;

    spi_master_configure(rate, mode);

    //disable tx/rx int disable
    param = 0;
    spi_ctrl(CMD_SPI_TXINT_EN, (void *)&param);

    param = 0;
    spi_ctrl(CMD_SPI_RXINT_EN, (void *)&param);

    //disable rx/tx finish enable bit
    param = 0;
    spi_ctrl(CMD_SPI_TXFINISH_EN, (void *)&param);

    param = 0;
    spi_ctrl(CMD_SPI_RXFINISH_EN, (void *)&param);

    //disable rx/tx over
    param = 0;
    spi_ctrl(CMD_SPI_RXOVR_EN, (void *)&param);

    param = 0;
    spi_ctrl(CMD_SPI_TXOVR_EN, (void *)&param);

    param = 0;
    spi_ctrl(CMD_SPI_SET_BITWIDTH, (void *)&param);

    //disable CSN intterrupt
    param = 0;
    spi_ctrl(CMD_SPI_CS_EN, (void *)&param);

    BK_SPI_PRT("spi_master [CTRL]:0x%08x \n", REG_READ(SPI_CTRL));
    BK_SPI_PRT("spi_master [CONFIG]:0x%08x \n", REG_READ(SPI_CONFIG));
}


int bk_spi_master_dma_tx_init(UINT32 mode, UINT32 rate, struct spi_message *spi_msg)
{
    OSStatus result = 0;

    UINT32 send_len= spi_msg->send_len;


    if (spi_master_dev)
        bk_spi_master_deinit();

    spi_master_dev = os_zalloc(sizeof(struct spi_mdev));
    if (!spi_master_dev) {
        BK_SPI_PRT("[spi]:malloc memory for spi_master_dev failed\n");
        result = -1;
        goto _exit;
    }

    result = rtos_init_semaphore(&spi_master_dev->tx_sem, 1);
    if (result != kNoErr) {
        BK_SPI_PRT("[spi]: spi tx semp init failed\n");
        goto _exit;
    }

    bk_spi_master_dma_config(mode, rate);
    spi_dma_master_tx_init(spi_msg);

    spi_ctrl(CMD_SPI_TXTRANS_EN, (void *)&send_len);

    return 0;

_exit:

    if (spi_master_dev->tx_sem)
        rtos_deinit_semaphore(&spi_master_dev->tx_sem);


    if (spi_master_dev) {
        os_free(spi_master_dev);
        spi_master_dev = NULL;
    }

    return 1;
}

int bk_spi_master_dma_rx_init(UINT32 mode, UINT32 rate, struct spi_message *spi_msg)
{
    OSStatus result = 0;

    UINT32 recv_len= spi_msg->recv_len;


    if (spi_master_dev)
        bk_spi_master_deinit();

    spi_master_dev = os_zalloc(sizeof(struct spi_mdev));
    if (!spi_master_dev) {
        BK_SPI_WPRT("[spi]:malloc memory for spi_master_dev failed\n");
        result = -1;
        goto _exit;
    }

    result = rtos_init_semaphore(&spi_master_dev->rx_sem, 1);
    if (result != kNoErr) {
        BK_SPI_WPRT("[spi]: spi tx semp init failed\n");
        goto _exit;
    }

    bk_spi_master_dma_config(mode, rate);

    spi_dma_master_rx_init(spi_msg);

    spi_ctrl(CMD_SPI_RXTRANS_EN, (void *)&recv_len);

    return 0;

_exit:

    if (spi_master_dev->rx_sem)
        rtos_deinit_semaphore(&spi_master_dev->rx_sem);


    if (spi_master_dev) {
        os_free(spi_master_dev);
        spi_master_dev = NULL;
    }

    return 1;
}

int bk_spi_master_dma_send(struct spi_message *spi_msg)
{
    UINT32 ret = 0;
    GLOBAL_INT_DECLARATION();
    ASSERT(spi_msg != NULL);

    /*spi data port has a default data, hardware issue*/
    spi_txfifo_clr();

#if CFG_TUYA_EXTEND
    spi_dma_master_tx_init(spi_msg);
    spi_ctrl(CMD_SPI_TXTRANS_EN, (void *)&spi_msg->send_len);
#endif

    GLOBAL_INT_DISABLE();
    spi_master_dev->flag &= ~(TX_FINISH_FLAG);
    GLOBAL_INT_RESTORE();

    spi_dma_tx_enable(ENABLE);

    /* wait tx finish */
    rtos_get_semaphore(&spi_master_dev->tx_sem, BEKEN_NEVER_TIMEOUT);
    if (ret)
        BK_SPI_WPRT("spi_dma tx error:wait tx_sem\r\n");

    spi_dma_tx_enable(DISABLE);

    return ret;

}



int bk_spi_master_dma_recv(struct spi_message *spi_msg)

{
    UINT32 ret = 0;
    GLOBAL_INT_DECLARATION();
    ASSERT(spi_msg != NULL);

#if CFG_TUYA_EXTEND
    spi_dma_master_rx_init(spi_msg);
    spi_ctrl(CMD_SPI_RXTRANS_EN, (void *)&(spi_msg->recv_len));
#endif

    GLOBAL_INT_DISABLE();
    spi_dma_rx_enable(ENABLE);
    GLOBAL_INT_RESTORE();

    rtos_get_semaphore(&spi_master_dev->rx_sem, BEKEN_NEVER_TIMEOUT);
    if (ret)
        BK_SPI_WPRT("spi_dma tx error:wait tx_sem\r\n");

    spi_dma_rx_enable(DISABLE);

    return ret;

}

#if CFG_TUYA_EXTEND
int bk_spi_master_dma_init(UINT32 mode, UINT32 rate, struct spi_message *spi_msg)
{
    OSStatus result = 0;

    if (spi_master_dev)
        bk_spi_master_deinit();

    spi_master_dev = os_zalloc(sizeof(struct spi_mdev));
    if (!spi_master_dev) {
        BK_SPI_PRT("[spi]:malloc memory for spi_master_dev failed\n");
        result = -1;
        goto _exit;
    }

    result = rtos_init_semaphore(&spi_master_dev->tx_sem, 1);
    if (result != kNoErr) {
        BK_SPI_PRT("[spi]: spi tx semp init failed\n");
        goto _exit;
    }

    result = rtos_init_semaphore(&spi_master_dev->rx_sem, 1);
    if (result != kNoErr) {
        BK_SPI_WPRT("[spi]: spi tx semp init failed\n");
        goto _exit;
    }

    bk_spi_master_dma_config(mode, rate);
    return 0;

_exit:

    if (spi_master_dev->tx_sem)
        rtos_deinit_semaphore(&spi_master_dev->tx_sem);

    if (spi_master_dev->rx_sem)
        rtos_deinit_semaphore(&spi_master_dev->rx_sem);

    if (spi_master_dev) {
        os_free(spi_master_dev);
        spi_master_dev = NULL;
    }

    return 1;
}
#else
int bk_spi_master_dma_init(UINT32 mode, UINT32 rate, struct spi_message *spi_msg)
{
    UINT32 ret = 0;

    if (spi_msg->send_buf)
    {
        ret = bk_spi_master_dma_tx_init( mode, rate, spi_msg);
        if (ret)
            BK_SPI_WPRT("master:spi dma int error:%d\r\n", ret);
    }

    if (spi_msg->recv_buf)
    {
        ret = bk_spi_master_dma_rx_init( mode, rate, spi_msg);
        if (ret)
            BK_SPI_WPRT("master:spi dma init error:%d\r\n", ret);
    }

    return ret;
}
#endif

int bk_spi_master_dma_transfer(struct spi_message *spi_msg)
{
    UINT32 ret = 0;

    if (spi_msg->send_buf)
    {
        ret = bk_spi_master_dma_send(spi_msg);
        if (ret)
            BK_SPI_WPRT("spi dma send error:%d\r\n", ret);
    }

    if (spi_msg->recv_buf)
    {
        ret = bk_spi_master_dma_recv(spi_msg);
        if (ret)
            BK_SPI_WPRT("spi dma recv error:%d\r\n", ret);
    }

    return ret;

}

int bk_spi_dma_init(UINT32 mode, UINT32 rate, struct spi_message *spi_msg)
{
    UINT32 ret = 0;

    if (mode & SPI_SLAVE)
    {
        ret = bk_spi_slave_dma_init(mode, rate, spi_msg);
        if (ret)
            BK_SPI_WPRT("slave:spi dma int error:%d\r\n", ret);
    } else
    {
        ret = bk_spi_master_dma_init(mode, rate, spi_msg);
        if (ret)
            BK_SPI_WPRT("master:spi dma init error:%d\r\n", ret);
    }

    return ret;
}

int bk_spi_dma_transfer(UINT32 mode, struct spi_message *spi_msg)
{
    UINT32 ret = 0;

    if (mode & SPI_SLAVE)
    {
        ret = bk_spi_slave_dma_transfer(spi_msg);
        if (ret)
            BK_SPI_WPRT("slave:spi dma int error:%d\r\n", ret);
    } else
    {
        ret = bk_spi_master_dma_transfer(spi_msg);
        if (ret)
            BK_SPI_WPRT("master:spi dma init error:%d\r\n", ret);
    }


    return ret;
}

int spi_dma_master_tx_loop_init(struct spi_message *spi_msg)
{
    GDMACFG_TPYES_ST init_cfg;
    GDMA_CFG_ST en_cfg;
    UINT32 transfer_len;

    BK_SPI_PRT("spi dma tx init\r\n");
    os_memset(&init_cfg, 0, sizeof(GDMACFG_TPYES_ST));
    os_memset(&en_cfg, 0, sizeof(GDMA_CFG_ST));

    init_cfg.dstdat_width = 8;
    init_cfg.srcdat_width = 32;
    init_cfg.dstptr_incr =  0;
    init_cfg.srcptr_incr =  1;

    init_cfg.src_start_addr = spi_msg->send_buf;
    init_cfg.dst_start_addr = (void *)SPI_DAT;

    init_cfg.channel = SPI_TX_DMA_CHANNEL ;
    init_cfg.prio = 0;
    init_cfg.u.type4.src_loop_start_addr = spi_msg->send_buf;
    init_cfg.u.type4.src_loop_end_addr = spi_msg->send_buf + spi_msg->send_len;

    init_cfg.half_fin_handler = NULL;

    transfer_len = (spi_msg->repeat_cnt != 0)? spi_msg->repeat_cnt * spi_msg->send_len : spi_msg->send_len;
    if (transfer_len < SPI_TX_LENGTH_MAX)
    {
        struct spi_callback_des spi_dev_cb;
        // Not use dma finish, for may lost data, beacause dma fin earier than spi tx finish.
        // Don't care about dma finish, although dma transfer will continue, but spi only transfer with setting length.
        init_cfg.fin_handler = NULL;
        spi_dev_cb.callback = spi_dma_master_tx_finish_callback;
        spi_dev_cb.param = NULL;
        spi_ctrl(CMD_SPI_SET_TX_FINISH_INT_CALLBACK, (void *)&spi_dev_cb);

        // enable tx finish int
        UINT32 param = 1;
        spi_ctrl(CMD_SPI_TXFINISH_EN, (void *)&param);

        // set spi transfer len
        spi_ctrl(CMD_SPI_TXTRANS_EN, (void *)&transfer_len);
    } else {
        // but if len large than 4096, spi finish int will nerve happend.
        // it may lost data, beacause dma fin earier than spi tx finish.
        // we finish transfer in dma finish isr
        init_cfg.fin_handler = bk_spi_dma_tx_loop_finish_callback;

        // disable tx finish int
        UINT32 param = 0;
        spi_ctrl(CMD_SPI_TXFINISH_EN, (void *)&param);

        // Set spi transfer len to 0, means never stop
        param = 0;
        spi_ctrl(CMD_SPI_TXTRANS_EN, (void *)&param);
    }

    init_cfg.src_module = GDMA_X_SRC_DTCM_RD_REQ;
    init_cfg.dst_module = GDMA_X_DST_GSPI_TX_REQ;
    sddev_control(GDMA_DEV_NAME, CMD_GDMA_CFG_TYPE4, (void *)&init_cfg);

    en_cfg.channel = SPI_TX_DMA_CHANNEL;
    en_cfg.param = transfer_len;		// dma translen
    sddev_control(GDMA_DEV_NAME, CMD_GDMA_SET_TRANS_LENGTH, (void *)&en_cfg);

    en_cfg.channel = SPI_TX_DMA_CHANNEL;
    en_cfg.param = 1;				// 0:not repeat 1:repeat
    sddev_control(GDMA_DEV_NAME, CMD_GDMA_CFG_WORK_MODE, (void *)&en_cfg);

    en_cfg.channel = SPI_TX_DMA_CHANNEL;
    en_cfg.param = 1;				// 0: src no loop 1: src loop
    sddev_control(GDMA_DEV_NAME, CMD_GDMA_CFG_SRCADDR_LOOP, &en_cfg);

    return 0;
}

int bk_spi_master_dma_tx_loop_init(UINT32 mode, UINT32 rate, struct spi_message *spi_msg)
{
    OSStatus result = 0;

    if (spi_master_dev)
        bk_spi_master_deinit();

    spi_master_dev = os_zalloc(sizeof(struct spi_mdev));
    if (!spi_master_dev)
    {
        BK_SPI_PRT("[spi]:malloc memory for spi_master_dev failed\n");
        result = -1;
        goto _exit;
    }

    result = rtos_init_semaphore(&spi_master_dev->tx_sem, 1);
    if (result != kNoErr)
    {
        BK_SPI_PRT("[spi]: spi tx semp init failed\n");
        goto _exit;
    }

    bk_spi_master_dma_config(mode, rate);

    spi_dma_master_tx_loop_init(spi_msg);

    return 0;

_exit:

    if (spi_master_dev->tx_sem)
        rtos_deinit_semaphore(&spi_master_dev->tx_sem);


    if (spi_master_dev)
    {
        os_free(spi_master_dev);
        spi_master_dev = NULL;
    }

    return 1;
}

int bk_spi_master_dma_tx_loop_deinit(void)
{
    if (spi_master_dev == NULL)
        return 0;

    if (spi_master_dev->mutex)
        rtos_lock_mutex(&spi_master_dev->mutex);

    if (spi_master_dev->tx_sem)
        rtos_deinit_semaphore(&spi_master_dev->tx_sem);

    if (spi_master_dev->mutex)
    {
        rtos_unlock_mutex(&spi_master_dev->mutex);
        rtos_deinit_mutex(&spi_master_dev->mutex);
    }

    if (spi_master_dev)
    {
        os_free(spi_master_dev);
        spi_master_dev = NULL;
    }

    spi_master_dma_unconfigure();

    return 0;
}

int bk_spi_master_dma_send_loop(struct spi_message *spi_msg)
{
    UINT32 ret = 0;

    GLOBAL_INT_DECLARATION();
    ASSERT(spi_msg != NULL);

    GLOBAL_INT_DISABLE();
    GLOBAL_INT_RESTORE();

    spi_dma_tx_enable(ENABLE);

    /* wait tx finish */
    rtos_get_semaphore(&spi_master_dev->tx_sem, BEKEN_NEVER_TIMEOUT);
    if (ret)
        BK_SPI_WPRT("spi_dma tx error:wait tx_sem\r\n");

    spi_dma_tx_enable(DISABLE);
    BK_SPI_PRT("spi_dma send loop stop \r\n");

    return ret;
}

#if CFG_SUPPORT_SPI_TEST
#define SPI_DMA_TX_LOOP_TEST_LEN    2000

void spi_tx_loop_test(void *arg)
{
    struct spi_message msg;
    UINT8 *buf;
    int tx_len, ret;
    int cnt = 0;

    tx_len = SPI_DMA_TX_LOOP_TEST_LEN;

    BK_SPI_PRT("spi dma tx: tx_len:%d\n", tx_len);

    buf = os_zalloc(tx_len * sizeof(UINT8));
    if (!buf) {
        bk_printf("buf malloc fail\r\n");
        return;
    }

    for (int i = 0; i < tx_len; i++)
        buf[i] = i + 0x60;

    msg.send_buf = buf;
    msg.send_len = tx_len;
    msg.recv_buf = NULL;
    msg.recv_len = 0;

    UINT32 mode = SPI_MODE_0 | SPI_MSB | SPI_MASTER;
    UINT32 max_hz = 8 * 1000 * 1000;

    bk_spi_dma_init(mode, max_hz, &msg);

    while (1) {
        if (cnt >= 0x1000) {
            bk_printf("spi_tx[%d]_loop_test sucessfully\r\n", cnt);
            break;
        }

        ret = bk_spi_dma_transfer(mode,&msg);
        if (ret) {
            bk_printf("spi dma send error%d\r\n", ret);
            break;
        }

        if(cnt%100 == 0) {
            bk_printf("tx success cnt :%d\r\n", cnt);
        }
        cnt ++;
        rtos_delay_milliseconds(50);
    }

    bk_printf("rtos_delete_thread spi_tx_loop_test\r\n");
    rtos_delete_thread(NULL);
}

beken_thread_t spi_dma_master_tx_thread_handle ;
uint32 spi_dma_master_tx_thread_main(void)
{
    int ret;

    ret = rtos_create_thread(&spi_dma_master_tx_thread_handle,
                             BEKEN_DEFAULT_WORKER_PRIORITY,
                             "spidma",
                             (beken_thread_function_t)spi_tx_loop_test,
                             4096,
                             (beken_thread_arg_t)0);
    if (ret != kNoErr) {
        bk_printf("Error: spi dma master tx stop: %d\r\n", ret);
        goto init_err;
    }

    return kNoErr;

init_err:
    return kGeneralErr;
}

uint32 spi_dma_master_tx_loop_stop(void)
{
    int ret;

    ret = rtos_delete_thread(&spi_dma_master_tx_thread_handle);
    if (ret != kNoErr) {
        bk_printf("Error: spi dma master tx stop: %d\r\n", ret);
    }

    bk_spi_master_deinit();

    return kNoErr;
}

#endif

#endif  // CFG_USE_SPI_MASTER
#endif  //(CFG_SOC_NAME == SOC_BK7231N)




