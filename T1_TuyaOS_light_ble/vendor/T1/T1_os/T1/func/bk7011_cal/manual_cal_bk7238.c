#include "include.h"

#if (CFG_SOC_NAME == SOC_BK7238)
#include "arm_arch.h"
#if CFG_SUPPORT_MANUAL_CALI
#include "target_util_pub.h"
#include "mem_pub.h"

#include "drv_model_pub.h"
#include "sys_ctrl_pub.h"
#include "phy.h"

#include "bk7011_cal_pub.h"
#include "bk7011_cal.h"
#include "bk_cal_pub.h"

#include <string.h>
#include "flash_pub.h"
#include "temp_detect_pub.h"
#include "saradc_pub.h"
#include "param_config.h"

#include "rtos_pub.h"
#include "BkDriverFlash.h"
#include "power_save_pub.h"
#include "cmd_evm.h"
#include "sys_ctrl.h"
#include "ate_app.h"

#define TXPWR_DEFAULT_TAB                 1

#define MCAL_SAVE_MAC_ADDR                1

#define WLAN_2_4_G_CHANNEL_NUM            (14)
#define BLE_2_4_G_CHANNEL_NUM             (40)
#define MAX_RATE_FOR_B_5M                 (5)     // 5.5M
#define MAX_RATE_FOR_B                    (11)    // 11M
#define MAX_RATE_FOR_G                    (54)    // 54M
#define MIN_RATE_FOR_N                    (128)   // MCS0
#define MAX_RATE_FOR_N                    (135)   // MCS7

#define MOD_DIST_G_BW_N20                 (4)     // bk7231 is 2    //wyg 20200330  2->4
#define MOD_DIST_G_BW_N40                 (4) //wyg 20200330  4->8

#define MOD_DIST_G_BW_BLE_CH0             (-2)
#define MOD_DIST_G_BW_BLE_CH19            (0)
#define MOD_DIST_G_BW_BLE_CH39            (1)

#define TXPWR_ELEM_INUSED                 (0)
#define TXPWR_ELEM_UNUSED                 (1)

#define BK_FLASH_SECTOR_SIZE              (4*1024)  
#define BK_FLASH_WRITE_CHECK_TIMES        3

#define MCAL_DEBUG                        1
#include "uart_pub.h"
#if MCAL_DEBUG && CFG_ENABLE_ATE_FEATURE 
#define MCAL_PRT      os_printf
#define MCAL_WARN     os_printf
#define MCAL_FATAL    fatal_prf
#else
#define MCAL_PRT      null_prf
#define MCAL_WARN     null_prf
#define MCAL_FATAL    fatal_prf
#endif

typedef struct txpwr_elem_st
{
    UINT32 type;
    UINT32 len;
} TXPWR_ELEM_ST, *TXPWR_ELEM_PTR;

typedef struct tag_txpwr_st {
    TXPWR_ELEM_ST head;
}TAG_TXPWR_ST, *TAG_TXPWR_PTR;

typedef struct tag_enable_st {
    TXPWR_ELEM_ST head;
    UINT32 flag;
}TAG_ENABLE_ST, *TAG_ENABLE_PTR;

typedef struct tag_dif_st {
    TXPWR_ELEM_ST head;
    UINT32 differ;
}TAG_DIF_ST, *TAG_DIF_PTR;

typedef struct tag_txpwr_tab_st {
    TXPWR_ELEM_ST head;
    TXPWR_ST tab[WLAN_2_4_G_CHANNEL_NUM];
} __attribute__((packed)) TAG_TXPWR_TAB_ST, *TAG_TXPWR_TAB_PTR;

typedef struct tag_txpwr_tab_ble_st {
    TXPWR_ELEM_ST head;
    TXPWR_ST tab[BLE_2_4_G_CHANNEL_NUM];
} __attribute__((packed)) TAG_TXPWR_TAB_BLE_ST, *TAG_TXPWR_TAB_BLE_PTR;

typedef struct tag_common_st {
    TXPWR_ELEM_ST head;
    UINT32 value;
} TAG_COMM_ST, *TAG_COMM_PTR;

typedef struct tag_chip_mac_st {
    TXPWR_ELEM_ST head;
    UINT8 arry[6];
} __attribute__((packed)) TAG_CHIPMAC_ST, *TAG_CHIPMAC_PTR;

typedef struct tag_lpf_iq_st {
    TXPWR_ELEM_ST head;
    UINT32 lpf_i;
    UINT32 lpf_q;    
}TAG_LPF_IQ_ST, *TAG_LPF_IQ_PTR;

typedef struct tag_rx_dc_st {
    TXPWR_ELEM_ST head;
    UINT32 value[8]; 
} TAG_RX_DC_ST, *TAG_RX_DC_PTR;

TXPWR_ST gtxpwr_tab_b[WLAN_2_4_G_CHANNEL_NUM];
TXPWR_ST gtxpwr_tab_g[WLAN_2_4_G_CHANNEL_NUM];
TXPWR_ST gtxpwr_tab_n[WLAN_2_4_G_CHANNEL_NUM];
TXPWR_ST gtxpwr_tab_ble[BLE_2_4_G_CHANNEL_NUM];
UINT32 g_dif_g_n20 = MOD_DIST_G_BW_N20;
UINT32 g_cur_temp = DEFAULT_TXID_THERMAL;
UINT32 g_cur_temp_flash = DEFAULT_TXID_THERMAL;
UINT32 g_lpf_cal_i = DEFAULT_TXID_LPF_CAP_I, g_lpf_cal_q = DEFAULT_TXID_LPF_CAP_Q;
UINT32 g_xtal = DEFAULT_TXID_XTAL;
static unsigned char ble_cal_bit = 0;
static UINT32 ble_diff_to_wifi = 52;//change 24 to 52 by cunliang20221130 with PWR_GAIN_BASE_BLE 0xAA491C00

int g_dif_g_ble_ch0 = MOD_DIST_G_BW_BLE_CH0;
int g_dif_g_ble_ch19 = MOD_DIST_G_BW_BLE_CH19;
int g_dif_g_ble_ch39 = MOD_DIST_G_BW_BLE_CH39;

typedef enum {
    CALI_STA_NOFOUND = 0,
    CALI_STA_OK,
    CALI_STA_EVM_FAIL,
    CALI_STA_PWR_FAIL,
}E_CALI_STATUS;
UINT32 g_cali_status = CALI_STA_NOFOUND;

typedef struct xtal_cali_st 
{
	INT16 xtal_c_delta;
	INT16 init_xtal;
	INT16 last_xtal;
} XTAL_CALI_ST, *XTAL_CALI_PTR;
XTAL_CALI_ST g_xcali = {0};

extern uint8 is_rf_switch_to_ble(void);
static int manual_cal_fit_txpwr_tab_n_20(UINT32 differ);
static void manual_cal_adjust_fitting(TXPWR_PTR ptr, UINT16 dist);
UINT32 manual_cal_g_rfcali_status(void);
extern void manual_cal_init_xtal_cali(UINT16 init_temp, UINT16 init_xtal);

#define RF_CALI_FLAG_SET0        (0x1)
#define RF_CALI_FLAG_SET1        (0x2)
#define RF_CALI_MODE_SET0        (0x4)
#define RF_CALI_FLAG             (RF_CALI_FLAG_SET0 | RF_CALI_FLAG_SET1)
#define RF_CALI_MASK             (0x7)
UINT32 g_rfcali_mode = 0;

void manual_cal_set_setp0(void)
{
    g_rfcali_mode |= RF_CALI_FLAG_SET0;
}

void manual_cal_set_setp1(void)
{
    g_rfcali_mode |= RF_CALI_FLAG_SET1;
}

void manual_cal_set_rfcal_step0(void)
{
    g_rfcali_mode &= ~RF_CALI_MASK;
    g_rfcali_mode |= RF_CALI_MODE_SET0;
}

void manual_cal_clear_setp(void)
{
    g_rfcali_mode &= ~RF_CALI_MASK;
}

static UINT32 manual_cal_is_in_rfcali_mode(void)
{
    // include rf calibration and test
    return ((g_rfcali_mode & RF_CALI_FLAG) == RF_CALI_FLAG) ? 1 : 0;
}

UINT32 manual_cal_is_in_rftest_mode(void)
{
    if(g_rfcali_mode == 0)
    {
        // no thing happened, do "txevm" to send pkt, use vitual 
        return 1;
    }
    else if((g_rfcali_mode & RF_CALI_MASK) == RF_CALI_MASK)
    {
        // rfcali mode after save cali result, do test 
        return 1;
    }
    else
    {
        // rfcali mode, before save result,need use ture value
        // such as txevm -g 0,  
        return 0;
    }
}

UINT32 g_cmtag_flag = LOAD_FROM_CALI;
void manual_set_cmtag(UINT32 status)
{
    g_cmtag_flag = status;
}

int manual_cal_need_load_cmtag_from_flash(void)
{
    return (g_cmtag_flag == LOAD_FROM_FLASH)? 1 : 0;
}

void manual_cal_save_txpwr(UINT32 rate, UINT32 channel, UINT32 pwr_gain)
{
    TXPWR_PTR txpwr_tab_ptr = NULL;
    UINT8  is_g_rate = 0;

    // for ble
    if(rate == EVM_DEFUALT_BLE_RATE)
    {
        if(channel > BLE_2_4_G_CHANNEL_NUM) {
            MCAL_WARN("ble wrong channel:%d\r\n", channel);
            return;
        }
        
        txpwr_tab_ptr = &gtxpwr_tab_ble[channel];

        SET_TXPWR_GAIN(txpwr_tab_ptr, pwr_gain);
        SET_TXPWR_FLAG(txpwr_tab_ptr, TXPWR_ELEM_INUSED);

        if (channel == 0) {
            ble_cal_bit |= 0x1;
        } else if (channel == 19) {
            ble_cal_bit |= 0x2;
        } else if (channel == 39) {
            ble_cal_bit |= 0x4;
        }

        MCAL_FATAL("save c:%d, gain:%d\r\n", channel, pwr_gain);
        
        return;
    }

    // for wlan wifi
    if((channel == 0) || (channel > WLAN_2_4_G_CHANNEL_NUM)) {
        MCAL_WARN("Manual cal wrong %s:%d\r\n", "channel", channel);
        return;
    }
    
    channel -= 1;

    if((rate <= MAX_RATE_FOR_B_5M) || (rate == MAX_RATE_FOR_B)) {
        txpwr_tab_ptr = &gtxpwr_tab_b[channel];
    } else if(rate <= MAX_RATE_FOR_G) {
        txpwr_tab_ptr = &gtxpwr_tab_g[channel];
        is_g_rate = 1;
    } else {
        MCAL_FATAL("Manual cal wrong %s:%d\r\n", "rate", rate);
        return;
    }
    
    SET_TXPWR_GAIN(txpwr_tab_ptr, pwr_gain);
    SET_TXPWR_FLAG(txpwr_tab_ptr, TXPWR_ELEM_INUSED);  

    if(is_g_rate) {
        // need save n20 
        //os_memcpy(&gtxpwr_tab_n[channel], &gtxpwr_tab_g[channel], sizeof(TXPWR_ST));
        //manual_cal_adjust_fitting(&gtxpwr_tab_n[channel], g_dif_g_n20);
        //MCAL_PRT("fit n20 tab with dist:%d\r\n", g_dif_g_n20);
    }
}

UINT32 manual_cal_get_pwr_idx_shift(UINT32 rate, UINT32 bandwidth, UINT32 *pwr_gain)
{
    const UINT16 *shift;
    UINT32 idex, ret = 2;

    if(bandwidth == PHY_CHNL_BW_20) 
    {
        if(rate <= 3){
            shift = shift_tab_b;
            idex = 3 - rate;
            ret = 1;
        }
        else if(rate <= 11 ){  // for g: 6-54M -- 3-11
            shift = shift_tab_g;
            idex = 11 - rate;
        }else if((rate >= 128) && (rate <= 135)){ // for n20 MCS0-7
            shift = shift_tab_n20;
            idex = 135 - rate;
        }else{
            MCAL_FATAL("\r\nget_pwr_idx_shift wrong rate:%d\r\n", rate);
            return 0;
        }
    }
    else {
        if((rate >= 128) && (rate <= 135)){
            shift = shift_tab_n40;
            idex = 135 - rate;           
        }else{
            MCAL_FATAL("\r\nget_pwr_idx_shift wrong rate:%d\r\n", rate);
            return 0;
        }        
    }

    //MCAL_PRT("get_pwr_info: idx: %d, pwr:%d", shift[idex], *pwr_gain);remove for midea
   
    idex = shift[idex] + *pwr_gain;
    *pwr_gain = idex;
    //MCAL_PRT("--pwr:%d\r\n", *pwr_gain);remove for midea
    
    return ret;
}

UINT32 manual_cal_get_pwr_idx_shift_fcc(UINT32 rate, UINT32 bandwidth, UINT32 *pwr_gain)
{
    const INT16 *shift;
    INT32 pwr_index;
    UINT32 idex, ret = 2;

    if (bandwidth == PHY_CHNL_BW_20) {
        if (rate <= 3) {
            shift = fcc_shift_tab_b_ch13;
            idex = 3 - rate;
            ret = 1;
        } else if (rate <= 11 ) {  // for g: 6-54M -- 3-11
            shift = fcc_shift_tab_g_ch13;
            idex = 11 - rate;
        } else if ((rate >= 128) && (rate <= 135)) { // for n20 MCS0-7
            shift = fcc_shift_tab_n20_ch13;
            idex = 135 - rate;
        } else {
            MCAL_FATAL("\r\nget_pwr_idx_shift_fcc wrong rate:%d\r\n", rate);
            return 0;
        }
    } else {
        if ((rate >= 128) && (rate <= 135)) {
            shift = fcc_shift_tab_n40_ch13;
            idex = 135 - rate;
        } else {
            MCAL_FATAL("\r\nget_pwr_idx_shift_fcc wrong rate:%d\r\n", rate);
            return 0;
        }
    }

    //MCAL_PRT("get_pwr_info: idx: %d, pwr:%d", shift[idex], *pwr_gain);remove for midea

    pwr_index = shift[idex] + (INT32)*pwr_gain;
    if (pwr_index < 0) {
        pwr_index = 0;
    }
    *pwr_gain = (UINT32)pwr_index;
    //MCAL_PRT("--pwr:%d\r\n", *pwr_gain);remove for midea

    return ret;
}

int manual_cal_get_txpwr(UINT32 rate, UINT32 channel, UINT32 bandwidth, UINT32 *pwr_gain)
{
    TXPWR_PTR txpwr_tab_ptr = NULL;

    // for ble
    if(rate == EVM_DEFUALT_BLE_RATE)
    {
        if(channel >= BLE_2_4_G_CHANNEL_NUM) {
            MCAL_WARN("ble wrong channel:%d\r\n", channel);
            return 0;
        }
        
        txpwr_tab_ptr = &gtxpwr_tab_ble[channel];

        *pwr_gain = GET_TXPWR_GAIN(txpwr_tab_ptr);
        return 1;
    }

    // for wlan wifi
    if((channel == 0) || (channel > WLAN_2_4_G_CHANNEL_NUM)) {
        MCAL_WARN("Manual cal wrong %s:%d\r\n", "channel", channel);
        return 0;
    }
    
    if((bandwidth != PHY_CHNL_BW_20) && (bandwidth != PHY_CHNL_BW_40)) {
        MCAL_WARN("Manual cal wrong %s:%d\r\n", "bandwidth", bandwidth);
        return 0;
    }
   
    channel -= 1;

    if(bandwidth == PHY_CHNL_BW_20) {
        if((rate <= MAX_RATE_FOR_B_5M) || (rate == MAX_RATE_FOR_B)) {
            txpwr_tab_ptr = &gtxpwr_tab_b[channel];
        }else if(rate <= MAX_RATE_FOR_G) {
            txpwr_tab_ptr = &gtxpwr_tab_g[channel];
        }else if((rate <= MAX_RATE_FOR_N) && (rate >= MIN_RATE_FOR_N)) {  
            txpwr_tab_ptr = &gtxpwr_tab_n[channel];
        } else {
            MCAL_FATAL("\r\nManual cal wrong %s:%d\r\n", "rate", rate);
            return 0;
        }
    } else {
        MCAL_FATAL("\r\nManual cal wrong rate with BW40? %d:%d\r\n", bandwidth, rate);
        txpwr_tab_ptr = &gtxpwr_tab_n[channel];
    }

    *pwr_gain = GET_TXPWR_GAIN(txpwr_tab_ptr);
     //MCAL_PRT("get txpwrtab gain:%d,ch:%d\r\n", *pwr_gain, channel+1); ///remove for midea
	 
     return 1;
}

uint8_t manual_cal_get_ble_pwr_idx(uint8_t channel)
{
	TXPWR_PTR txpwr_tab_ptr = NULL;

	if (channel > 39)
		channel = 39;

	txpwr_tab_ptr = &gtxpwr_tab_ble[channel];

	return (GET_TXPWR_GAIN(txpwr_tab_ptr));
}

void manual_cal_show_txpwr_tab(void)
{
#if CFG_SUPPORT_BKREG
    TXPWR_PTR txpwr_tab_ptr = NULL;
    UINT32 i;
    INT32 power_cali_shift_g = 0;
    INT32 power_cali_shift_b = 0;
    
    MCAL_FATAL("\r\ntxpwr table for %s:\r\n", "b");
    for(i=0; i<WLAN_2_4_G_CHANNEL_NUM; i++) {
        txpwr_tab_ptr = &gtxpwr_tab_b[i];
        MCAL_FATAL("ch:%2d: value:%02x, flag:%01d, gain:%02d\r\n", 
            i+1, txpwr_tab_ptr->value, 
            GET_TXPWR_FLAG(txpwr_tab_ptr), GET_TXPWR_GAIN(txpwr_tab_ptr));
    }

    MCAL_FATAL("\r\ntxpwr table for %s:\r\n", "g");
    for(i=0; i<WLAN_2_4_G_CHANNEL_NUM; i++) {
        txpwr_tab_ptr = &gtxpwr_tab_g[i];
        MCAL_FATAL("ch:%2d: value:%02x, flag:%01d, gain:%02d\r\n", 
            i+1, txpwr_tab_ptr->value, 
            GET_TXPWR_FLAG(txpwr_tab_ptr), GET_TXPWR_GAIN(txpwr_tab_ptr));
    }  

    MCAL_FATAL("\r\ntxpwr table for %s:\r\n", "n20");
    for(i=0; i<WLAN_2_4_G_CHANNEL_NUM; i++) {
        txpwr_tab_ptr = &gtxpwr_tab_n[i];
        MCAL_FATAL("ch:%2d: value:%02x, flag:%01d, gain:%02d\r\n", 
            i+1, txpwr_tab_ptr->value, 
            GET_TXPWR_FLAG(txpwr_tab_ptr), GET_TXPWR_GAIN(txpwr_tab_ptr));
    }  

    MCAL_FATAL("\r\ntxpwr table for %s:\r\n", "ble");
    for(i=0; i<BLE_2_4_G_CHANNEL_NUM; i++) {
        txpwr_tab_ptr = &gtxpwr_tab_ble[i];
        MCAL_FATAL("ch:%2d: value:%02x, flag:%01d, gain:%02d\r\n", 
            i, txpwr_tab_ptr->value, 
            GET_TXPWR_FLAG(txpwr_tab_ptr), GET_TXPWR_GAIN(txpwr_tab_ptr));
    }

    MCAL_FATAL("\r\nsys temper:%d\r\n", g_cur_temp);
    MCAL_FATAL("sys xtal:%d\r\n", g_xtal);
    bk7011_get_tx_tssi_thred(&power_cali_shift_b, &power_cali_shift_g, NULL, NULL);
    MCAL_FATAL("shift in auto mode:b-%d,g-%d\r\n", power_cali_shift_b, power_cali_shift_g);
    MCAL_FATAL("DIST_g n20:%d, ble-ch0:%d, ch19:%d, ch39:%d\r\n",
        g_dif_g_n20, ble_diff_to_wifi - 3, ble_diff_to_wifi - 2, ble_diff_to_wifi);
    MCAL_FATAL("txpwr ready flag:0x%x\r\n", manual_cal_txpwr_tab_ready_in_flash());
    
    MCAL_FATAL("rf calibration in auto mode: %s\r\n", 
        (bk7011_is_rfcali_mode_auto() == 1)? "yes" : "no");

    MCAL_FATAL("rf cali flag in flash: %s\r\n", 
        (manual_cal_rfcali_status() == CALI_STATUS_PASS)? "valid" : "invalid");

    if(manual_cal_need_load_cmtag_from_flash() == 1)
    {
        BK7011_CALI_RESULT cali_result;

        manual_cal_load_cali_result(&cali_result);
        
        MCAL_PRT("*********** flash result **********\r\n");
        MCAL_PRT("rcb_0x4f[25-16]  gtx_i_dc_comp          : 0x%x\r\n", cali_result.gtx_i_dc_comp);
        MCAL_PRT("trx_0x4f[09-00]  gtx_q_dc_comp          : 0x%x\r\n", cali_result.gtx_q_dc_comp);
        MCAL_PRT("rcb_0x50[25-16]  gtx_i_gain_comp        : 0x%x\r\n", cali_result.gtx_i_gain_comp);
        MCAL_PRT("rcb_0x50[09-00]  gtx_q_gain_comp        : 0x%x\r\n", cali_result.gtx_q_gain_comp);
        MCAL_PRT("trx_0x06[15-10]  gtx_ifilter_corner over: 0x%x\r\n", cali_result.gtx_ifilter_corner);
        MCAL_PRT("trx_0x06[09-04]  gtx_qfilter_corner over: 0x%x\r\n", cali_result.gtx_qfilter_corner);
        MCAL_PRT("rcb_0x51[25-16]  gtx_phase_comp         : 0x%x\r\n", cali_result.gtx_phase_comp);
        MCAL_PRT("rcb_0x51[09-00]  gtx_phase_ty2          : 0x%x\r\n", cali_result.gtx_phase_ty2);

        MCAL_PRT("trx_0x14[31-00]  g_rx_dc_gain_tab 0 over: 0x%x\r\n", cali_result.g_rx_dc_gain_tab[0]);
        MCAL_PRT("trx_0x15[31-00]  g_rx_dc_gain_tab 1 over: 0x%x\r\n", cali_result.g_rx_dc_gain_tab[1]);
        MCAL_PRT("trx_0x16[31-00]  g_rx_dc_gain_tab 2 over: 0x%x\r\n", cali_result.g_rx_dc_gain_tab[2]);
        MCAL_PRT("trx_0x17[31-00]  g_rx_dc_gain_tab 3 over: 0x%x\r\n", cali_result.g_rx_dc_gain_tab[3]);
        MCAL_PRT("trx_0x18[31-00]  g_rx_dc_gain_tab 4 over: 0x%x\r\n", cali_result.g_rx_dc_gain_tab[4]);
        MCAL_PRT("trx_0x19[31-00]  g_rx_dc_gain_tab 5 over: 0x%x\r\n", cali_result.g_rx_dc_gain_tab[5]);
        MCAL_PRT("trx_0x1a[31-00]  g_rx_dc_gain_tab 6 over: 0x%x\r\n", cali_result.g_rx_dc_gain_tab[6]);
        MCAL_PRT("trx_0x1b[31-00]  g_rx_dc_gain_tab 7 over: 0x%x\r\n", cali_result.g_rx_dc_gain_tab[7]);

        MCAL_PRT("rcb_0x42[25-16]  grx_amp_err_wr         : 0x%03x\r\n", cali_result.grx_amp_err_wr);
        MCAL_PRT("rcb_0x42[09-00]  grx_phase_err_wr       : 0x%03x\r\n", cali_result.grx_phase_err_wr);
        MCAL_PRT("**************************************\r\n");
    }
#endif
}

TXPWR_IS_RD manual_cal_txpwr_tab_is_fitted(void)
{
    return (TXPWR_TAB_B_RD | TXPWR_TAB_G_RD | TXPWR_TAB_N_RD | TXPWR_TAB_BLE);
}

static void manual_cal_adjust_fitting(TXPWR_PTR ptr, UINT16 dist)
{   
    UINT16 gain;
    //if(GET_TXPWR_FLAG(ptr) == TXPWR_ELEM_UNUSED) 
    //    return;
    
    gain = GET_TXPWR_GAIN(ptr);
    gain = (gain > dist)? gain - dist : 0;

    SET_TXPWR_GAIN(ptr, gain);
}

static void manual_cal_do_fitting_base(TXPWR_PTR dst, TXPWR_PTR srclow, TXPWR_PTR srchigh)
{
    UINT16 gain = 0, dist;
    
    if((GET_TXPWR_FLAG(srclow) == TXPWR_ELEM_UNUSED) 
        || (GET_TXPWR_FLAG(srchigh) == TXPWR_ELEM_UNUSED))
        return;

    if(GET_TXPWR_GAIN(srclow) > GET_TXPWR_GAIN(srchigh)) {
        dist = GET_TXPWR_GAIN(srclow) - GET_TXPWR_GAIN(srchigh);
        gain = (UINT16)((float)(dist) / 3.0 + 0.5) + GET_TXPWR_GAIN(srchigh) + 1;
    }
    else {
        dist = GET_TXPWR_GAIN(srchigh) - GET_TXPWR_GAIN(srclow);
        gain = (UINT16)((float)(dist) / 3.0 + 0.5) + GET_TXPWR_GAIN(srclow) + 1;
    }
    
    SET_TXPWR_GAIN(dst, gain);
    SET_TXPWR_FLAG(dst, TXPWR_ELEM_INUSED);
}

static void manual_cal_do_fitting(TXPWR_PTR dst, TXPWR_PTR srclow, TXPWR_PTR srchigh)
{
    UINT16 gain = 0;
    
    if((GET_TXPWR_FLAG(srclow) == TXPWR_ELEM_UNUSED) 
        || (GET_TXPWR_FLAG(srchigh) == TXPWR_ELEM_UNUSED))
        return;
    
    gain = (UINT16)((float)(GET_TXPWR_GAIN(srclow) + GET_TXPWR_GAIN(srchigh)) / 2 + 0.5);
    SET_TXPWR_GAIN(dst, gain);
    SET_TXPWR_FLAG(dst, TXPWR_ELEM_INUSED);
}


void manual_cal_11b_2_ble(void)
{	
	TXPWR_PTR tab_ptr = NULL;

	unsigned char gain;
	tab_ptr = gtxpwr_tab_g;
	if (ble_cal_bit == 0) {
		if (GET_TXPWR_FLAG(&tab_ptr[0]) == TXPWR_ELEM_INUSED) {
			gain = GET_TXPWR_GAIN(&tab_ptr[0]);

			// think ble power need to be 7db
			if (gain > ble_diff_to_wifi) {
				gain = gain - ble_diff_to_wifi;
			} else {
				gain = 0;
			}

			SET_TXPWR_GAIN(&gtxpwr_tab_ble[0],gain);
			SET_TXPWR_FLAG(&gtxpwr_tab_ble[0],TXPWR_ELEM_INUSED);
		}
		if (GET_TXPWR_FLAG(&tab_ptr[6]) == TXPWR_ELEM_INUSED) {
			gain = GET_TXPWR_GAIN(&tab_ptr[6]);

			// think ble power need to be 7db
			if (gain > ble_diff_to_wifi) {
				gain = gain - ble_diff_to_wifi;
			} else {
				gain = 0;
			}

			SET_TXPWR_GAIN(&gtxpwr_tab_ble[19],gain);
			SET_TXPWR_FLAG(&gtxpwr_tab_ble[19],TXPWR_ELEM_INUSED);
		} else if ((GET_TXPWR_FLAG(&tab_ptr[12]) == TXPWR_ELEM_INUSED)
			&& (GET_TXPWR_FLAG(&tab_ptr[0]) == TXPWR_ELEM_INUSED)) {
			gain = (GET_TXPWR_GAIN(&tab_ptr[0]) + GET_TXPWR_GAIN(&tab_ptr[12])) / 2;

			if (gain > ble_diff_to_wifi) {
				gain = gain - ble_diff_to_wifi;
			} else {
				gain = 0;
			}

			SET_TXPWR_GAIN(&gtxpwr_tab_ble[19],gain);
			SET_TXPWR_FLAG(&gtxpwr_tab_ble[19],TXPWR_ELEM_INUSED);
		}
		if (GET_TXPWR_FLAG(&tab_ptr[12]) == TXPWR_ELEM_INUSED) {
			gain = GET_TXPWR_GAIN(&tab_ptr[12]);

			// think ble power need to be 7db
			if ((gain + 0) > ble_diff_to_wifi) {
				gain = gain + 0 - ble_diff_to_wifi;
			} else {
				gain = 0;
			}

			SET_TXPWR_GAIN(&gtxpwr_tab_ble[39],gain);
			SET_TXPWR_FLAG(&gtxpwr_tab_ble[39],TXPWR_ELEM_INUSED);
		}
	} else if ((ble_cal_bit & 0x2) == 0x2) {
		if ((ble_cal_bit & 0x1) == 0) {
			if ((GET_TXPWR_FLAG(&tab_ptr[0]) == TXPWR_ELEM_INUSED)
				&& (GET_TXPWR_FLAG(&tab_ptr[6]) == TXPWR_ELEM_INUSED)) {
				gain = (char)GET_TXPWR_GAIN(&gtxpwr_tab_ble[19]) - ((char)GET_TXPWR_GAIN(&tab_ptr[6]) - (char)GET_TXPWR_GAIN(&tab_ptr[0]));
				SET_TXPWR_GAIN(&gtxpwr_tab_ble[0],gain);
				SET_TXPWR_FLAG(&gtxpwr_tab_ble[0],TXPWR_ELEM_INUSED);
			}
		}
		if ((ble_cal_bit & 0x4) == 0) {
			if ((GET_TXPWR_FLAG(&tab_ptr[6]) == TXPWR_ELEM_INUSED)
				&& (GET_TXPWR_FLAG(&tab_ptr[12]) == TXPWR_ELEM_INUSED)) {
				gain = (char)GET_TXPWR_GAIN(&gtxpwr_tab_ble[19]) - ((char)GET_TXPWR_GAIN(&tab_ptr[6]) - (char)GET_TXPWR_GAIN(&tab_ptr[12]));
				SET_TXPWR_GAIN(&gtxpwr_tab_ble[39],gain);
				SET_TXPWR_FLAG(&gtxpwr_tab_ble[39],TXPWR_ELEM_INUSED);
			}
		}
	}
}

UINT32 manual_cal_fitting_txpwr_tab(void)
{
    UINT32 ret = 0, i;
    TXPWR_PTR tab_ptr = NULL;

    // for b, check ch1, ch7, ch13 is in used
    tab_ptr = gtxpwr_tab_b;
    if((GET_TXPWR_FLAG(&tab_ptr[0]) == TXPWR_ELEM_UNUSED)  
      ||(GET_TXPWR_FLAG(&tab_ptr[12]) == TXPWR_ELEM_UNUSED) ){  
        MCAL_WARN("txpwr table for %s fitting failed!, ch1 ch13 unused\r\n", "b");
    } else {
        if(GET_TXPWR_FLAG(&tab_ptr[6]) == TXPWR_ELEM_UNUSED) {
            // fitting ch7, use ch1, ch13  
            manual_cal_do_fitting_base(&tab_ptr[6], &tab_ptr[0], &tab_ptr[12]);
        }
        // fitting ch4, use ch1, ch7  
        manual_cal_do_fitting(&tab_ptr[3], &tab_ptr[0], &tab_ptr[6]);
        // fitting ch2, use ch1, ch4  
        manual_cal_do_fitting(&tab_ptr[1], &tab_ptr[0], &tab_ptr[3]);
        // fitting ch3, use ch2, ch4  
        manual_cal_do_fitting(&tab_ptr[2], &tab_ptr[1], &tab_ptr[3]); 
        // fitting ch5, use ch4, ch7  
        manual_cal_do_fitting(&tab_ptr[4], &tab_ptr[3], &tab_ptr[6]);
        // fitting ch6, use ch5, ch7  
        manual_cal_do_fitting(&tab_ptr[5], &tab_ptr[4], &tab_ptr[6]); 

        // fitting ch10, use ch7, ch13  
        manual_cal_do_fitting(&tab_ptr[9], &tab_ptr[6], &tab_ptr[12]);
        // fitting ch8, use ch7, ch10  
        manual_cal_do_fitting(&tab_ptr[7], &tab_ptr[6], &tab_ptr[9]);
        // fitting ch9, use ch8, ch10  
        manual_cal_do_fitting(&tab_ptr[8], &tab_ptr[7], &tab_ptr[9]); 
        // fitting ch11, use ch10, ch13  
        manual_cal_do_fitting(&tab_ptr[10], &tab_ptr[9], &tab_ptr[12]);
        // fitting ch12, use ch11, ch13 
        manual_cal_do_fitting(&tab_ptr[11], &tab_ptr[10], &tab_ptr[12]);

        // fitting ch14, the same as ch13
        manual_cal_do_fitting(&tab_ptr[13], &tab_ptr[12], &tab_ptr[12]); 

        // clear flag, only base change set used
        for(i=0; i<WLAN_2_4_G_CHANNEL_NUM; i++){
            if((i==0) || (i==12)||(i==6))
                continue;
            SET_TXPWR_FLAG(&tab_ptr[i], TXPWR_ELEM_UNUSED);
        }
        ret = 1;
    }

    // for g
    tab_ptr = gtxpwr_tab_g;
    if((GET_TXPWR_FLAG(&tab_ptr[0]) == TXPWR_ELEM_UNUSED)  
      ||(GET_TXPWR_FLAG(&tab_ptr[12]) == TXPWR_ELEM_UNUSED) ){ 
        MCAL_WARN("txpwr table for %s fitting failed!, ch1 ch13 unused\r\n", "g");
    } else {
        if(GET_TXPWR_FLAG(&tab_ptr[6]) == TXPWR_ELEM_UNUSED) {
            // fitting ch7, use ch1, ch13  
            manual_cal_do_fitting_base(&tab_ptr[6], &tab_ptr[0], &tab_ptr[12]);
        }
    
        // fitting ch4, use ch1, ch7  
        manual_cal_do_fitting(&tab_ptr[3], &tab_ptr[0], &tab_ptr[6]);
        // fitting ch2, use ch1, ch4  
        manual_cal_do_fitting(&tab_ptr[1], &tab_ptr[0], &tab_ptr[3]);
        // fitting ch3, use ch2, ch4  
        manual_cal_do_fitting(&tab_ptr[2], &tab_ptr[1], &tab_ptr[3]); 
        // fitting ch5, use ch4, ch7  
        manual_cal_do_fitting(&tab_ptr[4], &tab_ptr[3], &tab_ptr[6]);
        // fitting ch6, use ch5, ch7  
        manual_cal_do_fitting(&tab_ptr[5], &tab_ptr[4], &tab_ptr[6]); 

        // fitting ch10, use ch7, ch13  
        manual_cal_do_fitting(&tab_ptr[9], &tab_ptr[6], &tab_ptr[12]);
        // fitting ch8, use ch7, ch10  
        manual_cal_do_fitting(&tab_ptr[7], &tab_ptr[6], &tab_ptr[9]);
        // fitting ch9, use ch8, ch10  
        manual_cal_do_fitting(&tab_ptr[8], &tab_ptr[7], &tab_ptr[9]); 
        // fitting ch11, use ch10, ch13  
        manual_cal_do_fitting(&tab_ptr[10], &tab_ptr[9], &tab_ptr[12]);
        // fitting ch12, use ch11, ch13 
        manual_cal_do_fitting(&tab_ptr[11], &tab_ptr[10], &tab_ptr[12]);

        // fitting ch14, the same as ch13
        manual_cal_do_fitting(&tab_ptr[13], &tab_ptr[12], &tab_ptr[12]);

        // clear flag, only base change set used
        for(i=0; i<WLAN_2_4_G_CHANNEL_NUM; i++){
            if((i==0) || (i==12)||(i==6))
                continue;
            SET_TXPWR_FLAG(&tab_ptr[i], TXPWR_ELEM_UNUSED);
        }
        
        // fit n20 synch
        manual_cal_fit_txpwr_tab_n_20(g_dif_g_n20);
 
        ret = 1;
    }

    // for ble
    tab_ptr = gtxpwr_tab_ble;
    if((GET_TXPWR_FLAG(&tab_ptr[0]) == TXPWR_ELEM_INUSED)       // ch0
      ||(GET_TXPWR_FLAG(&tab_ptr[19]) == TXPWR_ELEM_INUSED)     // ch19
      ||(GET_TXPWR_FLAG(&tab_ptr[39]) == TXPWR_ELEM_INUSED) )  // ch39
    {  
        UINT32 flag = 0;
        TXPWR_PTR base = NULL;
        //MCAL_WARN("txpwr table for ble ch0/19/39 inused\r\n");

        if(GET_TXPWR_FLAG(&tab_ptr[0]) == TXPWR_ELEM_INUSED)
        {
            flag |= 0x01;
            base = &tab_ptr[0];
        }
        if(GET_TXPWR_FLAG(&tab_ptr[19]) == TXPWR_ELEM_INUSED)
        {
            flag |= 0x02;
            base = &tab_ptr[19];
        }
        if(GET_TXPWR_FLAG(&tab_ptr[39]) == TXPWR_ELEM_INUSED)
        {
            flag |= 0x04;
            base = &tab_ptr[39];
        }
        //MCAL_WARN("0x%x\r\n", flag);
        if(flag != 0x7)
        {
            // only ch19 do fit
            if(flag == 0x02)
            {
                // ch0 = ch19 + 4
                TXPWR_PTR ptr;
                base = &tab_ptr[19];
                ptr = &tab_ptr[0];
                SET_TXPWR_GAIN(ptr, GET_TXPWR_GAIN(base) + 4);
                SET_TXPWR_FLAG(ptr, TXPWR_ELEM_INUSED);

                // fitting ch10, use ch0, ch19 
                manual_cal_do_fitting(&tab_ptr[10], &tab_ptr[0], &tab_ptr[19]);

                // fitting ch5, use ch0, ch10 
                manual_cal_do_fitting(&tab_ptr[5], &tab_ptr[0], &tab_ptr[10]);

                // fitting ch15, use ch10, ch19 
                manual_cal_do_fitting(&tab_ptr[15], &tab_ptr[10], &tab_ptr[19]);
                for(i=0; i<BLE_2_4_G_CHANNEL_NUM; i++) {
                    if(i == 0)
                        base = &tab_ptr[0];
                    else if(i == 5)
                        base = &tab_ptr[5];
                    else if(i == 10)
                        base = &tab_ptr[10];
                    else if(i == 15)
                        base = &tab_ptr[15];
                    else if(i == 19) {
                        base = &tab_ptr[19];
                        continue;
                    }
                    
                    // ch19 -ch39 are same with ch20
                    os_memcpy(&tab_ptr[i], base, sizeof(TXPWR_ST));
                    SET_TXPWR_FLAG(&tab_ptr[i], TXPWR_ELEM_UNUSED);
                }            
            }
            else
            {
                // clear flag to default set
                TXPWR_PTR ptr = &tab_ptr[0];
                SET_TXPWR_FLAG(ptr, TXPWR_ELEM_UNUSED);

                ptr = &tab_ptr[19];
                SET_TXPWR_FLAG(ptr, TXPWR_ELEM_INUSED);

                ptr = &tab_ptr[39];
                SET_TXPWR_FLAG(ptr, TXPWR_ELEM_UNUSED);
            }
        }
        else
        {
            // fitting ch10, use ch0, ch19 
            manual_cal_do_fitting(&tab_ptr[10], &tab_ptr[0], &tab_ptr[19]);

            // fitting ch5, use ch0, ch10 
            manual_cal_do_fitting(&tab_ptr[5], &tab_ptr[0], &tab_ptr[10]);

            // fitting ch15, use ch10, ch19 
            manual_cal_do_fitting(&tab_ptr[15], &tab_ptr[10], &tab_ptr[19]);
            
            // fitting ch30, use ch19, ch39 
            manual_cal_do_fitting(&tab_ptr[30], &tab_ptr[19], &tab_ptr[39]);

            // fitting ch25, use ch19, ch30 
            manual_cal_do_fitting(&tab_ptr[25], &tab_ptr[19], &tab_ptr[30]);

            // fitting ch35, use ch30, ch39 
            manual_cal_do_fitting(&tab_ptr[35], &tab_ptr[30], &tab_ptr[39]);

            for(i=0; i<BLE_2_4_G_CHANNEL_NUM; i++) {
                if(i == 0)
                    base = &tab_ptr[0];
                else if(i == 5)
                    base = &tab_ptr[5];
                else if(i == 10)
                    base = &tab_ptr[10];
                else if(i == 15)
                    base = &tab_ptr[15];
                else if(i == 19) {
                    base = &tab_ptr[19];
                    continue;
                }
                else if(i == 25)
                    base = &tab_ptr[25];
                else if(i == 30)
                    base = &tab_ptr[30];
                else if(i == 35)
                    base = &tab_ptr[35];
                else if(i == 39)
                    base = &tab_ptr[39];
                
                os_memcpy(&tab_ptr[i], base, sizeof(TXPWR_ST));
                SET_TXPWR_FLAG(&tab_ptr[i], TXPWR_ELEM_UNUSED);
            }
        }
    }
    else
    {
        MCAL_WARN("txpwr table ble ch0/19/39 none one unused, use def\r\n");
    }

    return ret;
}

static int manual_cal_fit_txpwr_tab_n_20(UINT32 differ)
{
    TXPWR_PTR tab_ptr_temp, tab_ptr = NULL;
    UINT32 i = 0;
    
    tab_ptr = gtxpwr_tab_n;
    tab_ptr_temp = gtxpwr_tab_g;
    
    for(i=0; i<WLAN_2_4_G_CHANNEL_NUM; i++) {
        os_memcpy(&tab_ptr[i], &tab_ptr_temp[i], sizeof(TXPWR_ST));
        manual_cal_adjust_fitting(&tab_ptr[i], differ);
        SET_TXPWR_FLAG(&tab_ptr[i], TXPWR_ELEM_UNUSED);
    }

	return 0;
}

void manual_cal_set_dif_g_n20(UINT32 diff)
{
    if(diff == g_dif_g_n20) {
        MCAL_PRT("no need to do, same with g_dif_g_n20:%d\r\n", g_dif_g_n20);
        return;
    }
    
    if(diff > 31)
        diff = 31;
    
    g_dif_g_n20 = (diff&GAIN_MASK);
    manual_cal_fit_txpwr_tab_n_20(g_dif_g_n20);
}

void manual_cal_set_dif_g_n40(UINT32 diff)
{
}

void manual_cal_set_dif_g_ble(int dif_ch0, int dif_ch19, int dif_ch39)
{
    if(dif_ch0 > 31)
        dif_ch0 = 31;
    else if(dif_ch0 < -31)
        dif_ch0 = -31;

    if(dif_ch19 > 31)
        dif_ch19 = 31;
    else if(dif_ch19 < -31)
        dif_ch19 = -31;

    if(dif_ch39 > 31)
        dif_ch39 = 31;
    else if(dif_ch39 < -31)
        dif_ch39 = -31;

    g_dif_g_ble_ch0 = dif_ch0;
    g_dif_g_ble_ch19 = dif_ch19;
    g_dif_g_ble_ch39 = dif_ch39;
}

void manual_cal_set_dif_ble(UINT32 diff)
{
	ble_diff_to_wifi = diff;
}

////////////////////////////////////////////////////////////////////////////////
static UINT32 manual_cal_search_opt_tab(UINT32 *len)
{
    UINT32 ret = 0, status;
    DD_HANDLE flash_handle;
    TXPWR_ELEM_ST head;
	bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);
		
    *len = 0;
    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
    ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR);
    if(BK_FLASH_OPT_TLV_HEADER == head.type){
        *len = head.len + sizeof(TAG_TXPWR_ST);
        ret = 1;
    } 
    ddev_close(flash_handle);

    return ret;
}

static UINT32 manual_cal_search_txpwr_tab(UINT32 type, UINT32 start_addr)
{
    UINT32 status, addr, end_addr;
    DD_HANDLE flash_handle;
    TXPWR_ELEM_ST head;

    status = manual_cal_search_opt_tab(&addr);
    if(!status) {
        return 0;
    }

    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
    ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), start_addr);
    addr = start_addr + sizeof(TXPWR_ELEM_ST);
    end_addr = addr + head.len;
    while(addr < end_addr) {
        ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
        if(type == head.type){
            break;
        } else {
            addr += sizeof(TXPWR_ELEM_ST);
            addr += head.len;
        }
    }

    if(addr >= end_addr) {
        addr = 0;
    }
    ddev_close(flash_handle);

    return addr;
}

static UINT8 manual_cal_update_flash_area(UINT32 addr_offset, char *buf, UINT32 len)
{
    DD_HANDLE flash_handle = DD_HANDLE_UNVALID;
    UINT32 param, status, write_len, write_addr, flash_len;
    UINT8 ret = 0;
    UINT8 *read_buf = NULL;
    UINT8 check_times = BK_FLASH_WRITE_CHECK_TIMES;
	bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);
	
    if(addr_offset > (BK_FLASH_SECTOR_SIZE)){
        MCAL_FATAL("%s flash addr error:%08x\r\n", "write", addr_offset);
        return 1;
    }
    if(len == 0)
        return 0;

    status = manual_cal_search_opt_tab(&flash_len);
    if(status && (flash_len >= (addr_offset + len))) {
        // read all flash otp
        write_len = flash_len;
    } else {
        write_len = addr_offset + len;
    }
    
    write_addr = pt->partition_start_addr;//TXPWR_TAB_FLASH_ADDR;

    read_buf = (UINT8*)os_malloc(write_len); 
    if(!read_buf){
        MCAL_FATAL("no memory for %s to flash\r\n", "write");
        ret = 1;
        goto updata_exit;
    }

    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);

write_again:
    if(addr_offset) {   
        status = ddev_read(flash_handle, (char *)read_buf, write_len, write_addr);
        if(status != FLASH_SUCCESS) {
            MCAL_FATAL("cann't read flash before write\r\n");
            ret = 1;
            goto updata_exit;
        }
        if (0 == os_memcmp(read_buf+addr_offset, buf, len))
        {
            MCAL_WARN("same value ignore update\r\n");
            goto updata_exit;
        }
    }

    os_memcpy(read_buf+addr_offset, buf, len);

	bk_flash_enable_security(FLASH_PROTECT_NONE);

    param = write_addr;
    ddev_control(flash_handle, CMD_FLASH_ERASE_SECTOR, &param);
    
    status = ddev_write(flash_handle, (char *)read_buf, write_len, write_addr);

    if(status != FLASH_SUCCESS) {
        MCAL_FATAL("save txpwr tab to flash failed\r\n");
        ret = 1;
        goto updata_exit;
    }
	
	bk_flash_enable_security(FLASH_UNPROTECT_LAST_BLOCK);

    {
        UINT8 *check_buf = read_buf, *org_buf = (UINT8 *)buf;
        UINT32 check_addr = write_addr + addr_offset;
        UINT8 check_result;

        os_memset(check_buf, 0, len);   
        
        status = ddev_read(flash_handle, (char *)check_buf, len, check_addr);
        if(status != FLASH_SUCCESS) {
            MCAL_FATAL("cann't read flash in check\r\n");
            ret = 1;
            goto updata_exit;
        }

        check_result = 1;
        for(int i=0; i<len; i++) {
            if(check_buf[i] != org_buf[i]) {
                check_result = 0;
                break;
            }
        }

        if(check_result) 
        {
            //MCAL_PRT("\r\nshow txpwr tags before write flash:\r\n");
            #if 1
            for(int i=0; i<len; i++) 
            {
                null_prf("%02x,", org_buf[i]);
                if((i+1)%16 == 0)
                    null_prf("\r\n");
            }
            null_prf("\r\n");
            #endif
            MCAL_FATAL("manual_cal_write_flash ok\r\n");
        
        }
        else 
        {
            check_times--;
            if(check_times)
               goto write_again;
            else
               MCAL_PRT("manual_cal_write_flash failed\r\n"); 
        }  
    }
    
updata_exit:
    if(flash_handle != DD_HANDLE_UNVALID)
        ddev_close(flash_handle);

    if(read_buf)
        os_free(read_buf);
    
    return ret;    
}

#if CFG_ENABLE_ATE_FEATURE
static UINT8 manual_cal_read_flash(UINT32 addr_offset, char *buf, UINT32 len)
{
    UINT32 status, addr;
    UINT8 ret = 0;
    DD_HANDLE flash_handle;
    bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);
	
    if(addr_offset > (BK_FLASH_SECTOR_SIZE)){
        MCAL_FATAL("%s flash addr error:%08x\r\n", "read", addr_offset);
        return 0;
    }

    addr = pt->partition_start_addr+addr_offset;//TXPWR_TAB_FLASH_ADDR + addr_offset;
    
    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
    status = ddev_read(flash_handle, buf, len, addr);
    ddev_close(flash_handle);

    if(status != FLASH_SUCCESS)
        ret = 0;
    else 
        ret = len;
    
    return ret;
}
#endif

UINT32 manual_cal_load_txpwr_tab_flash(void)
{
    UINT32 status, addr, addr_start;
    DD_HANDLE flash_handle;
    TXPWR_ELEM_ST head;
    TXPWR_IS_RD is_ready_flash = 0; 
	bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);

    if(bk7011_is_rfcali_mode_auto())
    {
        return 0;
    }

    addr_start = manual_cal_search_txpwr_tab(TXPWR_TAB_TAB, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR); 
    if(!addr_start) {
        MCAL_WARN("NO %s found in flash\r\n", "TXPWR_TAB_TAB");
        return TXPWR_NONE_RD;
    }
    
    addr = manual_cal_search_txpwr_tab(TXPWR_ENABLE_ID, addr_start);  
    if(!addr)
    {
        MCAL_WARN("NO %s found in flash\r\n", "TXPWR_ENABLE_ID");
        return TXPWR_NONE_RD;
    }

    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
    ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
    ddev_read(flash_handle, (char *)&status, head.len, addr + sizeof(TXPWR_ELEM_ST));
    is_ready_flash = status;
    MCAL_PRT("flash txpwr table:0x%x\r\n", is_ready_flash);

    // If txpwr tab in flash is unused, we should use auto calibration result    
    if(is_ready_flash == TXPWR_NONE_RD){
        MCAL_WARN("txpwr tabe in flash is unused\r\n");
        return TXPWR_NONE_RD;
    }

    // for txpwr b
    if(is_ready_flash & TXPWR_TAB_B_RD) {
        addr = manual_cal_search_txpwr_tab(TXPWR_TAB_B_ID, addr_start);
        if(addr) {
            ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
            ddev_read(flash_handle, (char *)gtxpwr_tab_b, head.len, addr + sizeof(TXPWR_ELEM_ST));
        }else {
            MCAL_WARN("txpwr tabe %s in flash no found\r\n", "b");
        }
    }

    // for txpwr g and n20?  
    if(is_ready_flash & TXPWR_TAB_G_RD) {
        //for g first
        addr = manual_cal_search_txpwr_tab(TXPWR_TAB_G_ID, addr_start);
        if(addr) {
            ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
            ddev_read(flash_handle, (char *)gtxpwr_tab_g, head.len, addr + sizeof(TXPWR_ELEM_ST));            
        } else {
            MCAL_WARN("txpwr tabe %s in flash no found\r\n", "g");
        }

        // for n20    
        addr = manual_cal_search_txpwr_tab(TXPWR_TAB_DIF_GN20_ID, addr_start);
        if(addr) {
            ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
            ddev_read(flash_handle, (char *)&g_dif_g_n20, head.len, addr + sizeof(TXPWR_ELEM_ST));      
            MCAL_PRT("dif g and n20 ID in flash:%d\r\n", g_dif_g_n20);
        } else {
            MCAL_WARN("dif g and n20 ID in flash no found, use def:%d\r\n", g_dif_g_n20);
        }
        manual_cal_fit_txpwr_tab_n_20(g_dif_g_n20); 
    }

    // for ble tx pwr
    if(is_ready_flash & TXPWR_TAB_BLE) {
        addr = manual_cal_search_txpwr_tab(TXPWR_TAB_BLE_ID, addr_start);
        if(addr) {
            ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
            ddev_read(flash_handle, (char *)gtxpwr_tab_ble, head.len, addr + sizeof(TXPWR_ELEM_ST));
        }else {
            MCAL_WARN("txpwr tabe %s in flash no found\r\n", "ble");
        }
    }
    
    ddev_close(flash_handle);
    MCAL_PRT("read txpwr tab from flash success\r\n");
    
    return is_ready_flash;
}

UINT32 manual_cal_load_default_txpwr_tab(UINT32 is_ready_flash)
{
    #if TXPWR_DEFAULT_TAB
    if(bk7011_is_rfcali_mode_auto())
    {
        return 0;
    }

    if(!(is_ready_flash & TXPWR_TAB_B_RD)) {
        os_memcpy(gtxpwr_tab_b, gtxpwr_tab_def_b, sizeof(gtxpwr_tab_def_b));
        MCAL_WARN("Load default txpwr for %s:%p\r\n", "b", gtxpwr_tab_def_b);
    }

    if(!(is_ready_flash & TXPWR_TAB_G_RD)) {
        os_memcpy(gtxpwr_tab_g, gtxpwr_tab_def_g, sizeof(gtxpwr_tab_def_g));
        MCAL_WARN("Load default txpwr for %s:%p\r\n", "g", gtxpwr_tab_def_g);

        manual_cal_fit_txpwr_tab_n_20(g_dif_g_n20); 
        MCAL_WARN("fit n20 table with dist:%d\r\n", g_dif_g_n20);
    }

    if(!(is_ready_flash & TXPWR_TAB_BLE)) {
        os_memcpy(gtxpwr_tab_ble, gtxpwr_tab_def_ble, sizeof(gtxpwr_tab_def_ble));
        MCAL_WARN("Load default txpwr for %s:%p\r\n", "ble", gtxpwr_tab_def_ble);
    }
    #endif
    return 0;
}

#if CFG_ENABLE_ATE_FEATURE
int manual_cal_save_txpwr_tab_to_flash(void)
{
    TXPWR_IS_RD is_ready, is_ready_flash;
    UINT32 len = 0, txpwr_len = 0, flash_len = 0;
    UINT8 *buf = NULL, *txpwr_buf = NULL;;
    TAG_TXPWR_ST tag_txpwr;
    TAG_TXPWR_PTR tag_txpwr_ptr = NULL;
    TAG_ENABLE_ST tag_enable;    
    TAG_ENABLE_PTR tag_enable_ptr = NULL;
    TAG_TXPWR_TAB_ST tag_tab;
    TAG_TXPWR_TAB_PTR tag_tab_ptr = NULL;
    TAG_DIF_ST tag_dif;
    TAG_DIF_PTR tag_dif_ptr = NULL;

    UINT32 status, addr, addr_start;
    DD_HANDLE flash_handle;
    TXPWR_ELEM_ST head;
	bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);

    is_ready = manual_cal_txpwr_tab_is_fitted();
    MCAL_PRT("current txpwr table:0x%x\r\n", is_ready);
    if(is_ready == TXPWR_NONE_RD) {
        MCAL_WARN("TXPWR_NONE_RD, Cann't save txpwr tabe in flash\r\n");
        return 0;
    }

    // alloc all memery at onece, so we no need to change the size of buf in combin function
    txpwr_len = sizeof(TAG_TXPWR_ST) + sizeof(TAG_ENABLE_ST) 
            + 3*sizeof(TAG_TXPWR_TAB_ST) + 2*sizeof(TAG_DIF_ST) 
            + sizeof(TAG_TXPWR_TAB_BLE_ST) + sizeof(TAG_ENABLE_ST) ;

    
    // read flash, then combin the table in flash
    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
    status = manual_cal_search_opt_tab(&flash_len);
    // Has TLV Header?
    if(status) {
        addr_start = manual_cal_search_txpwr_tab(TXPWR_TAB_TAB, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR); 
        if(!addr_start) {
            // not TXPWR_TAB_TAB, but has any other id, so attch TXPWR_TAB_TAB after the table
            len = flash_len + txpwr_len;
            buf = (UINT8*)os_malloc(len); 
            if(!buf) {
                MCAL_FATAL("no memory for %s to flash\r\n", "chipinfo");
                return 0;
            }
            // copy flash
            ddev_read(flash_handle, (char *)buf, flash_len, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR);
            ddev_close(flash_handle);

            // updata new TLV header
            tag_txpwr_ptr = (TAG_TXPWR_PTR)buf;
            tag_txpwr.head.type= BK_FLASH_OPT_TLV_HEADER;
            tag_txpwr.head.len = len - sizeof(TAG_TXPWR_ST);;
            os_memcpy(tag_txpwr_ptr, &tag_txpwr, sizeof(TAG_TXPWR_ST));

            txpwr_buf = (UINT8 *)(buf + flash_len);
            addr_start = pt->partition_start_addr;//TXPWR_TAB_FLASH_ADDR;
        }else {
            // txpwr is exist, and found start addr.
            len = txpwr_len;
            txpwr_buf = buf = (UINT8*)os_malloc(txpwr_len);
            if(!buf) {
                MCAL_FATAL("no memory for %s to flash\r\n", "txpwr");
                return 0;
            }
        }        
    } else {
        // nothing in flash, write TLV with chipid
        MCAL_WARN("NO BK_FLASH_OPT_TLV_HEADER found, save_txpwr_tab_to_flash failed\r\n");
        return 0;
    }

    is_ready_flash = TXPWR_NONE_RD;
    addr = manual_cal_search_txpwr_tab(TXPWR_ENABLE_ID, addr_start); 
    if(addr) {
        ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
        ddev_read(flash_handle, (char *)&is_ready_flash, head.len, addr + sizeof(TXPWR_ELEM_ST));
        MCAL_PRT("flash txpwr table:0x%x\r\n", is_ready_flash);
    }
    
    // for tag TXPW
    tag_txpwr_ptr = (TAG_TXPWR_PTR)txpwr_buf;
    tag_txpwr.head.type = TXPWR_TAB_TAB;
    tag_txpwr.head.len = txpwr_len - sizeof(TAG_TXPWR_ST);
    os_memcpy(tag_txpwr_ptr, &tag_txpwr, sizeof(TAG_TXPWR_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_TXPWR_ST));
    
    // for tag TXPWR_ENABLE_ID
    tag_enable_ptr = (TAG_ENABLE_PTR)(txpwr_buf);
    tag_enable.head.type = TXPWR_ENABLE_ID;
    tag_enable.head.len = sizeof(tag_enable.flag);

    tag_enable.flag = (UINT32)TXPWR_NONE_RD;
    os_memcpy(tag_enable_ptr, &tag_enable, sizeof(TAG_ENABLE_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_ENABLE_ST));    
    
    // for tag TXPWR_TAB_B_ID
    tag_tab_ptr = (TAG_TXPWR_TAB_PTR)(txpwr_buf);
    tag_tab.head.type = TXPWR_TAB_B_ID;
    tag_tab.head.len = sizeof(TXPWR_ST)*WLAN_2_4_G_CHANNEL_NUM; 
    if(is_ready & TXPWR_TAB_B_RD) {
        os_memcpy(&tag_tab.tab[0], gtxpwr_tab_b, tag_tab.head.len);
    } else if(is_ready_flash & TXPWR_TAB_B_RD) {
        addr = manual_cal_search_txpwr_tab(TXPWR_TAB_B_ID, addr_start);
        if(addr) {
            ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
            ddev_read(flash_handle, (char *)&tag_tab.tab[0], head.len, addr + sizeof(TXPWR_ELEM_ST)); 
        } else {
            MCAL_PRT("txpwr tabe %s in flash no found\r\n", "b");
        }
    }
    os_memcpy(tag_tab_ptr, &tag_tab, sizeof(TAG_TXPWR_TAB_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_TXPWR_TAB_ST));      
    
    
    // for tag TXPWR_TAB_G_ID
    tag_tab_ptr = (TAG_TXPWR_TAB_PTR)(txpwr_buf);
    tag_tab.head.type = TXPWR_TAB_G_ID;
    tag_tab.head.len = sizeof(TXPWR_ST)*WLAN_2_4_G_CHANNEL_NUM;
    if(is_ready & TXPWR_TAB_G_RD) {
        os_memcpy(&tag_tab.tab[0], gtxpwr_tab_g, tag_tab.head.len);
    } else if(is_ready_flash & TXPWR_TAB_G_RD) {
        addr = manual_cal_search_txpwr_tab(TXPWR_TAB_G_ID, addr_start);
        if(addr) {
            ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
            ddev_read(flash_handle, (char *)&tag_tab.tab[0], head.len, addr + sizeof(TXPWR_ELEM_ST)); 
        } else {
            MCAL_PRT("txpwr tabe %s in flash no found\r\n", "g");
        }
    }
    os_memcpy(tag_tab_ptr, &tag_tab, sizeof(TAG_TXPWR_TAB_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_TXPWR_TAB_ST)); 

    // for tag TXPWR_TAB_DIF_GN20_ID
    tag_dif_ptr = (TAG_DIF_PTR)(txpwr_buf);  
    tag_dif.head.type = TXPWR_TAB_DIF_GN20_ID;
    tag_dif.head.len = sizeof(UINT32);
    tag_dif.differ = g_dif_g_n20;
    os_memcpy(tag_dif_ptr, &tag_dif, sizeof(TAG_DIF_ST)); 
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_DIF_ST)); 

    // for tag TXPWR_TAB_BLE_ID
    TAG_TXPWR_TAB_BLE_PTR tag_tab_ble_ptr = (TAG_TXPWR_TAB_BLE_PTR)(txpwr_buf); 
    TAG_TXPWR_TAB_BLE_ST tag_tab_ble;
    tag_tab_ble.head.type = TXPWR_TAB_BLE_ID;
    tag_tab_ble.head.len = sizeof(TXPWR_ST)*BLE_2_4_G_CHANNEL_NUM;
    if(is_ready & TXPWR_TAB_BLE) {
        os_memcpy(&tag_tab_ble.tab[0], gtxpwr_tab_ble, tag_tab_ble.head.len);
    } else if(is_ready_flash & TXPWR_TAB_BLE) {
        addr = manual_cal_search_txpwr_tab(TXPWR_TAB_BLE_ID, addr_start);
        if(addr) {
            ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
            ddev_read(flash_handle, (char *)&tag_tab_ble.tab[0], head.len, addr + sizeof(TXPWR_ELEM_ST)); 
        } else {
            MCAL_PRT("txpwr tabe %s in flash no found\r\n", "ble");
        }
    }
    os_memcpy(tag_tab_ble_ptr, &tag_tab_ble, sizeof(TAG_TXPWR_TAB_BLE_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_TXPWR_TAB_BLE_ST)); 

    // for tag TXPWR_TAB_CALI_STATUTS
    tag_enable_ptr = (TAG_ENABLE_PTR)(txpwr_buf);
    tag_enable.head.type = TXPWR_TAB_CALI_STATUTS;
    tag_enable.head.len = sizeof(tag_enable.flag);
    tag_enable.flag = manual_cal_g_rfcali_status();
    os_memcpy(tag_enable_ptr, &tag_enable, sizeof(TAG_ENABLE_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_ENABLE_ST));    

    ddev_close(flash_handle);

    addr_start -= pt->partition_start_addr;//TXPWR_TAB_FLASH_ADDR;
    manual_cal_update_flash_area(addr_start, (char *)buf, len);
    os_free(buf);
    
    return 1;
}
#endif

int manual_cal_save_chipinfo_tab_to_flash(void)
{
    UINT32 len = 0, chipinfo_len = 0, flash_len = 0;
    UINT8 *buf = NULL, *info_buf = NULL;
    TAG_TXPWR_ST tag_txpwr;
    TAG_TXPWR_PTR tag_txpwr_ptr = NULL;
    TAG_COMM_ST tag_com;    
    TAG_COMM_PTR tag_com_ptr = NULL;
    TAG_CHIPMAC_ST tag_mac;    
    TAG_CHIPMAC_PTR tag_mac_ptr = NULL;
    TAG_LPF_IQ_ST tag_lpf_iq;
    TAG_LPF_IQ_PTR tag_lpf_iq_ptr = NULL;
    UINT32 status, addr_start;
    DD_HANDLE flash_handle;
	bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);

    chipinfo_len = sizeof(TAG_TXPWR_ST) + sizeof(TAG_COMM_ST)
        #if MCAL_SAVE_MAC_ADDR
        + sizeof(TAG_CHIPMAC_ST)
        #endif
        + sizeof(TAG_COMM_ST) + sizeof(TAG_COMM_ST) + sizeof(TAG_COMM_ST)
        + sizeof(TAG_COMM_ST)
        + sizeof(TAG_LPF_IQ_ST);

    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
    status = manual_cal_search_opt_tab(&flash_len);
    // Has TLV Header?
    if(status) {
        addr_start = manual_cal_search_txpwr_tab(TXID, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR); 
        if(!addr_start) {
            // not txid, but has any other id, so attch txid after the table
            len = flash_len + chipinfo_len;
            buf = (UINT8*)os_malloc(len); 
            if(!buf) {
                MCAL_FATAL("no memory for %s to flash\r\n", "chipinfo");
                return 0;
            }
            // copy flash
            ddev_read(flash_handle, (char *)buf, flash_len, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR);
            ddev_close(flash_handle);

            // updata new TLV header
            tag_txpwr_ptr = (TAG_TXPWR_PTR)buf;
            tag_txpwr.head.type= BK_FLASH_OPT_TLV_HEADER;
            tag_txpwr.head.len = len - sizeof(TAG_TXPWR_ST);
            os_memcpy(tag_txpwr_ptr, &tag_txpwr, sizeof(TAG_TXPWR_ST));

            info_buf = (UINT8 *)(buf + flash_len);
        } else {
        #if 1
            // updata txid
            len = flash_len;
            buf = (UINT8*)os_malloc(len); 
            if(!buf) {
                MCAL_FATAL("no memory for %s to flash\r\n", "txid");
                return 0;
            }
            // copy flash
            ddev_read(flash_handle, (char *)buf, flash_len, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR);
            ddev_close(flash_handle);

            // point to txid
            info_buf = (UINT8 *)(buf + sizeof(TAG_TXPWR_ST));            
        #endif
        }        
    } else {
        // nothing in flash, write TLV with chipid
        len = chipinfo_len + sizeof(TAG_TXPWR_ST);

        buf = (UINT8*)os_malloc(len); 
        if(!buf) {
            MCAL_FATAL("no memory for %s to flash\r\n", "chipinfo");
            return 0;
        }
        
        // updata new TLV header
        tag_txpwr_ptr = (TAG_TXPWR_PTR)buf;
        tag_txpwr.head.type= BK_FLASH_OPT_TLV_HEADER;
        tag_txpwr.head.len = len - sizeof(TAG_TXPWR_ST);
        os_memcpy(tag_txpwr_ptr, &tag_txpwr, sizeof(TAG_TXPWR_ST));
        info_buf = (UINT8 *)(buf + sizeof(TAG_TXPWR_ST));
    }

    //////////////////////////////////////////////
    // for tag TXID
    tag_txpwr_ptr = (TAG_TXPWR_PTR)(info_buf);
    tag_txpwr.head.type = TXID;
    tag_txpwr.head.len = chipinfo_len - sizeof(TAG_TXPWR_ST);
    os_memcpy(tag_txpwr_ptr, &tag_txpwr, sizeof(TAG_TXPWR_ST));
    
    // for tag TXID_ID
    info_buf = (UINT8 *)(info_buf + sizeof(TAG_TXPWR_ST));
    tag_com_ptr = (TAG_COMM_PTR)(info_buf);
    tag_com.head.type = TXID_ID;
    tag_com.head.len = sizeof(tag_com.value);
    tag_com.value = (UINT32)DEFAULT_TXID_ID;
    os_memcpy(tag_com_ptr, &tag_com, sizeof(TAG_COMM_ST));

#if MCAL_SAVE_MAC_ADDR
    // for tag TXID_MAC
    info_buf = (UINT8 *)(info_buf + sizeof(TAG_COMM_ST));
    tag_mac_ptr = (TAG_CHIPMAC_PTR)(info_buf);
    tag_mac.head.type = TXID_MAC;
    tag_mac.head.len = 6;
    os_memcpy(&tag_mac.arry[0], system_mac, 6);
    os_memcpy(tag_mac_ptr, &tag_mac, sizeof(TAG_CHIPMAC_ST));
    info_buf = (UINT8 *)(info_buf + sizeof(TAG_CHIPMAC_ST)); 
#else
    info_buf = (UINT8 *)(info_buf + sizeof(TAG_COMM_ST)); 
#endif  
    // for tag TXID_THERMAL
    //manual_cal_get_current_temperature();
    MCAL_PRT("save sys temper:%d\r\n", g_cur_temp);
    tag_com_ptr = (TAG_COMM_PTR)(info_buf  );
    tag_com.head.type = TXID_THERMAL;
    tag_com.head.len = sizeof(tag_com.value);
    tag_com.value = (UINT32)g_cur_temp;
    os_memcpy(tag_com_ptr, &tag_com, sizeof(TAG_COMM_ST));

    // for tag TXID_CHANNEL
    info_buf = (UINT8 *)(info_buf + sizeof(TAG_COMM_ST));      
    tag_com_ptr = (TAG_COMM_PTR)(info_buf);
    tag_com.head.type = TXID_CHANNEL;
    tag_com.head.len = sizeof(tag_com.value);
    tag_com.value = (UINT32)DEFAULT_TXID_CHANNEL;
    os_memcpy(tag_com_ptr, &tag_com, sizeof(TAG_COMM_ST));

    // for tag TXID_XTAL
    info_buf = (UINT8 *)(info_buf + sizeof(TAG_COMM_ST));      
    tag_com_ptr = (TAG_COMM_PTR)(info_buf);
    tag_com.head.type = TXID_XTAL;
    tag_com.head.len = sizeof(tag_com.value);
    tag_com.value = (UINT32)g_xtal;
    os_memcpy(tag_com_ptr, &tag_com, sizeof(TAG_COMM_ST));

    // for tag TXID_ADC
    info_buf = (UINT8 *)(info_buf + sizeof(TAG_COMM_ST));      
    tag_com_ptr = (TAG_COMM_PTR)(info_buf);
    tag_com.head.type = TXID_ADC;
    tag_com.head.len = sizeof(tag_com.value);

    void *tmp = (unsigned short*)&saradc_val; //Define tmp to avoid "strict-aliasing" warning
    tag_com.value = *((UINT32 *)tmp);
    os_memcpy(tag_com_ptr, &tag_com, sizeof(TAG_COMM_ST));
	
    // for tag lpf i&q
    info_buf = (UINT8 *)(info_buf + sizeof(TAG_COMM_ST));      
    tag_lpf_iq_ptr = (TAG_LPF_IQ_PTR)(info_buf);
    tag_lpf_iq.head.type = TXID_LPFCAP;
    tag_lpf_iq.head.len = sizeof(TAG_LPF_IQ_ST) - sizeof(TXPWR_ELEM_ST);

    tag_lpf_iq.lpf_i = g_lpf_cal_i;
    tag_lpf_iq.lpf_q = g_lpf_cal_q; 
    MCAL_PRT("%x, %d, %d, %d\r\n", TXID_LPFCAP, tag_lpf_iq.head.len, g_lpf_cal_i, g_lpf_cal_q);
    os_memcpy(tag_lpf_iq_ptr, &tag_lpf_iq, sizeof(TAG_LPF_IQ_ST));

    manual_cal_update_flash_area(0, (char *)buf, len);
    os_free(buf);
    
    return 1;
}

int manual_cal_get_macaddr_from_flash(UINT8 *mac_ptr)
{
    #if MCAL_SAVE_MAC_ADDR
    UINT32 flash_len = 0;
    UINT32 status, addr, addr_start;
    DD_HANDLE flash_handle;
    TXPWR_ELEM_ST head;
	bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);
    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
    status = manual_cal_search_opt_tab(&flash_len);
    // Has TLV Header?
    if(status) {
        addr_start = manual_cal_search_txpwr_tab(TXID, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR); 
        if(!addr_start) {
            // not txid, but has any other id, so attch txid after the table
            MCAL_FATAL("No %s header found in flash\r\n", "txid");
            return 0;
        }      
    } 
    else {
        MCAL_FATAL("No %s header found in flash\r\n", "TLV");
        return 0;
    }

    addr = manual_cal_search_txpwr_tab(TXID_MAC, addr_start); 
    if(addr) {
        ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
        ddev_read(flash_handle, (char *)mac_ptr, head.len, addr + sizeof(TXPWR_ELEM_ST));
        //MCAL_PRT("read MAC ADDR from flash\r\n");
    }else {
        MCAL_FATAL("No %s found in txid header\r\n", "TXID_MAC");
        return 0;
    }
    
    return 1;
    #else
    return 0;
    #endif
}

int manual_cal_write_macaddr_to_flash(UINT8 *mac_ptr)
{
    #if MCAL_SAVE_MAC_ADDR
    UINT32 flash_len = 0;
    UINT32 status, addr, addr_start;
    DD_HANDLE flash_handle;
    TXPWR_ELEM_ST head;
	bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);

    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
    status = manual_cal_search_opt_tab(&flash_len);
    // Has TLV Header?
    if(!status) {
        if (g_xtal == DEFAULT_TXID_XTAL) {
            g_xtal = manual_cal_load_xtal_tag_from_flash();
        }
        if (!manual_cal_save_chipinfo_tab_to_flash())
        {
            MCAL_FATAL("No TLV header found in flash, init %s\r\n", "failed");
            return 0;
        }
        else
        {
            MCAL_FATAL("No TLV header found in flash, init %s\r\n", "success");
        }
    }
    addr_start = manual_cal_search_txpwr_tab(TXID, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR);
    if(!addr_start) {
        // not txid, but has any other id, so attch txid after the table
        MCAL_FATAL("No %s header found in flash\r\n", "txid");
        return 0;
    }

    addr = manual_cal_search_txpwr_tab(TXID_MAC, addr_start); 
    if(addr) {
        ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
        addr += sizeof(TXPWR_ELEM_ST);
        addr -= pt->partition_start_addr;//TXPWR_TAB_FLASH_ADDR;
        manual_cal_update_flash_area(addr, (char *)mac_ptr, 6); //0: sucess, 1 failed
    }else {
        MCAL_FATAL("No %s found in txid header\r\n", "TXID_MAC");
        return 0;
    }
    
    return 1;
    #else
    return 0;
    #endif
}

UINT8 manual_cal_wirte_otp_flash(UINT32 addr, UINT32 len, UINT8 *buf)
{
    UINT8 ret = 0; 
	bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);
    //MCAL_PRT("wirte_otp_flash:addr:%08x, len:%d, buf:%p\r\n", addr, len, buf);
    addr -= pt->partition_start_addr;//TXPWR_TAB_FLASH_ADDR; 
    ret = manual_cal_update_flash_area(addr, (char *)buf, len); //0: sucess, 1 failed
    return ret;
}

#if CFG_ENABLE_ATE_FEATURE
UINT8 manual_cal_read_otp_flash(UINT32 addr, UINT32 len, UINT8 *buf)
{
    UINT8 ret = 0; 
    //MCAL_PRT("read_otp_flash:addr:%08x, len:%d, buf:%p\r\n",addr, len, buf);
    ret = manual_cal_read_flash(addr, (char *)buf, len);  //0:failed, others: len
    return ret;
}

void manual_cal_get_current_temperature(void)
{   
    UINT32 temp_value;
    
    if(!temp_single_get_current_temperature(&temp_value))
        g_cur_temp = temp_value;

    MCAL_FATAL("system temperature:%0d\r\n", g_cur_temp);
}

void manual_cal_show_otp_flash(void)
{   
    UINT32 status, flash_len, addr_start;
    DD_HANDLE flash_handle;
    bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);
	
    flash_len = 0;
    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
    status = manual_cal_search_opt_tab(&flash_len);

    if(!status) {
        status = 1;
        flash_len = 1024;
    }
        
    if(status) 
    {
        UINT8 *buf = (UINT8*)os_malloc(flash_len); 
        if(!buf) 
        {
            MCAL_FATAL("no memory for %s to flash\r\n", "show_otp");
            ddev_close(flash_handle);
            return;
        }

        os_memset(buf, 0, sizeof(flash_len));
        addr_start = pt->partition_start_addr;
        // copy flash
        ddev_read(flash_handle, (char *)buf, flash_len, addr_start);//TXPWR_TAB_FLASH_ADDR);
        for(int i=0; i<flash_len; i++) 
        {
            MCAL_PRT("%02x,", buf[i]);
            if((i+1)%16 == 0)
                MCAL_PRT("\r\n");
        }
        MCAL_PRT("\r\n");  

        os_free(buf);
    }
    else
    {
        MCAL_FATAL("No %s header found in flash\r\n", "TLV");
    }

    ddev_close(flash_handle);
}

void manual_cal_clear_otp_flash(void)
{   
    UINT32 flash_len = 1024;
    UINT8 *buf = (UINT8*)os_malloc(flash_len); 

    os_memset(buf, 0xff, sizeof(flash_len));
    manual_cal_update_flash_area(0, (char *)buf, flash_len);
    os_free(buf);
}
#endif

UINT32 manual_cal_g_rfcali_status(void)
{
    UINT32 ret, flash_status;

    if(bk7011_is_rfcali_mode_auto())
    {
   #if 0
        #if (TPYE_OF_BIN == APP_NORMAL_BIN)
        // in 600k or app,  always return ok
        g_cali_status = CALI_STA_OK;
        #else
        // only in ate bin, set it to nofound
        // onece updata app, when first powup, app bin change it in flash, and alway return ok
        g_cali_status = CALI_STA_NOFOUND;
        #endif
   #endif
		g_cali_status = CALI_STA_OK;
        return g_cali_status;

    }

    ret = manual_cal_get_rfcali_status_inflash(&flash_status);
    if(ret == 0)
    {
        // not found in flash
        g_cali_status = CALI_STA_NOFOUND;
    }
    else
    {
        if(manual_cal_is_in_rfcali_mode() == 1)
        {
            // only clear it while in rfcali mode 
            g_cali_status = CALI_STA_NOFOUND;
        }
        else
            g_cali_status = flash_status;
    }
    //os_printf("%d, %d\r\n", g_cali_status, g_rfcali_mode);
    
    return g_cali_status;
}

int manual_cal_updata_rfcali_status(void)
{
    #if (TPYE_OF_BIN == APP_NORMAL_BIN)
    // ret == 0, not found in flash
    // flash_status == CALI_STA_NOFOUND
    // onece updata app, when first powup, app bin change it in flash, and alway return ok
     
    UINT32 ret, flash_status;
    ret = manual_cal_get_rfcali_status_inflash(&flash_status);
    if((ret == 0) || (flash_status == CALI_STA_NOFOUND))
    {
        UINT32 flash_len = 0, rf_status;
        UINT32 status, addr, addr_start;
        DD_HANDLE flash_handle;
        TXPWR_ELEM_ST head;
    	bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);
        
        flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
        status = manual_cal_search_opt_tab(&flash_len);
        // Has TLV Header?
        if(status) {
            addr_start = manual_cal_search_txpwr_tab(TXPWR_TAB_TAB, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR); 
            if(!addr_start) {
                // not txid, but has any other id, so attch txid after the table
                MCAL_FATAL("No %s header found in flash\r\n", "txpwr");
                return 0;
            }      
        } 
        else {
            MCAL_FATAL("No %s header found in flash\r\n", "TLV");
            return 0;
        }

        rf_status = CALI_STA_OK;
        addr = manual_cal_search_txpwr_tab(TXPWR_TAB_CALI_STATUTS, addr_start); 
        if(addr) {
            ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
            addr += sizeof(TXPWR_ELEM_ST);
            addr -= pt->partition_start_addr;//TXPWR_TAB_FLASH_ADDR;
            manual_cal_update_flash_area(addr, (char *)&rf_status, sizeof(UINT32)); //0: sucess, 1 failed
            return 1;
        }else {
            MCAL_FATAL("No %s found in txid header\r\n", "RFCALI STATUS");
            return 0;
        }
    }
    return 0;
    #endif
}

int manual_cal_rfcali_status(void)
{
    UINT32 status = manual_cal_g_rfcali_status();

    if(status != CALI_STA_OK)
        return CALI_STATUS_FAIL;
    else
        return CALI_STATUS_PASS;
}

int manual_cal_get_rfcali_status_inflash(UINT32 *rf_status)
{
    UINT32 flash_len = 0;
    UINT32 status, addr, addr_start, status_bak;
    DD_HANDLE flash_handle;
    TXPWR_ELEM_ST head;
	bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);
    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
    status = manual_cal_search_opt_tab(&flash_len);
    // Has TLV Header?
    if(status) {
        addr_start = manual_cal_search_txpwr_tab(TXPWR_TAB_TAB, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR); 
        if(!addr_start) {
            // not txid, but has any other id, so attch txid after the table
            MCAL_FATAL("No %s header found in flash\r\n", "txpwr");
            return 0;
        }      
    } 
    else {
        MCAL_FATAL("No %s header found in flash\r\n", "TLV");
        return 0;
    }

    addr = manual_cal_search_txpwr_tab(TXPWR_TAB_CALI_STATUTS, addr_start); 
    if(addr) {
        ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
        ddev_read(flash_handle, (char *)&status_bak, head.len, addr + sizeof(TXPWR_ELEM_ST));
    }else {
        MCAL_FATAL("No %s found in txid header\r\n", "RFCALI STATUS");
        return 0;
    }

    if(rf_status)
        *rf_status = status_bak;
    
    return 1;
}

#if CFG_ENABLE_ATE_FEATURE
int manual_cal_set_rfcali_status_inflash(UINT32 rf_status)
{
    if(manual_cal_is_in_rfcali_mode() == 0)
    {
        MCAL_FATAL("not in rfcali mode\r\n");
        return 0;
    }

    UINT32 flash_len = 0;
    UINT32 status, addr, addr_start;
    DD_HANDLE flash_handle;
    TXPWR_ELEM_ST head;
    bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);
    
    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
    status = manual_cal_search_opt_tab(&flash_len);
    // Has TLV Header?
    if(status) {
        addr_start = manual_cal_search_txpwr_tab(TXPWR_TAB_TAB, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR); 
        if(!addr_start) {
            // not txid, but has any other id, so attch txid after the table
            MCAL_FATAL("No %s header found in flash\r\n", "txpwr");
            return 0;
        }      
    } 
    else {
        MCAL_FATAL("No %s header found in flash\r\n", "TLV");
        return 0;
    }
    
    addr = manual_cal_search_txpwr_tab(TXPWR_TAB_CALI_STATUTS, addr_start); 
    if(addr) {
        ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
        addr += sizeof(TXPWR_ELEM_ST);
        addr -= pt->partition_start_addr;//TXPWR_TAB_FLASH_ADDR;
        manual_cal_update_flash_area(addr, (char *)&rf_status, sizeof(UINT32)); //0: sucess, 1 failed
    }else {
        MCAL_FATAL("No %s found in txid header\r\n", "RFCALI STATUS");
        return 0;
    }

    addr = manual_cal_search_txpwr_tab(TXPWR_ENABLE_ID, addr_start); 
    if(addr) {
        UINT32 is_ready;      
        ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
        addr += sizeof(TXPWR_ELEM_ST);
        addr -= pt->partition_start_addr;//TXPWR_TAB_FLASH_ADDR;
        if(rf_status == 0)
            is_ready = TXPWR_NONE_RD;
        else
            is_ready = manual_cal_txpwr_tab_is_fitted();
        manual_cal_update_flash_area(addr, (char *)&is_ready, sizeof(UINT32)); //0: sucess, 1 failed
    }else {
        MCAL_FATAL("No %s found in txid header\r\n", "TXPWR_ENABLE_ID");
        return 0;
    }
    
    return 1;
}
#endif

void manual_cal_set_xtal(UINT32 xtal)
{   
    UINT32 param = xtal;
    if(xtal > PARAM_XTALH_CTUNE_MASK)
        param = PARAM_XTALH_CTUNE_MASK;

    MCAL_PRT("xtal_cali:%d\r\n", xtal);
    sddev_control(SCTRL_DEV_NAME, CMD_SCTRL_SET_XTALH_CTUNE, &param);
    g_xtal = param;
}

UINT32 manual_cal_get_xtal(void)
{   
   return g_xcali.last_xtal;
}

void manual_cal_set_lpf_iq(UINT32 lpf_i, UINT32 lpf_q)
{   
    if(lpf_q > 0x7f)
        lpf_q = 0x7f;
    if(lpf_i > 0x7f)
        lpf_i = 0x7f;

    g_lpf_cal_i = lpf_i;
    g_lpf_cal_q = lpf_q;
    rwnx_cal_set_lpfcap_iq(lpf_i, lpf_q);
}

void manual_cal_load_lpf_iq_tag_flash(void)
{
    UINT32 status, addr, addr_start;
    DD_HANDLE flash_handle;
	bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);
    TAG_LPF_IQ_ST lpf;

    bk7011_get_tx_filter_corner((INT32 *)&lpf.lpf_i, (INT32 *)&lpf.lpf_q);

    addr_start = manual_cal_search_txpwr_tab(TXID, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR); 
    if(!addr_start) {
        MCAL_FATAL("NO %s found in flash, use def %s:%d, %d\r\n",
            "TXID", "lpf", lpf.lpf_i, lpf.lpf_q); 
        goto init_lpf;
    }
    
    addr = manual_cal_search_txpwr_tab(TXID_LPFCAP, addr_start);  
    if(!addr)
    {
        MCAL_FATAL("NO %s found in flash, use def %s:%d, %d\r\n", 
            "TXID_LPFCAP", "lpf", lpf.lpf_i, lpf.lpf_q); 
        goto init_lpf;
    }

    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
    ddev_read(flash_handle, (char *)&lpf, sizeof(TXPWR_ELEM_ST), addr);
    ddev_read(flash_handle, (char *)&lpf.lpf_i, lpf.head.len, addr + sizeof(TXPWR_ELEM_ST));
    MCAL_FATAL("lpf_i & q in flash is:%d, %d\r\n", lpf.lpf_i, lpf.lpf_q);

init_lpf:

    g_lpf_cal_i = lpf.lpf_i;
    g_lpf_cal_q = lpf.lpf_q;
    
    rwnx_cal_set_lpfcap_iq(g_lpf_cal_i, g_lpf_cal_q);
}

#if CFG_ENABLE_ATE_FEATURE
void manual_cal_load_differ_tag_from_flash(void)
{
    UINT32 status, addr, addr_start;
    DD_HANDLE flash_handle;
    TXPWR_ELEM_ST head;
	bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);
    UINT32 dif_n20 = MOD_DIST_G_BW_N20;
    UINT32 dif_n40 = MOD_DIST_G_BW_N40;

    addr_start = manual_cal_search_txpwr_tab(TXPWR_TAB_TAB, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR); 
    if(!addr_start) {
        MCAL_FATAL("NO %s found in flash, use def %s:%d, %d\r\n", 
            "TXPWR_TAB_TAB", "differ", MOD_DIST_G_BW_N20, MOD_DIST_G_BW_N40); 
        goto load_diff;
    }
    
    addr = manual_cal_search_txpwr_tab(TXPWR_TAB_DIF_GN20_ID, addr_start);  
    if(!addr) {
        MCAL_FATAL("NO %s found in flash, use def %s:%d\r\n", "TXPWR_TAB_DIF_GN20_ID", "differ", MOD_DIST_G_BW_N20);
    } else {
        flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
        ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
        ddev_read(flash_handle, (char *)&status, head.len, addr + sizeof(TXPWR_ELEM_ST));
        dif_n20 = status;
    }

    addr = manual_cal_search_txpwr_tab(TXPWR_TAB_DIF_GN40_ID, addr_start);  
    if(!addr) {
        MCAL_FATAL("NO %s found in flash, use def %s:%d\r\n", "TXPWR_TAB_DIF_GN40_ID", "differ", TXPWR_TAB_DIF_GN40_ID);
    } else {
        flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
        ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
        ddev_read(flash_handle, (char *)&status, head.len, addr + sizeof(TXPWR_ELEM_ST));
        dif_n40 = status;
    }

load_diff:
    MCAL_FATAL("diff in flash:n20-%d, n40-%d\r\n", dif_n20, dif_n40);
    return;
}
#endif

int manual_cal_load_xtal_tag_from_flash(void)
{
    UINT32 status, addr, addr_start;
    DD_HANDLE flash_handle;
    TXPWR_ELEM_ST head;
	bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);
    UINT32 xtal = DEFAULT_TXID_XTAL;

    if(rwnx_cal_load_user_xtal)
    {
        UINT32 xtal_bak =0;
        UINT32 is_used = rwnx_cal_load_user_xtal(&xtal_bak);
        if(is_used)
        {
            xtal = xtal_bak;
            MCAL_FATAL("found user config XTAL:%d\r\n", xtal);
        }
    }

    addr_start = manual_cal_search_txpwr_tab(TXID, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR);
    if(!addr_start) {
        MCAL_FATAL("NO %s found in flash, use def %s:%d\r\n", "TXID", "xtal", DEFAULT_TXID_XTAL); 
        goto init_xtal;
    }

    addr = manual_cal_search_txpwr_tab(TXID_XTAL, addr_start);
    if(!addr)
    {
        MCAL_FATAL("NO %s found in flash, use def %s:%d\r\n", "TXID_THERMAL", "xtal", DEFAULT_TXID_XTAL);
        goto init_xtal;
    }

    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
    ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
    ddev_read(flash_handle, (char *)&status, head.len, addr + sizeof(TXPWR_ELEM_ST));
    xtal = status;
    MCAL_FATAL("found flash XTAL:%d\r\n", xtal);
  
init_xtal:
    MCAL_FATAL("use xtal:%d\r\n", xtal);
    return xtal;
}

void manual_cal_load_xtal_tag_flash(void)
{
    g_xtal = manual_cal_load_xtal_tag_from_flash();
    manual_cal_set_xtal(g_xtal);
#if CFG_USE_TEMPERATURE_DETECT
	manual_cal_init_xtal_cali(g_cur_temp, g_xtal);
#endif
}

void manual_cal_do_xtal_temp_delta_set(INT16 shift)
{
	 g_xcali.xtal_c_delta = shift;
}

int manual_cal_load_temp_tag_from_flash(void)
{
    UINT32 status, addr, addr_start;
    DD_HANDLE flash_handle;
    TXPWR_ELEM_ST head;
	bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);
    UINT32 tem_in_flash = DEFAULT_TXID_THERMAL;

    addr_start = manual_cal_search_txpwr_tab(TXID, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR); 
    if(!addr_start) {
        MCAL_FATAL("NO %s found in flash, use def %s:%d\r\n", "TXID", "temp", DEFAULT_TXID_THERMAL); 
        goto init_temp;
    }
    
    addr = manual_cal_search_txpwr_tab(TXID_THERMAL, addr_start);  
    if(!addr)
    {
        MCAL_FATAL("NO %s found in flash, use def %s:%d\r\n", "TXID_THERMAL", "temp", DEFAULT_TXID_THERMAL);
        goto init_temp;
    }

    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
    ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
    ddev_read(flash_handle, (char *)&status, head.len, addr + sizeof(TXPWR_ELEM_ST));
    tem_in_flash = status;
    
init_temp:
    MCAL_FATAL("temp in flash is:%d\r\n", tem_in_flash);
    return tem_in_flash;
}

#if CFG_ENABLE_ATE_FEATURE
int manual_cal_save_cailmain_tx_tab_to_flash(void)
{
    INT32 gtx_i_dc_comp = 0;
    INT32 gtx_q_dc_comp = 0;
    INT32 gtx_i_gain_comp = 0;
    INT32 gtx_q_gain_comp = 0;
    INT32 gtx_ifilter_corner = 0;
    INT32 gtx_qfilter_corner = 0;
    INT32 gtx_phase_comp = 0;
    INT32 gtx_phase_ty2 = 0;

    UINT32 len = 0, txpwr_len = 0, flash_len = 0;
    UINT8 *buf = NULL, *txpwr_buf = NULL;;
    TAG_TXPWR_ST tag_txpwr;
    TAG_TXPWR_PTR tag_txpwr_ptr = NULL;
    TAG_COMM_ST tag_comm;
    TAG_COMM_PTR tag_comm_ptr = NULL;

    UINT32 status, addr_start;
    DD_HANDLE flash_handle;
	bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);

    // alloc all memery at onece, so we no need to change the size of buf in combin function
    txpwr_len = sizeof(TAG_TXPWR_ST)    // head
            + sizeof(TAG_COMM_ST)       // gtx_dcorMod
            + sizeof(TAG_COMM_ST)       // gtx_dcorPA
            + sizeof(TAG_COMM_ST)       // gtx_pre_gain
            + sizeof(TAG_COMM_ST)       // gtx_i_dc_comp
            + sizeof(TAG_COMM_ST)       // gtx_q_dc_comp
            + sizeof(TAG_COMM_ST)       // gtx_i_gain_comp
            + sizeof(TAG_COMM_ST)       // gtx_q_gain_comp
            + sizeof(TAG_COMM_ST)       // gtx_ifilter_corner
            + sizeof(TAG_COMM_ST)       // gtx_qfilter_corner
            + sizeof(TAG_COMM_ST)       // gtx_phase_comp
            + sizeof(TAG_COMM_ST);      // gtx_phase_ty2
    
    // read flash, then combin the table in flash
    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
    status = manual_cal_search_opt_tab(&flash_len);
    // Has TLV Header?
    if(status) {
        addr_start = manual_cal_search_txpwr_tab(CALI_MAIN_TX, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR); 
        if(!addr_start) {
            // no CALI_MAIN_TX, but has any other id, so attch CALI_MAIN_TX after the table
            len = flash_len + txpwr_len;
            buf = (UINT8*)os_malloc(len); 
            if(!buf) {
                MCAL_FATAL("no memory for %s to flash\r\n", "tx_tab");
                ddev_close(flash_handle);
                return 0;
            }
            // copy flash
            ddev_read(flash_handle, (char *)buf, flash_len, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR);
            ddev_close(flash_handle);

            // updata new TLV header
            tag_txpwr_ptr = (TAG_TXPWR_PTR)buf;
            tag_txpwr.head.type= BK_FLASH_OPT_TLV_HEADER;
            tag_txpwr.head.len = len - sizeof(TAG_TXPWR_ST);;
            os_memcpy(tag_txpwr_ptr, &tag_txpwr, sizeof(TAG_TXPWR_ST));

            txpwr_buf = (UINT8 *)(buf + flash_len);
            addr_start = pt->partition_start_addr;//TXPWR_TAB_FLASH_ADDR;
        }else {
            // CALI_MAIN_TX is exist, and found start addr.
            len = txpwr_len;
            txpwr_buf = buf = (UINT8*)os_malloc(txpwr_len);
            if(!buf) {
                MCAL_FATAL("no memory for %s to flash\r\n", "txpwr");
                ddev_close(flash_handle);
                return 0;
            }
        }        
    } else {
        // nothing in flash, write TLV with chipid
        MCAL_WARN("NO BK_FLASH_OPT_TLV_HEADER found, save_cailmain_tx_tab failed\r\n");
        ddev_close(flash_handle);
        return 0;
    }
    
    ddev_close(flash_handle);

    bk7011_get_tx_filter_corner(&gtx_ifilter_corner, &gtx_qfilter_corner);
    bk7011_get_tx_dc_comp(&gtx_i_dc_comp, &gtx_q_dc_comp);
    bk7011_get_tx_gain_comp(&gtx_i_gain_comp, &gtx_q_gain_comp);
    bk7011_get_tx_phase(&gtx_phase_comp, &gtx_phase_ty2);
    //bk7011_get_tx_tssi_thred(&gtx_tssi_thred_b, &gtx_tssi_thred_g);
    
    // for tag CALI_MAIN_TX
    tag_txpwr_ptr = (TAG_TXPWR_PTR)txpwr_buf;
    tag_txpwr.head.type = CALI_MAIN_TX;
    tag_txpwr.head.len = txpwr_len - sizeof(TAG_TXPWR_ST);
    os_memcpy(tag_txpwr_ptr, &tag_txpwr, sizeof(TAG_TXPWR_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_TXPWR_ST));
    
    // for tag gtx_dcorMod
    tag_comm_ptr = (TAG_COMM_PTR)(txpwr_buf);
    tag_comm.head.type = CM_TX_DCOR_MOD;
    tag_comm.head.len = sizeof(tag_comm.value);
    tag_comm.value = (UINT32)0; //NOT_USED
    os_memcpy(tag_comm_ptr, &tag_comm, sizeof(TAG_COMM_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_COMM_ST));

    // for tag gtx_dcorPA
    tag_comm_ptr = (TAG_COMM_PTR)(txpwr_buf);
    tag_comm.head.type = CM_TX_DCOR_PA;
    tag_comm.head.len = sizeof(tag_comm.value);
    tag_comm.value = (UINT32)0; //NOT_USED
    os_memcpy(tag_comm_ptr, &tag_comm, sizeof(TAG_COMM_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_COMM_ST));

    // for tag gtx_pre_gain
    tag_comm_ptr = (TAG_COMM_PTR)(txpwr_buf);
    tag_comm.head.type = CM_TX_PREGAIN;
    tag_comm.head.len = sizeof(tag_comm.value);
    tag_comm.value = (UINT32)0; //NOT_USED
    os_memcpy(tag_comm_ptr, &tag_comm, sizeof(TAG_COMM_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_COMM_ST)); 

    // for tag gtx_i_dc_comp
    tag_comm_ptr = (TAG_COMM_PTR)(txpwr_buf);
    tag_comm.head.type = CM_TX_I_DC_COMP;
    tag_comm.head.len = sizeof(tag_comm.value);
    tag_comm.value = (UINT32)gtx_i_dc_comp;
    os_memcpy(tag_comm_ptr, &tag_comm, sizeof(TAG_COMM_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_COMM_ST));

    // for tag gtx_q_dc_comp
    tag_comm_ptr = (TAG_COMM_PTR)(txpwr_buf);
    tag_comm.head.type = CM_TX_Q_DC_COMP;
    tag_comm.head.len = sizeof(tag_comm.value);
    tag_comm.value = (UINT32)gtx_q_dc_comp;
    os_memcpy(tag_comm_ptr, &tag_comm, sizeof(TAG_COMM_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_COMM_ST));

    // for tag gtx_i_gain_comp
    tag_comm_ptr = (TAG_COMM_PTR)(txpwr_buf);
    tag_comm.head.type = CM_TX_I_GAIN_COMP;
    tag_comm.head.len = sizeof(tag_comm.value);
    tag_comm.value = (UINT32)gtx_i_gain_comp;
    os_memcpy(tag_comm_ptr, &tag_comm, sizeof(TAG_COMM_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_COMM_ST));

    // for tag gtx_q_gain_comp
    tag_comm_ptr = (TAG_COMM_PTR)(txpwr_buf);
    tag_comm.head.type = CM_TX_Q_GAIN_COMP;
    tag_comm.head.len = sizeof(tag_comm.value);
    tag_comm.value = (UINT32)gtx_q_gain_comp;
    os_memcpy(tag_comm_ptr, &tag_comm, sizeof(TAG_COMM_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_COMM_ST));

    // for tag gtx_ifilter_corner
    tag_comm_ptr = (TAG_COMM_PTR)(txpwr_buf);
    tag_comm.head.type = CM_TX_I_FILTER_CORNER;
    tag_comm.head.len = sizeof(tag_comm.value);
    tag_comm.value = (UINT32)gtx_ifilter_corner;
    os_memcpy(tag_comm_ptr, &tag_comm, sizeof(TAG_COMM_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_COMM_ST));

    // for tag gtx_qfilter_corner
    tag_comm_ptr = (TAG_COMM_PTR)(txpwr_buf);
    tag_comm.head.type = CM_TX_Q_FILTER_CORNER;
    tag_comm.head.len = sizeof(tag_comm.value);
    tag_comm.value = (UINT32)gtx_qfilter_corner;
    os_memcpy(tag_comm_ptr, &tag_comm, sizeof(TAG_COMM_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_COMM_ST));

    // for tag gtx_phase_comp
    tag_comm_ptr = (TAG_COMM_PTR)(txpwr_buf);
    tag_comm.head.type = CM_TX_PHASE_COMP;
    tag_comm.head.len = sizeof(tag_comm.value);
    tag_comm.value = (UINT32)gtx_phase_comp;
    os_memcpy(tag_comm_ptr, &tag_comm, sizeof(TAG_COMM_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_COMM_ST));

    // for tag gtx_phase_ty2
    tag_comm_ptr = (TAG_COMM_PTR)(txpwr_buf);
    tag_comm.head.type = CM_TX_PHASE_TY2;
    tag_comm.head.len = sizeof(tag_comm.value);
    tag_comm.value = (UINT32)gtx_phase_ty2;
    os_memcpy(tag_comm_ptr, &tag_comm, sizeof(TAG_COMM_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_COMM_ST));
    
    addr_start -= pt->partition_start_addr;//TXPWR_TAB_FLASH_ADDR;
    manual_cal_update_flash_area(addr_start, (char *)buf, len);
    os_free(buf);
    
    return 1;
}

int manual_cal_save_cailmain_rx_tab_to_flash(void)
{
    INT32 rx_dc_gain_tab[8];
    INT32 rx_amp_err_wr = 0;
    INT32 rx_phase_err_wr = 0;

    UINT32 len = 0, txpwr_len = 0, flash_len = 0;
    UINT8 *buf = NULL, *txpwr_buf = NULL;;
    TAG_TXPWR_ST tag_txpwr;
    TAG_TXPWR_PTR tag_txpwr_ptr = NULL;
    TAG_COMM_ST tag_comm;
    TAG_COMM_PTR tag_comm_ptr = NULL;
    TAG_RX_DC_ST tag_rx_dc;
    TAG_RX_DC_PTR tag_rx_dc_ptr = NULL;

    UINT32 status, addr_start;
    DD_HANDLE flash_handle;
	bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);

    // alloc all memery at onece, so we no need to change the size of buf in combin function
    txpwr_len = sizeof(TAG_TXPWR_ST)    // head
            + sizeof(TAG_RX_DC_ST)      // g_rx_dc_gain_tab 0 -7
            + sizeof(TAG_COMM_ST)       // grx_amp_err_wr
            + sizeof(TAG_COMM_ST);      // grx_phase_err_wr
    
    // read flash, then combin the table in flash
    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
    status = manual_cal_search_opt_tab(&flash_len);
    // Has TLV Header?
    if(status) {
        addr_start = manual_cal_search_txpwr_tab(CALI_MAIN_RX, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR); 
        if(!addr_start) {
            // no CALI_MAIN_RX, but has any other id, so attch CALI_MAIN_TX after the table
            len = flash_len + txpwr_len;
            buf = (UINT8*)os_malloc(len); 
            if(!buf) {
                MCAL_FATAL("no memory for %s to flash\r\n", "rx_tab");
                ddev_close(flash_handle);
                return 0;
            }
            // copy flash
            ddev_read(flash_handle, (char *)buf, flash_len, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR);
            ddev_close(flash_handle);

            // updata new TLV header
            tag_txpwr_ptr = (TAG_TXPWR_PTR)buf;
            tag_txpwr.head.type= BK_FLASH_OPT_TLV_HEADER;
            tag_txpwr.head.len = len - sizeof(TAG_TXPWR_ST);;
            os_memcpy(tag_txpwr_ptr, &tag_txpwr, sizeof(TAG_TXPWR_ST));

            txpwr_buf = (UINT8 *)(buf + flash_len);
            addr_start = pt->partition_start_addr;//TXPWR_TAB_FLASH_ADDR;
        }else {
            // CALI_MAIN_RX is exist, and found start addr.
            len = txpwr_len;
            txpwr_buf = buf = (UINT8*)os_malloc(txpwr_len);
            if(!buf) {
                MCAL_FATAL("no memory for %s to flash\r\n", "txpwr");
                ddev_close(flash_handle);
                return 0;
            }
        }        
    } else {
        // nothing in flash, write TLV with chipid
        MCAL_WARN("NO BK_FLASH_OPT_TLV_HEADER found, save_cailmain_rx_tab failed\r\n");
        ddev_close(flash_handle);
        return 0;
    }
    
    ddev_close(flash_handle);
    
    // for tag CALI_MAIN_TX
    tag_txpwr_ptr = (TAG_TXPWR_PTR)txpwr_buf;
    tag_txpwr.head.type = CALI_MAIN_RX;
    tag_txpwr.head.len = txpwr_len - sizeof(TAG_TXPWR_ST);
    os_memcpy(tag_txpwr_ptr, &tag_txpwr, sizeof(TAG_TXPWR_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_TXPWR_ST));
    
    bk7011_get_rx_err_wr(&rx_amp_err_wr, &rx_phase_err_wr, rx_dc_gain_tab);
    // for tag rx_dc_gain_tab
    tag_rx_dc_ptr = (TAG_RX_DC_PTR)(txpwr_buf);
    tag_rx_dc.head.type = CM_RX_DC_GAIN_TAB;
    tag_rx_dc.head.len = sizeof(tag_rx_dc.value);
    tag_rx_dc.value[0] = rx_dc_gain_tab[0];
    tag_rx_dc.value[1] = rx_dc_gain_tab[1];
    tag_rx_dc.value[2] = rx_dc_gain_tab[2];
    tag_rx_dc.value[3] = rx_dc_gain_tab[3];
    tag_rx_dc.value[4] = rx_dc_gain_tab[4];
    tag_rx_dc.value[5] = rx_dc_gain_tab[5];
    tag_rx_dc.value[6] = rx_dc_gain_tab[6];
    tag_rx_dc.value[7] = rx_dc_gain_tab[7];
    os_memcpy(tag_rx_dc_ptr, &tag_rx_dc, sizeof(TAG_RX_DC_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_RX_DC_ST));

    // for tag rx_amp_err_wr
    tag_comm_ptr = (TAG_COMM_PTR)(txpwr_buf);
    tag_comm.head.type = CM_RX_AMP_ERR_WR;
    tag_comm.head.len = sizeof(tag_comm.value);
    tag_comm.value = (UINT32)rx_amp_err_wr;
    os_memcpy(tag_comm_ptr, &tag_comm, sizeof(TAG_COMM_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_COMM_ST));

    // for tag rx_phase_err_wr
    tag_comm_ptr = (TAG_COMM_PTR)(txpwr_buf);
    tag_comm.head.type = CM_RX_PHASE_ERR_WR;
    tag_comm.head.len = sizeof(tag_comm.value);
    tag_comm.value = (UINT32)rx_phase_err_wr;
    os_memcpy(tag_comm_ptr, &tag_comm, sizeof(TAG_COMM_ST));
    txpwr_buf = (UINT8*)(txpwr_buf + sizeof(TAG_COMM_ST)); 
    
    addr_start -= pt->partition_start_addr;//TXPWR_TAB_FLASH_ADDR;
    manual_cal_update_flash_area(addr_start, (char *)buf, len);
    os_free(buf);

    return 1;
}
#endif

int manual_cal_load_calimain_tag_from_flash(UINT32 tag, int *tag_addr, int tag_size)
{
    UINT32 status, addr, addr_start;
    DD_HANDLE flash_handle;
    TXPWR_ELEM_ST head;
	bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);

    status = manual_cal_search_opt_tab(&addr);
    if(!status) {
        // no tlv in flash
        MCAL_PRT("NO TLV tag in flash \r\n");
        return -1;
    }
    
    if((tag >= CM_TX_DCOR_MOD) && (tag < CM_TX_END))
    {
        addr_start = manual_cal_search_txpwr_tab(CALI_MAIN_TX, pt->partition_start_addr);
    } 
    else if((tag >= CM_RX_DC_GAIN_TAB) && (tag < CM_RX_END))
    {
        addr_start = manual_cal_search_txpwr_tab(CALI_MAIN_RX, pt->partition_start_addr);
    }
    else
    {
        MCAL_PRT("not a CALI_MAIN_tag \r\n");
        return 0;
    }
    
    if(!addr_start) {
        MCAL_PRT("NO CALI_MAIN_tag in flash \r\n");
        return -2;
    }
    
    addr = manual_cal_search_txpwr_tab(tag, addr_start);  
    if(!addr) {
        MCAL_PRT("NO %x tag in flash\r\n", tag);
        return -3; 
    } else {
        flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
        ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
        if((tag_addr) && (tag_size >= head.len))
        {
            ddev_read(flash_handle, (char *)tag_addr, head.len, addr + sizeof(TXPWR_ELEM_ST));
        }
        return 1; 
    }
}

int manual_cal_load_cali_result(BK7011_CALI_RESULT *cali_result)
{
	int result;

	os_memset(cali_result, 0, sizeof(*cali_result));

	result = manual_cal_load_calimain_tag_from_flash(CM_TX_I_DC_COMP, &cali_result->gtx_i_dc_comp, sizeof(int));
	if (result != 1)
	{
		return -CM_TX_I_DC_COMP;
	}
	result = manual_cal_load_calimain_tag_from_flash(CM_TX_Q_DC_COMP, &cali_result->gtx_q_dc_comp, sizeof(int));
	if (result != 1)
	{
		return -CM_TX_Q_DC_COMP;
	}
	result = manual_cal_load_calimain_tag_from_flash(CM_TX_I_GAIN_COMP, &cali_result->gtx_i_gain_comp, sizeof(int));
	if (result != 1)
	{
		return -CM_TX_I_GAIN_COMP;
	}
	result = manual_cal_load_calimain_tag_from_flash(CM_TX_Q_GAIN_COMP, &cali_result->gtx_q_gain_comp, sizeof(int));
	if (result != 1)
	{
		return -CM_TX_Q_GAIN_COMP;
	}

	result = manual_cal_load_calimain_tag_from_flash(CM_TX_I_FILTER_CORNER, &cali_result->gtx_ifilter_corner, sizeof(int));
	if (result != 1)
	{
		return -CM_TX_I_FILTER_CORNER;
	}
	manual_cal_load_calimain_tag_from_flash(CM_TX_Q_FILTER_CORNER, &cali_result->gtx_qfilter_corner, sizeof(int));
	if (result != 1)
	{
		return -CM_TX_Q_FILTER_CORNER;
	}
	result = manual_cal_load_calimain_tag_from_flash(CM_TX_PHASE_COMP, &cali_result->gtx_phase_comp, sizeof(int));
	if (result != 1)
	{
		return -CM_TX_PHASE_COMP;
	}
	manual_cal_load_calimain_tag_from_flash(CM_TX_PHASE_TY2, &cali_result->gtx_phase_ty2, sizeof(int));
	if (result != 1)
	{
		return -CM_TX_PHASE_TY2;
	}

	result = manual_cal_load_calimain_tag_from_flash(CM_RX_DC_GAIN_TAB, &cali_result->g_rx_dc_gain_tab[0], sizeof(int)*8);
	if (result != 1)
	{
		return -CM_RX_DC_GAIN_TAB;
	}
	result = manual_cal_load_calimain_tag_from_flash(CM_RX_AMP_ERR_WR, &cali_result->grx_amp_err_wr, sizeof(int));
	if (result != 1)
	{
		return -CM_RX_AMP_ERR_WR;
	}
	result = manual_cal_load_calimain_tag_from_flash(CM_RX_PHASE_ERR_WR, &cali_result->grx_phase_err_wr, sizeof(int));
	if (result != 1)
	{
		return -CM_RX_PHASE_ERR_WR;
	}

	return 1;
}

UINT32 manual_cal_is_tlv_tag_in_flash(void)
{
    UINT32 status, addr;

    status = manual_cal_search_opt_tab(&addr);
    if(!status) {
        // no tlv in flash
        return 0;
    }
    else
    {
        return 1;
    }
}

UINT32 manual_cal_txpwr_tab_ready_in_flash(void)
{
    UINT32 status, addr, addr_start;
    DD_HANDLE flash_handle;
    TXPWR_ELEM_ST head;
    TXPWR_IS_RD is_ready_flash = 0;
    
	bk_logic_partition_t *pt = bk_flash_get_info(BK_PARTITION_RF_FIRMWARE);

    addr_start = manual_cal_search_txpwr_tab(TXPWR_TAB_TAB, pt->partition_start_addr);//TXPWR_TAB_FLASH_ADDR); 
    if(!addr_start) {
        //MCAL_WARN("NO TXPWR_TAB_TAB_V2 found in flash\r\n");
        return TXPWR_NONE_RD;
    }
    
    addr = manual_cal_search_txpwr_tab(TXPWR_ENABLE_ID, addr_start);  
    if(!addr)
    {
        //MCAL_WARN("NO TXPWR_ENABLE_ID found in flash\r\n");
        return TXPWR_NONE_RD;
    }

    flash_handle = ddev_open(FLASH_DEV_NAME, &status, 0);
    ddev_read(flash_handle, (char *)&head, sizeof(TXPWR_ELEM_ST), addr);
    ddev_read(flash_handle, (char *)&status, head.len, addr + sizeof(TXPWR_ELEM_ST));
    is_ready_flash = status;
    //MCAL_PRT("flash txpwr table:0x%x\r\n", is_ready_flash);

    return is_ready_flash;
}

#endif  // CFG_SUPPORT_MANUAL_CALI


#if CFG_USE_TEMPERATURE_DETECT
#define TMP_PWR_TAB_LEN             39

typedef struct tmp_set_pwr_st {
    UINT8 indx;
    UINT8 indx_cali_bias;
    UINT8 indx_cali_dpll;
    UINT8 indx_cali_rxadc;
    UINT8 flag;
    UINT16 temp_tab[TMP_PWR_TAB_LEN];
    TMP_PWR_PTR pwr_ptr;
} TMP_SET_PWR_ST, *TMP_SET_PWR_PTR;

TMP_SET_PWR_ST g_tmp_pwr;
extern void sctrl_cali_dpll(UINT8 flag);
extern void sctrl_dpll_int_open(void);

void manual_cal_init_xtal_cali(UINT16 init_temp, UINT16 init_xtal)
{
	g_xcali.init_xtal = init_xtal;
	g_xcali.last_xtal = init_xtal;
	MCAL_FATAL("--init_xtal = %d\n",init_xtal);
}

void manual_cal_set_tmp_pwr_flag(UINT8 flag)
{
    os_null_printf("set flag to %d\r\n", flag);
    g_tmp_pwr.flag = flag;    
}

void manual_cal_tmp_pwr_init_reg(UINT16 reg_mod, UINT16 reg_pa)
{

}

extern struct temp_cal_pwr_st g_temp_pwr_current;
extern struct temp_cal_pwr_st g_temp_pwr_current_tpc;
extern INT16 g_ble_pwr_indx, g_ble_pwr_shift;
extern void rwnx_cal_set_txpwr_by_tmpdetect(INT16 shift_b, INT16 shift_g, INT16 shift_ble);
UINT16 g_tmp_pwr_indx_bak = 255;
void manual_cal_store_cur_temp(void)
{
    g_tmp_pwr_indx_bak = g_tmp_pwr.indx;

    MCAL_PRT("restore g_tmp_pwr.indx:%d\r\n", g_tmp_pwr_indx_bak);
}

void manual_cal_recover_cur_temp(void)
{
    if(g_tmp_pwr_indx_bak == 255)
    {
        //g_tmp_pwr.indx = g_tmp_pwr.indx;
    }
    else
        g_tmp_pwr.indx = g_tmp_pwr_indx_bak;

    MCAL_PRT("recover g_tmp_pwr.indx:%d\r\n", g_tmp_pwr.indx);
}

extern void rwnx_set_tpc_txpwr_by_tmpdetect(INT16 shift_b, INT16 shift_g, INT16 shift_ble);
extern void rwnx_cal_set_ble_txpwr_by_tmpdetect(INT16 shift_ble);
void manual_cal_temp_pwr_unint(void)
{
#if CFG_ENABLE_ATE_FEATURE
    rwnx_cal_set_txpwr_by_tmpdetect(0, 0, 0);

	manual_cal_do_xtal_temp_delta_set(0);
    manual_cal_do_xtal_cali(0, 0, 0, 0);

    MCAL_PRT("stop pwr info:     pwridx:%d, shift_b:%d, shift_g:%d, rate:%d\r\n", 
        g_temp_pwr_current.idx,
        g_temp_pwr_current.shift,
        g_temp_pwr_current.shift_g, 
        g_temp_pwr_current.mode);


    MCAL_PRT("stop td-indx:%d, tab:%d,",
        g_tmp_pwr.indx,
        g_tmp_pwr.temp_tab[g_tmp_pwr.indx]);

    MCAL_PRT("stop xtal info: init:%d, c_delta:%d\r\n", 
        g_xcali.init_xtal, g_xcali.xtal_c_delta);
    
	MCAL_PRT("--0xc:%02x, pidx_b:%d, pidx_g:%d, X:%d\n",
        g_tmp_pwr.pwr_ptr->trx0x0c_12_15,
        g_tmp_pwr.pwr_ptr->p_index_delta,
        g_tmp_pwr.pwr_ptr->p_index_delta_g,
		g_tmp_pwr.pwr_ptr->xtal_c_dlta);
    manual_cal_store_cur_temp();

    manual_cal_set_tmp_pwr_flag(0);
    MCAL_PRT("set flag to disable, don't do pwr any more:%d\r\n", g_tmp_pwr.flag);
#endif
}

void manual_cal_tmp_pwr_init(UINT16 init_temp, UINT16 init_thre, UINT16 init_dist)
{
	INT32 idx = 13, i;
	INT16 temp = 0;
	
	os_null_printf("init temp pwr table:tmp:%d, idx:%d, dist:%d, init_thre:%d\r\n",
		init_temp, idx, init_dist,init_thre);

	if(init_temp >= ADC_TEMP_VAL_MAX)
    {
		MCAL_FATAL("init temp too large %d, failed\r\n");
		return;
	}
	
	init_temp += init_dist;
	if(init_temp > ADC_TEMP_VAL_MAX)
		init_temp = ADC_TEMP_VAL_MAX;

    os_memset(&g_tmp_pwr.temp_tab[0], 0, sizeof(UINT16)*TMP_PWR_TAB_LEN);
    g_tmp_pwr.indx = idx;
    g_tmp_pwr.indx_cali_bias = idx;
    g_tmp_pwr.indx_cali_dpll = idx;
    g_tmp_pwr.indx_cali_rxadc = idx;
    g_tmp_pwr.pwr_ptr = (TMP_PWR_PTR)&tmp_pwr_tab[idx];
    g_tmp_pwr.temp_tab[idx] = init_temp;

    for(i=idx+1; i<TMP_PWR_TAB_LEN; i++) {
        //temp = g_tmp_pwr.temp_tab[i-1] + ADC_TMEP_LSB_PER_10DEGREE;
        temp = g_tmp_pwr.temp_tab[i-1] - (init_thre >> 1);
        temp = (temp < ADC_TEMP_VAL_MIN)? ADC_TEMP_VAL_MIN : temp;
        g_tmp_pwr.temp_tab[i] = temp; 
    }

    for(i=idx-1; i>=0; i--) {
        //temp = g_tmp_pwr.temp_tab[i+1] - ADC_TMEP_LSB_PER_10DEGREE;
        temp = g_tmp_pwr.temp_tab[i+1] + (init_thre >> 1);
        temp = (temp > ADC_TEMP_VAL_MAX)? ADC_TEMP_VAL_MAX : temp;
        g_tmp_pwr.temp_tab[i] = temp;
    }

    os_null_printf("Temp tab\r\n");
    for(i=0; i<TMP_PWR_TAB_LEN; i++) {
        os_null_printf("%02d: %03d\r\n", i, g_tmp_pwr.temp_tab[i]);
    }
    os_null_printf("\r\n");

    if(temp_detect_is_init() == 0) {
        manual_cal_set_tmp_pwr_flag(1);
        os_null_printf("open set pwr flag for the first time: %d\r\n", g_tmp_pwr.flag);
    }

    temp_detect_init(init_temp);
}

extern void bk7011_cal_rx_adc_dlym();
TMP_PWR_PTR manual_cal_set_tmp_pwr(UINT16 cur_val, UINT16 thre, UINT16 *last)
{
    #define DO_SETP     (10)
    //change thre from ADC_TMEP_LSB_PER_10DEGREE to ADC_TMEP_LSB_PER_5DEGREE first
    float dist = 0;
    float thre_2_5_degree = ((float)thre / 4) + 2; /* -2.5 ~ +2.5 ===> 5, for tmp_pwr_tab */
    float thre_5_degree = ((float)thre / 2);
    float thre_50_degree = DO_SETP * thre_5_degree;
    UINT8 dist_cal_dpll = 0, dist_cal_bias = 0;
    UINT8 dist_cal_rxadc = 0;
    UINT16 last_val = g_tmp_pwr.temp_tab[g_tmp_pwr.indx];

    UINT8 indx = g_tmp_pwr.indx;

    *last = cur_val;
    if(cur_val > last_val)
    {
        dist = (float)(cur_val - last_val);
        if(dist >= thre_50_degree)
        {
            indx = ((indx-DO_SETP) > 0)? (indx - DO_SETP) : 0;
        }
        else if(dist >= thre_2_5_degree)
        {
            //round down to find step index
            int i = (int)((dist - thre_2_5_degree) / thre_5_degree);
            indx = ((indx-(i+1)) > 0)? (indx-(i+1)) : 0;
        }
    }
    else if(cur_val < last_val)
    {
        dist = (float)(last_val - cur_val);
        if(dist >= thre_50_degree)
        {
            indx = (indx+DO_SETP<TMP_PWR_TAB_LEN)? (indx+DO_SETP):(TMP_PWR_TAB_LEN-1);
        }
        else if(dist >= thre_2_5_degree)
        {
            //round down to find step index
            int i = (int)((dist - thre_2_5_degree) / thre_5_degree);
            indx = ((indx +i+1)<TMP_PWR_TAB_LEN)? (indx+i+1) : (TMP_PWR_TAB_LEN-1);
        }
    }

    if(g_tmp_pwr.indx == indx)
        return NULL;

    if (indx > g_tmp_pwr.indx_cali_dpll)
    {
        dist_cal_dpll = indx - g_tmp_pwr.indx_cali_dpll;
    }
    else
    {
        dist_cal_dpll = g_tmp_pwr.indx_cali_dpll - indx;
    }

    if (indx > g_tmp_pwr.indx_cali_bias)
    {
        dist_cal_bias = indx - g_tmp_pwr.indx_cali_bias;
    }
    else
    {
        dist_cal_bias = g_tmp_pwr.indx_cali_bias - indx;
    }

    if (indx > g_tmp_pwr.indx_cali_rxadc)
    {
        dist_cal_rxadc = indx - g_tmp_pwr.indx_cali_rxadc;
    }
    else
    {
        dist_cal_rxadc = g_tmp_pwr.indx_cali_rxadc - indx;
    }

    /* cali order: bias -> dpll -> rxadc */

    /* cali bias each 4*5degree */
    if (dist_cal_bias >= 4)
    {
        if (!get_ate_mode_state())
        {
            os_printf("cal_bias!\r\n");
        }

        g_tmp_pwr.indx_cali_bias = indx;
        bk7011_cal_bias();
    }

    /* cali dpll each 4*5degree */
    if (dist_cal_dpll >= 4)
    {
        if (!get_ate_mode_state())
        {
            os_printf("cal dpll!\r\n");
        }

        g_tmp_pwr.indx_cali_dpll = indx;
        power_save_wake_rf_if_in_sleep();
        sctrl_cali_dpll(0);
        sctrl_dpll_int_open();
        power_save_check_clr_rf_prevent_flag();
    }

    /* cali rx adc each 2*5degree */
    if (dist_cal_rxadc >= 2)
    {
        g_tmp_pwr.indx_cali_rxadc = indx;
		bk7011_cal_rx_adc_dlym();
    }


    INT16 temp_code;
    if (g_cur_temp_flash >= cur_val)
    {
        temp_code = 25 + (g_cur_temp_flash - cur_val) * 10 / thre;
    }
    else
    {
        temp_code = 25 - (cur_val - g_cur_temp_flash) * 10 / thre;
    }
    bk7011_update_by_temperature(temp_code,cur_val);
    // bk7231U need dist>60, then do tx pwr.
    if(g_tmp_pwr.flag)
    {
        UINT8 last_idx = g_tmp_pwr.indx;

        g_tmp_pwr.indx = indx;
        g_tmp_pwr.pwr_ptr = (TMP_PWR_PTR)&tmp_pwr_tab[indx];

        if (!get_ate_mode_state())
        {
            os_printf("temp_code:%d - adc_code:%d - adc_trend:[%d]:%d->[%d]:%d\r\n",
                temp_code, cur_val,
                last_idx, g_tmp_pwr.temp_tab[last_idx],
                g_tmp_pwr.indx, g_tmp_pwr.temp_tab[g_tmp_pwr.indx]);
        }

        return g_tmp_pwr.pwr_ptr;
		(void)last_idx;
		(void)temp_code;
    }
    else
    {
        g_tmp_pwr.indx = indx;
        return NULL;
    }
}

void manual_cal_do_single_temperature(void)
{   
    UINT32 temp_value;
    
    if(!temp_single_get_current_temperature(&temp_value))
    {
        UINT32 last_value = g_cur_temp;
        GLOBAL_INT_DECLARATION();
        
        GLOBAL_INT_DISABLE(); 
        //manual_cal_tmp_pwr_init(g_cur_temp, ADC_TMEP_LSB_PER_10DEGREE * ADC_TMEP_10DEGREE_PER_DBPWR, ADC_TMEP_DIST_INTIAL_VAL);
        manual_cal_recover_cur_temp();
        manual_cal_set_tmp_pwr_flag(1);
        rwnx_cal_do_temp_detect(temp_value, ADC_TMEP_LSB_PER_10DEGREE * ADC_TMEP_10DEGREE_PER_DBPWR, (UINT16 *)&last_value);
        manual_cal_set_tmp_pwr_flag(0);
        manual_cal_store_cur_temp();
        
        GLOBAL_INT_RESTORE();

        MCAL_PRT("std set pwr: idx:%d, shift:%d, rate:%d\r\n", 
            g_temp_pwr_current.idx, g_temp_pwr_current.shift, 
            g_temp_pwr_current.mode);

        MCAL_PRT("std done:%0d\r\n", temp_value);
    }
    else
    {
        MCAL_PRT("std failed\r\n", temp_value);
    }
}

void manual_cal_do_xtal_cali(UINT16 cur_val, UINT16 *last, UINT16 thre, UINT16 init_val)
{
    if(g_tmp_pwr.flag == 0)  {
        return;
    }
    
    INT32 param;

	param = g_xcali.init_xtal + g_xcali.xtal_c_delta;
    if(g_xcali.last_xtal != param) 
    {
        if (!get_ate_mode_state())
        {
            MCAL_PRT("init_xtal:%d, delta:%d, last_xtal:%d\r\n",
                        g_xcali.init_xtal,
                        g_xcali.xtal_c_delta,
                        g_xcali.last_xtal);
        }
		
        if (param > PARAM_XTALH_CTUNE_MASK)
        {
            param = PARAM_XTALH_CTUNE_MASK;
        }
        else if (param < 0)
        {
            param = 0;
        }
        
        sddev_control(SCTRL_DEV_NAME, CMD_SCTRL_SET_XTALH_CTUNE, &param);
        g_xcali.last_xtal = param;

        //os_printf("do_xtal_cali: c-d:%d-%d, l:%d, h:%d, v:%d\r\n", cur_val, dist, 
        //    p_xtal->low, p_xtal->high, param); 
    }
}

UINT32 manual_cal_load_temp_tag_flash(void)
{
    g_cur_temp = g_cur_temp_flash= manual_cal_load_temp_tag_from_flash();
    // start temp dectect
    manual_cal_tmp_pwr_init(g_cur_temp, ADC_TMEP_LSB_PER_10DEGREE * ADC_TMEP_10DEGREE_PER_DBPWR, 
            ADC_TMEP_DIST_INTIAL_VAL);
    
    return g_cur_temp;
}

#endif // CFG_USE_TEMPERATURE_DETECT

#if CFG_SARADC_CALIBRATE
UINT32 manual_cal_load_adc_cali_flash(void)
{
    UINT8 values[3];
    values[0] = wifi_read_efuse(1);
    values[1] = wifi_read_efuse(2);
#if CFG_DEFAULT_ADC_HIGH_BITS
    //qunshan20240123: saradc_val.low[11:8] MUST BE 4; saradc_val.high[11:8] MUST BE 8/9;
    //so we DO NOT save them any more, and save other INFO instead
    //wafer_id in EFUSE[0]:
    //bits[4:0] for wafer_id=[1,25]
    //bits[7]=1 if saradc_val.high[11:8] = 9
    UINT8 wafer_id = wifi_read_efuse(0);
    if (wafer_id == 0) {
        //no wafer_id, old policy
        values[2] = wifi_read_efuse(3);
    } else if (wafer_id & 0x80) {
        values[2] = CFG_DEFAULT_ADC_HIGH_BITS + 0x10;
    } else {
        values[2] = CFG_DEFAULT_ADC_HIGH_BITS;
    }
#else
    values[2] = wifi_read_efuse(3);
#endif
    if (((0xFF == values[0]) && (0xFF == values[1]))
     || ((0x00 == values[0]) && (0x00 == values[1]))
     || (0xFF == values[2]) || (0x00 == values[2]))
    {
        os_printf("uncali adc value:[%02x %02x %02x]\r\n", values[0], values[1], values[2]);
        goto FAILURE;
    }
    saradc_val.low = values[2] & 0x0F;
    saradc_val.low = (saradc_val.low << 8) | values[0];

    saradc_val.high = values[2] & 0xF0;
    saradc_val.high = (saradc_val.high << 4) | values[1];

    os_printf("calibrate %s value:[%x]\r\n", "low", saradc_val.low);
    os_printf("calibrate %s value:[%x]\r\n", "high", saradc_val.high);

    return SARADC_SUCCESS;

FAILURE:
    return SARADC_FAILURE;
}
#endif

#endif // (CFG_SOC_NAME == SOC_BK7238)
