
#include "include.h"
#if (CFG_SOC_NAME == SOC_BK7238)

#include "arm_arch.h"

#include "target_util_pub.h"
#include "mem_pub.h"
#include "ble_pub.h"
#include "drv_model_pub.h"
#include "sys_ctrl_pub.h"
#include "phy.h"

#include "bk7011_cal_pub.h"
#include "bk7011_cal.h"
#include "bk_cal_pub.h"

#include <string.h>
#include "flash_pub.h"
#ifdef INCLUDE_OS
#include "cmd_evm.h"
#include "temp_detect_pub.h"
#endif
#include "power_save_pub.h"

#include "icu_pub.h"
#include "saradc_pub.h"
#include "sys_ctrl.h"
#include "param_config.h"
#include "mac_phy_bypass_pub.h"
#include "reg_mdm_cfg.h"
#include "rw_msdu.h"

#define CAL_RESULT_TO_FLASH		0
#define CAL_RESULT_FLASH_ADDR		0x000F1000UL

#define MPB_ADDR_BASE				(0x01060000)

/* 12 bits, [0, 2^12]==>[0x000, 0xFFF]==>[0x000 - 0x800, 0xFFF - 0x800]==>[-2048,2047] */
#define BK_TX_DAC_SIGNED_MIN 0x800
#define BK_TX_DAC_SIGNED_MAX 0x7FF
#define BK_TX_DAC_UNSIGNED_MAX 0x1000
#define BK_TX_DAC_UNSIGNED_MASK 0xFFF
#define BK_TX_DAC_UNSIGNED_MASK_GAIN 0xFFF
#define BK_TX_DAC_COEF 4 // 2^(12-10) from 10 bits to 12 bits
#define BK_TX_ADC_UNSIGNED_MAX 0x3FF

#if CFG_SUPPORT_CALIBRATION

#define TX_WANTED_POWER_CAL			0
#define TX_IQ_POWER_CAL			1
#define TX_IQ_LOOPBACK_POWER_CAL			2
#define TX_DC_CAL		0
#define TX_DC_CAL_IQ		1
#define TX_DC_LOOPBACK_CAL_IQ			2
#define TX_GAIN_IMB_CAL			0
#define TX_PHASE_IMB_CAL			0

#define CAL_DEBUG		  0
#include "uart_pub.h"
#if CAL_DEBUG
#define CAL_PRT	  bk_printf
#define CAL_WARN	 bk_printf// warning_prf
#define CAL_FATAL	bk_printf
#define CAL_RX_PRT	null_prf
#define CAL_TIM_PRT  null_prf
#define CAL_FLASH_PRT os_printf
#else
#define CAL_PRT	  null_prf
#define CAL_WARN	 null_prf
#define CAL_FATAL	null_prf
#define CAL_RX_PRT	null_prf
#define CAL_TIM_PRT  null_prf
#define CAL_FLASH_PRT null_prf
#endif

extern UINT32 ble_ctrl( UINT32 cmd, void *param );
extern void bk7011_cal_pll(void);
UINT32 manual_cal_txpwr_tab_ready_in_flash(void);
extern uint32_t get_ate_mode_state(void);
extern UINT32 gtest_mode;
extern UINT32 g_single_carrier;

#define TRX_REG_0XA_VAL		 0xA93F80FF
#define TRX_REG_0XB_VAL		 0x8862AAAA //shuguang20220915 for device id 0x22068000
#define TRX_REG_0XC_VAL		 0xC785278C //Dr.Guo20220602 <19:16>Dgmdc 2->5
#define TRX_REG_0XD_VAL		 0xDDF90339//0xD9FB0339
#define TSSI_POUT_TH_G		  0xCC//0xB5 actually, yongguang20200918 tune it for workaround
#define TSSI_POUT_TH_B		  0xD0//0xE0 actually, yongguang20200918 tune it for workaround

#define POWER_TABLE_11B_1DB_STEP (4) /* refer to cfg_tab_b, 0.50db for each step */
#define POWER_TABLE_11G_1DB_STEP (4) /* refer to cfg_tab_g, 0.25db for each step */

#define POWER_CALI_11B_SHIFT (0) /* add 0db for 11b when auto calibration for tuya, should adjust this for each batch */
#define POWER_CALI_11G_SHIFT (0) /* add 2db for 11g when auto calibration for tuya, should adjust this for each batch */

#define TXIQ_IMB_TSSI_TH	0x200// (0x2C0-0x40)

#define TXIQ_IMB_TSSI_TH_LOOPBACK			 60

#define No_TXPOWERCAL	0
#define TXIQ_TSSI_TH			 0x40
#define TRX_REG_0XD_TX_IQ_VAL	0xDDFB0339 //0xD9FF0338   //0214  //wyg1/17
#define TRX_REG_0XD_TX_IQ_VAL_GAIN_PHASE	0xD9FB0339   //0xD9FF0338   //wyg1/17
#define TRX_REG_0XD_TX_LOOPBACK_IQ_VAL	0xD9FE7FF1   //0214   0xD9FE7FF1
#define TRX_REG_0XD_TX_FILTER_IQ_VAL	0xFC4E03B9

#define TRX_REG_0XC_RXIQ_VAL	TRX_REG_0XC_VAL  // 1A244ED	//0215 increasse gain due to load antenna   01A244DD
#define TRX_REG_0XE_RXIQ_VAL	0xD9F87FF1   //0214  FDF87FF1

#define gi_cal_tx_rgm	 0x2
#define gi_cal_tx_gmgain  0xC

//#define gi_dc_tx_pa_dgainPA30  0x3
UINT8 gi_dc_tx_pa_dgainPA30 = 0x3;
#define gi_dc_tx_pa_dgainPAD30  0x1
#define gi_gain_tx_pa_dgainPA30  0x1
#define gi_gain_tx_pa_dgainbuf30  0x1
#define gi_phase_tx_pa_dgainPA30  0x1
#define gi_phase_tx_pa_dgainbuf30  0x1

#define gi_dc_tx_loopback_pa_dgainPA30  7
#define gi_dc_tx_loopback_pa_dgainbuf30  6
#define gi_gain_tx_loopback_pa_dgainPA30  6
#define gi_gain_tx_loopback_pa_dgainbuf30  4
#define FILTER_CORNER_RX_SHIFT  0xFF //0x64
#define gi_phase_tx_loopback_pa_dgainbuf30 4

#define gi_cal_rx_iq_pa_dgainPA30  4
#define gi_cal_rx_iq_pa_dgainbuf30  5

#define PRE_GAIN_2ND_DEFAULT 0x300
#define READ_TSSI_AFTER_PA  0
#define PREGAIN_2ND_IQCAL_P 0x680 //calibrate IQ power like rf tx power, get tssi before PA: BK7238_TRX_RAM.REG0x0.bits.NC = 1
static BK7011_CALI_CONTEXT gcali_context =
{
	2,			  /* gtx_dc_n, the times of first dc cal. (64 * BK_TX_DAC_COEF)=2^8 */
	CAL_DELAY100US, /* gst_rx_adc */
	CAL_DELAY05US,  /* gst_sar_adc */

	CALI_MODE_MANUAL, /* cali_mode */
	TSSI_POUT_TH_B,   /* gtx_tssi_thred_b */
	TSSI_POUT_TH_G,   /* gtx_tssi_thred_g */
	POWER_CALI_11B_SHIFT,   /* power_cali_shift_b */
	POWER_CALI_11G_SHIFT,   /* power_cali_shift_g */

	0,			  /* is_tpc_used */
	DEVICE_ID_BK7231N_D & DEVICE_ID_MASK, /* device_id */
};

static BK7011_CALI_RESULT gcali_result;

const static UINT32 BK7238_TRX_ROM[] = {
	0x1B20040A,					  /* 00-R0x00, //	   */ //cunliang20220923 0x1F20040A->0x1B20040A
	0x103A9D3C,					  /* 01-R0x01, //	   */ //wangjian20211022 0x100F9D0C->0x100F9D3C->0x103A9D3C(20231201)
	0xCFA0E805,					  /* 02-R0x02, //	   */ //wangjian20211029 <25>=0 cunliang20221102 <27>=<26>=<25>=<2>=1 cunliang20221111 <25>=0 mingshen20221115<18:17>=0 cunliang20230317 <25>=1
	0x80000108,					  /* 03-R0x03, //	   */ //wangjian20200828 0x00002164->0x000023E4
	0x45C8A9AA,					  /* 04-R0x04, //	   */ //wanjian20200907 0x65C89655->0x65C89659->0x45C8A9AA(20231201)
	0x250CE655,					  /* 05-R0x05, //	   */ //wangjian20211022 0x25F7A600->0x2504A600
	0x80800000,					  /* 06-R0x06, //	   */
	0xF2246A6B,					  /* 07-R0x07, //	   */// //guo20211026 <8>=0 cunliang20230616<13>=1
	0xFB6B0FC0,					  /* 08-R0x08, //	   */ //yiming20221021 <31:28>=F <27:24>=B <23:20>=6 for wifi sensitivity; yiming20221216 <19:16>=B for ble sensitivity
	0x3819B39F,					  /* 09-R0x09, //	   */ //wangjian20211022 0xA019939F->0x3019B39F //cunliang20211206 <27>=1
	TRX_REG_0XA_VAL,				 /* 10-R0x0A, //	   */
	TRX_REG_0XB_VAL,				 /* 11-R0x0B, //	   */
	TRX_REG_0XC_VAL,				 /* 12-R0x0C, //	   */
	TRX_REG_0XD_VAL,				 /* 13-R0x0D, //	   */
	0xDA01BCF0,					  /* 14-R0x0E, //	   */
	0x00008000,					  /* 15-R0x0F, //	   */
	0xD8C00130,					  /* 16-R0x10, //	   */
	0x00000000,					  /* 17-R0x11, //	   */
	0x973B1945,					  /* 18-R0x12, //	   */ //gaodonghui20211020 0xD73D2155->0x973b2155, revert by wangjian20211116
	0x7B305ECC,					  /* 19-R0x13, //	   */
	0x807C807C,					  /* 20-R0x14, //	   */
	0x80788078,					  /* 21-R0x15, //	   */
	0x80788078,					  /* 22-R0x16, //	   */
	0x88688870,					  /* 23-R0x17, //	   */
	0x88688868,					  /* 24-R0x18, //	   */
	0x88688868,					  /* 25-R0x19, //	   */
	0x88688868,					  /* 26-R0x1A, //	   */
	0x88688868,					  /* 27-R0x1B, //	   */
	0x10F8FFA7					   /* 28-R0x1C, //	   */
};

const static UINT32 BK7238_RC_ROM[] = {
	0x00000009,					  /* 00-R0x0,  0x0000;  */
	0xF0000000,					  /* 01-R0x1,  0x0004;  */
	0x00000030,					  /* 02-R0x5,  0x0014;  */
	0x00010001,					  /* 03-R0x8,  0x0020;  */
	0x00010080,					  /* 04-R0xB,  0x002C;  */
	0x00010040,					  /* 05-R0xE,  0x0038;  */
	0x00010001,					  /* 06-R0x11, 0x0044;  */
	0x00010005,					  /* 07-R0x19, 0x0064;  */
	TRX_REG_0XD_VAL,				 /* 07-R0x1A, 0x0068; the same with BK7238_TRX_RAM.REG0xD */
	0x00000002,					  /* 08-R0x1C, 0x0070;  */
	0x0000012c,					  /* 09-R0x1E, 0x0078;  */
	0x10F8FFA7,					  /* 10-R0x3C, 0x00F0;  */
	0x00F8FFA7,					  /* 11-R0x3E, 0x00F8;  */
	0x00BA0201,					  /* 12-R0x3F, 0x00FC;  */
	0x00000095,					  /* 13-R0x40, 0x0100;  */
	0x00000000,					  /* 14-R0x41, 0x0104;  */
	0x03570108,					  /* 15-R0x42, 0x0108;  */
	0x00000200,					  /* 15-R0x43, 0x010C;  */
	0x08000800,					  /* 16-R0x4C, 0x0130;  */
	0x2CC02000,					  /* 17-R0x4D, 0x0134;  */
	0x00000001,					  /* 25-R0x4E, 0x0138;  */
	0x07B507DE,					  /* 18-R0x4F, 0x013C;  */
	0x0FFF0FFF,					  /* 19-R0x50, 0x0140;  */
	0x08000800,					  /* 20-R0x51, 0x0144;  */
	0xC4008800,					  /* 21-R0x52, 0x0148;  */
	0x000A0806,					  /* 21-R0x53, 0x0148;  */
   (0x007456A8|((TSSI_POUT_TH_G)<<1)), /* 22-R0x54, 0x0150;  */
	0x00000000,					  /* 23-R0x55, 0x0154;  */
	0x00000000,					  /* 24-R0x56, 0x0158;  */
	0x80B2E065,					  /* 25-R0x57, 0x015C;  */
	0x00000000,					  /* 26-R0x5A, 0x0168;  */
	0x00000000,					  /* 27-R0x5B, 0x016C;  */
	0x80000064,					  /* 24-R0x5C, 0x0170;  */
	0x00000000,					  /* 28-R0x6A, 0x01A8;  */
};

static BK7238_TRX_TypeDef BK7238_TRX_RAM;
static BK7238_RC_TypeDef BK7238_RC_RAM;

UINT8 tpc_pwr_gain_11b = 0xFF; /* only use in ATE mode for txevm -p xx */
UINT8 tpc_pwr_gain_11g = 0xFF; /* only use in ATE mode for txevm -p xx */
INT16 pwr_gain_shift_fcc = 0x0;
extern UINT32 gtest_mode;

struct cal_pwr_st
{
	UINT8 idx;
	UINT8 mode;
};

struct cal_pwr_st g_pwr_current;

#include "net_param_pub.h"


#define PWRI(gain)	  \
{							\
	 .unuse	  = 0,			\
	 .pregain	= gain,		 \
}

/**
 * pwr_gain<09:00> pregain in cfg_power_table.pregain
 * pwr_gain<13:10> pactrl in TRX_C<7:4>, 7 at present
 * pwr_gain<17:14> padctrl in TRX_C<11:8>, 8 at present
 * pwr_gain<21:18> Rgm in TRX_C<15:12>, 2 at present
 * pwr_gain<25:22> Dib in TRX_A<27:24>, 9 at present
 * pwr_gain<29:26> Dia in TRX_A<31:28>, A at present
 * pwr_gain<31:31> 1:11g/n 0:11b
 */
#define PWR_GAIN_BASE_B				 0x3DCA1C00//0x2A4A1C00//(0x120A9C00)
#define TCP_PAMAP_TAB_B_LEN			 (128)
#define TPC_PAMAP_TAB_B_SHIFT		 (-10)

#define PWR_GAIN_BASE_G				 0xAA4A1C00//(0x120A9C00)
#define TCP_PAMAP_TAB_G_LEN			 (128)
#define TPC_PAMAP_TAB_G_SHIFT		 (0)

#define PWR_GAIN_BASE_BLE			 (0xAA4A0400) //cunliang20230203: update analog pa and reduce power index to avoid spur in ble delta F2 test
#define TCP_PAMAP_TAB_BLE_LEN		 (128)
#define TPC_PAMAP_TAB_BLE_SHIFT		 (14)
const static PWR_REGS cfg_power_table[TCP_PAMAP_TAB_B_LEN] = {
	// pregain
	#if 1
	PWRI(0x1A),	//0	-25.75db
	PWRI(0x1B),	//1	-25.5db
	PWRI(0x1C),	//2	-25.25db
	PWRI(0x1D),	//3	-25db
	PWRI(0x1E),	//4	-24.75db
	PWRI(0x1E),	//5	-24.5db
	PWRI(0x1F),	//6	-24.25db
	PWRI(0x20),	//7	-24db
	PWRI(0x21),	//8	-23.75db
	PWRI(0x22),	//9	-23.5db
	PWRI(0x23),	//10	-23.25db
	PWRI(0x24),	//11	-23db
	PWRI(0x25),	//12	-22.75db
	PWRI(0x26),	//13	-22.5db
	//ble should shift above 14
	#endif
	PWRI(0x28),	//14	-22.25db
	PWRI(0x29),	//15	-22db
	PWRI(0x2A),	//16	-21.75db
	PWRI(0x2B),	//17	-21.5db
	PWRI(0x2C),	//18	-21.25db
	PWRI(0x2E),	//19	-21db
	PWRI(0x2F),	//20	-20.75db
	PWRI(0x30),	//21	-20.5db
	PWRI(0x32),	//22	-20.25db
	PWRI(0x33),	//23	-20db
	PWRI(0x35),	//24	-19.75db
	PWRI(0x36),	//25	-19.5db
	PWRI(0x38),	//26	-19.25db
	PWRI(0x39),	//27	-19db
	PWRI(0x3B),	//28	-18.75db
	PWRI(0x3D),	//29	-18.5db
	PWRI(0x3F),	//30	-18.25db
	PWRI(0x40),	//31	-18db
	PWRI(0x42),	//32	-17.75db
	PWRI(0x44),	//33	-17.5db
	PWRI(0x46),	//34	-17.25db
	PWRI(0x48),	//35	-17db
	PWRI(0x4A),	//36	-16.75db
	PWRI(0x4D),	//37	-16.5db
	PWRI(0x4F),	//38	-16.25db
	PWRI(0x51),	//39	-16db
	PWRI(0x54),	//40	-15.75db
	PWRI(0x56),	//41	-15.5db
	PWRI(0x58),	//42	-15.25db
	PWRI(0x5B),	//43	-15db
	PWRI(0x5E),	//44	-14.75db
	PWRI(0x60),	//45	-14.5db
	PWRI(0x63),	//46	-14.25db
	PWRI(0x66),	//47	-14db
	PWRI(0x69),	//48	-13.75db
	PWRI(0x6C),	//49	-13.5db
	PWRI(0x6F),	//50	-13.25db
	PWRI(0x73),	//51	-13db
	PWRI(0x76),	//52	-12.75db
	PWRI(0x79),	//53	-12.5db
	PWRI(0x7D),	//54	-12.25db
	PWRI(0x81),	//55	-12db
	PWRI(0x84),	//56	-11.75db
	PWRI(0x88),	//57	-11.5db
	PWRI(0x8C),	//58	-11.25db
	PWRI(0x90),	//59	-11db
	PWRI(0x95),	//60	-10.75db
	PWRI(0x99),	//61	-10.5db
	PWRI(0x9D),	//62	-10.25db
	PWRI(0xA2),	//63	-10db
	PWRI(0xA7),	//64	-9.75db
	PWRI(0xAC),	//65	-9.5db
	PWRI(0xB1),	//66	-9.25db
	PWRI(0xB6),	//67	-9db
	PWRI(0xBB),	//68	-8.75db
	PWRI(0xC0),	//69	-8.5db
	PWRI(0xC6),	//70	-8.25db
	PWRI(0xCC),	//71	-8db
	PWRI(0xD2),	//72	-7.75db
	PWRI(0xD8),	//73	-7.5db
	PWRI(0xDE),	//74	-7.25db
	PWRI(0xE5),	//75	-7db
	PWRI(0xEB),	//76	-6.75db
	PWRI(0xF2),	//77	-6.5db
	PWRI(0xF9),	//78	-6.25db
	PWRI(0x101),	//79	-6db
	PWRI(0x108),	//80	-5.75db
	PWRI(0x110),	//81	-5.5db
	PWRI(0x118),	//82	-5.25db
	PWRI(0x120),	//83	-5db
	PWRI(0x128),	//84	-4.75db
	PWRI(0x131),	//85	-4.5db
	PWRI(0x13A),	//86	-4.25db
	PWRI(0x143),	//87	-4db
	PWRI(0x14C),	//88	-3.75db
	PWRI(0x156),	//89	-3.5db
	PWRI(0x160),	//90	-3.25db
	PWRI(0x16A),	//91	-3db
	PWRI(0x175),	//92	-2.75db
	PWRI(0x180),	//93	-2.5db
	PWRI(0x18B),	//94	-2.25db
	PWRI(0x197),	//95	-2db
	PWRI(0x1A3),	//96	-1.75db
	PWRI(0x1AF),	//97	-1.5db
	PWRI(0x1BB),	//98	-1.25db
	PWRI(0x1C8),	//99	-1db
	PWRI(0x1D6),	//100	-0.75db
	PWRI(0x1E3),	//101	-0.5db
	PWRI(0x1F1),	//102	-0.25db
	PWRI(0x200),	//103	0db
	PWRI(0x20F),	//104	0.25db
	PWRI(0x21E),	//105	0.5db
	PWRI(0x22E),	//106	0.75db
	PWRI(0x23E),	//107	1db
	PWRI(0x24F),	//108	1.25db
	PWRI(0x261),	//109	1.5db
	PWRI(0x272),	//110	1.75db
	PWRI(0x285),	//111	2db
	PWRI(0x297),	//112	2.25db
	PWRI(0x2AB),	//113	2.5db
	PWRI(0x2BF),	//114	2.75db
	PWRI(0x2D3),	//115	3db
	PWRI(0x2E8),	//116	3.25db
	PWRI(0x2FE),	//117	3.5db
	PWRI(0x314),	//118	3.75db
	PWRI(0x32B),	//119	4db
	PWRI(0x343),	//120	4.25db
	PWRI(0x35C),	//121	4.5db
	PWRI(0x375),	//122	4.75db
	PWRI(0x38E),	//123	5db
	PWRI(0x3A9),	//124	5.25db
	PWRI(0x3C4),	//125	5.5db
	PWRI(0x3E1),	//126	5.75db
	PWRI(0x3FE),	//127	6db
	#if 0
	PWRI(0x3FE),	//127	6db
	PWRI(0x3FE),	//127	6db
	PWRI(0x3FE),	//127	6db
	PWRI(0x3FE),	//127	6db
	PWRI(0x3FE),	//127	6db
	PWRI(0x3FE),	//127	6db
	PWRI(0x3FE),	//127	6db
	PWRI(0x3FE),	//127	6db
	PWRI(0x3FE),	//127	6db
	PWRI(0x3FE),	//127	6db
	PWRI(0x3FE),	//127	6db
	PWRI(0x3FE),	//127	6db
	PWRI(0x3FE),	//127	6db
	PWRI(0x3FE),	//127	6db
	#endif
};

const struct BK7011RCBEKEN_TypeDef BK7238_RC_REG =
{
	(volatile BK7011_RC_BEKEN_REG0x0_TypeDef *) (RC_BEKEN_BASE + 0 * 4),
	(volatile BK7011_RC_BEKEN_REG0x1_TypeDef *) (RC_BEKEN_BASE + 1 * 4),
	(volatile BK7011_RC_BEKEN_REG0x5_TypeDef *) (RC_BEKEN_BASE + 5 * 4),
	(volatile BK7011_RC_BEKEN_REG0x8_TypeDef *) (RC_BEKEN_BASE + 8 * 4),
	(volatile BK7011_RC_BEKEN_REG0xB_TypeDef *) (RC_BEKEN_BASE + 11 * 4),
	(volatile BK7011_RC_BEKEN_REG0xE_TypeDef *) (RC_BEKEN_BASE + 14 * 4),
	(volatile BK7011_RC_BEKEN_REG0x11_TypeDef *)(RC_BEKEN_BASE + 17 * 4),
	(volatile BK7011_RC_BEKEN_REG0x19_TypeDef *)(RC_BEKEN_BASE + 25 * 4),
	(volatile BK7011_RC_BEKEN_REG0x1A_TypeDef *)(RC_BEKEN_BASE + 0x1A * 4),
	(volatile BK7011_RC_BEKEN_REG0x1C_TypeDef *)(RC_BEKEN_BASE + 28 * 4),
	(volatile BK7011_RC_BEKEN_REG0x1E_TypeDef *)(RC_BEKEN_BASE + 30 * 4),
	(volatile BK7011_RC_BEKEN_REG0x3C_TypeDef *)(RC_BEKEN_BASE + 60 * 4),
	(volatile BK7011_RC_BEKEN_REG0x3E_TypeDef *)(RC_BEKEN_BASE + 62 * 4),
	(volatile BK7011_RC_BEKEN_REG0x3F_TypeDef *)(RC_BEKEN_BASE + 63 * 4),
	(volatile BK7011_RC_BEKEN_REG0x40_TypeDef *)(RC_BEKEN_BASE + 64 * 4),
	(volatile BK7011_RC_BEKEN_REG0x41_TypeDef *)(RC_BEKEN_BASE + 65 * 4),
	(volatile BK7011_RC_BEKEN_REG0x42_TypeDef *)(RC_BEKEN_BASE + 66 * 4),
	(volatile BK7011_RC_BEKEN_REG0x43_TypeDef *)(RC_BEKEN_BASE + 0x43 * 4),
	(volatile BK7011_RC_BEKEN_REG0x4C_TypeDef *)(RC_BEKEN_BASE + 76 * 4),
	(volatile BK7011_RC_BEKEN_REG0x4D_TypeDef *)(RC_BEKEN_BASE + 77 * 4),
	(volatile BK7011_RC_BEKEN_REG0x4E_TypeDef *)(RC_BEKEN_BASE + 78 * 4),
	(volatile BK7011_RC_BEKEN_REG0x4F_TypeDef *)(RC_BEKEN_BASE + 79 * 4),
	(volatile BK7011_RC_BEKEN_REG0x50_TypeDef *)(RC_BEKEN_BASE + 80 * 4),
	(volatile BK7011_RC_BEKEN_REG0x51_TypeDef *)(RC_BEKEN_BASE + 81 * 4),
	(volatile BK7011_RC_BEKEN_REG0x52_TypeDef *)(RC_BEKEN_BASE + 82 * 4),
	(volatile BK7011_RC_BEKEN_REG0x53_TypeDef *)(RC_BEKEN_BASE + 83 * 4),
	(volatile BK7011_RC_BEKEN_REG0x54_TypeDef *)(RC_BEKEN_BASE + 84 * 4),
	(volatile BK7011_RC_BEKEN_REG0x55_TypeDef *)(RC_BEKEN_BASE + 85 * 4),
	(volatile BK7011_RC_BEKEN_REG0x56_TypeDef *)(RC_BEKEN_BASE + 0x56 * 4),
	(volatile BK7011_RC_BEKEN_REG0x57_TypeDef *)(RC_BEKEN_BASE + 0x57 * 4),
	(volatile BK7011_RC_BEKEN_REG0x5A_TypeDef *)(RC_BEKEN_BASE + 90 * 4),
	(volatile BK7011_RC_BEKEN_REG0x5B_TypeDef *)(RC_BEKEN_BASE + 91 * 4),
	(volatile BK7011_RC_BEKEN_REG0x5C_TypeDef *)(RC_BEKEN_BASE + 92 * 4),
	(volatile BK7011_RC_BEKEN_REG0x6A_TypeDef *)(RC_BEKEN_BASE + 106 * 4),
};

const struct BK7238_TRX_REG_TypeDef BK7238_TRX_REG =
{
	(volatile BK7011_TRxV2A_REG0x0_TypeDef *) (TRX_BEKEN_BASE + 0 * 4),
	(volatile BK7011_TRxV2A_REG0x1_TypeDef *) (TRX_BEKEN_BASE + 1 * 4),
	(volatile BK7011_TRxV2A_REG0x2_TypeDef *) (TRX_BEKEN_BASE + 2 * 4),
	(volatile BK7011_TRxV2A_REG0x3_TypeDef *) (TRX_BEKEN_BASE + 3 * 4),
	(volatile BK7011_TRxV2A_REG0x4_TypeDef *) (TRX_BEKEN_BASE + 4 * 4),
	(volatile BK7011_TRxV2A_REG0x5_TypeDef *) (TRX_BEKEN_BASE + 5 * 4),
	(volatile BK7011_TRxV2A_REG0x6_TypeDef *) (TRX_BEKEN_BASE + 6 * 4),
	(volatile BK7011_TRxV2A_REG0x7_TypeDef *) (TRX_BEKEN_BASE + 7 * 4),
	(volatile BK7011_TRxV2A_REG0x8_TypeDef *) (TRX_BEKEN_BASE + 8 * 4),
	(volatile BK7011_TRxV2A_REG0x9_TypeDef *) (TRX_BEKEN_BASE + 9 * 4),
	(volatile BK7011_TRxV2A_REG0xA_TypeDef *) (TRX_BEKEN_BASE + 10 * 4),
	(volatile BK7011_TRxV2A_REG0xB_TypeDef *) (TRX_BEKEN_BASE + 11 * 4),
	(volatile BK7011_TRxV2A_REG0xC_TypeDef *) (TRX_BEKEN_BASE + 12 * 4),
	(volatile BK7011_TRxV2A_REG0xD_TypeDef *) (TRX_BEKEN_BASE + 13 * 4),
	(volatile BK7011_TRxV2A_REG0xE_TypeDef *) (TRX_BEKEN_BASE + 14 * 4),
	(volatile BK7011_TRxV2A_REG0xF_TypeDef *) (TRX_BEKEN_BASE + 15 * 4),
	(volatile BK7011_TRxV2A_REG0x10_TypeDef *)(TRX_BEKEN_BASE + 16 * 4),
	(volatile BK7011_TRxV2A_REG0x11_TypeDef *)(TRX_BEKEN_BASE + 17 * 4),
	(volatile BK7011_TRxV2A_REG0x12_TypeDef *)(TRX_BEKEN_BASE + 18 * 4),
	(volatile BK7011_TRxV2A_REG0x13_TypeDef *)(TRX_BEKEN_BASE + 19 * 4),
	(volatile BK7011_TRxV2A_REG0x14_TypeDef *)(TRX_BEKEN_BASE + 20 * 4),
	(volatile BK7011_TRxV2A_REG0x15_TypeDef *)(TRX_BEKEN_BASE + 21 * 4),
	(volatile BK7011_TRxV2A_REG0x16_TypeDef *)(TRX_BEKEN_BASE + 22 * 4),
	(volatile BK7011_TRxV2A_REG0x17_TypeDef *)(TRX_BEKEN_BASE + 23 * 4),
	(volatile BK7011_TRxV2A_REG0x18_TypeDef *)(TRX_BEKEN_BASE + 24 * 4),
	(volatile BK7011_TRxV2A_REG0x19_TypeDef *)(TRX_BEKEN_BASE + 25 * 4),
	(volatile BK7011_TRxV2A_REG0x1A_TypeDef *)(TRX_BEKEN_BASE + 26 * 4),
	(volatile BK7011_TRxV2A_REG0x1B_TypeDef *)(TRX_BEKEN_BASE + 27 * 4),
	(volatile BK7011_TRxV2A_REG0x1C_TypeDef *)(TRX_BEKEN_BASE + 28 * 4),
};

struct temp_cal_pwr_st g_temp_pwr_current = {0};

void bk_dump_regs();

void delay05us(INT32 num)
{
	volatile INT32 i, j;

	for(i = 0; i < num; i ++)
	{
		for(j = 0; j < 5; j ++)
			;
	}
}

void delay100us(INT32 num)
{
	volatile INT32 i, j;

	for(i = 0; i < num; i ++)
	{
		for(j = 0; j < 1050; j ++)
			;
	}
}

void delay150us(INT32 num)
{
	volatile INT32 i, j;

	for(i = 0; i < num; i ++)
	{
		for(j = 0; j < 1575; j ++)
			;
	}
}

UINT32 bk7011_get_power_gain(void)
{
	UINT32 pwr_gain;

	pwr_gain = REG_READ(MPB_ADDR_BASE + (0x92 * 4)) & 0xFF;
	pwr_gain = (pwr_gain << 8) | (REG_READ(MPB_ADDR_BASE + (0x91 * 4)) & 0xFF);
	pwr_gain = (pwr_gain << 8) | (REG_READ(MPB_ADDR_BASE + (0x90 * 4)) & 0xFF);
	pwr_gain = (pwr_gain << 8) | (REG_READ(MPB_ADDR_BASE + (0x80 * 4)) & 0xFF);

	return pwr_gain;
}

int bk7011_find_power_index(UINT32 pwr_gain)
{
	int low = 0;
	int high = TCP_PAMAP_TAB_B_LEN - 1;
	int mid;

	pwr_gain = pwr_gain & 0x3FF;
	while (low <= high) {
		mid = (low + high) / 2;
		if (cfg_power_table[mid].pregain == pwr_gain)
		{
			return mid;
		}
		if (cfg_power_table[mid].pregain < pwr_gain)
		{
			low = mid + 1;
		}
		else
		{
			high = mid - 1;
		}
	}

	return -1;
}

void bk7011_set_power_gain(UINT32 pwr_gain)
{
	REG_WRITE((MPB_ADDR_BASE + (0x80 * 4)), (pwr_gain >> 0) & 0xFF);
	REG_WRITE((MPB_ADDR_BASE + (0x90 * 4)), (pwr_gain >> 8) & 0xFF);
	REG_WRITE((MPB_ADDR_BASE + (0x91 * 4)), (pwr_gain >> 16) & 0xFF);
	REG_WRITE((MPB_ADDR_BASE + (0x92 * 4)), (pwr_gain >> 24) & 0xFF);
}

void bk7011_set_second_pregain(UINT32 pwr_gain)
{
	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = pwr_gain;
}

#if 0
#define CAL_WR_TRXREGS(reg)	do{\
									power_save_wake_rf_if_in_sleep();\
									while(BK7238_RC_REG.REG0x1->value & (0x1 << reg));\
									BK7238_TRX_REG.REG##reg->value = BK7238_TRX_RAM.REG##reg.value;\
									cal_delay(6);\
									while(BK7238_RC_REG.REG0x1->value & (0x1 << reg));\
									power_save_check_clr_rf_prevent_flag();\
								}while(0)
#else
void CAL_WR_TRXREGS(int reg)
{
    uint32_t *trx_reg_ptr = ((uint32_t **)&BK7238_TRX_REG)[reg];
    uint32_t trx_ram_value = ((uint32_t *)&BK7238_TRX_RAM)[reg];

    power_save_wake_rf_if_in_sleep();
    while(BK7238_RC_REG.REG0x1->value & (0x1 << reg));
    *trx_reg_ptr = trx_ram_value;
    cal_delay(6);
    while(BK7238_RC_REG.REG0x1->value & (0x1 << reg));
    power_save_check_clr_rf_prevent_flag();
}
#endif
void bk7011_set_analog_power_gain(UINT32 pwr_gain)
{
	BK7238_TRX_REG.REG0xC->bits.pactrl = (pwr_gain >> 10) & 0xF;
	BK7238_TRX_REG.REG0xC->bits.padctrl = (pwr_gain >> 14) & 0xF;
	BK7238_TRX_REG.REG0xC->bits.Rgm = (pwr_gain >> 18) & 0xF;
	while(BK7238_RC_REG.REG0x1->value & (0x1 << 0xC)); //confirm write done
	BK7238_TRX_REG.REG0xA->bits.Dib = (pwr_gain >> 22) & 0xF;
	BK7238_TRX_REG.REG0xA->bits.Dia = (pwr_gain >> 26) & 0xF;
	while(BK7238_RC_REG.REG0x1->value & (0x1 << 0xA));
}

void bk7011_set_pamapen(int value)
{
	BK7238_TRX_REG.REG0xC->bits.pamapen = value;
	while(BK7238_RC_REG.REG0x1->value & (0x1 << 0xC));
}

void bk7011_recover_evm_regs()
{
	BK7238_RC_REG.REG0x43->value = BK7238_RC_RAM.REG0x43.value;
	BK7238_RC_REG.REG0x5A->value=BK7238_RC_RAM.REG0x5A.value;
	BK7238_RC_REG.REG0x5B->value=BK7238_RC_RAM.REG0x5B.value;
	BK7238_RC_REG.REG0x4C->value=BK7238_RC_RAM.REG0x4C.value;
	CAL_WR_TRXREGS(0x3);
	CAL_WR_TRXREGS(0x7);
	CAL_WR_TRXREGS(0xC);
	CAL_WR_TRXREGS(0xA);
	CAL_WR_TRXREGS(0xB);
}


void rwnx_cal_load_default_result(void)
{
	gcali_result.gtx_i_dc_comp = BK7238_RC_RAM.REG0x4F.bits.TXIDCCOMP;
	gcali_result.gtx_q_dc_comp = BK7238_RC_RAM.REG0x4F.bits.TXQDCCOMP;

	gcali_result.gtx_i_gain_comp = BK7238_RC_RAM.REG0x50.bits.TXIGAINCOMP;
	gcali_result.gtx_q_gain_comp = BK7238_RC_RAM.REG0x50.bits.TXQGAINCOMP;

	//gcali_result.gtx_ifilter_corner = BK7238_TRX_RAM.REG0x6.bits.lpfcapcali50;
	//gcali_result.gtx_ifilter_corner += BK7238_TRX_RAM.REG0x7.bits.lpfcapcali << 6;
	//gcali_result.gtx_qfilter_corner = BK7238_TRX_RAM.REG0x6.bits.lpfcapcalq50;
	//gcali_result.gtx_qfilter_corner += BK7238_TRX_RAM.REG0x7.bits.lpfcapcalq << 6;
	gcali_result.gtx_phase_comp = BK7238_RC_RAM.REG0x51.bits.TXPHASECOMP;
	gcali_result.gtx_phase_ty2 = BK7238_RC_RAM.REG0x51.bits.TXTY2;

	gcali_result.g_rx_dc_gain_tab[0] = BK7238_TRX_RAM.REG0x14.value;
	gcali_result.g_rx_dc_gain_tab[1] = BK7238_TRX_RAM.REG0x15.value;
	gcali_result.g_rx_dc_gain_tab[2] = BK7238_TRX_RAM.REG0x16.value;
	gcali_result.g_rx_dc_gain_tab[3] = BK7238_TRX_RAM.REG0x17.value;
	gcali_result.g_rx_dc_gain_tab[4] = BK7238_TRX_RAM.REG0x18.value;
	gcali_result.g_rx_dc_gain_tab[5] = BK7238_TRX_RAM.REG0x19.value;
	gcali_result.g_rx_dc_gain_tab[6] = BK7238_TRX_RAM.REG0x1A.value;
	gcali_result.g_rx_dc_gain_tab[7] = BK7238_TRX_RAM.REG0x1B.value;

	gcali_result.grx_amp_err_wr = BK7238_RC_RAM.REG0x42.bits.RXAMPERRWR;
	gcali_result.grx_phase_err_wr = BK7238_RC_RAM.REG0x42.bits.RXPHASEERRWR;

	//gstat_cal = (BK7238_RC_RAM[16] >> 29) & 0x1;
}

void rwnx_cal_read_current_cal_result(BK7011_CALI_RESULT *cali_result)
{
	memcpy(cali_result, &gcali_result, sizeof(gcali_result));
}

void calibration_print_result()
{
	CAL_FATAL("*********** finally result 7231N **********\r\n");
	CAL_FATAL("gbias_after_cal: 0x%x\r\n", gcali_result.gbias_after_cal);
	CAL_FATAL("gtx_q_dc_comp:0x%x\r\n", gcali_result.gtx_q_dc_comp);
	CAL_FATAL("gtx_i_dc_comp:0x%x\r\n", gcali_result.gtx_i_dc_comp);
	CAL_FATAL("gtx_i_gain_comp:0x%x\r\n", gcali_result.gtx_i_gain_comp);
	CAL_FATAL("gtx_q_gain_comp:0x%x\r\n", gcali_result.gtx_q_gain_comp);
	CAL_FATAL("gtx_phase_comp:0x%x\r\n", gcali_result.gtx_phase_comp);
	CAL_FATAL("gtx_phase_ty2:0x%x\r\n", gcali_result.gtx_phase_ty2);
	CAL_FATAL("gtx_ifilter_corner over: 0x%x\r\n", gcali_result.gtx_ifilter_corner);
	CAL_FATAL("gtx_qfilter_corner over: 0x%x\r\n", gcali_result.gtx_qfilter_corner);
	CAL_FATAL("const_iqcal_p over: 0x%x\r\n", gcali_result.const_iqcal_p);
	CAL_FATAL("g_rx_dc_gain_tab 0 over: 0x%x\r\n", gcali_result.g_rx_dc_gain_tab[0]);
	CAL_FATAL("g_rx_dc_gain_tab 1 over: 0x%x\r\n", gcali_result.g_rx_dc_gain_tab[1]);
	CAL_FATAL("g_rx_dc_gain_tab 2 over: 0x%x\r\n", gcali_result.g_rx_dc_gain_tab[2]);
	CAL_FATAL("g_rx_dc_gain_tab 3 over: 0x%x\r\n", gcali_result.g_rx_dc_gain_tab[3]);
	CAL_FATAL("g_rx_dc_gain_tab 4 over: 0x%x\r\n", gcali_result.g_rx_dc_gain_tab[4]);
	CAL_FATAL("g_rx_dc_gain_tab 5 over: 0x%x\r\n", gcali_result.g_rx_dc_gain_tab[5]);
	CAL_FATAL("g_rx_dc_gain_tab 6 over: 0x%x\r\n", gcali_result.g_rx_dc_gain_tab[6]);
	CAL_FATAL("g_rx_dc_gain_tab 7 over: 0x%x\r\n", gcali_result.g_rx_dc_gain_tab[7]);

	CAL_FATAL("grx_amp_err_wr:0x%03x\r\n", gcali_result.grx_amp_err_wr);
	CAL_FATAL("grx_phase_err_wr:0x%03x\r\n", gcali_result.grx_phase_err_wr);
	CAL_FATAL("**************************************\r\n");
}

void calibration_print_results(BK7011_CALI_RESULT *cali_result, int calibrate_time)
{
	int i, j;
	int tx_filter_corner_max, tx_filter_corner_min;
	int tx_filter_corner;
	BK7011_CALI_RESULT max;
	BK7011_CALI_RESULT min;

	tx_filter_corner_max = -1100 * BK_TX_DAC_COEF;
	tx_filter_corner_min = 1100 * BK_TX_DAC_COEF;

	max.gbias_after_cal = -1100 * BK_TX_DAC_COEF;
	min.gbias_after_cal = 1100 * BK_TX_DAC_COEF;
	max.gtx_ifilter_corner = -1100 * BK_TX_DAC_COEF;
	min.gtx_ifilter_corner = 1100 * BK_TX_DAC_COEF;
	max.gtx_qfilter_corner = -1100 * BK_TX_DAC_COEF;
	min.gtx_qfilter_corner = 1100 * BK_TX_DAC_COEF;
	max.gtx_i_dc_comp = -1100 * BK_TX_DAC_COEF;
	min.gtx_i_dc_comp = 1100 * BK_TX_DAC_COEF;
	max.gtx_q_dc_comp = -1100 * BK_TX_DAC_COEF;
	min.gtx_q_dc_comp = 1100 * BK_TX_DAC_COEF;
	max.gtx_i_gain_comp = -1100 * BK_TX_DAC_COEF;
	min.gtx_i_gain_comp = 1100 * BK_TX_DAC_COEF;
	max.gtx_q_gain_comp = -1100 * BK_TX_DAC_COEF;
	min.gtx_q_gain_comp = 1100 * BK_TX_DAC_COEF;
	max.gtx_phase_comp = -1100 * BK_TX_DAC_COEF;
	min.gtx_phase_comp = 1100 * BK_TX_DAC_COEF;
	max.gtx_phase_ty2 = -1100 * BK_TX_DAC_COEF;
	min.gtx_phase_ty2 = 1100 * BK_TX_DAC_COEF;
	max.rx_amp_err_rd = -1100 * BK_TX_DAC_COEF;
	min.rx_amp_err_rd = 1100 * BK_TX_DAC_COEF;
	max.rx_phase_err_rd = -1100 * BK_TX_DAC_COEF;
	min.rx_phase_err_rd = 1100 * BK_TX_DAC_COEF;
	max.rx_ty2_rd = -1100 * BK_TX_DAC_COEF;
	min.rx_ty2_rd = 1100 * BK_TX_DAC_COEF;

	CAL_TIM_PRT("i_dc_comp q_dc_comp iq_power i_gain_comp q_gain_comp phase_comp phase_ty2 ifilter_corner qfilter_corner\r\n");
	for (i = 0; i < calibrate_time; i++)
	{
		//bias_after_cal:
		if (max.gbias_after_cal < cali_result[i].gbias_after_cal)
		{
			max.gbias_after_cal = cali_result[i].gbias_after_cal;
		}
		if (min.gbias_after_cal > cali_result[i].gbias_after_cal)
		{
			min.gbias_after_cal = cali_result[i].gbias_after_cal;
		}

		//tx_ifilter_corner:
		if (max.gtx_ifilter_corner < cali_result[i].gtx_ifilter_corner)
		{
			max.gtx_ifilter_corner = cali_result[i].gtx_ifilter_corner;
		}
		if (min.gtx_ifilter_corner > cali_result[i].gtx_ifilter_corner)
		{
			min.gtx_ifilter_corner = cali_result[i].gtx_ifilter_corner;
		}

		//gtx_qfilter_corner:
		if (max.gtx_qfilter_corner < cali_result[i].gtx_qfilter_corner)
		{
			max.gtx_qfilter_corner = cali_result[i].gtx_qfilter_corner;
		}
		if (min.gtx_qfilter_corner > cali_result[i].gtx_qfilter_corner)
		{
			min.gtx_qfilter_corner = cali_result[i].gtx_qfilter_corner;
		}

		tx_filter_corner = cali_result[i].gtx_ifilter_corner - cali_result[i].gtx_qfilter_corner;
		if (tx_filter_corner_max < tx_filter_corner)
		{
			tx_filter_corner_max = tx_filter_corner;
		}
		if (tx_filter_corner_min > tx_filter_corner)
		{
			tx_filter_corner_min = tx_filter_corner;
		}

		//tx_i_dc_comp:
		if (max.gtx_i_dc_comp < cali_result[i].gtx_i_dc_comp)
		{
			max.gtx_i_dc_comp = cali_result[i].gtx_i_dc_comp;
		}
		if (min.gtx_i_dc_comp > cali_result[i].gtx_i_dc_comp)
		{
			min.gtx_i_dc_comp = cali_result[i].gtx_i_dc_comp;
		}

		//tx_q_dc_comp:
		if (max.gtx_q_dc_comp < cali_result[i].gtx_q_dc_comp)
		{
			max.gtx_q_dc_comp = cali_result[i].gtx_q_dc_comp;
		}
		if (min.gtx_q_dc_comp > cali_result[i].gtx_q_dc_comp)
		{
			min.gtx_q_dc_comp = cali_result[i].gtx_q_dc_comp;
		}

		//tx_i_gain_comp:
		if (max.gtx_i_gain_comp < cali_result[i].gtx_i_gain_comp)
		{
			max.gtx_i_gain_comp = cali_result[i].gtx_i_gain_comp;
		}
		if (min.gtx_i_gain_comp > cali_result[i].gtx_i_gain_comp)
		{
			min.gtx_i_gain_comp = cali_result[i].gtx_i_gain_comp;
		}

		//tx_q_gain_comp:
		if (max.gtx_q_gain_comp < cali_result[i].gtx_q_gain_comp)
		{
			max.gtx_q_gain_comp = cali_result[i].gtx_q_gain_comp;
		}
		if (min.gtx_q_gain_comp > cali_result[i].gtx_q_gain_comp)
		{
			min.gtx_q_gain_comp = cali_result[i].gtx_q_gain_comp;
		}

		//tx_phase_comp:
		if (max.gtx_phase_comp < cali_result[i].gtx_phase_comp)
		{
			max.gtx_phase_comp = cali_result[i].gtx_phase_comp;
		}
		if (min.gtx_phase_comp > cali_result[i].gtx_phase_comp)
		{
			min.gtx_phase_comp = cali_result[i].gtx_phase_comp;
		}

		//gtx_phase_ty2:
		if (max.gtx_phase_ty2 < cali_result[i].gtx_phase_ty2)
		{
			max.gtx_phase_ty2 = cali_result[i].gtx_phase_ty2;
		}
		if (min.gtx_phase_ty2 > cali_result[i].gtx_phase_ty2)
		{
			min.gtx_phase_ty2 = cali_result[i].gtx_phase_ty2;
		}

		//rx_amp_err_rd:
		if (max.rx_amp_err_rd < cali_result[i].rx_amp_err_rd)
		{
			max.rx_amp_err_rd = cali_result[i].rx_amp_err_rd;
		}
		if (min.rx_amp_err_rd > cali_result[i].rx_amp_err_rd)
		{
			min.rx_amp_err_rd = cali_result[i].rx_amp_err_rd;
		}

		//rx_phase_err_rd:
		if (max.rx_phase_err_rd < cali_result[i].rx_phase_err_rd)
		{
			max.rx_phase_err_rd = cali_result[i].rx_phase_err_rd;
		}
		if (min.rx_phase_err_rd > cali_result[i].rx_phase_err_rd)
		{
			min.rx_phase_err_rd = cali_result[i].rx_phase_err_rd;
		}

		//rx_ty2_rd:
		if (max.rx_ty2_rd < cali_result[i].rx_ty2_rd)
		{
			max.rx_ty2_rd = cali_result[i].rx_ty2_rd;
		}
		if (min.rx_ty2_rd > cali_result[i].rx_ty2_rd)
		{
			min.rx_ty2_rd = cali_result[i].rx_ty2_rd;
		}
		CAL_TIM_PRT("%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\r\n",
				  cali_result[i].gtx_i_dc_comp, cali_result[i].gtx_q_dc_comp, cali_result[i].const_iqcal_p,
				  cali_result[i].gtx_i_gain_comp, cali_result[i].gtx_q_gain_comp,
				  cali_result[i].gtx_phase_comp, cali_result[i].gtx_phase_ty2,
				  cali_result[i].gtx_ifilter_corner, cali_result[i].gtx_qfilter_corner);
	}

	CAL_TIM_PRT("\r\n");
	CAL_TIM_PRT("gtx_i_dc_comp: min = %d, max = %d, max-min = %d\r\n", min.gtx_i_dc_comp, max.gtx_i_dc_comp, max.gtx_i_dc_comp - min.gtx_i_dc_comp);
	CAL_TIM_PRT("gtx_q_dc_comp: min = %d, max = %d, max-min = %d\r\n", min.gtx_q_dc_comp, max.gtx_q_dc_comp, max.gtx_q_dc_comp - min.gtx_q_dc_comp);
	CAL_TIM_PRT("gtx_i_gain_comp: min = %d, max = %d, max-min = %d\r\n", min.gtx_i_gain_comp, max.gtx_i_gain_comp, max.gtx_i_gain_comp - min.gtx_i_gain_comp);
	CAL_TIM_PRT("gtx_q_gain_comp: min = %d, max = %d, max-min = %d\r\n", min.gtx_q_gain_comp, max.gtx_q_gain_comp, max.gtx_q_gain_comp - min.gtx_q_gain_comp);
	CAL_TIM_PRT("gtx_phase_comp: min = %d, max = %d, max-min = %d\r\n", min.gtx_phase_comp, max.gtx_phase_comp, max.gtx_phase_comp - min.gtx_phase_comp);
	CAL_TIM_PRT("gtx_phase_ty2: min = %d, max = %d, max-min = %d\r\n", min.gtx_phase_ty2, max.gtx_phase_ty2, max.gtx_phase_ty2 - min.gtx_phase_ty2);
	CAL_TIM_PRT("gtx_ifilter_corner: min = %d, max = %d, max-min = %d\r\n", min.gtx_ifilter_corner, max.gtx_ifilter_corner, max.gtx_ifilter_corner - min.gtx_ifilter_corner);
	CAL_TIM_PRT("gtx_qfilter_corner: min = %d, max = %d, max-min = %d\r\n", min.gtx_qfilter_corner, max.gtx_qfilter_corner, max.gtx_qfilter_corner - min.gtx_qfilter_corner);

	for (j = 0; j < 8; j++)
	{
		int iTemp;

		max.g_rx_dc_gain_tab[j] = -1100 * BK_TX_DAC_COEF;
		min.g_rx_dc_gain_tab[j] = 1100 * BK_TX_DAC_COEF;
		for (i = 0; i < calibrate_time; i++)
		{
			iTemp = cali_result[i].g_rx_dc_gain_tab[j];
			if (max.g_rx_dc_gain_tab[j] < (iTemp & 0x00FF))
			{
				max.g_rx_dc_gain_tab[j] = iTemp & 0x00FF;
			}
			if (min.g_rx_dc_gain_tab[j] > (iTemp & 0x00FF))
			{
				min.g_rx_dc_gain_tab[j] = iTemp & 0x00FF;
			}
		}
		CAL_TIM_PRT("g_rx_dc_gain_tab[%d].i_%ddb: min = %d, max = %d, max-min = %d\r\n", j, j * 6, min.g_rx_dc_gain_tab[j], max.g_rx_dc_gain_tab[j], max.g_rx_dc_gain_tab[j] - min.g_rx_dc_gain_tab[j]);

		max.g_rx_dc_gain_tab[j] = -1100 * BK_TX_DAC_COEF;
		min.g_rx_dc_gain_tab[j] = 1100 * BK_TX_DAC_COEF;
		for (i = 0; i < calibrate_time; i++)
		{
			iTemp = cali_result[i].g_rx_dc_gain_tab[j] >> 8;
			if (max.g_rx_dc_gain_tab[j] < (iTemp & 0x00FF))
			{
				max.g_rx_dc_gain_tab[j] = iTemp & 0x00FF;
			}
			if (min.g_rx_dc_gain_tab[j] > (iTemp & 0x00FF))
			{
				min.g_rx_dc_gain_tab[j] = iTemp & 0x00FF;
			}
		}
		CAL_TIM_PRT("g_rx_dc_gain_tab[%d].q_%ddb: min = %d, max = %d, max-min = %d\r\n", j, j * 6, min.g_rx_dc_gain_tab[j], max.g_rx_dc_gain_tab[j], max.g_rx_dc_gain_tab[j] - min.g_rx_dc_gain_tab[j]);

		max.g_rx_dc_gain_tab[j] = -1100 * BK_TX_DAC_COEF;
		min.g_rx_dc_gain_tab[j] = 1100 * BK_TX_DAC_COEF;
		for (i = 0; i < calibrate_time; i++)
		{
			iTemp = cali_result[i].g_rx_dc_gain_tab[j] >> 16;
			if (max.g_rx_dc_gain_tab[j] < (iTemp & 0x00FF))
			{
				max.g_rx_dc_gain_tab[j] = iTemp & 0x00FF;
			}
			if (min.g_rx_dc_gain_tab[j] > (iTemp & 0x00FF))
			{
				min.g_rx_dc_gain_tab[j] = iTemp & 0x00FF;
			}
		}
		CAL_TIM_PRT("g_rx_dc_gain_tab[%d].i_%ddb: min = %d, max = %d, max-min = %d\r\n", j, j * 6 + 3, min.g_rx_dc_gain_tab[j], max.g_rx_dc_gain_tab[j], max.g_rx_dc_gain_tab[j] - min.g_rx_dc_gain_tab[j]);

		max.g_rx_dc_gain_tab[j] = -1100 * BK_TX_DAC_COEF;
		min.g_rx_dc_gain_tab[j] = 1100 * BK_TX_DAC_COEF;
		for (i = 0; i < calibrate_time; i++)
		{
			iTemp = cali_result[i].g_rx_dc_gain_tab[j] >> 24;
			if (max.g_rx_dc_gain_tab[j] < (iTemp & 0x00FF))
			{
				max.g_rx_dc_gain_tab[j] = iTemp & 0x00FF;
			}
			if (min.g_rx_dc_gain_tab[j] > (iTemp & 0x00FF))
			{
				min.g_rx_dc_gain_tab[j] = iTemp & 0x00FF;
			}
		}
		CAL_TIM_PRT("g_rx_dc_gain_tab[%d].q_%ddb: min = %d, max = %d, max-min = %d\r\n", j, j * 6 + 3, min.g_rx_dc_gain_tab[j], max.g_rx_dc_gain_tab[j], max.g_rx_dc_gain_tab[j] - min.g_rx_dc_gain_tab[j]);
	}
}

void calibration_auto_test(unsigned long ul_calibrate_times)
{
	BK7011_CALI_RESULT *cali_results;
	uint32_t start, end;
	int index;

	if (ul_calibrate_times == 0)
	{
		ul_calibrate_times = 100;
	}

	cali_results = (BK7011_CALI_RESULT *)malloc(ul_calibrate_times * sizeof(BK7011_CALI_RESULT));
	if (NULL == cali_results)
	{
		CAL_FATAL("malloc(%d*sizeof(%d)) failed\r\n", ul_calibrate_times, sizeof(BK7011_CALI_RESULT));
		return;
	}

	CAL_FATAL("\r\n***********************************************************************\r\n"
			  "calibration_auto_test: \r\n");
	start = rtos_get_time();
	for (index=0; index<ul_calibrate_times; index++)
	{
		CAL_FATAL("%dth:\r\n", index);
		calibration_main();

		rwnx_cal_read_current_cal_result(cali_results + index);
	}
	end = rtos_get_time();
	calibration_print_results(cali_results, ul_calibrate_times);
	CAL_FATAL("***********************************************************************\r\n");
	CAL_FATAL("tick total=%d,avg=%d\n", end - start, (end - start)/ul_calibrate_times);
	free(cali_results);
	(void)end;
	(void)start;
}

void rwnx_cal_set_lpfcap_iq(UINT32 lpfcap_i, UINT32 lpfcap_q)
{
	BK7238_TRX_RAM.REG0x6.bits.lpfcapcalq50 = lpfcap_q & 0x3F;
	BK7238_TRX_RAM.REG0x7.bits.lpfcapcalq = (lpfcap_q >> 6) & 0x3;
	BK7238_TRX_RAM.REG0x6.bits.lpfcapcali50 = lpfcap_i & 0x3F;
	BK7238_TRX_RAM.REG0x7.bits.lpfcapcali = (lpfcap_i >> 6) & 0x3;
	CAL_WR_TRXREGS(0x6);
	CAL_WR_TRXREGS(0x7);
	CAL_TIM_PRT("[%d]v=0x%x,0x%x ram=0x%x,0x%x reg=0x%x,0x%x\n", __LINE__, lpfcap_i, lpfcap_q, BK7238_TRX_RAM.REG0x6.bits.lpfcapcali50, BK7238_TRX_RAM.REG0x6.bits.lpfcapcalq50, BK7238_TRX_REG.REG0x6->bits.lpfcapcali50, BK7238_TRX_REG.REG0x6->bits.lpfcapcalq50);
}

#if CFG_SUPPORT_MANUAL_CALI
static UINT32 rwnx_cal_translate_tx_rate(UINT32 rate)
{
	UINT32 param;

	switch(rate)
	{
	case 0 :
		param = 1;
		break;  // 1Mbps
	case 1 :
		param = 2;
		break;  // 2Mbps
	case 2 :
		param = 5;
		break;	// 5.5Mbps
	case 3:
		param = 11;
		break;	// 11Mbps
	case 4:
		param = 6;
		break;	// 6Mbps
	case 5 :
		param = 9;
		break;	// 9Mbps
	case 6:
		param = 12;
		break;	// 12Mbps
	case 7:
		param = 18;
		break;	// 18Mbps
	case 8:
		param = 24;
		break;	// 24Mbps
	case 9:
		param = 36;
		break;	// 36Mbps
	case 10:
		param = 48;
		break;	// 48Mbps
	case 11:
		param = 54;
		break;	// 54Mbps
	default:
		param = rate;
		break;	// 54Mbps
	}

	return param;
}

///__maybe_unused static UINT32 rwnx_cal_translate_tx_rate_for_n(UINT32 rate, UINT32 bandwidth);
static UINT32 rwnx_cal_translate_tx_rate_for_n(UINT32 rate, UINT32 bandwidth)
{
	UINT32 param;

	switch(rate)
	{
	case 128 :
	case 129 :
	case 130 :
	case 131 :
	case 132 :
	case 133 :
		param = rate - 123;
		break;	// MCS0-5 the same rate indx as 9M to 36M

	case 134:
	case 135:
		if(bandwidth == PHY_CHNL_BW_20)
			param = 11;  // MCS6-7the same rate indx as to 54M  - band:20M
		else
			param = 12;  // MCS6-7the same rate indx as to 135M - band:40M
		break;

	default:
		param = rate;
		break;
	}

	return param;
}
#endif

//static INT32 cur_rate;
void rwnx_cal_set_txpwr_by_rate(INT32 rate, UINT32 test_mode)
{
#if CFG_SUPPORT_MANUAL_CALI	 
	UINT32 ret;
	UINT32 pwr_gain;

	struct phy_channel_info info;
	UINT32 channel, bandwidth;	// PHY_CHNL_BW_20,  PHY_CHNL_BW_40:

	phy_get_channel(&info, 0);
	bandwidth = (info.info1 >> 8) & 0xff;

	channel = (((info.info2 & 0xffff) - 2400) - 7)/5;
	if(channel > 14)
		channel = 14;

	if(!manual_cal_get_txpwr(rwnx_cal_translate_tx_rate(rate),
		channel, bandwidth, &pwr_gain))
	{
		// unable get txpwr from manual cal
		return;
	}

	if (test_mode == 0)
	{
		ret = manual_cal_get_pwr_idx_shift(rate, bandwidth, &pwr_gain);
	}
	else
	{
		ret = 2;
		if((bandwidth == PHY_CHNL_BW_20) && (rate <= 3))
		{
			ret = 1;
		}
		//pwr_gain += 7; //cunliang20221023: power gain + 7 for FCC
		if (channel == 13)
		{
			manual_cal_get_pwr_idx_shift_fcc(rate, bandwidth, &pwr_gain);
		}
	}
	os_null_printf("txpwr info- r:%d, c:%d, b:%d -- idx1:%d, idx2: %d\r\n",
			rate, channel, bandwidth, pwr_gain, ret);
	if(!ret ){
		// unable get txpwr from manual cal
		return;
	} else if(ret == 1) {
		rwnx_cal_set_txpwr(pwr_gain, EVM_DEFUALT_B_RATE);
	} else if(ret == 2) {
		rwnx_cal_set_txpwr(pwr_gain, EVM_DEFUALT_RATE);
	}

	if(test_mode)
	{
		BK7238_TRX_REG.REG0x3->bits.ctune_mixer = 0;
		//BK7238_TRX_REG.REG0xA->bits.Dvb = 0;
		BK7238_RC_REG.REG0x5A->bits.TXCALCAPI = 0xFF;
		BK7238_RC_REG.REG0x5B->bits.TXCALCAPQ = 0xFF;
		if ((test_mode == 2) && (ret == 2))
		{
			/* -t 1 and -y parameter */
			BK7238_TRX_REG.REG0xC->value = 0x49A63FAC;
			bk7011_set_second_pregain(0x188);
		}
		if ((rate <= 3) && (channel == 14))
		{
			BK7238_RC_REG.REG0x5A->bits.TXCALCAPI = 0x7f;
			BK7238_RC_REG.REG0x5B->bits.TXCALCAPQ = 0x7f;
			REG_WRITE((REG_MDM_CFG_BASE_ADDR + 0xC00 * 4), REG_READ(REG_MDM_CFG_BASE_ADDR + 0xC00 * 4) | 0x1);
			REG_WRITE((REG_MDM_CFG_BASE_ADDR + 0xC0C * 4), REG_READ(REG_MDM_CFG_BASE_ADDR + 0xC0C * 4) & (~0x1));
		}
		if (ret == 1)
		{
			UINT32 mdm_value = REG_READ(REG_MDM_CFG_BASE_ADDR + 0xC00 * 4);
			BK7238_TRX_REG.REG0xB->bits.padCd = 0xF;  //cunliang20230209 avoid spur in SRRC
			while(BK7238_RC_REG.REG0x1->value & (0x1 << 0xB));
			BK7238_TRX_REG.REG0x7->bits.txif_2rd_b = 0;
			while(BK7238_RC_REG.REG0x1->value & (0x1 << 0x7));
			mdm_value = mdm_value & (~(0x3 << 10));
			REG_WRITE((REG_MDM_CFG_BASE_ADDR + 0xC00 * 4), mdm_value | (0x1 << 10));
			if (channel == 12)
			{
				//cunliang20230210: srrc 11b channel 12 spur
				BK7238_TRX_REG.REG0xC->bits.pamapen = 0;
				while(BK7238_RC_REG.REG0x1->value & (0x1 << 0xC));
				BK7238_TRX_REG.REG0xC->bits.Dibias = 0x9;
				while(BK7238_RC_REG.REG0x1->value & (0x1 << 0xC));
				BK7238_TRX_REG.REG0xA->bits.Dia = 0xF;
				while(BK7238_RC_REG.REG0x1->value & (0x1 << 0xA));
				bk7011_set_second_pregain(0x2AB);
			}
		}
	}
	else if (rate <= 1)
	{
		// just for 11b_1Mbps/11b_2Mbps
		BK7238_RC_REG.REG0x5A->bits.TXCALCAPI = 0x7f;
		BK7238_RC_REG.REG0x5B->bits.TXCALCAPQ = 0xff;
	}
	else if (rate <= 3)
	{
		// just for 11b_5.5Mbps/11b_11Mbps
		BK7238_RC_REG.REG0x5A->bits.TXCALCAPI = 0xff;
		BK7238_RC_REG.REG0x5B->bits.TXCALCAPQ = 0xff;
	}
	else
	{
		// restore iq for 11g/11n
		extern UINT32 g_lpf_cal_i;
		extern UINT32 g_lpf_cal_q;
		BK7238_RC_REG.REG0x5A->bits.TXCALCAPI = g_lpf_cal_i;
		BK7238_RC_REG.REG0x5B->bits.TXCALCAPQ = g_lpf_cal_q;
	}
#endif
}

UINT32 rwnx_setting_for_single_rate(INT32 rate)
{
	// qunshan20210405 set filter like none-signal mode
	if (!get_ate_mode_state())
	{
		return 0;
	}
	if (rate < 0)
	{
		// restore iq for 11g/11n
		extern UINT32 g_lpf_cal_i;
		extern UINT32 g_lpf_cal_q;
		BK7238_RC_REG.REG0x5A->bits.TXCALCAPI = g_lpf_cal_i;
		BK7238_RC_REG.REG0x5B->bits.TXCALCAPQ = g_lpf_cal_q;
	}
	else if ((gtest_mode) && ((rate <= 4) || (rate == 128)))
	{
		// just for 11b/11g_6Mbps/MCS0
		BK7238_RC_REG.REG0x5A->bits.TXCALCAPI = 0xff;
		BK7238_RC_REG.REG0x5B->bits.TXCALCAPQ = 0xff;
	}
	else if (rate <= 1)
	{
		// just for 11b_1Mbps/11b_2Mbps
		BK7238_RC_REG.REG0x5A->bits.TXCALCAPI = 0x7f;
		BK7238_RC_REG.REG0x5B->bits.TXCALCAPQ = 0xff;
	}
	else if (rate <= 3)
	{
		// just for 11b_5.5Mbps/11b_11Mbps
		BK7238_RC_REG.REG0x5A->bits.TXCALCAPI = 0xff;
		BK7238_RC_REG.REG0x5B->bits.TXCALCAPQ = 0xff;
	}
	else
	{
		// restore iq for 11g/11n
		extern UINT32 g_lpf_cal_i;
		extern UINT32 g_lpf_cal_q;
		BK7238_RC_REG.REG0x5A->bits.TXCALCAPI = g_lpf_cal_i;
		BK7238_RC_REG.REG0x5B->bits.TXCALCAPQ = g_lpf_cal_q;
	}

	return 0;
}

uint32_t ble_cal_get_txpwr(uint8_t idx)
{
	const PWR_REGS *pcfg;
	int16_t pwr_idx = (int16_t)idx + g_temp_pwr_current.shift_ble;

	pwr_idx += TPC_PAMAP_TAB_BLE_SHIFT;

	if (pwr_idx >= TCP_PAMAP_TAB_BLE_LEN) {
		pwr_idx = TCP_PAMAP_TAB_BLE_LEN - 1;
	} else if (pwr_idx < 0) {
		pwr_idx = 0;
	}

	pcfg = cfg_power_table + pwr_idx;

	return (PWR_GAIN_BASE_BLE | pcfg->pregain);
}

extern void tpc_init(void);
extern void tpc_deinit(void);
UINT32 rwnx_tpc_pwr_idx_translate(UINT32 pwr_gain, UINT32 rate, UINT32 print_log)
{
	INT16 idx = TCP_PAMAP_TAB_B_LEN - 1;
	INT16 shift;
	INT16 idx_max;

	if(rate == EVM_DEFUALT_B_RATE) {
	// for b
		idx_max = TCP_PAMAP_TAB_B_LEN;
		shift = g_temp_pwr_current.shift + TPC_PAMAP_TAB_B_SHIFT;
	} else if(rate == EVM_DEFUALT_RATE) {
	// for g
		idx_max = TCP_PAMAP_TAB_G_LEN;
		shift = g_temp_pwr_current.shift_g + TPC_PAMAP_TAB_G_SHIFT;
	} else {
		os_printf("no support :%d\r\n", rate);
		return idx;
	}

	idx = pwr_gain + shift;

	if(idx >= idx_max) {
		idx = idx_max - 1;
	} else if (idx < 0)
		idx = 0;

#if CFG_USE_TEMPERATURE_DETECT
	g_temp_pwr_current.idx = idx;
#endif

	if (print_log)
	{
		os_printf("translate idx1:%d, td_shift:%d, b/g:%d --- idx2:%d\r\n", pwr_gain, 
			shift, rate, idx);
	}

	return idx;
}

UINT32 rwnx_tpc_get_pwridx_by_rate(UINT32 rate, UINT32 print_log, UINT32 ex_shift)
{
	UINT32 ret, ret_bak;
	UINT32 pwr_gain;
	UINT32 pwr_gain_base = 0;
	const PWR_REGS *pcfg;
	static UINT32 last_ret = 0;

	struct phy_channel_info info;
	UINT32 channel, bandwidth;	// PHY_CHNL_BW_20,  PHY_CHNL_BW_40:

	phy_get_channel(&info, 0);
	bandwidth = (info.info1 >> 8) & 0xff;
	if(rate <= 128)
		bandwidth = 0;

	channel = (((info.info2 & 0xffff) - 2400) - 7)/5;

	if(channel > 14)
		channel = 14;

	if(manual_cal_get_txpwr(rwnx_cal_translate_tx_rate(rate),
		channel, bandwidth, &pwr_gain) == 0)
	{
		os_printf("unable get txpwr %d, %d, %d\r\n", rate, channel, bandwidth);
		return 0;
	}
	
	pwr_gain += pwr_gain_shift_fcc;
	ret_bak = ret = manual_cal_get_pwr_idx_shift(rate, bandwidth, &pwr_gain);

	if(ret == 1) {
		//pwr_gain = pwr_gain + ex_shift;
		if ((tpc_pwr_gain_11b < TCP_PAMAP_TAB_B_LEN) && get_ate_mode_state())  {
			pwr_gain = tpc_pwr_gain_11b;
		}
		ret = rwnx_tpc_pwr_idx_translate(pwr_gain, EVM_DEFUALT_B_RATE, 0);
		pwr_gain_base = PWR_GAIN_BASE_B;
		pcfg = cfg_power_table + ret;
	} else if(ret == 2) {
		//pwr_gain = pwr_gain + ex_shift;
		if ((tpc_pwr_gain_11g < TCP_PAMAP_TAB_G_LEN) && get_ate_mode_state())  {
			pwr_gain = tpc_pwr_gain_11g;
		}
		ret = rwnx_tpc_pwr_idx_translate(pwr_gain, EVM_DEFUALT_RATE, 0);
		pwr_gain_base = PWR_GAIN_BASE_G;
		pcfg = cfg_power_table + ret;
	} else {
		os_printf("unable get txpwr shift %d, %d, %d\r\n", rate, channel, bandwidth);
		return 0;
	}

	if (last_ret != ret || print_log)
	{
		INT16 shift = g_temp_pwr_current.shift;
		if(ret_bak == 2) {
			shift = g_temp_pwr_current.shift_g;
		}

		CAL_PRT("tpc info r:%d, c:%d, b:%d -- idx:%d+t(%d)=%d, pwr_gain:%08x\r\n",
			rate, channel, bandwidth, pwr_gain, shift, ret, pwr_gain_base + pcfg->pregain);

		(void)shift;
	}
	last_ret = ret;

	return pwr_gain_base + pcfg->pregain;
}

void rwnx_use_tpc_set_pwr(void)
{
	#if CFG_SUPPORT_TPC_PA_MAP
	gcali_context.is_tpc_used = 1;
	#endif
}

void rwnx_no_use_tpc_set_pwr(void)
{
	#if CFG_SUPPORT_TPC_PA_MAP
	gcali_context.is_tpc_used = 0;
	#endif
}

UINT32 rwnx_is_tpc_bit_on(void)
{
	return (gcali_context.is_tpc_used == 1)? 1: 0;
}

UINT32 rwnx_sys_is_enable_hw_tpc(void)
{
	UINT32 mac_phy_bypass = 0;

	sddev_control(MPB_DEV_NAME, MCMD_IS_BYPASS_MAC_EN, &mac_phy_bypass);

	return mac_phy_bypass ? 0 : 1;
}

void rwnx_tpc_pa_map_init(void)
{
	rwnx_use_tpc_set_pwr();

	BK7238_TRX_RAM.REG0xC.bits.pamapen = 1;
	CAL_WR_TRXREGS(0xC);
}

void rwnx_cal_initial_calibration(void)
{
	rwnx_cal_set_txpwr(93, EVM_DEFUALT_RATE);
	tpc_pwr_gain_11b = 0xFF;
	tpc_pwr_gain_11g = 0xFF;

	rwnx_tpc_pa_map_init();
}

void rwnx_cal_set_reg_adda_ldo(UINT32 val)
{
//	os_printf("set_reg_adda_ldo:%d \r\n", val);
	
	val = val & 0x3;

	BK7238_TRX_RAM.REG0x12.bits.ldoadda = val;
	CAL_WR_TRXREGS(0x12);
}

void rwnx_cal_en_extra_txpa(void)
{
#if CFG_BK7238_NON_SIGNALING_OPTIMIZE
	BK7238_TRX_RAM.REG0x10.value = BK7238_TRX_REG.REG0xD->value;
	BK7238_TRX_RAM.REG0x10.bits.entxfebias = 0;
	CAL_WR_TRXREGS(0x10);
#endif
}

void rwnx_cal_dis_extra_txpa(void)
{
#if CFG_BK7238_NON_SIGNALING_OPTIMIZE
	BK7238_TRX_RAM.REG0x10.value = BK7238_TRX_ROM[0x10];
	CAL_WR_TRXREGS(0x10);
#endif
}

void rwnx_cal_set_anabuf(int tx_mode)
{
#if CFG_BK7238_WORKAROUND
	if (tx_mode)
	{
        /* cunliang20211214: temp code for EVB, recover sctrl_0x19<10>=0 */
        sctrl_analog_set(SCTRL_ANALOG_CTRL3, sctrl_analog_get(SCTRL_ANALOG_CTRL3) & ~ANALOG_BUF_SEL_RX_BIT);
	}
	else
	{
        /* cunliang20211214: temp code for EVB, set sctrl_0x19<10>=1 */
        sctrl_analog_set(SCTRL_ANALOG_CTRL3, sctrl_analog_get(SCTRL_ANALOG_CTRL3) | ANALOG_BUF_SEL_RX_BIT);
	}
#endif
}

void rwnx_cal_set_pacapsw(int tx_mode)
{
#if CFG_BK7238_NON_SIGNALING_OPTIMIZE
	if (tx_mode)
	{
		/* wangjiang20211026: TRX_C<30>=1 when TX */
		BK7238_TRX_RAM.REG0xC.bits.pacapsw = 1;
		CAL_WR_TRXREGS(0xC);
	}
	else
	{
		/* wangjiang20211026: TRX_C<30>=0 when RX */
		BK7238_TRX_RAM.REG0xC.bits.pacapsw = 0;
		CAL_WR_TRXREGS(0xC);
	}
	rwnx_cal_set_anabuf(tx_mode);
#endif
}

void rwnx_cal_set_txif_2rd(uint8_t txif_2rd_b, uint8_t txif_2rd_g)
{
#if CFG_BK7238_WORKAROUND
	if (get_ate_mode_state()) {
		BK7238_TRX_RAM.REG0x7.bits.txif_2rd_b = txif_2rd_b;
		BK7238_TRX_RAM.REG0x7.bits.txif_2rd_g = txif_2rd_g;
		CAL_WR_TRXREGS(0x7);
	}
#endif
}

void rwnx_cal_set_bw_i2v(int enable)
{
}

void rwnx_cal_en_rx_filter_offset(void)
{
	if (gcali_result.gtx_qfilter_corner+FILTER_CORNER_RX_SHIFT > 0xFF)
	{
		BK7238_RC_RAM.REG0x5B.bits.RXCALCAPQ = 0xFF;
	}
	else
	{
		BK7238_RC_RAM.REG0x5B.bits.RXCALCAPQ = gcali_result.gtx_qfilter_corner+FILTER_CORNER_RX_SHIFT;
	}
	if (gcali_result.gtx_ifilter_corner+FILTER_CORNER_RX_SHIFT > 0xFF)
	{
		BK7238_RC_RAM.REG0x5A.bits.RXCALCAPI = 0xFF;
	}
	else
	{
		BK7238_RC_RAM.REG0x5A.bits.RXCALCAPI = gcali_result.gtx_ifilter_corner+FILTER_CORNER_RX_SHIFT;
	}
	BK7238_RC_REG.REG0x5A->value = BK7238_RC_RAM.REG0x5A.value;
	BK7238_RC_REG.REG0x5B->value = BK7238_RC_RAM.REG0x5B.value;
}

void rwnx_cal_dis_rx_filter_offset(void)
{
	BK7238_RC_RAM.REG0x5B.bits.RXCALCAPQ = gcali_result.gtx_qfilter_corner;
	BK7238_RC_RAM.REG0x5A.bits.RXCALCAPI = gcali_result.gtx_ifilter_corner;
	BK7238_RC_REG.REG0x5A->value = BK7238_RC_RAM.REG0x5A.value;
	BK7238_RC_REG.REG0x5B->value = BK7238_RC_RAM.REG0x5B.value;
}

void rwnx_cal_set_reg_rx_ldo(void)
{
	BK7238_TRX_RAM.REG0x9.bits.vsrxlnaldo10 = 0x3;
	CAL_WR_TRXREGS(0x9);
}

void rwnx_cal_set_40M_extra_setting(UINT8 val)
{
	if (1==val)
	{
		BK7238_TRX_RAM.REG0xF.bits.clkadc_sel = 1;
		CAL_WR_TRXREGS(0xF);
	}
	else
	{
		BK7238_TRX_RAM.REG0xF.bits.clkadc_sel = 0;
		CAL_WR_TRXREGS(0xF);
	}
}

void rwnx_cal_set_40M_setting(void)
{
	BK7238_TRX_RAM.REG0x12.bits.fictrl30 = 3;
	CAL_WR_TRXREGS(0x12);

	BK7238_TRX_RAM.REG0xD.bits.lpfrxbw = 1;
	BK7238_TRX_RAM.REG0xD.bits.lpftxbw = 1;
	CAL_WR_TRXREGS(0xD);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;

	BK7238_TRX_RAM.REG0xE.bits.lpfrxbw = 1;
	BK7238_TRX_RAM.REG0xE.bits.lpftxbw = 1;
	CAL_WR_TRXREGS(0xE);

	BK7238_TRX_RAM.REG0x10.bits.lpfrxbw = 1;
	BK7238_TRX_RAM.REG0x10.bits.lpftxbw = 1;
	CAL_WR_TRXREGS(0x10);

	BK7238_TRX_RAM.REG0xF.bits.clkdac_sel = 1;
	BK7238_TRX_RAM.REG0xF.bits.clkadc_sel = 1;
	CAL_WR_TRXREGS(0xF);
}

void rwnx_cal_set_20M_setting(void)
{
	BK7238_TRX_RAM.REG0x12.bits.fictrl30 = 3;
	CAL_WR_TRXREGS(0x12);

	BK7238_TRX_RAM.REG0xD.bits.lpfrxbw = 0;
	BK7238_TRX_RAM.REG0xD.bits.lpftxbw = 0;
	CAL_WR_TRXREGS(0xD);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;

	BK7238_TRX_RAM.REG0xE.bits.lpfrxbw = 0;
	BK7238_TRX_RAM.REG0xE.bits.lpftxbw = 0;
	CAL_WR_TRXREGS(0xE);

	BK7238_TRX_RAM.REG0x10.bits.lpfrxbw = 0;
	BK7238_TRX_RAM.REG0x10.bits.lpftxbw = 0;
	CAL_WR_TRXREGS(0x10);

	// cunliang20210512 keep TRX_F<1>=1 to fix mask burst at 80MHz issue
	if (get_ate_mode_state())
	{
		BK7238_TRX_RAM.REG0xF.bits.clkdac_sel = 1;
	}
	else
	{
		BK7238_TRX_RAM.REG0xF.bits.clkdac_sel = 0;
	}
	BK7238_TRX_RAM.REG0xF.bits.clkadc_sel = 0;
	CAL_WR_TRXREGS(0xF);
}

#if CFG_SUPPORT_MANUAL_CALI
void rwnx_cal_set_txpwr(UINT32 pwr_gain, UINT32 grate)
{
	const PWR_REGS *pcfg;
	UINT32 pwr_gain_base = 0;
	UINT32 pwr_gain_orig = pwr_gain;
	INT16 temp_shift = 0;
	INT16 rate_shift = 0;

	g_temp_pwr_current.idx = pwr_gain;
	g_temp_pwr_current.mode = grate;
	
#if CFG_USE_TEMPERATURE_DETECT
	temp_shift = g_temp_pwr_current.shift;

	if(g_temp_pwr_current.mode == EVM_DEFUALT_RATE)
		temp_shift = g_temp_pwr_current.shift_g;

#ifdef ATE_PRINT_DEBUG
	os_printf("-----pwr_gain:%d, rate=%d, g_idx:%d, shift_b:%d, shift_g:%d\n",
	pwr_gain,
	grate,
	g_temp_pwr_current.idx,
	g_temp_pwr_current.shift,
	g_temp_pwr_current.shift_g);
#endif

	pwr_gain = g_temp_pwr_current.idx + temp_shift;

#endif // CFG_USE_TEMPERATURE_DETECT

	if (gtest_mode)
	{
		pwr_gain += pwr_gain_shift_fcc;
	}

	if(grate == EVM_DEFUALT_B_RATE) {
	// for b
		if(get_ate_mode_state()) {
			tpc_pwr_gain_11b = g_temp_pwr_current.idx;
		}
		rate_shift = TPC_PAMAP_TAB_B_SHIFT;
		pwr_gain += TPC_PAMAP_TAB_B_SHIFT;
		if ((INT32)pwr_gain < 0)
		{
			//avoid negative overflow
			pwr_gain = 0;
			g_temp_pwr_current.idx = pwr_gain;
		}
		else if (pwr_gain > TCP_PAMAP_TAB_B_LEN - 1)
		{
			pwr_gain = TCP_PAMAP_TAB_B_LEN - 1;
			g_temp_pwr_current.idx = pwr_gain;
		}
		pcfg = cfg_power_table + pwr_gain;
		pwr_gain_base = PWR_GAIN_BASE_B;
	} else if(grate == EVM_DEFUALT_RATE) {
	// for g
		if(get_ate_mode_state()) {
			tpc_pwr_gain_11g = g_temp_pwr_current.idx;
		}
		rate_shift = TPC_PAMAP_TAB_G_SHIFT;
		pwr_gain += TPC_PAMAP_TAB_G_SHIFT;
		if ((INT32)pwr_gain < 0)
		{
			//avoid negative overflow
			pwr_gain = 0;
			g_temp_pwr_current.idx = pwr_gain;
		}
		else if (pwr_gain > TCP_PAMAP_TAB_G_LEN - 1)
		{
			pwr_gain = TCP_PAMAP_TAB_G_LEN - 1;
			g_temp_pwr_current.idx = pwr_gain;
		}
		pcfg = cfg_power_table + pwr_gain;
		pwr_gain_base = PWR_GAIN_BASE_G;
	} else {
		os_printf("set_txpwr unknow rate:%d \r\n", grate);
		return;
	}

	if(get_ate_mode_state()) {
#ifdef ATE_PRINT_DEBUG
		os_printf("idx:%02d,r:%03d- pg:0x%02x, %01x, %01x\r\n", pwr_gain, grate, pcfg->pregain);
		os_printf("Xtal C: %d\r\n", manual_cal_get_xtal());
#else
		os_printf("idx:%02d=orig_idx(%d)-temp_shift(%d)-rate_shift(%d)\r\n", pwr_gain, pwr_gain_orig, temp_shift, rate_shift);
#endif

		//set UPD_RATE flag since tpc_pwr_gain change
		rwm_mgmt_update_rate();
	}

	power_save_wake_rf_if_in_sleep();

	bk7011_set_power_gain(pwr_gain_base | pcfg->pregain);

	os_null_printf("%s:%d pregain=0x%x\r\n", __FUNCTION__, __LINE__, pcfg->pregain);
	power_save_check_clr_rf_prevent_flag();
	g_pwr_current.idx = pwr_gain;
	g_pwr_current.mode = grate;
}

#if CFG_USE_TEMPERATURE_DETECT
void rwnx_cal_set_txpwr_by_tmpdetect(INT16 shift_b, INT16 shift_g, INT16 shift_ble)
{
	UINT32 should_do = 0;

	if(g_temp_pwr_current.shift != shift_b)
	{
		g_temp_pwr_current.shift = shift_b;
		should_do = 1;
	}

	if(g_temp_pwr_current.shift_g!= shift_g)
	{
		g_temp_pwr_current.shift_g = shift_g;
		should_do = 1;
	}

	if(g_temp_pwr_current.shift_ble != shift_ble)
	{
		g_temp_pwr_current.shift_ble = shift_ble;
		should_do = 1;
	}

	if( should_do)
	{
#ifdef ATE_PRINT_DEBUG
		os_printf("td set pwr: shift_b:%d, shift_g:%d, shift_ble:%d rate:%d\r\n",
			g_temp_pwr_current.shift,
			g_temp_pwr_current.shift_g,
			g_temp_pwr_current.shift_ble,
			g_temp_pwr_current.mode);
#endif

		if (rwnx_is_tpc_bit_on() == 0)
		{
			rwnx_cal_set_txpwr(g_temp_pwr_current.idx, g_temp_pwr_current.mode);
		}
	}
}
#endif  // CFG_USE_TEMPERATURE_DETECT

void rwnx_cal_set_reg_mod_pa(UINT16 reg_mod, UINT16 reg_pa)
{
}

void rwnx_cal_recover_txpwr_for_wifi(void)
{
	if(gcali_context.is_tpc_used)
	{
		rwnx_use_tpc_set_pwr();
	}
	else
	{
		rwnx_cal_set_txpwr(g_pwr_current.idx, g_pwr_current.mode);
	}
}

#endif

#if CFG_USE_TEMPERATURE_DETECT
void rwnx_cal_do_temp_detect(UINT16 cur_val, UINT16 thre, UINT16 *last)
{
	TMP_PWR_PTR tmp_pwr_ptr;

	if (cur_val == 0)
	{
		/* 0 is invalid, but saradc may return 0 in power save mode */
		return;
	}
	tmp_pwr_ptr = manual_cal_set_tmp_pwr(cur_val, thre, last);
	if(tmp_pwr_ptr)
	{
		manual_cal_do_xtal_temp_delta_set(tmp_pwr_ptr->xtal_c_dlta);
		manual_cal_do_xtal_cali(cur_val, 0, 0, 0);

		rwnx_cal_set_txpwr_by_tmpdetect((INT16)tmp_pwr_ptr->p_index_delta, (INT16)tmp_pwr_ptr->p_index_delta_g, (INT16)tmp_pwr_ptr->p_index_delta_ble);

		//set UPD_RATE flag since temprature change
		rwm_mgmt_update_rate();
	}
}
#endif // CFG_USE_TEMPERATURE_DETECT

void rwnx_tx_cal_save_cal_result(void)
{
	BK7238_RC_RAM.REG0x4F.bits.TXIDCCOMP = gcali_result.gtx_i_dc_comp;
	BK7238_RC_RAM.REG0x4F.bits.TXQDCCOMP = gcali_result.gtx_q_dc_comp;

	BK7238_RC_RAM.REG0x50.bits.TXIGAINCOMP = gcali_result.gtx_i_gain_comp;
	BK7238_RC_RAM.REG0x50.bits.TXQGAINCOMP = gcali_result.gtx_q_gain_comp;

	BK7238_TRX_RAM.REG0x6.bits.lpfcapcalq50 = gcali_result.gtx_qfilter_corner & 0x3F;
	BK7238_TRX_RAM.REG0x7.bits.lpfcapcalq = (gcali_result.gtx_qfilter_corner >> 6) & 0x3;
	BK7238_TRX_RAM.REG0x6.bits.lpfcapcali50 = gcali_result.gtx_ifilter_corner & 0x3F;
	BK7238_TRX_RAM.REG0x7.bits.lpfcapcali = (gcali_result.gtx_ifilter_corner >> 6) & 0x3;

	BK7238_RC_RAM.REG0x51.bits.TXPHASECOMP = gcali_result.gtx_phase_comp;
	BK7238_RC_RAM.REG0x51.bits.TXTY2 = gcali_result.gtx_phase_ty2;

	BK7238_RC_RAM.REG0x5A.bits.TXCALCAPI = gcali_result.gtx_ifilter_corner;
	BK7238_RC_RAM.REG0x5A.bits.STANDBYCALCAPI = gcali_result.gtx_ifilter_corner;
	if (gcali_result.gtx_ifilter_corner+FILTER_CORNER_RX_SHIFT > 0xFF)
	{
		BK7238_RC_RAM.REG0x5A.bits.RXCALCAPI = 0xFF;
	}
	else
	{
		BK7238_RC_RAM.REG0x5A.bits.RXCALCAPI = gcali_result.gtx_ifilter_corner+FILTER_CORNER_RX_SHIFT;
	}

	BK7238_RC_RAM.REG0x5B.bits.STANDBYCALCAPQ = gcali_result.gtx_qfilter_corner;
	BK7238_RC_RAM.REG0x5B.bits.TXCALCAPQ = gcali_result.gtx_qfilter_corner;
	if (gcali_result.gtx_qfilter_corner+FILTER_CORNER_RX_SHIFT > 0xFF)
	{
		BK7238_RC_RAM.REG0x5B.bits.RXCALCAPQ = 0xFF;
	}
	else
	{
		BK7238_RC_RAM.REG0x5B.bits.RXCALCAPQ = gcali_result.gtx_qfilter_corner+FILTER_CORNER_RX_SHIFT;
	}
}

void rwnx_rx_cal_save_cal_result(void)
{
	BK7238_TRX_RAM.REG0x14.value = gcali_result.g_rx_dc_gain_tab[0];
	BK7238_TRX_RAM.REG0x15.value = gcali_result.g_rx_dc_gain_tab[1];
	BK7238_TRX_RAM.REG0x16.value = gcali_result.g_rx_dc_gain_tab[2];
	BK7238_TRX_RAM.REG0x17.value = gcali_result.g_rx_dc_gain_tab[3];
	BK7238_TRX_RAM.REG0x18.value = gcali_result.g_rx_dc_gain_tab[4];
	BK7238_TRX_RAM.REG0x19.value = gcali_result.g_rx_dc_gain_tab[5];
	BK7238_TRX_RAM.REG0x1A.value = gcali_result.g_rx_dc_gain_tab[6];
	BK7238_TRX_RAM.REG0x1B.value = gcali_result.g_rx_dc_gain_tab[7];

	BK7238_RC_RAM.REG0x42.bits.RXAMPERRWR = gcali_result.grx_amp_err_wr;
	BK7238_RC_RAM.REG0x42.bits.RXPHASEERRWR = gcali_result.grx_phase_err_wr;
}

/*******************************************************************************
* Function Implemantation
*******************************************************************************/
void bk7011_read_cal_param(void)
{
	gcali_context.gtx_dc_n = 2;//gst_sar_adc=4  gst_rx_adc=2

	return;
}

static void rwnx_cal_recover_rcbeken_reg_val(void)
{
	BK7238_RC_REG.REG0x0->value  = BK7238_RC_RAM.REG0x0.value;
	BK7238_RC_REG.REG0x1->value  = BK7238_RC_RAM.REG0x1.value;
	BK7238_RC_REG.REG0x5->value  = BK7238_RC_RAM.REG0x5.value;
	BK7238_RC_REG.REG0x8->value  = BK7238_RC_RAM.REG0x8.value;
	BK7238_RC_REG.REG0xB->value  = BK7238_RC_RAM.REG0xB.value;
	BK7238_RC_REG.REG0xE->value  = BK7238_RC_RAM.REG0xE.value;
	BK7238_RC_REG.REG0x11->value = BK7238_RC_RAM.REG0x11.value;
	BK7238_RC_REG.REG0x19->value = BK7238_RC_RAM.REG0x19.value;
	//BK7238_RC_REG.REG0x1A->value = BK7238_RC_RAM.REG0x1A.value;
	BK7238_RC_REG.REG0x1C->value = BK7238_RC_RAM.REG0x1C.value;
	BK7238_RC_REG.REG0x1E->value = BK7238_RC_RAM.REG0x1E.value;

	/**********NEW ADDED************/
	BK7238_RC_REG.REG0x3C->value = BK7238_RC_RAM.REG0x3C.value;
	BK7238_RC_REG.REG0x3E->value = BK7238_RC_RAM.REG0x3E.value;
	BK7238_RC_REG.REG0x3F->value = BK7238_RC_RAM.REG0x3F.value;
	BK7238_RC_REG.REG0x40->value = BK7238_RC_RAM.REG0x40.value;
	BK7238_RC_REG.REG0x41->value = BK7238_RC_RAM.REG0x41.value;
	BK7238_RC_REG.REG0x42->value = BK7238_RC_RAM.REG0x42.value;
	//BK7238_RC_REG.REG0x43->value = BK7238_RC_RAM.REG0x43.value;
	BK7238_RC_REG.REG0x4C->value = BK7238_RC_RAM.REG0x4C.value;
	BK7238_RC_REG.REG0x4D->value = BK7238_RC_RAM.REG0x4D.value;
	BK7238_RC_REG.REG0x4F->value = BK7238_RC_RAM.REG0x4F.value;
	BK7238_RC_REG.REG0x50->value = BK7238_RC_RAM.REG0x50.value;
	BK7238_RC_REG.REG0x51->value = BK7238_RC_RAM.REG0x51.value;
	BK7238_RC_REG.REG0x52->value = BK7238_RC_RAM.REG0x52.value;
	BK7238_RC_REG.REG0x53->value = BK7238_RC_RAM.REG0x53.value;
	BK7238_RC_REG.REG0x54->value = BK7238_RC_RAM.REG0x54.value;
	BK7238_RC_REG.REG0x55->value = BK7238_RC_RAM.REG0x55.value;
	BK7238_RC_REG.REG0x5C->value = BK7238_RC_RAM.REG0x5C.value;

	BK7238_RC_REG.REG0x4E->value = BK7238_RC_RAM.REG0x4E.value;
	//BK7238_RC_REG.REG0x56->value = BK7238_RC_RAM.REG0x56.value;
	//BK7238_RC_REG.REG0x57->value = BK7238_RC_RAM.REG0x57.value;
	BK7238_RC_REG.REG0x5A->value = BK7238_RC_RAM.REG0x5A.value;
	BK7238_RC_REG.REG0x5B->value = BK7238_RC_RAM.REG0x5B.value;
	BK7238_RC_REG.REG0x6A->value = BK7238_RC_RAM.REG0x6A.value;
}

static void rwnx_cal_recover_trx_reg_val(void)
{
	BK7238_TRX_REG.REG0x0->value = BK7238_TRX_RAM.REG0x0.value;
	BK7238_TRX_REG.REG0x1->value = BK7238_TRX_RAM.REG0x1.value;
	BK7238_TRX_REG.REG0x2->value = BK7238_TRX_RAM.REG0x2.value;
	BK7238_TRX_REG.REG0x3->value = BK7238_TRX_RAM.REG0x3.value;
	BK7238_TRX_REG.REG0x4->value = BK7238_TRX_RAM.REG0x4.value;
	BK7238_TRX_REG.REG0x5->value = BK7238_TRX_RAM.REG0x5.value;
	BK7238_TRX_REG.REG0x6->value = BK7238_TRX_RAM.REG0x6.value;
	BK7238_TRX_REG.REG0x7->value = BK7238_TRX_RAM.REG0x7.value;
	BK7238_TRX_REG.REG0x8->value = BK7238_TRX_RAM.REG0x8.value;
	BK7238_TRX_REG.REG0x9->value = BK7238_TRX_RAM.REG0x9.value;
	BK7238_TRX_REG.REG0xA->value = BK7238_TRX_RAM.REG0xA.value;
	BK7238_TRX_REG.REG0xB->value = BK7238_TRX_RAM.REG0xB.value;
	BK7238_TRX_REG.REG0xC->value = BK7238_TRX_RAM.REG0xC.value;
	BK7238_TRX_REG.REG0xD->value = BK7238_TRX_RAM.REG0xD.value;
	BK7238_TRX_REG.REG0xE->value = BK7238_TRX_RAM.REG0xE.value;
	BK7238_TRX_REG.REG0xF->value = BK7238_TRX_RAM.REG0xF.value;
	BK7238_TRX_REG.REG0x10->value = BK7238_TRX_RAM.REG0x10.value;
	BK7238_TRX_REG.REG0x11->value = BK7238_TRX_RAM.REG0x11.value;
	BK7238_TRX_REG.REG0x12->value = BK7238_TRX_RAM.REG0x12.value;
	BK7238_TRX_REG.REG0x13->value = BK7238_TRX_RAM.REG0x13.value;
	BK7238_TRX_REG.REG0x14->value = BK7238_TRX_RAM.REG0x14.value;
	BK7238_TRX_REG.REG0x15->value = BK7238_TRX_RAM.REG0x15.value;
	BK7238_TRX_REG.REG0x16->value = BK7238_TRX_RAM.REG0x16.value;
	BK7238_TRX_REG.REG0x17->value = BK7238_TRX_RAM.REG0x17.value;
	BK7238_TRX_REG.REG0x18->value = BK7238_TRX_RAM.REG0x18.value;
	BK7238_TRX_REG.REG0x19->value = BK7238_TRX_RAM.REG0x19.value;
	BK7238_TRX_REG.REG0x1A->value = BK7238_TRX_RAM.REG0x1A.value;
	BK7238_TRX_REG.REG0x1B->value = BK7238_TRX_RAM.REG0x1B.value;

	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;

}

void rwnx_cal_recover_rf_setting(void)
{
	rwnx_cal_recover_rcbeken_reg_val();
	while(BK7238_RC_REG.REG0x1->value & 0x0FFFFFFF)
	{
		cpu_delay(1);
	}
	rwnx_cal_recover_trx_reg_val();
	while(BK7238_RC_REG.REG0x1->value & 0x0FFFFFFF)
	{
		cpu_delay(1);
	}
}

void rwnx_cal_recover_wifi_setting(void)
{
	//rwnx_cal_recover_trx_reg_val();
	rwnx_tpc_pa_map_init();
}

INT32 rwnx_cal_load_trx_rcbekn_reg_val(void)
{
	INT32 tryCount = 100;

	rwnx_cal_recover_rcbeken_reg_val();
	rwnx_cal_recover_trx_reg_val();
	while(BK7238_RC_REG.REG0x1->value & 0x0FFFFFFF)
	{
		if (--tryCount < 0)
		{
			os_printf("BK7238_RC_REG.REG0x1=0x%x\r\n", BK7238_RC_REG.REG0x1->value);
			break;
		}
		cpu_delay(1);
	}

	// cal rf pll when reload trx and rc beken value
	bk7011_cal_pll();

	return 0;
}

INT32 rwnx_cal_save_trx_rcbekn_reg_val(void)
{
	INT32 tryCount = 100;

	BK7238_RC_RAM.REG0x0.value = BK7238_RC_REG.REG0x0->value;
	BK7238_RC_RAM.REG0x1.value = BK7238_RC_REG.REG0x1->value;
	BK7238_RC_RAM.REG0x5.value = BK7238_RC_REG.REG0x5->value;
	BK7238_RC_RAM.REG0x8.value = BK7238_RC_REG.REG0x8->value;
	BK7238_RC_RAM.REG0xB.value = BK7238_RC_REG.REG0xB->value;
	BK7238_RC_RAM.REG0xE.value = BK7238_RC_REG.REG0xE->value;
	BK7238_RC_RAM.REG0x11.value = BK7238_RC_REG.REG0x11->value;
	BK7238_RC_RAM.REG0x19.value = BK7238_RC_REG.REG0x19->value;
	BK7238_RC_RAM.REG0x1C.value = BK7238_RC_REG.REG0x1C->value;
	BK7238_RC_RAM.REG0x1E.value = BK7238_RC_REG.REG0x1E->value;

	/**********NEW ADDED************/
	BK7238_RC_RAM.REG0x3C.value = BK7238_RC_REG.REG0x3C->value;
	BK7238_RC_RAM.REG0x3E.value = BK7238_RC_REG.REG0x3E->value;
	BK7238_RC_RAM.REG0x3F.value = BK7238_RC_REG.REG0x3F->value;
	BK7238_RC_RAM.REG0x40.value = BK7238_RC_REG.REG0x40->value;
	BK7238_RC_RAM.REG0x41.value = BK7238_RC_REG.REG0x41->value;
	BK7238_RC_RAM.REG0x42.value = BK7238_RC_REG.REG0x42->value;
	BK7238_RC_RAM.REG0x4C.value = BK7238_RC_REG.REG0x4C->value;
	BK7238_RC_RAM.REG0x4D.value = BK7238_RC_REG.REG0x4D->value;
	BK7238_RC_RAM.REG0x4F.value = BK7238_RC_REG.REG0x4F->value;
	BK7238_RC_RAM.REG0x50.value = BK7238_RC_REG.REG0x50->value;
	BK7238_RC_RAM.REG0x51.value = BK7238_RC_REG.REG0x51->value;
	BK7238_RC_RAM.REG0x52.value = BK7238_RC_REG.REG0x52->value;
	BK7238_RC_RAM.REG0x53.value = BK7238_RC_REG.REG0x53->value;
	BK7238_RC_RAM.REG0x54.value = BK7238_RC_REG.REG0x54->value;
	BK7238_RC_RAM.REG0x55.value = BK7238_RC_REG.REG0x55->value;
	BK7238_RC_RAM.REG0x5C.value = BK7238_RC_REG.REG0x5C->value;

	BK7238_RC_RAM.REG0x4E.value = BK7238_RC_REG.REG0x4E->value;
	BK7238_RC_RAM.REG0x5A.value = BK7238_RC_REG.REG0x5A->value;
	BK7238_RC_RAM.REG0x5B.value = BK7238_RC_REG.REG0x5B->value;
	BK7238_RC_RAM.REG0x6A.value = BK7238_RC_REG.REG0x6A->value;

	BK7238_TRX_RAM.REG0x0.value  = BK7238_TRX_REG.REG0x0->value ;
	BK7238_TRX_RAM.REG0x1.value  = BK7238_TRX_REG.REG0x1->value ;
	BK7238_TRX_RAM.REG0x2.value  = BK7238_TRX_REG.REG0x2->value ;
	BK7238_TRX_RAM.REG0x3.value  = BK7238_TRX_REG.REG0x3->value ;
	BK7238_TRX_RAM.REG0x4.value  = BK7238_TRX_REG.REG0x4->value ;
	BK7238_TRX_RAM.REG0x5.value  = BK7238_TRX_REG.REG0x5->value ;
	BK7238_TRX_RAM.REG0x6.value  = BK7238_TRX_REG.REG0x6->value ;
	BK7238_TRX_RAM.REG0x7.value  = BK7238_TRX_REG.REG0x7->value ;
	BK7238_TRX_RAM.REG0x8.value  = BK7238_TRX_REG.REG0x8->value ;
	BK7238_TRX_RAM.REG0x9.value  = BK7238_TRX_REG.REG0x9->value ;
	BK7238_TRX_RAM.REG0xA.value = BK7238_TRX_REG.REG0xA->value ;
	BK7238_TRX_RAM.REG0xB.value = BK7238_TRX_REG.REG0xB->value ;
	BK7238_TRX_RAM.REG0xC.value = BK7238_TRX_REG.REG0xC->value ;
	BK7238_TRX_RAM.REG0xD.value = BK7238_TRX_REG.REG0xD->value ;
	BK7238_TRX_RAM.REG0xE.value = BK7238_TRX_REG.REG0xE->value ;
	BK7238_TRX_RAM.REG0xF.value = BK7238_TRX_REG.REG0xF->value ;
	BK7238_TRX_RAM.REG0x10.value = BK7238_TRX_REG.REG0x10->value;
	BK7238_TRX_RAM.REG0x11.value = BK7238_TRX_REG.REG0x11->value;
	BK7238_TRX_RAM.REG0x12.value = BK7238_TRX_REG.REG0x12->value;
	BK7238_TRX_RAM.REG0x13.value = BK7238_TRX_REG.REG0x13->value;
	BK7238_TRX_RAM.REG0x14.value = BK7238_TRX_REG.REG0x14->value;
	BK7238_TRX_RAM.REG0x15.value = BK7238_TRX_REG.REG0x15->value;
	BK7238_TRX_RAM.REG0x16.value = BK7238_TRX_REG.REG0x16->value;
	BK7238_TRX_RAM.REG0x17.value = BK7238_TRX_REG.REG0x17->value;
	BK7238_TRX_RAM.REG0x18.value = BK7238_TRX_REG.REG0x18->value;
	BK7238_TRX_RAM.REG0x19.value = BK7238_TRX_REG.REG0x19->value;
	BK7238_TRX_RAM.REG0x1A.value = BK7238_TRX_REG.REG0x1A->value;
	BK7238_TRX_RAM.REG0x1B.value = BK7238_TRX_REG.REG0x1B->value;

	while(BK7238_RC_REG.REG0x1->value & 0x0FFFFFFF)
	{
		if (--tryCount < 0)
		{
			os_printf("BK7238_RC_REG.REG0x1=0x%x\r\n", BK7238_RC_REG.REG0x1->value);
			break;
		}
		cpu_delay(1);
	}

	return 0;
}

void rwnx_cal_save_reg_val_with_addr(UINT32 addr, UINT32 val)
{
	rwnx_cal_save_trx_rcbekn_reg_val();
}

typedef struct
{
	DD_HANDLE handle;
	saradc_desc_t desc;
	UINT16 buffer[16];
} cali_saradc_desc_t;
static cali_saradc_desc_t *cali_saradc_desc;

void bk7011_cal_saradc_close(cali_saradc_desc_t *cali_saradc_ptr)
{
	UINT32 param;

	if (NULL != cali_saradc_ptr)
	{
		INT32 value = 0;
		ddev_control(cali_saradc_desc->handle, SARADC_CMD_SET_BYPASS_CALIB, &value);

		ddev_close(cali_saradc_ptr->handle);
		cali_saradc_ptr->handle = DD_HANDLE_UNVALID;
	}

	param = PWD_SARADC_CLK_BIT;
	sddev_control(ICU_DEV_NAME, CMD_CLK_PWR_DOWN, &param);

	param = BLK_BIT_SARADC;
	sddev_control(SCTRL_DEV_NAME, CMD_SCTRL_BLK_DISABLE, &param);

	free(cali_saradc_ptr);
	cali_saradc_desc = NULL;

	BK7238_TRX_RAM.REG0x9.bits.agcrxfeEn = 1;
	BK7238_TRX_RAM.REG0x6.bits.capcal_sel = 1;

	CAL_WR_TRXREGS(0x9);
	CAL_WR_TRXREGS(0x6);

	param = sddev_control(SCTRL_DEV_NAME, CMD_SCTRL_GET_ANALOG2, NULL);
	param &= ~VREF_SCALE_BIT;
	sddev_control(SCTRL_DEV_NAME, CMD_SCTRL_SET_ANALOG2, &param);
}

cali_saradc_desc_t *bk7011_cal_saradc_open(void)
{
	UINT32 param;

	param = sddev_control(SCTRL_DEV_NAME, CMD_SCTRL_GET_ANALOG2, NULL);
	param |= VREF_SCALE_BIT;
	sddev_control(SCTRL_DEV_NAME, CMD_SCTRL_SET_ANALOG2, &param);

	BK7238_TRX_RAM.REG0xD.bits.entssi = 1;

	CAL_WR_TRXREGS(0xD);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;

	if (NULL != cali_saradc_desc)
	{
		return cali_saradc_desc;
	}

	cali_saradc_desc = (cali_saradc_desc_t *)malloc(sizeof(cali_saradc_desc_t));
	if (NULL == cali_saradc_desc)
	{
		return cali_saradc_desc;
	}

	param = PWD_SARADC_CLK_BIT;
	sddev_control(ICU_DEV_NAME, CMD_CLK_PWR_UP, &param);//REG_0x2\A3\BA00FFFD7C

	param = BLK_BIT_SARADC;
	sddev_control(SCTRL_DEV_NAME, CMD_SCTRL_BLK_ENABLE, &param);

	memset(cali_saradc_desc, 0x00, sizeof(cali_saradc_desc_t));
	cali_saradc_desc->desc.channel = 8;
	cali_saradc_desc->desc.data_buff_size = sizeof(cali_saradc_desc->buffer) / sizeof(cali_saradc_desc->buffer[0]);
	cali_saradc_desc->desc.mode = (ADC_CONFIG_MODE_CONTINUE << 0)
						  |(ADC_CONFIG_MODE_4CLK_DELAY << 2);
	cali_saradc_desc->desc.has_data				= 0;
	cali_saradc_desc->desc.current_read_data_cnt = 0;
	cali_saradc_desc->desc.current_sample_data_cnt = 0;
	cali_saradc_desc->desc.pre_div = 0x09;//0x10; /* 26/[2*(4+1)]=2.6 < 120/[2*(16+1)]=3.53 */
	cali_saradc_desc->desc.samp_rate = 0x4;
	cali_saradc_desc->desc.pData = cali_saradc_desc->buffer;

	cali_saradc_desc->handle = ddev_open(SARADC_DEV_NAME, &param, (UINT32)&cali_saradc_desc->desc);
	if (DD_HANDLE_UNVALID == cali_saradc_desc->handle)
	{
		bk_printf("ddev_open(%s) failed\n", SARADC_DEV_NAME);
		bk7011_cal_saradc_close(cali_saradc_desc);
		cali_saradc_desc = NULL;
	}

	{
		INT32 value = 1;
		ddev_control(cali_saradc_desc->handle, SARADC_CMD_SET_BYPASS_CALIB, &value);
	}

	return cali_saradc_desc;
}

UINT32 bk7011_cal_saradc_runorstop(cali_saradc_desc_t *cali_saradc_ptr, UINT8 run_stop)
{
#if 1
	if (NULL == cali_saradc_ptr)
	{
		return DRV_FAILURE;
	}
	return ddev_control(cali_saradc_ptr->handle, SARADC_CMD_RUN_OR_STOP_ADC, (VOID *)&run_stop);
#else
	return 0;
#endif
}

UINT32 bk7011_cal_saradc_read(cali_saradc_desc_t *cali_saradc_ptr)
{
#define TSSI_SAMPLE_COUNT 19
	INT32 index;
	INT32 count = 0;
	UINT32 sum = 0;
#if 0
	if (NULL == cali_saradc_ptr)
	{
		return sum;
	}

	ddev_control(cali_saradc_ptr->handle, SARADC_CMD_RESUME, NULL);

	while (1)
	{
		if (cali_saradc_ptr->desc.current_sample_data_cnt == cali_saradc_ptr->desc.data_buff_size)
		{
			break;
		}
	}

	for (index = 0; index < cali_saradc_ptr->desc.data_buff_size; index++)
	{
		sum += cali_saradc_ptr->buffer[index];
	}
	sum = sum / (cali_saradc_ptr->desc.data_buff_size - 0);
	CAL_TIM_PRT("\navg: %d\n", sum);
	(void)count;
#else
	INT16 buffer[TSSI_SAMPLE_COUNT];
	heap_t heap[(TSSI_SAMPLE_COUNT + 1) / 2];

	delay05us(60);
	for (index = 0; index < sizeof(heap) / sizeof(heap[0]); index++) {
		delay05us(60);
		buffer[index] = BK7238_RC_REG.REG0x54->bits.TSSIRD;
		MinHeapInsert(heap, index, (heap_t)buffer[index]);
	}

	for (index = sizeof(heap) / sizeof(heap[0]); index < sizeof(buffer) / sizeof(buffer[0]); index++) {
		delay05us(60);
		buffer[index] = BK7238_RC_REG.REG0x54->bits.TSSIRD;
		if (heap[0] < (heap_t)buffer[index])
		{
			MinHeapReplace(heap, sizeof(heap) / sizeof(heap[0]), (heap_t)buffer[index]);
		}
	}

	for (index = 0; index < sizeof(buffer) / sizeof(buffer[0]); index++)
	{
		//bk_printf("%d ", buffer[index]);
		if ((buffer[index] > heap[0] + 0x20) || (heap[0] > buffer[index] + 0x20))
		{
			continue;
		}

		count++;
		sum += buffer[index];
	}

	sum = sum / count / 4;
	//bk_printf("count=%d,avg=%d\r\n", count, sum);
#endif

	return sum;
}

void bk7011_cal_ready(void)
{
	rwnx_cal_load_trx_rcbekn_reg_val();

	bk7011_cal_saradc_open();
	bk7011_read_cal_param();
	rwnx_cal_load_default_result();

	cpu_delay(1000);
	/*step 4.2*/
	BK7238_RC_REG.REG0x4C->bits.TXCOMPDIS = 0;

	return;
}

void bk7011_cal_dpll(void)
{
	sddev_control(SCTRL_DEV_NAME, CMD_SCTRL_CALI_DPLL, NULL);
}

void bk7011_update_tx_power_when_cal_dpll(int start_or_stop, UINT32 *trx_0xc, UINT32 *pwtbl_0x34)
{
	if (/*(!gtest_mode) || */(NULL == trx_0xc) || (NULL == pwtbl_0x34))
	{
		return;
	}

	//bk_printf("[in] TRX_Oxc_pactrl=0x%x,pwtbl_0x34=0x%x\n", BK7238_TRX_REG.REG0xC->value, REG_READ(RCB_POWER_TABLE_ADDR + (0x34 * 4)));
	if (start_or_stop)
	{
		/* start */
		/* 1. save trx_0xc, pwtbl_0x34 */
		*trx_0xc = BK7238_TRX_REG.REG0xC->value;
		*pwtbl_0x34 = BK7238_RC_REG.REG0x43->value;
		/* 2. set trx_0xc<11:8>=0, pwtbl_0x34<31:30>=0 */
		BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = 0x0;
	}
	else
	{
		/* stop */
		/* 3. restore trx_0xc, pwtbl_0x34 */
		BK7238_RC_REG.REG0x43->value = *pwtbl_0x34;
	}
	//bk_printf("TRX_OxC=0x%x,pwtbl_0x34=0x%x,trx_0xc=0x%x,start_or_stop=%d\n", BK7238_TRX_RAM.REG0xC.value, txpwr, *trx_0xc, start_or_stop);
}

#define BAND_CAL_GPIO_TIMES			10
#define BAND_CAL_ADD_STEP			  8
#define BAND_CAL_VAL_MAX			0x7FU
#define BAND_CAL_VAL_MIN			0x00U

#if CFG_BK7238_WORKAROUND
int bias_temprature_shift = 0;
int bias_shift = 0;
typedef enum {
	CALI_BIAS_IDLE,
	CALI_BIAS_TX,
	CALI_BIAS_PHASE,
} CALI_BIAS_MODE;
void bk8011_update_bias_shift(CALI_BIAS_MODE tx_mode)
{
    if (CALI_BIAS_TX == tx_mode) {
        bias_shift = 4;
    } else if (CALI_BIAS_PHASE == tx_mode) {
		bias_shift = -4;
    } else {
        bias_shift = 0;
    }
    bk7011_cal_bias();
}
#endif
#define BIAS_DIFF_VAL1		(2u)//6u
#define BIAS_DIFF_VAL2		(2u)
void bk7011_cal_bias(void)
{
	UINT32 param;
	INT32  param2;
	UINT32 trx_0xc = 0;
	UINT32 pwtbl_0x34 = 0;

	bk7011_update_tx_power_when_cal_dpll(1, &trx_0xc, &pwtbl_0x34);
	//	BK7238_TRX_RAM.REG0xF->bits.biascalmanual = 0;
	param = PARAM_BIAS_CAL_MANUAL_BIT;
	sddev_control(SCTRL_DEV_NAME, CMD_SCTRL_BIAS_REG_CLEAN, &param);

	param = sddev_control(SCTRL_DEV_NAME, CMD_SCTRL_GET_ANALOG4, NULL);
	param |= BGCAL_EN_BIT;
	sddev_control(SCTRL_DEV_NAME, CMD_SCTRL_SET_ANALOG4, &param);

	//	BK7238_TRX_RAM.REG0xF->bits.biascaltrig = 0;
	param = PARAM_BIAS_CAL_TRIGGER_BIT;
	sddev_control(SCTRL_DEV_NAME, CMD_SCTRL_BIAS_REG_CLEAN, &param);
	//trx_reg_is_write(st_TRXREG0F);
	//BK7238_TRX_REG.REG0xF->value = BK7238_TRX_RAM.REG0xF->value;
	cpu_delay(100);
	//	BK7238_TRX_RAM.REG0xF->bits.biascaltrig = 1;
	param = PARAM_BIAS_CAL_TRIGGER_BIT;
	sddev_control(SCTRL_DEV_NAME, CMD_SCTRL_BIAS_REG_SET, &param);

	//trx_reg_is_write(st_TRXREG0F);
	//BK7238_TRX_REG.REG0xF->value = BK7238_TRX_RAM.REG0xF->value;
	cpu_delay(DELAY1US * 40);//40us = 30 + 10;

	//Read SYS_CTRL.REG0x4C->bias_cal_out
	param = sddev_control(SCTRL_DEV_NAME, CMD_SCTRL_BIAS_REG_READ, &param);
	param = (param >> PARAM_BIAS_CAL_OUT_POSI) & PARAM_BIAS_CAL_OUT_MASK;

	//First, Write SYS_CTRL.REG0x4C->ldo_val_man = bias_cal_out + BIAS_DIFF_VAL1
	param += BIAS_DIFF_VAL1;
#if CFG_BK7238_WORKAROUND
	param += bias_shift + bias_temprature_shift;
#endif
	param2 = (INT32)param;
	if (param2 < 0) param = 0;
	else if (param2 > 0x1f) param = 0x1f;
	param = ((param & PARAM_BIAS_CAL_OUT_MASK) << PARAM_LDO_VAL_MANUAL_POSI)
			| PARAM_BIAS_CAL_MANUAL_BIT;
	sddev_control(SCTRL_DEV_NAME, CMD_SCTRL_BIAS_REG_WRITE, &param);

	//Second, Write SYS_CTRL.REG0x4C->ldo_val_man = ldo_val_man - BIAS_DIFF_VAL2
	param2 = param2 - BIAS_DIFF_VAL2;
	if (param2 < 0) param = 0;
	else if (param2 > 0x1f) param = 0x1f;
	else param = (UINT32)param2;
	gcali_result.gbias_after_cal = param;
	BK7238_TRX_RAM.REG0x8.bits.vbias_trx= param;
	CAL_WR_TRXREGS(0x8);
	param = ((param & PARAM_BIAS_CAL_OUT_MASK) << PARAM_LDO_VAL_MANUAL_POSI)
			| PARAM_BIAS_CAL_MANUAL_BIT;
	sddev_control(SCTRL_DEV_NAME, CMD_SCTRL_BIAS_REG_WRITE, &param);

	param = sddev_control(SCTRL_DEV_NAME, CMD_SCTRL_GET_ANALOG4, NULL);
	param &= ~BGCAL_EN_BIT;
	sddev_control(SCTRL_DEV_NAME, CMD_SCTRL_SET_ANALOG4, &param);

	bk7011_update_tx_power_when_cal_dpll(0, &trx_0xc, &pwtbl_0x34);

	return;
}

void bk7011_update_by_temperature(INT16 temp_code, UINT16 cur_val)
{
	UINT16 pwr_gain_shift = 0xFFFF;
	//bk_printf("temperature_code=%d,cur_val=%d\n", temp_code,cur_val);
	if (temp_code < TEMPERATURE_LOW)
	{
		bias_temprature_shift = 0;
	}
	else if (temp_code > TEMPERATURE_HIGH)
	{
		bias_temprature_shift = -4;
	}
	else
	{
		bias_temprature_shift = 0;
	}
#if 0
	if (temp_code >= 80)
	{
		BK7238_TRX_RAM.REG0x2.bits.ampctrl_m = 1; //use manual ctrl when high temp
		CAL_WR_TRXREGS(0x2);
	}

	if (temp_code <= 75)
	{
		BK7238_TRX_RAM.REG0x2.bits.ampctrl_m = 0;
		CAL_WR_TRXREGS(0x2);
	}
#endif
	if ((temp_code <= -30) && !(g_single_carrier || gtest_mode))
	{
		BK7238_TRX_RAM.REG0xC.bits.Dibias = 0xF;
		BK7238_TRX_REG.REG0xC->bits.Dibias = 0xF;
		BK7238_RC_RAM.REG0x43.bits.PRE_GAIN_2ND = PRE_GAIN_2ND_DEFAULT * 2 / 3;
		BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = PRE_GAIN_2ND_DEFAULT * 2 / 3;
	}

	if ((temp_code >= -20) && !(g_single_carrier || gtest_mode))
	{
		BK7238_TRX_RAM.REG0xC.bits.Dibias = 0x7;
		BK7238_TRX_REG.REG0xC->bits.Dibias = 0x7;
		BK7238_RC_RAM.REG0x43.bits.PRE_GAIN_2ND = PRE_GAIN_2ND_DEFAULT;
		BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = PRE_GAIN_2ND_DEFAULT;
	}

	if(cur_val < 60)
	{
		BK7238_TRX_RAM.REG0x2.bits.errdet_en = 0;
		BK7238_TRX_RAM.REG0x2.bits.errdet_spien = 0; //disable rfpll detect
		CAL_WR_TRXREGS(0x2);
	}
	else if (cur_val > 120)
	{
		BK7238_TRX_RAM.REG0x2.bits.errdet_en = 1;
		BK7238_TRX_RAM.REG0x2.bits.errdet_spien = 1;
		CAL_WR_TRXREGS(0x2);
	}

    if (get_ate_mode_state()) {
		if(cur_val < 60)
		{
			BK7238_TRX_RAM.REG0xA.bits.Dvb = 0; //reduce current
			CAL_WR_TRXREGS(0xA);
			pwr_gain_shift = 6; //+1.5dB when Dvb=0
		}
		else if (cur_val > 120)
		{
			BK7238_TRX_RAM.REG0xA.bits.Dvb = 3;
			CAL_WR_TRXREGS(0xA);
			pwr_gain_shift = 0;
		}
	} else {
		if (temp_code >= 60) {
			BK7238_TRX_RAM.REG0xA.bits.Dvb = 0; //reduce current
			CAL_WR_TRXREGS(0xA);
			pwr_gain_shift = 6; //+1.5dB when Dvb=0
		} else if (temp_code >= 50) {
			//keep it
		} else {
			BK7238_TRX_RAM.REG0xA.bits.Dvb = 3;
			CAL_WR_TRXREGS(0xA);
			pwr_gain_shift = 0;
		}
 	}

	if ((pwr_gain_shift != 0xFFFF) && (pwr_gain_shift_fcc != pwr_gain_shift))
	{
		pwr_gain_shift_fcc = pwr_gain_shift;
		if (gtest_mode)
		{
			char pwr_idx[5];
			char *const txevm_exit[3] = {"txevm", "-p", pwr_idx};
			snprintf(pwr_idx, sizeof(pwr_idx), "%d", g_temp_pwr_current.idx);
			do_evm(NULL, 0, 3, txevm_exit);
		}
	}
}

void bk7011_cal_pll(void)
{
	BK7238_TRX_RAM.REG0x10.bits.enrfpll = 1;
	BK7238_TRX_RAM.REG0x10.bits.endpll = 1;
	CAL_WR_TRXREGS(0x10);

	cpu_delay(DELAY1US * 10);
}

void bk7011_set_rfcali_mode(int mode)
{
	if((mode != CALI_MODE_AUTO) && (mode != CALI_MODE_MANUAL))
	{
		CAL_FATAL("rfcali_mode 0/1\r\n");
		return;
	}

	gcali_context.cali_mode = mode;

	save_info_item(RF_CFG_MODE_ITEM, (UINT8 *)&gcali_context.cali_mode, NULL, NULL);

	CAL_FATAL("set rfcali_mode:%d\r\n", gcali_context.cali_mode);
}

void bk7011_get_rfcali_mode(void)
{
	int cali_mode, in_valid = 1;

	if(get_info_item(RF_CFG_MODE_ITEM, (UINT8 *)&cali_mode, NULL, NULL))
	{
		if((cali_mode == CALI_MODE_AUTO) || (cali_mode == CALI_MODE_MANUAL))
		{
			gcali_context.cali_mode = cali_mode;
			CAL_FATAL("load flash rfcali mode:%d \r\n", cali_mode);
			in_valid = 0;
		}
		else
		{
			CAL_FATAL("rfcali_mode other:%d\r\n", cali_mode);
			in_valid = 1;
		}
	}

	if(in_valid == 1)
	{
		if(rwnx_cal_load_user_rfcali_mode)
		{
			UINT32 is_used = rwnx_cal_load_user_rfcali_mode(&cali_mode);
			if(is_used)
			{
				in_valid = 0;
				gcali_context.cali_mode = cali_mode;
				CAL_FATAL("user define rfcali mode:%d \r\n", cali_mode);
			}
		}
	}

	if(in_valid == 1)
	{
		if(manual_cal_txpwr_tab_ready_in_flash() != TXPWR_NONE_RD)
		{
			// found rfcali flag in flash, turn it to manual mode
			gcali_context.cali_mode = CALI_MODE_MANUAL;
			in_valid = 0;
		}
	}

	CAL_FATAL("get rfcali_mode:%d\r\n", gcali_context.cali_mode);
}

int bk7011_is_rfcali_mode_auto(void)
{
	return (gcali_context.cali_mode == CALI_MODE_AUTO) ? 1 : 0;
}

void bk7011_set_rf_config_tssithred_b(int power_cali_shift_b)
{
    if((power_cali_shift_b < -32) || (power_cali_shift_b > 32))
    {
        CAL_FATAL("%c power shift:-32~32, %d\r\n", 'b', power_cali_shift_b);
        return;
    }

    gcali_context.power_cali_shift_b = power_cali_shift_b;

    save_info_item(RF_CFG_TSSI_B_ITEM, (UINT8 *)&gcali_context.power_cali_shift_b, NULL, NULL);

    CAL_FATAL("set %c_power_shift:0x%x\r\n", 'b', gcali_context.power_cali_shift_b);
}

void bk7011_set_rf_config_tssithred_g(int power_cali_shift_g)
{
    if((power_cali_shift_g < -32) || (power_cali_shift_g > 32))
    {
        CAL_FATAL("%c power shift:-32~32, %d\r\n", 'g', power_cali_shift_g);
        return;
    }

    gcali_context.power_cali_shift_g = power_cali_shift_g;

    save_info_item(RF_CFG_TSSI_ITEM, (UINT8 *)&gcali_context.power_cali_shift_g, NULL, NULL);

    CAL_FATAL("set %c_power_shift:%d\r\n", 'g', gcali_context.power_cali_shift_g);
}

void bk7011_get_txpwr_config_reg(void)
{
    int   index_shift;
    float power_shift;

    #if CFG_ENABLE_ATE_FEATURE
    // load from flash first
    if(get_info_item(RF_CFG_TSSI_ITEM, (UINT8 *)&index_shift, NULL, NULL))
    {
        gcali_context.power_cali_shift_g = index_shift;
        os_printf("load flash %c_power_shift:%d \r\n", 'g', gcali_context.power_cali_shift_g);
    }
    // otherwise check if user set default value
    else
    #endif
        if(rwnx_cal_load_user_g_power_shift)
        {
            UINT32 is_used = rwnx_cal_load_user_g_power_shift(&power_shift);
            if(is_used)
            {
                gcali_context.power_cali_shift_g = (INT32)(power_shift * POWER_TABLE_11G_1DB_STEP);
                CAL_PRT("user define %c_power_shift:%d \r\n", 'g', gcali_context.power_cali_shift_g);
            }
        }

    #if CFG_ENABLE_ATE_FEATURE
    if(get_info_item(RF_CFG_TSSI_B_ITEM, (UINT8 *)&index_shift, NULL, NULL))
    {
        gcali_context.power_cali_shift_b = index_shift;
        os_printf("load flash %c_power_shift:%d \r\n", 'b', gcali_context.power_cali_shift_b);
    }
    else
    #endif
        if(rwnx_cal_load_user_b_tssi_threshold)
        {
            UINT32 is_used = rwnx_cal_load_user_b_tssi_threshold(&index_shift);
            if(is_used)
            {
                gcali_context.power_cali_shift_b = (INT32)(power_shift * POWER_TABLE_11B_1DB_STEP);
                CAL_PRT("user define %c_power_shift:%d \r\n", 'b', gcali_context.power_cali_shift_b);
            }
        }

    CAL_PRT("power_shift b:%d, g:%d\r\n", gcali_context.power_cali_shift_b, gcali_context.power_cali_shift_g);
}

void bk7011_tx_cal_en(void)
{
	BK7238_RC_REG.REG0x0->bits.forceenable = 1;
	cpu_delay(1);
	BK7238_RC_REG.REG0x19->bits.FCH0EN = 1;
	BK7238_RC_REG.REG0x19->bits.FCH0SHDN = 1;
	BK7238_RC_REG.REG0x19->bits.FCH0RXEN = 0;
	BK7238_RC_REG.REG0x19->bits.FCH0TXEN = 1;
	BK7238_RC_REG.REG0x1C->bits.FRXON = 0;
	BK7238_RC_REG.REG0x1C->bits.FTXON = 1;
	//BK7238_RC_REG.REG0x4D->bits.TXSINF = 0x1A;

	//BK7011ICU.REG0x3->value = 0x00010002;
	return;
}
#if READ_TSSI_AFTER_PA
static INT32 bk7011_get_tx_output_power(INT32 tx_power_cal_mode, INT32 gav_tssi_temp)
{
	INT32 tssioutpower = bk7011_cal_saradc_read(cali_saradc_desc);

	if(tx_power_cal_mode == TX_WANTED_POWER_CAL) //
	{
		tssioutpower = tssioutpower - TSSI_POUT_TH_G - gav_tssi_temp;
	}
	else if(tx_power_cal_mode == TX_IQ_POWER_CAL) //
	{
		tssioutpower = tssioutpower - TXIQ_IMB_TSSI_TH - gav_tssi_temp;
	}
	else
	{
		tssioutpower = tssioutpower - TXIQ_IMB_TSSI_TH_LOOPBACK - gav_tssi_temp;
	}

	//tssioutpower = abs(tssioutpower);

	return tssioutpower;
}
#endif

static INT32 bk7011_set_tx_pa(INT32 pa, INT32 pad, INT32 rgm, INT32 gmgain)
{
	BK7238_TRX_RAM.REG0xC.bits.pactrl = pa;
	BK7238_TRX_RAM.REG0xC.bits.padctrl = pad;
	BK7238_TRX_RAM.REG0xC.bits.Rgm = rgm;
	BK7238_TRX_RAM.REG0xC.bits.Gmgain = gmgain;
	CAL_WR_TRXREGS(0xC);

	return 0;
}

/**
 * find BK7238_RC_REG.REG0x4C->bits.ICONSTANT/QCONSTANT in [0x0, 0x800] that tssi(IQ) = threshold + tssi(MIN)
 */
#if READ_TSSI_AFTER_PA
INT32 bk7011_cal_tx_output_power(INT32 tx_power_cal_mode)
{
	INT32 gold_index = 0;
	INT32 tssi = 0;
	INT32 index = 0;
	INT16 high, low;
	INT32 gav_tssi_temp = 0;

	bk7011_cal_saradc_runorstop(cali_saradc_desc, 1);

	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = BK_TX_DAC_SIGNED_MIN;
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = BK_TX_DAC_SIGNED_MIN;
	BK7238_RC_REG.REG0x4C->bits.TESTPATTERN = 1;
	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = 0xC0;//wyg for iqpower

	BK7238_TRX_RAM.REG0xA.value = TRX_REG_0XA_VAL;//0x036F0757;//by yiming 20170315;
	bk7011_set_tx_pa(gi_gain_tx_pa_dgainPA30, gi_gain_tx_pa_dgainbuf30, gi_cal_tx_rgm, gi_cal_tx_gmgain);

	BK7238_TRX_RAM.REG0x0.bits.enDCcal = 0;
	BK7238_TRX_RAM.REG0x0.bits.enIQcal = 1;
	BK7238_TRX_RAM.REG0x0.bits.enPcal = 0;
	BK7238_TRX_RAM.REG0x0.bits.tssi_atten = 7;
	BK7238_TRX_RAM.REG0x0.bits.tssiIQ_gc = 0;
	BK7238_TRX_RAM.REG0x0.bits.tssiDC_gc = 0;
	BK7238_TRX_RAM.REG0x0.bits.tssi_dc = 0;

	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	//BK7238_TRX_RAM.REG0x0.bits.tssi_selrange = 0;
	BK7238_TRX_RAM.REG0xC.bits.Dibias = 1;		//gaim_power

	BK7238_TRX_RAM.REG0xD.bits.entssi = 1;
	BK7238_TRX_RAM.REG0xD.bits.entssiadc = 1;//20170503 enable TSSI
	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 1;

	//BK7238_TRX_RAM.REG0x12.bits.buftstselection = 3;

	//CAL_WR_TRXREGS(0x12);

	CAL_WR_TRXREGS(0x0);
	CAL_WR_TRXREGS(0xA);
	CAL_WR_TRXREGS(0xC);
	CAL_WR_TRXREGS(0xD);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	CAL_WR_TRXREGS(0xF);
	cal_delay(150);//for reg C,D,F write spi=80/16=5M,total time is 21.6us
	cal_delay(5 * gcali_context.gst_sar_adc);

	delay05us(10);
	gav_tssi_temp = bk7011_cal_saradc_read(cali_saradc_desc);//Get small power tssi of each sample to remove tssi dc

	CAL_WARN("TX_PWR:TRX_0=%x,TRX_6=%x,TRX_C=%x,TRX_D=%x,RC_0=%x,RC_4C=%x,tssi_temp=%x\r\n",
			BK7238_TRX_REG.REG0x0->value,
			BK7238_TRX_REG.REG0x6->value,
			BK7238_TRX_REG.REG0xC->value,
			BK7238_TRX_REG.REG0xD->value,
			BK7238_RC_REG.REG0x0->value,
			BK7238_RC_REG.REG0x4C->value,
			gav_tssi_temp);

	if(tx_power_cal_mode == TX_IQ_POWER_CAL)
	{
		low = 0x000;
		high = 0x800;
		index = 0x400;

		do
		{
			BK7238_RC_REG.REG0x4C->bits.ICONSTANT = index;
			BK7238_RC_REG.REG0x4C->bits.QCONSTANT = index;
			cal_delay(CAL_TX_NUM);//first sar dac delay needs double time
			tssi = bk7011_get_tx_output_power(tx_power_cal_mode, gav_tssi_temp);
			CAL_TIM_PRT("%d:[0x%x, 0x%x] tssi[0x%x]=%d\n", __LINE__, low, high, index, tssi);

			/* monotonically descrising in [0x000, 0x800] */
			if (tssi == 0)
			{
				break;
			}
			else if (tssi > 0)
			{
				low = index;
				index = high - ((high - low) >> 1);
			}
			else
			{
				high = index;
				index = low + ((high - low) >> 1);
			}
		}
		while((high - low) > 1);

		if (index)
		{
			/* index=0 cause (const_iqcal_p + UNSIGNEDOFFSET10)=0x1000 overflow, use default */
			gcali_result.const_iqcal_p=0x800-index;
		}
	}

	CAL_WARN("const_iqcal_p=0x%x\r\n", gcali_result.const_iqcal_p);

	gold_index = index << 8;
	cal_delay(6);

	/* restore changed registers, 20210507: except REG0xC/REG0xD to avoid large signal */
	BK7238_TRX_RAM.REG0xD.bits.entssi = 0;
	BK7238_TRX_RAM.REG0x0.bits.enIQcal = 1;
	BK7238_TRX_RAM.REG0x0.bits.enPcal = 0;
	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 0;
	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = 0x200;//
	CAL_WR_TRXREGS(0x0);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	CAL_WR_TRXREGS(0xF);

	bk7011_cal_saradc_runorstop(cali_saradc_desc, 0);

	return (gold_index);
}
#else
INT32 bk7011_cal_tx_output_power(INT32 tx_power_cal_mode, INT32 delta)
{
	INT32 gold_index = 0;
	INT32 tssi = 0;
	INT32 index = 0;
	INT16 high, low;
	INT32 gav_tssi_temp = 0;

	bk7011_cal_saradc_runorstop(cali_saradc_desc, 1);

	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = BK_TX_DAC_SIGNED_MIN - delta;
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = BK_TX_DAC_SIGNED_MIN - delta;
	BK7238_RC_REG.REG0x4C->bits.TESTPATTERN = 1;
	//BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = 0xC0;//wyg for iqpower
	

	BK7238_TRX_RAM.REG0xA.value = TRX_REG_0XA_VAL;//0x036F0757;//by yiming 20170315;
	bk7011_set_tx_pa(gi_gain_tx_pa_dgainPA30, gi_gain_tx_pa_dgainbuf30, gi_cal_tx_rgm, gi_cal_tx_gmgain);

	BK7238_TRX_RAM.REG0x0.bits.enDCcal = 0;
	BK7238_TRX_RAM.REG0x0.bits.enIQcal = 1;
	BK7238_TRX_RAM.REG0x0.bits.enPcal = 0;
	BK7238_TRX_RAM.REG0x0.bits.tssi_atten = 7;
	BK7238_TRX_RAM.REG0x0.bits.tssiIQ_gc = 0;
	BK7238_TRX_RAM.REG0x0.bits.tssiDC_gc = 0;
	BK7238_TRX_RAM.REG0x0.bits.tssi_dc = 0;

	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	//BK7238_TRX_RAM.REG0x0.bits.tssi_selrange = 0;
	BK7238_TRX_RAM.REG0xC.bits.Dibias = 7;		//gaim_power

	BK7238_TRX_RAM.REG0xD.bits.entssi = 1;
	BK7238_TRX_RAM.REG0xD.bits.entssiadc = 1;//20170503 enable TSSI
	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 1;

	//BK7238_TRX_RAM.REG0x12.bits.buftstselection = 3;

	//CAL_WR_TRXREGS(0x12);

	CAL_WR_TRXREGS(0x0);
	CAL_WR_TRXREGS(0xA);
	CAL_WR_TRXREGS(0xC);
	CAL_WR_TRXREGS(0xD);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	CAL_WR_TRXREGS(0xF);
	cal_delay(150);//for reg C,D,F write spi=80/16=5M,total time is 21.6us
	cal_delay(5 * gcali_context.gst_sar_adc);

	delay05us(10);
	gav_tssi_temp = bk7011_cal_saradc_read(cali_saradc_desc);//Get small power tssi of each sample to remove tssi dc

	CAL_WARN("TX_PWR:TRX_0=%x,TRX_6=%x,TRX_C=%x,TRX_D=%x,RC_0=%x,RC_4C=%x,tssi_temp=%x\r\n",
			BK7238_TRX_REG.REG0x0->value,
			BK7238_TRX_REG.REG0x6->value,
			BK7238_TRX_REG.REG0xC->value,
			BK7238_TRX_REG.REG0xD->value,
			BK7238_RC_REG.REG0x0->value,
			BK7238_RC_REG.REG0x4C->value,
			gav_tssi_temp);

	if(tx_power_cal_mode == TX_IQ_POWER_CAL)
	{
		low = 0x10;
		high = 0xc0;
		index = 0x60;

		do
		{
			//BK7238_RC_REG.REG0x4C->bits.ICONSTANT = index;
			//BK7238_RC_REG.REG0x4C->bits.QCONSTANT = index;
			BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = index;//wyg for iqpower
			cal_delay(CAL_TX_NUM);//first sar dac delay needs double time
			tssi = bk7011_cal_saradc_read(cali_saradc_desc);
			//tssi = bk7011_get_tx_output_power(tx_power_cal_mode, gav_tssi_temp);
			CAL_TIM_PRT("%d:[0x%x, 0x%x] tssi[0x%x]=%d\n", __LINE__, low, high, index, tssi);

			/* monotonically descrising in [0x000, 0x800] */
			if (tssi == 0x2AA)
			{
				break;
			}
			else if (tssi > 0x2AA)
			{
				high = index;
				index = low + ((high - low) >> 1);
			}
			
			else
			{
				low = index;
				index = high - ((high - low) >> 1);
			}
		}
		while((high - low) > 1);

		if (index)
		{
			/* index=0 cause (const_iqcal_p + UNSIGNEDOFFSET10)=0x1000 overflow, use default */
			gcali_result.const_iqcal_p = delta;
		}
	}

	CAL_WARN("const_iqcal_p=0x%x, index=0x%x, tssi=0x%x\r\n", gcali_result.const_iqcal_p, index, tssi);

	gold_index = index;
	cal_delay(6);

	/* restore changed registers, 20210507: except REG0xC/REG0xD to avoid large signal */
	BK7238_TRX_RAM.REG0xD.bits.entssi = 0;
	BK7238_TRX_RAM.REG0x0.bits.enIQcal = 1;
	BK7238_TRX_RAM.REG0x0.bits.enPcal = 0;
	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 0;
	//BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = 0x200;//
	CAL_WR_TRXREGS(0x0);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	CAL_WR_TRXREGS(0xF);

	bk7011_cal_saradc_runorstop(cali_saradc_desc, 0);

	(void)gav_tssi_temp;
	return (gold_index);
}
#endif

#define AUTO_CAL_PTR		null_prf
static void bk7011_do_atuo_tx_cal_print(const char *fmt, ...)
{
	UINT32 is_on = 1;
	if (rwnx_cal_is_auto_rfcali_printf_on)
	{
		is_on = rwnx_cal_is_auto_rfcali_printf_on();
	}
	if(is_on)
	{
		va_list ap;
		int length;
		char string[128];

		va_start(ap, fmt);
		length = vsnprintf(string, sizeof(string) - 1, fmt, ap);
		if (length > sizeof(string) - 1)
		{
			length = sizeof(string) - 1;
		}
		string[length] = '\0';
		va_end(ap);
		bk_printf("%s", string);
	}
}

static UINT32 bk7011_do_atuo_tx_cal(UINT32 channel, UINT32 rate, INT32 tssi_thred, UINT32 tssi_offset)
{
	UINT32 tssi_target = tssi_thred + tssi_offset;
	UINT32 tssi[max(TCP_PAMAP_TAB_B_LEN, TCP_PAMAP_TAB_G_LEN)];
	INT16 index;
	INT16 index_max;
	INT16 index_target;
	INT16 step;
	const PWR_REGS *pcfg = cfg_power_table;

	if ((channel < 1) || (channel > 14))
	{
		AUTO_CAL_PTR("wrong channel:%d\r\n", channel);
		return 16;
	}
	else if (channel != 14)
	{
		BK7238_TRX_RAM.REG0x5.bits.chspi = 12 + 5 * (channel - 1);
	}
	else
	{
		BK7238_TRX_RAM.REG0x5.bits.chspi = 84;
	}

	// do for channel
	CAL_WR_TRXREGS(0x5);
	delay100us(1);
	os_memset(tssi, 0x00, sizeof(tssi));

	//index = (pwr_idx_low + pwr_idx_high + 1) / 2;
	index = 85; //start from 85 instead of (low + high) / 2 by shuguang20220826
	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = (pcfg[index].pregain & 0x3FF);
	cal_delay(CAL_TX_NUM);//first sar dac delay needs double time
	tssi[index] = bk7011_cal_saradc_read(cali_saradc_desc);
	index_max = index;
	step = index >> 3;

	AUTO_CAL_PTR("pwr_gain[%d]=0x%x,tssi=%d,index_max=%d,step=%d\r\n", index, pcfg[index].pregain, tssi[index], index_max, step);

	step = 8;
	while (step >= 1)
	{
		if (tssi[index] > tssi_target)
		{
			index -= step;
		}
		else if (tssi[index] < tssi_target)
		{
			index += step;
		}
		else
		{
			break;
		}
		BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = (pcfg[index].pregain & 0x3FF);
		cal_delay(CAL_TX_NUM);//first sar dac delay needs double time
		tssi[index] = bk7011_cal_saradc_read(cali_saradc_desc);
		AUTO_CAL_PTR("pwr_gain[%d]=0x%x,tssi=%d,index_max=%d,step=%d\r\n", index, pcfg[index].pregain, tssi[index], index_max, step);
		step /= 2;
	}
	index_target = index;
	if (tssi[index_target] > tssi_target)
	{
		index -= 1;
		BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = (pcfg[index].pregain & 0x3FF);
		cal_delay(CAL_TX_NUM);//first sar dac delay needs double time
		tssi[index] = bk7011_cal_saradc_read(cali_saradc_desc);
	}
	else if (tssi[index_target] < tssi_target)
	{
		index += 1;
		BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = (pcfg[index].pregain & 0x3FF);
		cal_delay(CAL_TX_NUM);//first sar dac delay needs double time
		tssi[index] = bk7011_cal_saradc_read(cali_saradc_desc);
	}
	if (abs((int)(tssi[index] - tssi_target)) < abs((int)(tssi[index_target] - tssi_target)))
	{
		index_target = index;
	}

	AUTO_CAL_PTR("rate=%d,channel=%d,tssi_thred=0x%x,tssi_offset=%d,index=%d\n", rate, channel, tssi_thred, tssi_offset, index_target);

	return (index_target);
}

static INT32 bk7011_do_delta_pa_cal(UINT32 channel, UINT32 rate, INT32 pwr_idx)
{
#define DELTA_PA_OFFSET 50
	UINT32 tssi_target, tssi_offset, tssi_thred;
	UINT32 tssi[max(TCP_PAMAP_TAB_B_LEN, TCP_PAMAP_TAB_G_LEN)];
	INT16 index;
	INT16 index_target;
	INT16 step;
	const PWR_REGS *pcfg = cfg_power_table;

	if ((channel < 1) || (channel > 14))
	{
		AUTO_CAL_PTR("wrong channel:%d\r\n", channel);
		return 16;
	}
	else if (channel != 14)
	{
		BK7238_TRX_RAM.REG0x5.bits.chspi = 12 + 5 * (channel - 1);
	}
	else
	{
		BK7238_TRX_RAM.REG0x5.bits.chspi = 84;
	}

	// do for channel
	CAL_WR_TRXREGS(0x5);

	os_memset(tssi, 0x00, sizeof(tssi));

	/* disable PA, calc tssi_thred = [tssi(pwr_idx) - tssi(pwr_idx - offset)] / 2 */
	BK7238_TRX_RAM.REG0x0.bits.enPcal = 0;
	BK7238_TRX_RAM.REG0x0.bits.NC = 1;
	BK7238_TRX_RAM.REG0xC.bits.pactrl = 0x0;
	CAL_WR_TRXREGS(0x0);
	CAL_WR_TRXREGS(0xC);
	delay100us(1);
	index = pwr_idx - DELTA_PA_OFFSET;
	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = (pcfg[index].pregain & 0x3FF);
	cal_delay(CAL_TX_NUM);//first sar dac delay needs double time
	tssi_offset = bk7011_cal_saradc_read(cali_saradc_desc);

	index = pwr_idx;
	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = (pcfg[index].pregain & 0x3FF);
	cal_delay(CAL_TX_NUM);//first sar dac delay needs double time
	tssi_thred = bk7011_cal_saradc_read(cali_saradc_desc);
	tssi_thred -= tssi_offset;
	tssi_thred /= 2;

	/* enable PA, calc tssi_target = tssi_thred + tssi(pwr_idx - offset) */
	BK7238_TRX_RAM.REG0x0.bits.enPcal = 1;
	BK7238_TRX_RAM.REG0x0.bits.NC = 0;
    BK7238_TRX_RAM.REG0xC.bits.pactrl = 0x1;
	CAL_WR_TRXREGS(0x0);
	CAL_WR_TRXREGS(0xC);
	delay100us(1);

	index = pwr_idx - DELTA_PA_OFFSET;
	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = (pcfg[index].pregain & 0x3FF);
	cal_delay(CAL_TX_NUM);//first sar dac delay needs double time
	tssi_offset = bk7011_cal_saradc_read(cali_saradc_desc);

	tssi_target = tssi_offset + tssi_thred;

	BK7238_TRX_RAM.REG0xC.bits.pactrl = 0xE;
	CAL_WR_TRXREGS(0xC);
	delay100us(2);

	cal_delay(CAL_TX_NUM);//first sar dac delay needs double time
	tssi[index] = bk7011_cal_saradc_read(cali_saradc_desc);

	step = 8;
	AUTO_CAL_PTR("pwr_gain[%d]=0x%x,tssi=%d,tssi_offset=%d,tssi_target=%d\r\n", index, pcfg[index].pregain, tssi[index], tssi_offset, tssi_target);
	while (step >= 1)
	{
		if (tssi[index] > tssi_target)
		{
			index -= step;
		}
		else if (tssi[index] < tssi_target)
		{
			index += step;
		}
		else
		{
			break;
		}
		BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = (pcfg[index].pregain & 0x3FF);
		cal_delay(CAL_TX_NUM);//first sar dac delay needs double time
		tssi[index] = bk7011_cal_saradc_read(cali_saradc_desc);
		AUTO_CAL_PTR("pwr_gain[%d]=0x%x,tssi=%d,step=%d,tssi_target=%d\r\n", index, pcfg[index].pregain, tssi[index], step, tssi_target);
		step /= 2;
	}

	index_target = index;

	if (tssi[index_target] > tssi_target)
	{
		index -= 1;
		BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = (pcfg[index].pregain & 0x3FF);
		cal_delay(CAL_TX_NUM);//first sar dac delay needs double time
		tssi[index] = bk7011_cal_saradc_read(cali_saradc_desc);
	}
	else if (tssi[index_target] < tssi_target)
	{
		index += 1;
		BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = (pcfg[index].pregain & 0x3FF);
		cal_delay(CAL_TX_NUM);//first sar dac delay needs double time
		tssi[index] = bk7011_cal_saradc_read(cali_saradc_desc);
	}
	if (abs((int)(tssi[index] - tssi_target)) < abs((int)(tssi[index_target] - tssi_target)))
	{
		index_target = index;
	}
	AUTO_CAL_PTR("rate=%d,channel=%d,pwr_idx - 50=0x%x,index_target=0x%x, delta=%d\r\n", rate, channel, pwr_idx - DELTA_PA_OFFSET, index_target, index_target +  DELTA_PA_OFFSET - pwr_idx);

	return (index_target + DELTA_PA_OFFSET - pwr_idx);
} 

INT32 bk7011_cal_auto_tx_power(void)
{
#define POWER_TABLE_11G_11B_OFFSET 10
	extern void manual_cal_11b_2_ble(void);
	UINT32 channel, rate, pwr_idx_ch1, pwr_idx_ch7, pwr_idx_ch13, tssi_thred;
	INT16 del_idx_ch1, del_idx_ch7, del_idx_ch13;
	UINT32 tssi_offset_ch1, tssi_offset_ch7, tssi_offset_ch13;
	INT32 tssi_index;
	UINT32 tssi_sum = 0;

	bk7011_cal_saradc_runorstop(cali_saradc_desc, 1);

	BK7238_RC_REG.REG0x4C->bits.TESTPATTERN = 1;
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;

	// tx chanin gain setting
	BK7238_TRX_RAM.REG0xD.value = TRX_REG_0XD_VAL;
	BK7238_TRX_RAM.REG0xA.value = TRX_REG_0XA_VAL;//by yg 20200915;
	BK7238_TRX_RAM.REG0xC.value = TRX_REG_0XC_VAL;//;
	BK7238_TRX_RAM.REG0xC.bits.pamapen = 0;//by shuguang20220802
	BK7238_TRX_RAM.REG0xD.bits.entssi = 1;
	BK7238_TRX_RAM.REG0x0.bits.enDCcal = 0;
	BK7238_TRX_RAM.REG0x0.bits.enIQcal = 0;
	BK7238_TRX_RAM.REG0x0.bits.tssiIQ_gc = 0;

	BK7238_TRX_RAM.REG0x0.bits.enPcal = 0;
	BK7238_TRX_RAM.REG0x0.bits.NC = 1;//PA qian
	BK7238_TRX_RAM.REG0xC.bits.pactrl = 0;

	BK7238_TRX_RAM.REG0xD.bits.entssi = 1;
	BK7238_TRX_RAM.REG0xD.bits.entssiadc = 1;//20170503 enable TSSI
	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 1;

	CAL_WR_TRXREGS(0x0);
	CAL_WR_TRXREGS(0xA);
	CAL_WR_TRXREGS(0xC);
	CAL_WR_TRXREGS(0xD);
	CAL_WR_TRXREGS(0xF);
	cal_delay(150);//for reg C,D,F write spi=80/16=5M,total time is 21.6us
	cal_delay(5 * gcali_context.gst_sar_adc);

	// Set tssi offset
	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = BK_TX_DAC_SIGNED_MIN ;///0x200;
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = BK_TX_DAC_SIGNED_MIN ;///0x200;
	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = 0x1A;//  power table 0

	channel = 1;
	BK7238_TRX_RAM.REG0x5.bits.chspi = 12 + 5 * (channel - 1);
	CAL_WR_TRXREGS(0x5);
	delay100us(1);
	tssi_sum = 0;
	for (tssi_index = 0; tssi_index < 2; tssi_index++)
	{
		tssi_sum += bk7011_cal_saradc_read(cali_saradc_desc);//Get small power tssi of each sample to remove tssi dc
	}
	tssi_offset_ch1 = tssi_sum / tssi_index;

	channel = 7;
	BK7238_TRX_RAM.REG0x5.bits.chspi = 12 + 5 * (channel - 1);
	CAL_WR_TRXREGS(0x5);
	delay100us(1);
	tssi_sum = 0;
	for (tssi_index = 0; tssi_index < 2; tssi_index++)
	{
		tssi_sum += bk7011_cal_saradc_read(cali_saradc_desc);//Get small power tssi of each sample to remove tssi dc
	}
	tssi_offset_ch7 = tssi_sum / tssi_index;

	channel = 13;
	BK7238_TRX_RAM.REG0x5.bits.chspi = 12 + 5 * (channel - 1);
	CAL_WR_TRXREGS(0x5);
	delay100us(1);
	tssi_sum = 0;
	for (tssi_index = 0; tssi_index < 2; tssi_index++)
	{
		tssi_sum += bk7011_cal_saradc_read(cali_saradc_desc);//Get small power tssi of each sample to remove tssi dc
	}
	tssi_offset_ch13 = tssi_sum / tssi_index;

	// tx sinewave setting
	rate = EVM_DEFUALT_RATE;
	tssi_thred = gcali_context.gtx_tssi_thred_g;
	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = 0x3A0;
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = 0x3A0;

	/* add 4db power gain for 11g */
	channel = 1;
	pwr_idx_ch1 = bk7011_do_atuo_tx_cal(channel, rate, tssi_thred, tssi_offset_ch1);

	channel = 7;
	pwr_idx_ch7 = bk7011_do_atuo_tx_cal(channel, rate, tssi_thred, tssi_offset_ch7);

	channel = 13;
	pwr_idx_ch13 = bk7011_do_atuo_tx_cal(channel, rate, tssi_thred, tssi_offset_ch13);

	BK7238_TRX_RAM.REG0x0.bits.tssi_atten = 3;
	CAL_WR_TRXREGS(0x0);

	channel = 1;
	del_idx_ch1 = bk7011_do_delta_pa_cal(channel, rate, pwr_idx_ch1);

	channel = 7;
	del_idx_ch7 = bk7011_do_delta_pa_cal(channel, rate, pwr_idx_ch7);

	channel = 13;
	del_idx_ch13 = bk7011_do_delta_pa_cal(channel, rate, pwr_idx_ch13);

	bk7011_do_atuo_tx_cal_print("rate=%d ch1=(%d,%d) ch7=(%d,%d) ch13=(%d,%d)\r\n", rate,
	          (INT32)pwr_idx_ch1, (INT32)(del_idx_ch1 * 0.8),
	          (INT32)pwr_idx_ch7, (INT32)(del_idx_ch7 * 0.8),
	          (INT32)pwr_idx_ch13, (INT32)(del_idx_ch13 * 0.8));
	pwr_idx_ch1 += (del_idx_ch1 * 0.8);
	pwr_idx_ch7 += (del_idx_ch7 * 0.8);
	pwr_idx_ch13 += (del_idx_ch13 * 0.8);

    channel = 1;
    manual_cal_save_txpwr(rate, channel, pwr_idx_ch1 + gcali_context.power_cali_shift_g);
    channel = 7;
    manual_cal_save_txpwr(rate, channel, pwr_idx_ch7 + gcali_context.power_cali_shift_g);
    channel = 13;
    manual_cal_save_txpwr(rate, channel, pwr_idx_ch13 + gcali_context.power_cali_shift_g);

	rate = EVM_DEFUALT_B_RATE;

    /* decrease 10 step for 11b */
    channel = 1;
    manual_cal_save_txpwr(rate, channel, pwr_idx_ch1 - POWER_TABLE_11G_11B_OFFSET + gcali_context.power_cali_shift_b);

    channel = 7;
    manual_cal_save_txpwr(rate, channel, pwr_idx_ch7 - POWER_TABLE_11G_11B_OFFSET + gcali_context.power_cali_shift_b);

    channel = 13;
    manual_cal_save_txpwr(rate, channel, pwr_idx_ch13 - POWER_TABLE_11G_11B_OFFSET + gcali_context.power_cali_shift_b);

	manual_cal_11b_2_ble();

	manual_cal_fitting_txpwr_tab();

	// exit, recover setting
	BK7238_TRX_RAM.REG0xD.bits.entssi = 0;
	BK7238_TRX_RAM.REG0x0.bits.enIQcal = 1;
	BK7238_TRX_RAM.REG0x0.bits.enPcal = 0;
	BK7238_TRX_RAM.REG0xC.value = TRX_REG_0XC_VAL;
	BK7238_TRX_RAM.REG0xD.value = TRX_REG_0XD_VAL;
	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 0;
	CAL_WR_TRXREGS(0x0);
	CAL_WR_TRXREGS(0xC);
	CAL_WR_TRXREGS(0xD);
	CAL_WR_TRXREGS(0xF);

	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = 0x200;
	BK7238_RC_REG.REG0x4C->bits.TESTPATTERN = 0;

	bk7011_cal_saradc_runorstop(cali_saradc_desc, 0);

	return 0;
}

void bk7011_set_const_iqcal_p(INT32 const_iqcal_p)
{
	gcali_result.const_iqcal_p = const_iqcal_p;
}

void bk7011_micopwr_config_tssi_read_prepare(void)
{
	BK7238_TRX_RAM.REG0x0.bits.enDCcal = 0;
	BK7238_TRX_RAM.REG0x0.bits.enIQcal = 0;
	BK7238_TRX_RAM.REG0x0.bits.enPcal = 1;
	BK7238_TRX_RAM.REG0xD.bits.entssi = 1;

	//BK7238_TRX_RAM.REG0x12.bits.buftstselection = 3;

	CAL_WR_TRXREGS(0x0);
	CAL_WR_TRXREGS(0xD);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	//CAL_WR_TRXREGS(0x12);
}

static INT32 bk7011_get_i_tx_dc(INT16 i_comp)
{
	BK7238_RC_REG.REG0x4F->bits.TXIDCCOMP = i_comp;
	return bk7011_cal_saradc_read(cali_saradc_desc);
}

static INT32 bk7011_get_q_tx_dc(INT16 q_comp)
{
	BK7238_RC_REG.REG0x4F->bits.TXQDCCOMP = q_comp;
	return bk7011_cal_saradc_read(cali_saradc_desc);
}

typedef INT32 (*get_value)(INT16);
typedef float (*get_float)(INT16);
INT16 bk7011_cal_local_minimum(INT16 low,INT16 high,get_value fp)
{
	INT16 left=high-0.618*(high-low);
	INT16 right=low+0.618*(high-low);
	INT32 detect_left=fp(left);
	INT32 detect_right=fp(right);
	INT16 delta=1;
	INT16 index=0;

	while(1)
	{
		if(detect_left>=detect_right)
		{
			low=left;
			if(high-low<=delta)
			{
				index=high;
				break;
			}
			else
			{
				detect_left=detect_right;
				left=right;
				right=low+0.618*(high-low);
				detect_right=fp(right);
			}
		}
		else
		{
			high=right;
			if(high-low<=delta)
			{
				index=high;
				break;
			}
			else
			{
				detect_right=detect_left;
				right=left;
				left=high-0.618*(high-low);
				detect_left=fp(left);
			}
		}
	}
	return index;
}


/**
 * find BK7238_RC_RAM.REG0x4F.bits.TXIDCCOMP/TXQDCCOMP in [0x0, 0x800] that tssi(IQ) = threshold + tssi(MIN)
 * fix I/QCONST
 * fix QCONST
 */
 #if 0
INT32 bk7011_cal_tx_dc(INT32 tx_dc_cal_mode)
{
	INT32 detect_dc_low = 0;
	INT32 detect_dc_high = 0;
	INT16 high, low;
	INT32 gold_index = 0;
	INT32 i_index, q_index;
	INT16 search_thrd = 32 * BK_TX_DAC_COEF * 3 / 2;//shuguang20220610:enlarge search range 0x80->0xC0
	INT16 min_offset = MINOFFSET;
	/*step 4*/

	bk7011_cal_saradc_runorstop(cali_saradc_desc, 1);

	BK7238_TRX_RAM.REG0x7.bits.txif_2rd_b = 0x1;
	BK7238_TRX_RAM.REG0x7.bits.txif_2rd_g = 0x1;
	BK7238_TRX_RAM.REG0x7.bits.abws_en = 0x0;
	BK7238_TRX_RAM.REG0xD.bits.entssi = 1;
	//BK7238_TRX_RAM.REG0x12.bits.buftstselection = 3;
	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = 0x200;//
	CAL_WR_TRXREGS(0x7);
	CAL_WR_TRXREGS(0xD);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	//CAL_WR_TRXREGS(0x12);
	if(tx_dc_cal_mode == TX_DC_CAL)
	{
		BK7238_TRX_RAM.REG0xD.value = TRX_REG_0XD_TX_IQ_VAL;  //BK7011TRXREG0xD;//
		CAL_WR_TRXREGS(0xD);
		BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
		bk7011_set_tx_pa(gi_dc_tx_pa_dgainPA30, gi_dc_tx_pa_dgainPAD30, gi_cal_tx_rgm, gi_cal_tx_gmgain);
	}
	else if (tx_dc_cal_mode == TX_DC_CAL_IQ)
	{
		BK7238_TRX_RAM.REG0xD.value = TRX_REG_0XD_TX_IQ_VAL;  //BK7011TRXREG0xD;//
		CAL_WR_TRXREGS(0xD);
		BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
		bk7011_set_tx_pa(gi_dc_tx_pa_dgainPA30, gi_dc_tx_pa_dgainPAD30, gi_cal_tx_rgm, gi_cal_tx_gmgain);
	}
	else if (tx_dc_cal_mode == TX_DC_LOOPBACK_CAL_IQ)
	{
		BK7238_TRX_RAM.REG0xD.value = TRX_REG_0XD_TX_LOOPBACK_IQ_VAL;
		CAL_WR_TRXREGS(0xD);
		BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
		bk7011_set_tx_pa(gi_dc_tx_loopback_pa_dgainPA30, gi_dc_tx_loopback_pa_dgainbuf30, gi_cal_tx_rgm, gi_cal_tx_gmgain);
	}

	if(tx_dc_cal_mode == TX_DC_CAL)
	{
		CAL_PRT("\r\nbk7011_cal_tx_dc: \r\n");
	}
	if(tx_dc_cal_mode == TX_DC_CAL_IQ)
	{
		CAL_PRT("\r\nbk7011_cal_tx_dc_iq: \r\n");
	}
	else if (tx_dc_cal_mode == TX_DC_LOOPBACK_CAL_IQ)
	{
		CAL_PRT("\r\nbk7011_cal_tx_loopback_dc_iq: \r\n");
	}
	CAL_PRT("pactrl  = %d\r\n", BK7238_TRX_RAM.REG0xC.bits.pactrl );
	CAL_PRT("padctrl =%d\r\n",  BK7238_TRX_RAM.REG0xC.bits.padctrl);
	//[-512 511]---->[0,BK_TX_DAC_UNSIGNED_MASK];

	//20170330
	BK7238_RC_REG.REG0x4F->bits.TXIDCCOMP = 0x800;//wyg
	BK7238_RC_REG.REG0x4F->bits.TXQDCCOMP = 0x800;//wyg
	BK7238_RC_REG.REG0x50->bits.TXIGAINCOMP=0xfff;//wyg
	BK7238_RC_REG.REG0x50->bits.TXQGAINCOMP=0xfff;//wyg
	BK7238_RC_REG.REG0x51->bits.TXPHASECOMP =  0x800;//wyg
	BK7238_RC_REG.REG0x51->bits.TXTY2 = 0x800;//wyg

	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = UNSIGNEDOFFSET10;
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = UNSIGNEDOFFSET10;
	BK7238_RC_REG.REG0x4C->bits.TXCOMPDIS = 0;
	BK7238_RC_REG.REG0x4C->bits.TESTPATTERN = 1;

	BK7238_TRX_RAM.REG0x0.bits.enDCcal = 1;
	BK7238_TRX_RAM.REG0x0.bits.enIQcal = 0;
	BK7238_TRX_RAM.REG0x0.bits.enPcal = 0;
	BK7238_TRX_RAM.REG0x0.bits.tssi_atten = 7;
	BK7238_TRX_RAM.REG0x0.bits.tssiIQ_gc = 0;
	BK7238_TRX_RAM.REG0x0.bits.tssiDC_gc = 0;
	BK7238_TRX_RAM.REG0x0.bits.tssi_dc = 3;
	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 1;
	//20170330
	BK7238_TRX_RAM.REG0xC.bits.pamapen = 0;
	BK7238_TRX_RAM.REG0xC.bits.Dibias = 1;		//DC

	CAL_WR_TRXREGS(0x0);
	CAL_WR_TRXREGS(0xC);
	CAL_WR_TRXREGS(0xF);
	cal_delay(CAL_TX_NUM);//first sar dac delay needs double time

	CAL_WARN("TX_DC:TRX_0=%x,TRX_6=%x,TRX_C=%x,TRX_D=%x,RC_0=%x,RC_4C=%x\r\n",
			BK7238_TRX_REG.REG0x0->value,
			BK7238_TRX_REG.REG0x6->value,
			BK7238_TRX_REG.REG0xC->value,
			BK7238_TRX_REG.REG0xD->value,
			BK7238_RC_REG.REG0x0->value,
			BK7238_RC_REG.REG0x4C->value);

	min_offset = MINOFFSET;
	do //fix default Q, calibrate I
	{
		// I DC calibration;
		BK7238_RC_REG.REG0x4F->bits.TXQDCCOMP = UNSIGNEDOFFSET10 + 0; //default

		if(tx_dc_cal_mode == TX_DC_CAL)
		{
			low = UNSIGNEDOFFSET10 - min_offset ;
			high = UNSIGNEDOFFSET10 + min_offset ;
		}
		else if (tx_dc_cal_mode == TX_DC_CAL_IQ)
		{
			low = UNSIGNEDOFFSET10 - min_offset ;
			high = UNSIGNEDOFFSET10 + min_offset ;
		}
		else if (tx_dc_cal_mode == TX_DC_LOOPBACK_CAL_IQ)
		{
			low = UNSIGNEDOFFSET10 - 3 * min_offset ;
			high = UNSIGNEDOFFSET10 + 3 * min_offset ;
		}
		else
		{
			low = BK7238_RC_REG.REG0x4F->bits.TXIDCCOMP;
			high = BK7238_RC_REG.REG0x4F->bits.TXIDCCOMP;
		}

		detect_dc_low = bk7011_get_i_tx_dc(low);


		detect_dc_high = bk7011_get_i_tx_dc(high);
		//Step 1 3~6 search;

		CAL_TIM_PRT("%d:(low=0x%x) detect_dc_low=%d,(high=0x%x) detect_dc_high=%d\n", __LINE__, low, detect_dc_low, high, detect_dc_high);
		if ((detect_dc_low == BK_TX_ADC_UNSIGNED_MAX) && (detect_dc_high == BK_TX_ADC_UNSIGNED_MAX)) {
			min_offset = min_offset / 2;
			if (min_offset > 2) {
				continue;
			}
		}

		if (detect_dc_low < detect_dc_high)
		{
			high = BK_TX_DAC_SIGNED_MAX;
			low = high - search_thrd;
		}
		else
		{
			low = BK_TX_DAC_SIGNED_MIN;
			high = low + search_thrd;
		}

		detect_dc_high = bk7011_get_i_tx_dc(high);
		detect_dc_low = bk7011_get_i_tx_dc(low);

		CAL_TIM_PRT("%d:(low=0x%x) detect_dc_low=%d,(high=0x%x) detect_dc_high=%d\n", __LINE__, low, detect_dc_low, high, detect_dc_high);
		do
		{
			if(detect_dc_low < detect_dc_high)
			{
				high = ((low + high) >> 1) + (((low + high) & 0x01) ? 1 : 0);
				detect_dc_high = bk7011_get_i_tx_dc(high);

			}
			else
			{
				low = ((low + high) >> 1) + (((low + high) & 0x01) ? 1 : 0);
				detect_dc_low = bk7011_get_i_tx_dc(low);
			}
		CAL_TIM_PRT("%d:(low=0x%x) detect_dc_low=%d,(high=0x%x) detect_dc_high=%d\n", __LINE__, low, detect_dc_low, high, detect_dc_high);
		}
		while((high - low) > 1);
		i_index = ((detect_dc_low < detect_dc_high) ? low : high);
		break;
	}while (1);

	min_offset = MINOFFSET;
	do //fix calibrated I, calibrated Q
	{
		// Q DC calibration;
		//Step 1 3~6 search;
		if ((tx_dc_cal_mode == TX_DC_CAL) || (tx_dc_cal_mode == TX_DC_CAL_IQ))
		{
			low = UNSIGNEDOFFSET10 - min_offset ;
			high = UNSIGNEDOFFSET10 + min_offset ;
		}
		else if (tx_dc_cal_mode == TX_DC_LOOPBACK_CAL_IQ)
		{
			low = UNSIGNEDOFFSET10 - 3 * min_offset ;
			high = UNSIGNEDOFFSET10 + 3 * min_offset ;
		}

		//20170330
		BK7238_RC_REG.REG0x4F->bits.TXIDCCOMP = i_index; //default

		detect_dc_low = bk7011_get_q_tx_dc(low);
		detect_dc_high = bk7011_get_q_tx_dc(high);

		CAL_TIM_PRT("%d:(low=0x%x) detect_dc_low=%d,(high=0x%x) detect_dc_high=%d\n", __LINE__, low, detect_dc_low, high, detect_dc_high);
		if ((detect_dc_low == BK_TX_ADC_UNSIGNED_MAX) && (detect_dc_high == BK_TX_ADC_UNSIGNED_MAX)) {
			min_offset = min_offset / 2;
			if (min_offset > 2) {
				continue;
			}
		}

		if(detect_dc_low < detect_dc_high)
		{

			high = BK_TX_DAC_SIGNED_MAX;
			low = high - search_thrd;
		}
		else
		{
			low = BK_TX_DAC_SIGNED_MIN;
			high = low + search_thrd;
		}

		detect_dc_high = bk7011_get_q_tx_dc(high);
		detect_dc_low = bk7011_get_q_tx_dc(low);
		CAL_TIM_PRT("%d:(low=0x%x) detect_dc_low=%d,(high=0x%x) detect_dc_high=%d\n", __LINE__, low, detect_dc_low, high, detect_dc_high);

		do
		{
			if(detect_dc_low < detect_dc_high)
			{
				//high = ((low + high) >> 1) + (((low + high) & 0x01) ? 1 : 0);
				high = high - ((high + 7 - low) >> 3);
				detect_dc_high = bk7011_get_q_tx_dc(high);

			}
			else
			{
				//low = ((low + high) >> 1) + (((low + high) & 0x01) ? 1 : 0);
				low = low + ((high + 7 - low) >> 3);
				detect_dc_low = bk7011_get_q_tx_dc(low);
			}
		CAL_TIM_PRT("%d:(low=0x%x) detect_dc_low=%d,(high=0x%x) detect_dc_high=%d\n", __LINE__, low, detect_dc_low, high, detect_dc_high);
		}
		while((high - low) > 1);
		q_index = ((detect_dc_low < detect_dc_high) ? low : high);
		break;
	}while (1);

	min_offset = MINOFFSET;
	do //fix calibrated Q, calibrated I again
	{
		// 2nd  I DC calibration;
		//Step 1 3~6 search;
		if ((tx_dc_cal_mode == TX_DC_CAL) || (tx_dc_cal_mode == TX_DC_CAL_IQ))
		{
			low = UNSIGNEDOFFSET10 - min_offset ;
			high = UNSIGNEDOFFSET10 + min_offset ;
		}
		else// (tx_dc_cal_mode == TX_DC_LOOPBACK_CAL_IQ)
		{
			low = UNSIGNEDOFFSET10 - 3 * min_offset ;
			high = UNSIGNEDOFFSET10 + 3 * min_offset ;
		}
		//20170330

		//BK7238_TRX_RAM.REG0x0.bits.tssiDC_gc = 3;//wyg
		CAL_WR_TRXREGS(0x0);
		BK7238_RC_REG.REG0x4F->bits.TXQDCCOMP = q_index; // optimum

		detect_dc_low = bk7011_get_i_tx_dc(low);
		detect_dc_high = bk7011_get_i_tx_dc(high);

		CAL_TIM_PRT("%d:(low=0x%x) detect_dc_low=%d,(high=0x%x) detect_dc_high=%d\n", __LINE__, low, detect_dc_low, high, detect_dc_high);
		if ((detect_dc_low == BK_TX_ADC_UNSIGNED_MAX) && (detect_dc_high == BK_TX_ADC_UNSIGNED_MAX)) {
			min_offset = min_offset / 2;
			if (min_offset > 2) {
				continue;
			}
		}

		if(detect_dc_low < detect_dc_high)
		{
			high = BK_TX_DAC_SIGNED_MAX;
			low = high - search_thrd;
		}
		else
		{
			low = BK_TX_DAC_SIGNED_MIN;
			high = low + search_thrd;
		}

		detect_dc_high = bk7011_get_i_tx_dc(high);
		detect_dc_low = bk7011_get_i_tx_dc(low);

		CAL_TIM_PRT("%d:adc(0x%x)=%d,adc(0x%x)=%d\n", __LINE__, low, detect_dc_low, high, detect_dc_high);
		do
		{
			if(detect_dc_low < detect_dc_high)
			{
				//high = ((low + high) >> 1) + (((low + high) & 0x01) ? 1 : 0);
				high = high - ((high + 7 - low) >> 3);
				detect_dc_high = bk7011_get_i_tx_dc(high);
			}
			else
			{
				//low = ((low + high) >> 1) + (((low + high) & 0x01) ? 1 : 0);
				low = low + ((high + 7 - low) >> 3);
				detect_dc_low = bk7011_get_i_tx_dc(low);
			}
		CAL_TIM_PRT("%d:(low=0x%x) detect_dc_low=%d,(high=0x%x) detect_dc_high=%d\n", __LINE__, low, detect_dc_low, high, detect_dc_high);
		}
		while((high - low) > 1);
		i_index = ((detect_dc_low < detect_dc_high) ? low : high);
		break;
	}while (1);

	if(tx_dc_cal_mode == TX_DC_CAL)
	{
		gcali_result.gtx_i_dc_comp = i_index ;//190614 I compensate
		CAL_WARN("gtx_i_dc_comp:0x%x\r\n", gcali_result.gtx_i_dc_comp);
	}
	else if(tx_dc_cal_mode == TX_DC_CAL_IQ)
	{
		gcali_result.gtx_i_dc_comp = i_index;
		CAL_WARN("gtx_i_dc_comp_iq:0x%x\r\n", gcali_result.gtx_i_dc_comp);
	}

	if(tx_dc_cal_mode == TX_DC_CAL)
	{
		gcali_result.gtx_q_dc_comp = q_index ;//190614 Q compensate
		CAL_WARN("gtx_q_dc_comp:0x%x\r\n", gcali_result.gtx_q_dc_comp);
	}
	else if(tx_dc_cal_mode == TX_DC_CAL_IQ)
	{
		gcali_result.gtx_q_dc_comp = q_index;
		CAL_WARN("gtx_q_dc_comp_iq:0x%x\r\n", gcali_result.gtx_q_dc_comp);
	}

	gold_index = q_index + (i_index << 16);

	/* restore changed registers */
	BK7238_TRX_RAM.REG0x0.bits.enDCcal = 0;
	BK7238_TRX_RAM.REG0xD.value = TRX_REG_0XD_VAL;
	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 0;

	CAL_WR_TRXREGS(0x0);
	CAL_WR_TRXREGS(0xD);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	CAL_WR_TRXREGS(0xF);

	bk7011_cal_saradc_runorstop(cali_saradc_desc, 0);

	return gold_index;
}
#else
INT32 bk7011_cal_tx_dc(INT32 tx_dc_cal_mode)
{
	INT32 detect_dc_low=0;
	INT32 detect_dc_high=0;
    INT16 high, low;
    INT32 i_index=0, q_index=0;
	INT16 search_thrd = 32 * BK_TX_DAC_COEF * 3 / 2;//shuguang20220610:enlarge search range 0x80->0xC0
	INT16 min_offset = MINOFFSET;
	/*step 4*/

	bk7011_cal_saradc_runorstop(cali_saradc_desc, 1);

	BK7238_TRX_RAM.REG0x7.bits.txif_2rd_b = 0x1;
	BK7238_TRX_RAM.REG0x7.bits.txif_2rd_g = 0x1;
	BK7238_TRX_RAM.REG0x7.bits.abws_en = 0x0;
	BK7238_TRX_RAM.REG0xD.bits.entssi = 1;
	//BK7238_TRX_RAM.REG0x12.bits.buftstselection = 3;
	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = 0x300;//
	CAL_WR_TRXREGS(0x7);
	CAL_WR_TRXREGS(0xD);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	//CAL_WR_TRXREGS(0x12);
	if(tx_dc_cal_mode == TX_DC_CAL)
	{
		BK7238_TRX_RAM.REG0xD.value = TRX_REG_0XD_TX_IQ_VAL;  //BK7011TRXREG0xD;//
		CAL_WR_TRXREGS(0xD);
		BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
		bk7011_set_tx_pa(gi_dc_tx_pa_dgainPA30, gi_dc_tx_pa_dgainPAD30, gi_cal_tx_rgm, gi_cal_tx_gmgain);
	}
	else if (tx_dc_cal_mode == TX_DC_CAL_IQ)
	{
		BK7238_TRX_RAM.REG0xD.value = TRX_REG_0XD_TX_IQ_VAL;  //BK7011TRXREG0xD;//
		CAL_WR_TRXREGS(0xD);
		BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
		bk7011_set_tx_pa(gi_dc_tx_pa_dgainPA30, gi_dc_tx_pa_dgainPAD30, gi_cal_tx_rgm, gi_cal_tx_gmgain);
	}
	else if (tx_dc_cal_mode == TX_DC_LOOPBACK_CAL_IQ)
	{
		BK7238_TRX_RAM.REG0xD.value = TRX_REG_0XD_TX_LOOPBACK_IQ_VAL;
		CAL_WR_TRXREGS(0xD);
		BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
		bk7011_set_tx_pa(gi_dc_tx_loopback_pa_dgainPA30, gi_dc_tx_loopback_pa_dgainbuf30, gi_cal_tx_rgm, gi_cal_tx_gmgain);
	}

	if(tx_dc_cal_mode == TX_DC_CAL)
	{
		CAL_PRT("\r\nbk7011_cal_tx_dc: \r\n");
	}
	if(tx_dc_cal_mode == TX_DC_CAL_IQ)
	{
		CAL_PRT("\r\nbk7011_cal_tx_dc_iq: \r\n");
	}
	else if (tx_dc_cal_mode == TX_DC_LOOPBACK_CAL_IQ)
	{
		CAL_PRT("\r\nbk7011_cal_tx_loopback_dc_iq: \r\n");
	}
	CAL_PRT("pactrl  = %d\r\n", BK7238_TRX_RAM.REG0xC.bits.pactrl );
	CAL_PRT("padctrl =%d\r\n",  BK7238_TRX_RAM.REG0xC.bits.padctrl);
	//[-512 511]---->[0,BK_TX_DAC_UNSIGNED_MASK];

	//20170330
	BK7238_RC_REG.REG0x4F->bits.TXIDCCOMP = 0x800;//wyg
	BK7238_RC_REG.REG0x4F->bits.TXQDCCOMP = 0x800;//wyg
	BK7238_RC_REG.REG0x50->bits.TXIGAINCOMP=0xfff;//wyg
	BK7238_RC_REG.REG0x50->bits.TXQGAINCOMP=0xfff;//wyg
	BK7238_RC_REG.REG0x51->bits.TXPHASECOMP =  0x800;//wyg
	BK7238_RC_REG.REG0x51->bits.TXTY2 = 0x800;//wyg

	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = UNSIGNEDOFFSET10;
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = UNSIGNEDOFFSET10;
	BK7238_RC_REG.REG0x4C->bits.TXCOMPDIS = 0;
	BK7238_RC_REG.REG0x4C->bits.TESTPATTERN = 1;

	BK7238_TRX_RAM.REG0x0.bits.enDCcal = 1;
	BK7238_TRX_RAM.REG0x0.bits.enIQcal = 0;
	BK7238_TRX_RAM.REG0x0.bits.enPcal = 0;
	BK7238_TRX_RAM.REG0x0.bits.tssi_atten = 7;
	BK7238_TRX_RAM.REG0x0.bits.tssiIQ_gc = 0;
	BK7238_TRX_RAM.REG0x0.bits.tssiDC_gc = 0;
	BK7238_TRX_RAM.REG0x0.bits.tssi_dc = 3;
	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 1;
	//20170330
	BK7238_TRX_RAM.REG0xC.bits.pamapen = 0;
	BK7238_TRX_RAM.REG0xC.bits.Dibias = 7;		//DC

	CAL_WR_TRXREGS(0x0);
	CAL_WR_TRXREGS(0xC);
	CAL_WR_TRXREGS(0xF);
	cal_delay(CAL_TX_NUM);//first sar dac delay needs double time

	CAL_WARN("TX_DC:TRX_0=%x,TRX_6=%x,TRX_C=%x,TRX_D=%x,RC_0=%x,RC_4C=%x\r\n",
			BK7238_TRX_REG.REG0x0->value,
			BK7238_TRX_REG.REG0x6->value,
			BK7238_TRX_REG.REG0xC->value,
			BK7238_TRX_REG.REG0xD->value,
			BK7238_RC_REG.REG0x0->value,
			BK7238_RC_REG.REG0x4C->value);

	//yiming20230119: switch channel to avoid rfpll unlock
	BK7238_TRX_RAM.REG0x5.bits.chspi = 0x05;
	CAL_WR_TRXREGS(0x5);
	delay100us(1);//delay 100us for RFPLL

	BK7238_TRX_RAM.REG0x5.bits.chspi = 0x00;
	CAL_WR_TRXREGS(0x5);
	delay100us(1);//delay 100us for RFPLL

	do //fix default Q, calibrate I
	{
		// I DC calibration;
		BK7238_RC_REG.REG0x4F->bits.TXQDCCOMP = UNSIGNEDOFFSET10 + 0; //default
		if(tx_dc_cal_mode == TX_DC_CAL)
		{
			low = UNSIGNEDOFFSET10 - min_offset ;
			high = UNSIGNEDOFFSET10 + min_offset ;
		}
		else if (tx_dc_cal_mode == TX_DC_CAL_IQ)
		{
			low = UNSIGNEDOFFSET10 - min_offset ;
			high = UNSIGNEDOFFSET10 + min_offset ;
		}
		else if (tx_dc_cal_mode == TX_DC_LOOPBACK_CAL_IQ)
		{
			low = UNSIGNEDOFFSET10 - 3 * min_offset ;
			high = UNSIGNEDOFFSET10 + 3 * min_offset ;
		}
		else
		{
			low = BK7238_RC_REG.REG0x4F->bits.TXIDCCOMP;
			high = BK7238_RC_REG.REG0x4F->bits.TXIDCCOMP;
		}


		detect_dc_low = bk7011_get_i_tx_dc(low);

		detect_dc_high = bk7011_get_i_tx_dc(high);
		//Step 1 3~6 search;

		CAL_TIM_PRT("%d:(low=0x%x) detect_dc_low=%d,(high=0x%x) detect_dc_high=%d\n", __LINE__, low, detect_dc_low, high, detect_dc_high);
		if ((detect_dc_low == BK_TX_ADC_UNSIGNED_MAX) && (detect_dc_high == BK_TX_ADC_UNSIGNED_MAX)) {
			min_offset = min_offset / 2;
			if (min_offset > 2) {
				continue;
			}
		}

		if (detect_dc_low < detect_dc_high)
		{
			high = BK_TX_DAC_SIGNED_MAX;
			low = high - search_thrd;
		}
		else
		{
			low = BK_TX_DAC_SIGNED_MIN;
			high = low + search_thrd;
		}
		
		i_index=bk7011_cal_local_minimum(low, high, bk7011_get_i_tx_dc);
		break;

	}while (1);

	do //fix calibrated I, calibrated Q
	{
		// Q DC calibration;
		//Step 1 3~6 search;

		if ((tx_dc_cal_mode == TX_DC_CAL) || (tx_dc_cal_mode == TX_DC_CAL_IQ))
		{
			low = UNSIGNEDOFFSET10 - min_offset ;
			high = UNSIGNEDOFFSET10 + min_offset ;
		}
		else if (tx_dc_cal_mode == TX_DC_LOOPBACK_CAL_IQ)
		{
			low = UNSIGNEDOFFSET10 - 3 * min_offset ;
			high = UNSIGNEDOFFSET10 + 3 * min_offset ;
		}

		//20170330
		BK7238_RC_REG.REG0x4F->bits.TXIDCCOMP = i_index; //default


		detect_dc_low = bk7011_get_q_tx_dc(low);
		detect_dc_high = bk7011_get_q_tx_dc(high);

		CAL_TIM_PRT("%d:(low=0x%x) detect_dc_low=%d,(high=0x%x) detect_dc_high=%d\n", __LINE__, low, detect_dc_low, high, detect_dc_high);
		if ((detect_dc_low == BK_TX_ADC_UNSIGNED_MAX) && (detect_dc_high == BK_TX_ADC_UNSIGNED_MAX)) {
			min_offset = min_offset / 2;
			if (min_offset > 2) {
				continue;
			}
		}

		if(detect_dc_low < detect_dc_high)
		{

			high = BK_TX_DAC_SIGNED_MAX;
			low = high - search_thrd;
		}
		else
		{
			low = BK_TX_DAC_SIGNED_MIN;
			high = low + search_thrd;
		}		
		q_index=bk7011_cal_local_minimum(low, high, bk7011_get_q_tx_dc);
		break;
	}while (1);


	do //fix calibrated Q, calibrated I again
	{
		// 2nd  I DC calibration;
		//Step 1 3~6 search;

		if ((tx_dc_cal_mode == TX_DC_CAL) || (tx_dc_cal_mode == TX_DC_CAL_IQ))
		{
			low = UNSIGNEDOFFSET10 - min_offset ;
			high = UNSIGNEDOFFSET10 + min_offset ;
		}
		else// (tx_dc_cal_mode == TX_DC_LOOPBACK_CAL_IQ)
		{
			low = UNSIGNEDOFFSET10 - 3 * min_offset ;
			high = UNSIGNEDOFFSET10 + 3 * min_offset ;
		}
		//20170330

		//BK7238_TRX_RAM.REG0x0.bits.tssiDC_gc = 3;//wyg
		CAL_WR_TRXREGS(0x0);
		BK7238_RC_REG.REG0x4F->bits.TXQDCCOMP = q_index; // optimum

		detect_dc_low = bk7011_get_i_tx_dc(low);
		detect_dc_high = bk7011_get_i_tx_dc(high);
		CAL_TIM_PRT("%d:(low=0x%x) detect_dc_low=%d,(high=0x%x) detect_dc_high=%d\n", __LINE__, low, detect_dc_low, high, detect_dc_high);
		if ((detect_dc_low == BK_TX_ADC_UNSIGNED_MAX) && (detect_dc_high == BK_TX_ADC_UNSIGNED_MAX)) {
			min_offset = min_offset / 2;
			if (min_offset > 2) {
				continue;
			}
		}
		
		if (detect_dc_low < detect_dc_high)
		{
			high = BK_TX_DAC_SIGNED_MAX;
			low = high - search_thrd;
		}
		else
		{
			low = BK_TX_DAC_SIGNED_MIN;
			high = low + search_thrd;
		}
		i_index=bk7011_cal_local_minimum(low, high, bk7011_get_i_tx_dc);
		break;
	}while (1);

	if(tx_dc_cal_mode == TX_DC_CAL)
	{
		gcali_result.gtx_i_dc_comp = i_index ;//190614 I compensate
		gcali_result.gtx_q_dc_comp = q_index ;//190614 Q compensate
		CAL_WARN("gtx_i_dc_comp:0x%x\r\n", gcali_result.gtx_i_dc_comp);
		CAL_WARN("gtx_q_dc_comp:0x%x\r\n", gcali_result.gtx_q_dc_comp);
	}
	else if(tx_dc_cal_mode == TX_DC_CAL_IQ)
	{
		gcali_result.gtx_i_dc_comp = i_index;
		gcali_result.gtx_q_dc_comp = q_index;
		CAL_WARN("gtx_i_dc_comp_iq:0x%x\r\n", gcali_result.gtx_i_dc_comp);
		CAL_WARN("gtx_q_dc_comp_iq:0x%x\r\n", gcali_result.gtx_q_dc_comp);
	}

	/* restore changed registers */
	BK7238_TRX_RAM.REG0x0.bits.enDCcal = 0;
	BK7238_TRX_RAM.REG0xD.value = TRX_REG_0XD_VAL;
	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 0;

	CAL_WR_TRXREGS(0x0);
	CAL_WR_TRXREGS(0xD);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	CAL_WR_TRXREGS(0xF);
	bk7011_cal_saradc_runorstop(cali_saradc_desc, 0);

	return q_index + (i_index << 16);
}
#endif

#if READ_TSSI_AFTER_PA
static INT32 bk7011_get_tx_i_gain(INT16 i_comp)
{
	BK7238_RC_REG.REG0x50->bits.TXIGAINCOMP = i_comp;
	INT32 detector_i_gain_p, detector_i_gain_n, detector_i_gain;
	INT32 temp_iqcal_p = (INT32)((float)gcali_result.const_iqcal_p * 1.4);

	if (temp_iqcal_p > UNSIGNEDOFFSET10 - 1) {
		temp_iqcal_p = UNSIGNEDOFFSET10 - 1;
	}

	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = UNSIGNEDOFFSET10 + temp_iqcal_p;
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = UNSIGNEDOFFSET10 + 0;
	detector_i_gain_p = bk7011_cal_saradc_read(cali_saradc_desc);

	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = UNSIGNEDOFFSET10 - temp_iqcal_p;//wyg
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = UNSIGNEDOFFSET10 + 0;//wyg
	detector_i_gain_n = bk7011_cal_saradc_read(cali_saradc_desc);//wyg

	detector_i_gain = detector_i_gain_p + detector_i_gain_n;
	CAL_TIM_PRT("%d:detector_i_gain_p=%d,detector_i_gain_n=%d,detector_i_gain=%d\n", __LINE__, detector_i_gain_p, detector_i_gain_n, detector_i_gain);

	return detector_i_gain;
}

static INT32 bk7011_get_tx_q_gain(INT16 q_comp)
{
	BK7238_RC_REG.REG0x50->bits.TXQGAINCOMP = q_comp;
	INT32 detector_q_gain_p, detector_q_gain_n, detector_q_gain;
	INT32 temp_iqcal_p = (INT32)((float)gcali_result.const_iqcal_p * 1.4);

	if (temp_iqcal_p > UNSIGNEDOFFSET10 - 1) {
		temp_iqcal_p = UNSIGNEDOFFSET10 - 1;
	}

	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = UNSIGNEDOFFSET10 + 0;
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = UNSIGNEDOFFSET10 + temp_iqcal_p;
	detector_q_gain_p = bk7011_cal_saradc_read(cali_saradc_desc);

	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = UNSIGNEDOFFSET10 + 0;//wyg
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = UNSIGNEDOFFSET10 - temp_iqcal_p;//wyg
	detector_q_gain_n = bk7011_cal_saradc_read(cali_saradc_desc);//wyg

	detector_q_gain = detector_q_gain_p + detector_q_gain_n;
	CAL_TIM_PRT("%d:detector_q_gain_p=%d,detector_q_gain_n=%d,detector_q_gain=%d\n", __LINE__, detector_q_gain_p, detector_q_gain_n, detector_q_gain);

	return detector_q_gain;
}
#else 
static INT32 bk7011_get_tx_i_gain(INT16 i_comp)
{
	BK7238_RC_REG.REG0x50->bits.TXIGAINCOMP = i_comp;
	INT32 detector_i_gain_p, detector_i_gain_n, detector_i_gain;
	INT32 temp_iqcal_p = gcali_result.const_iqcal_p;

	if (temp_iqcal_p > UNSIGNEDOFFSET10 - 1) {
		temp_iqcal_p = UNSIGNEDOFFSET10 - 1;
	}

	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = UNSIGNEDOFFSET10 + temp_iqcal_p;
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = UNSIGNEDOFFSET10 + 0;
	detector_i_gain_p = bk7011_cal_saradc_read(cali_saradc_desc);

	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = UNSIGNEDOFFSET10 - temp_iqcal_p;//wyg
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = UNSIGNEDOFFSET10 + 0;//wyg
	detector_i_gain_n = bk7011_cal_saradc_read(cali_saradc_desc);//wyg

	detector_i_gain = detector_i_gain_p + detector_i_gain_n;
	CAL_TIM_PRT("%d:i_comp=0x%x,detector_i_gain_p=%d,detector_i_gain_n=%d,detector_i_gain=%d\n", __LINE__, i_comp, detector_i_gain_p, detector_i_gain_n, detector_i_gain);

	return detector_i_gain;
}

static INT32 bk7011_get_tx_q_gain(INT16 q_comp)
{
	BK7238_RC_REG.REG0x50->bits.TXQGAINCOMP = q_comp;
	INT32 detector_q_gain_p, detector_q_gain_n, detector_q_gain;
	INT32 temp_iqcal_p = gcali_result.const_iqcal_p;

	if (temp_iqcal_p > UNSIGNEDOFFSET10 - 1) {
		temp_iqcal_p = UNSIGNEDOFFSET10 - 1;
	}

	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = UNSIGNEDOFFSET10 + 0;
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = UNSIGNEDOFFSET10 + temp_iqcal_p;
	detector_q_gain_p = bk7011_cal_saradc_read(cali_saradc_desc);

	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = UNSIGNEDOFFSET10 + 0;//wyg
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = UNSIGNEDOFFSET10 - temp_iqcal_p;//wyg
	detector_q_gain_n = bk7011_cal_saradc_read(cali_saradc_desc);//wyg

	detector_q_gain = detector_q_gain_p + detector_q_gain_n;
	CAL_TIM_PRT("%d:q_comp=0x%x,detector_q_gain_p=%d,detector_q_gain_n=%d,detector_q_gain=%d\n", __LINE__, q_comp,detector_q_gain_p, detector_q_gain_n, detector_q_gain);

	return detector_q_gain;
}
#endif

static INT32 bk7011_get_tx_i_phase(void)
{
	INT32 detector_i_phase_n, detector_i_phase_p, detector_i_phase;


	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = UNSIGNEDOFFSET10 + gcali_result.const_iqcal_p;
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = UNSIGNEDOFFSET10 - gcali_result.const_iqcal_p;
	detector_i_phase_p = bk7011_cal_saradc_read(cali_saradc_desc);

	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = UNSIGNEDOFFSET10 - (gcali_result.const_iqcal_p);
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = UNSIGNEDOFFSET10 + (gcali_result.const_iqcal_p);
	detector_i_phase_n = bk7011_cal_saradc_read(cali_saradc_desc);

	detector_i_phase = detector_i_phase_p + detector_i_phase_n;//wyg
	CAL_TIM_PRT("%d:detector_i_phase_p=%d,detector_i_phase_n=%d,detector_i_phase=%d\n", __LINE__, detector_i_phase_p, detector_i_phase_n, detector_i_phase);

	return detector_i_phase;
}

static INT32 bk7011_get_tx_q_phase(void)
{
	INT32 detector_q_phase_n, detector_q_phase_p, detector_q_phase;

	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = UNSIGNEDOFFSET10 + gcali_result.const_iqcal_p;
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = UNSIGNEDOFFSET10 + gcali_result.const_iqcal_p;
	detector_q_phase_p = bk7011_cal_saradc_read(cali_saradc_desc);

	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = UNSIGNEDOFFSET10 - (gcali_result.const_iqcal_p);
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = UNSIGNEDOFFSET10 - (gcali_result.const_iqcal_p);
	detector_q_phase_n = bk7011_cal_saradc_read(cali_saradc_desc);

	detector_q_phase = detector_q_phase_p + detector_q_phase_n;//wyg
	CAL_TIM_PRT("%d:detector_q_phase_p=%d,detector_q_phase_n=%d,detector_q_phase=%d\n", __LINE__, detector_q_phase_p, detector_q_phase_n, detector_q_phase);

	return detector_q_phase;
}

static INT32 bk7011_get_rx_i_avg_signed(void)
{
	INT32 val;
	val = BK7238_RC_REG.REG0x3C->bits.RXAVGIRD;

	return val;
}

static INT32 bk7011_get_rx_q_avg_signed(void)
{
	INT32 val;

	val = BK7238_RC_REG.REG0x3C->bits.RXAVGQRD;

	return val;
}


/**
 * find BK7238_RC_REG.REG0x50->bits.TXIGAINCOMP/TXQGAINCOMP in [0x0, 0x800] that tssi(IQ) = threshold + tssi(MIN)
 */


INT16 bk7011_cal_zero_point(INT16 low,INT16 high,INT32 value,get_value fp)
{
	//Only use in monotonic function
	INT16 delta=1;
	INT16 mid=0;
	INT32 detect_mid=0;
	if(fp(low)>fp(high))
	{
		while(delta<high-low)
		{
			mid=(low+high)/2;
			detect_mid=fp(mid);
			if(detect_mid>=value)
			{
				low=mid;
			}
			else
			{
				high=mid;
			}
		}
	}
	else
	{
		while(delta<high-low)
		{
			mid=(low+high)/2;
			detect_mid=fp(mid);
			if(detect_mid<=value)
			{
				low=mid;
			}
			else
			{
				high=mid;
			}
		}
	}
	return mid;
}

INT16 bk7011_cal_zero_point_float(INT16 low,INT16 high,float value,get_float fp)
{
	//Only use in monotonic function
	INT16 delta=1;
	INT16 mid=0;
	float detect_mid=0;
	if(fp(low)>fp(high))
	{
		while(delta<high-low)
		{
			mid=(low+high)/2;
			detect_mid=fp(mid);
			if(detect_mid>=value)
			{
				low=mid;
			}
			else
			{
				high=mid;
			}
		}
	}
	else
	{
		while(delta<high-low)
		{
			mid=(low+high)/2;
			detect_mid=fp(mid);
			if(detect_mid<=value)
			{
				low=mid;
			}
			else
			{
				high=mid;
			}
		}
	}
	return mid;
}
#if READ_TSSI_AFTER_PA
INT32  bk7011_cal_tx_gain_imbalance(INT32 tx_gain_imb_cal_mode)
{
    INT32 detector_i_gain;
    INT32 detector_q_gain;

	bk7011_cal_saradc_runorstop(cali_saradc_desc, 1);
	BK7238_RC_REG.REG0x50->bits.TXIGAINCOMP = BK_TX_DAC_UNSIGNED_MASK_GAIN;//1023;
	BK7238_RC_REG.REG0x50->bits.TXQGAINCOMP = BK_TX_DAC_UNSIGNED_MASK_GAIN;//1023;
	BK7238_RC_REG.REG0x4C->bits.TESTPATTERN = 1;
	BK7238_RC_REG.REG0x52->bits.TXIQSWAP = 0; /* I/Q SWAP*/

	//BK7238_TRX_RAM.REG0x12.bits.buftstselection = 3;

	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	//CAL_WR_TRXREGS(0x12);

	BK7238_TRX_RAM.REG0x0.bits.enDCcal = 0;
	BK7238_TRX_RAM.REG0x0.bits.tssiIQ_gc = 0;
	BK7238_TRX_RAM.REG0x0.bits.enIQcal = 1;
	BK7238_TRX_RAM.REG0x0.bits.enPcal = 0;

	BK7238_TRX_RAM.REG0xC.bits.Dibias = 1;		//gaim

	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 1;
	BK7238_TRX_RAM.REG0xD.bits.entssi = 1;
	BK7238_TRX_RAM.REG0xD.bits.entxsw= 0;
	BK7238_TRX_RAM.REG0xD.bits.entssiadc = 1;//20170503 enable TSSI
	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = 0xA0;
	CAL_WR_TRXREGS(0x0);
	CAL_WR_TRXREGS(0xC);
	CAL_WR_TRXREGS(0xD);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	CAL_WR_TRXREGS(0xF);
	//if(tx_gain_imb_cal_mode == TX_GAIN_IMB_CAL)
	{
		BK7238_RC_REG.REG0x4F->bits.TXIDCCOMP = gcali_result.gtx_i_dc_comp;
		BK7238_RC_REG.REG0x4F->bits.TXQDCCOMP = gcali_result.gtx_q_dc_comp;
	}

	bk7011_set_tx_pa(gi_gain_tx_pa_dgainPA30, gi_gain_tx_pa_dgainbuf30, gi_cal_tx_rgm, gi_cal_tx_gmgain);
	CAL_WARN("TX_GAIN:TRX_0=%x,TRX_6=%x,TRX_C=%x,TRX_D=%x,RC_0=%x,RC_4C=%x\r\n",
			BK7238_TRX_REG.REG0x0->value,
			BK7238_TRX_REG.REG0x6->value,
			BK7238_TRX_REG.REG0xC->value,
			BK7238_TRX_REG.REG0xD->value,
			BK7238_RC_REG.REG0x0->value,
			BK7238_RC_REG.REG0x4C->value);

	if(tx_gain_imb_cal_mode == TX_GAIN_IMB_CAL)
	{
		CAL_PRT("\r\nbk7011_cal_tx_gain_imbalance\r\n");
	}
	else
	{
		CAL_PRT("\r\nbk7011_cal_tx_loopback_gain_imbalance\r\n");
	}

	CAL_PRT("pactrl  = %d\r\n", BK7238_TRX_RAM.REG0xC.bits.pactrl );	  //??
	CAL_PRT("padctrl =%d\r\n",  BK7238_TRX_RAM.REG0xC.bits.padctrl);	  //??

	//if(tx_gain_imb_cal_mode == TX_GAIN_IMB_CAL)
	{
		gcali_result.gtx_i_gain_comp = BK7238_RC_REG.REG0x50->bits.TXIGAINCOMP;
		gcali_result.gtx_q_gain_comp = BK7238_RC_REG.REG0x50->bits.TXQGAINCOMP;
	}

	cpu_delay(500);
	detector_i_gain = bk7011_get_tx_i_gain(BK_TX_DAC_UNSIGNED_MASK_GAIN);
	detector_q_gain = bk7011_get_tx_q_gain(BK_TX_DAC_UNSIGNED_MASK_GAIN);

	CAL_TIM_PRT("%d:(i_comp=0x%x) detector_i_gain=%d,(q_comp=0x%x) detector_q_gain=%d\n", __LINE__, BK7238_RC_REG.REG0x50->bits.TXIGAINCOMP, detector_i_gain, BK7238_RC_REG.REG0x50->bits.TXQGAINCOMP, detector_q_gain);
	if(abs(detector_q_gain - detector_i_gain) < 3)
	{
		//if(tx_gain_imb_cal_mode == TX_GAIN_IMB_CAL)
		{
			gcali_result.gtx_i_gain_comp = BK7238_RC_REG.REG0x50->bits.TXIGAINCOMP;
			gcali_result.gtx_q_gain_comp = BK7238_RC_REG.REG0x50->bits.TXQGAINCOMP;
			CAL_WARN("gtx_i_gain_comp:0x%x\r\n", gcali_result.gtx_i_gain_comp);
			CAL_WARN("gtx_q_gain_comp:0x%x\r\n", gcali_result.gtx_q_gain_comp);
		}

		bk7011_cal_saradc_runorstop(cali_saradc_desc, 0);
		return (BK7238_RC_REG.REG0x50->bits.TXQGAINCOMP + (BK7238_RC_REG.REG0x50->bits.TXIGAINCOMP  << 16));
	}


	if(detector_i_gain > detector_q_gain)
	{
		gcali_result.gtx_i_gain_comp =bk7011_cal_zero_point(0, BK_TX_DAC_UNSIGNED_MASK_GAIN, detector_q_gain,bk7011_get_tx_i_gain);
	}
	else
	{
		gcali_result.gtx_q_gain_comp =bk7011_cal_zero_point(0, BK_TX_DAC_UNSIGNED_MASK_GAIN, detector_i_gain,bk7011_get_tx_q_gain);
	}

	if(tx_gain_imb_cal_mode == TX_GAIN_IMB_CAL)
	{
		CAL_WARN("gtx_i_gain_comp:0x%x\r\n", gcali_result.gtx_i_gain_comp);
		CAL_WARN("gtx_q_gain_comp:0x%x\r\n", gcali_result.gtx_q_gain_comp);
	}

	/* restore changed registers, 20210507 except REG0xC/REG0xD to avoid large signal */
	BK7238_TRX_RAM.REG0x0.bits.tssiIQ_gc = 1;
	BK7238_TRX_RAM.REG0xC.bits.Dibias = 6;
	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 0;
	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = 0x200;//
	CAL_WR_TRXREGS(0x0);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	CAL_WR_TRXREGS(0xC);
	CAL_WR_TRXREGS(0xF);
	BK7238_RC_REG.REG0x52->bits.TXIQSWAP = 1; /* I/Q SWAP*/
	bk7011_cal_saradc_runorstop(cali_saradc_desc, 0);
	return 0;
}
#else
INT32   bk7011_cal_tx_gain_imbalance(INT32 tx_gain_imb_cal_mode, INT32 set_pregain)
{
    INT32 detector_i_gain;
    INT32 detector_q_gain;

	bk7011_cal_saradc_runorstop(cali_saradc_desc, 1);
	BK7238_RC_REG.REG0x50->bits.TXIGAINCOMP = BK_TX_DAC_UNSIGNED_MASK_GAIN;//1023;
	BK7238_RC_REG.REG0x50->bits.TXQGAINCOMP = BK_TX_DAC_UNSIGNED_MASK_GAIN;//1023;
	BK7238_RC_REG.REG0x4C->bits.TESTPATTERN = 1;
	BK7238_RC_REG.REG0x52->bits.TXIQSWAP = 0; /* I/Q SWAP*/

	//BK7238_TRX_RAM.REG0x12.bits.buftstselection = 3;
	BK7238_TRX_RAM.REG0xD.value = TRX_REG_0XD_TX_IQ_VAL_GAIN_PHASE;//wyg//BK7011TRXREG0xD;//0214 close the TX switch to ellimite the antenna infect
	CAL_WR_TRXREGS(0xD);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	//CAL_WR_TRXREGS(0x12);

	BK7238_TRX_RAM.REG0x0.bits.enDCcal = 0;
	BK7238_TRX_RAM.REG0x0.bits.tssiIQ_gc = 0;
	BK7238_TRX_RAM.REG0x0.bits.enIQcal = 1;
	BK7238_TRX_RAM.REG0x0.bits.enPcal = 0;

	BK7238_TRX_RAM.REG0xC.bits.Dibias = 7;		//gaim

	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 1;
	BK7238_TRX_RAM.REG0xD.bits.entssi = 1;
	BK7238_TRX_RAM.REG0xD.bits.entxsw= 0;
	BK7238_TRX_RAM.REG0xD.bits.entssiadc = 1;//20170503 enable TSSI

	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = set_pregain*1.4;	//1.4->1.1	CAL_WR_TRXREGS(0x0);
	CAL_WR_TRXREGS(0xC);
	CAL_WR_TRXREGS(0xD);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	CAL_WR_TRXREGS(0xF);
	//if(tx_gain_imb_cal_mode == TX_GAIN_IMB_CAL)
	{
		BK7238_RC_REG.REG0x4F->bits.TXIDCCOMP = gcali_result.gtx_i_dc_comp;
		BK7238_RC_REG.REG0x4F->bits.TXQDCCOMP = gcali_result.gtx_q_dc_comp;
	}

	bk7011_set_tx_pa(gi_gain_tx_pa_dgainPA30, gi_gain_tx_pa_dgainbuf30, gi_cal_tx_rgm, gi_cal_tx_gmgain);
	CAL_WARN("TX_GAIN:TRX_0=%x,TRX_6=%x,TRX_C=%x,TRX_D=%x,RC_43=%x,RC_4C=%x\r\n",
			BK7238_TRX_REG.REG0x0->value,
			BK7238_TRX_REG.REG0x6->value,
			BK7238_TRX_REG.REG0xC->value,
			BK7238_TRX_REG.REG0xD->value,
			BK7238_RC_REG.REG0x43->value,
			BK7238_RC_REG.REG0x4C->value);

	if(tx_gain_imb_cal_mode == TX_GAIN_IMB_CAL)
	{
		CAL_PRT("\r\nbk7011_cal_tx_gain_imbalance\r\n");
	}
	else
	{
		CAL_PRT("\r\nbk7011_cal_tx_loopback_gain_imbalance\r\n");
	}

	CAL_PRT("pactrl  = %d\r\n", BK7238_TRX_RAM.REG0xC.bits.pactrl );	  //??
	CAL_PRT("padctrl =%d\r\n",  BK7238_TRX_RAM.REG0xC.bits.padctrl);	  //??

	//if(tx_gain_imb_cal_mode == TX_GAIN_IMB_CAL)
	{
		gcali_result.gtx_i_gain_comp = BK7238_RC_REG.REG0x50->bits.TXIGAINCOMP;
		gcali_result.gtx_q_gain_comp = BK7238_RC_REG.REG0x50->bits.TXQGAINCOMP;
	}

	cpu_delay(500);
	detector_i_gain = bk7011_get_tx_i_gain(BK_TX_DAC_UNSIGNED_MASK_GAIN);
	detector_q_gain = bk7011_get_tx_q_gain(BK_TX_DAC_UNSIGNED_MASK_GAIN);

	CAL_TIM_PRT("%d:(i_comp=0x%x) detector_i_gain=%d,(q_comp=0x%x) detector_q_gain=%d\n", __LINE__, BK7238_RC_REG.REG0x50->bits.TXIGAINCOMP, detector_i_gain, BK7238_RC_REG.REG0x50->bits.TXQGAINCOMP, detector_q_gain);
	if(abs(detector_q_gain - detector_i_gain) < 3)
	{
		//if(tx_gain_imb_cal_mode == TX_GAIN_IMB_CAL)
		{
			gcali_result.gtx_i_gain_comp = BK7238_RC_REG.REG0x50->bits.TXIGAINCOMP;
			gcali_result.gtx_q_gain_comp = BK7238_RC_REG.REG0x50->bits.TXQGAINCOMP;
			CAL_WARN("gtx_i_gain_comp:0x%x\r\n", gcali_result.gtx_i_gain_comp);
			CAL_WARN("gtx_q_gain_comp:0x%x\r\n", gcali_result.gtx_q_gain_comp);
		}

		bk7011_cal_saradc_runorstop(cali_saradc_desc, 0);
		return (BK7238_RC_REG.REG0x50->bits.TXQGAINCOMP + (BK7238_RC_REG.REG0x50->bits.TXIGAINCOMP  << 16));
	}


	if(detector_i_gain > detector_q_gain)
	{
		gcali_result.gtx_i_gain_comp =bk7011_cal_zero_point(0xDFF, BK_TX_DAC_UNSIGNED_MASK_GAIN, detector_q_gain,bk7011_get_tx_i_gain);
	}
	else
	{
		gcali_result.gtx_q_gain_comp =bk7011_cal_zero_point(0xDFF, BK_TX_DAC_UNSIGNED_MASK_GAIN, detector_i_gain,bk7011_get_tx_q_gain);
	}



	if(tx_gain_imb_cal_mode == TX_GAIN_IMB_CAL)
	{
		CAL_WARN("gtx_i_gain_comp:0x%x\r\n", gcali_result.gtx_i_gain_comp);
		CAL_WARN("gtx_q_gain_comp:0x%x\r\n", gcali_result.gtx_q_gain_comp);
	}

	detector_i_gain = bk7011_get_tx_i_gain(gcali_result.gtx_i_gain_comp);
	detector_q_gain = bk7011_get_tx_q_gain(gcali_result.gtx_q_gain_comp);

	CAL_TIM_PRT("%d:(i_comp=0x%x) detector_i_gain=%d,(q_comp=0x%x) detector_q_gain=%d\n", __LINE__, BK7238_RC_REG.REG0x50->bits.TXIGAINCOMP, detector_i_gain, BK7238_RC_REG.REG0x50->bits.TXQGAINCOMP, detector_q_gain);

	/* restore changed registers, 20210507 except REG0xC/REG0xD to avoid large signal */
	BK7238_TRX_RAM.REG0x0.bits.tssiIQ_gc = 1;
	//BK7238_TRX_RAM.REG0xC.bits.Dibias = 6;
	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 0;
	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = 0x200;//
	CAL_WR_TRXREGS(0x0);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	//CAL_WR_TRXREGS(0xC);
	CAL_WR_TRXREGS(0xF);
	//BK7238_RC_REG.REG0x52->bits.TXIQSWAP = 1; /* I/Q SWAP*/
	bk7011_cal_saradc_runorstop(cali_saradc_desc, 0);
	return 0;
}
#endif

static INT32 bk7011_cal_tx_ty2(INT32 tx_phase_comp)
{
	float ty1, ty1_sqr, ty2;
	INT32 tx_ty2;

	ty1 = (-1.0 * (tx_phase_comp - BK_TX_DAC_SIGNED_MIN) * (tx_phase_comp - BK_TX_DAC_SIGNED_MIN)) / (BK_TX_DAC_UNSIGNED_MAX * BK_TX_DAC_UNSIGNED_MAX);
	ty1_sqr = ty1 * ty1;
	ty2 = 1 - ty1 / 2 + 5 * ty1_sqr / 24;
	tx_ty2 = (INT32)((ty2 - 0.5) * BK_TX_DAC_UNSIGNED_MAX + 0.5);

	return tx_ty2;
}

static INT32 bk7011_get_phase(INT16 comp)
{
    INT32 detector_i_phase;
    INT32 detector_q_phase;
	BK7238_RC_REG.REG0x51->bits.TXPHASECOMP = comp;
	BK7238_RC_REG.REG0x51->bits.TXTY2 = bk7011_cal_tx_ty2(comp);
	detector_i_phase = bk7011_get_tx_i_phase();
	detector_q_phase = bk7011_get_tx_q_phase();
	return detector_i_phase - detector_q_phase;
}

/**
 * find BK7238_RC_REG.REG0x51->bits.TXPHASECOMP in [0x0, 0x800] that tssi(IQ) = threshold + tssi(MIN)
 */
#if READ_TSSI_AFTER_PA
INT32 bk7011_cal_tx_phase_imbalance(INT32 tx_phase_imb_cal_mode)
{
	INT16 index=0;

	bk7011_cal_saradc_runorstop(cali_saradc_desc, 1);

	//if(tx_phase_imb_cal_mode == TX_PHASE_IMB_CAL)
	{
		BK7238_RC_REG.REG0x4F->bits.TXIDCCOMP = gcali_result.gtx_i_dc_comp;
		BK7238_RC_REG.REG0x4F->bits.TXQDCCOMP = gcali_result.gtx_q_dc_comp;
		BK7238_RC_REG.REG0x50->bits.TXIGAINCOMP = gcali_result.gtx_i_gain_comp;
		BK7238_RC_REG.REG0x50->bits.TXQGAINCOMP = gcali_result.gtx_q_gain_comp;
		BK7238_TRX_RAM.REG0xD.value = TRX_REG_0XD_TX_IQ_VAL_GAIN_PHASE;//wyg//BK7011TRXREG0xD;//0214 close the TX switch to ellimite the antenna infect
		CAL_WR_TRXREGS(0xD);
		BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	}

	BK7238_RC_REG.REG0x52->bits.TXIQSWAP = 0; /* I/Q SWAP*/
	BK7238_RC_REG.REG0x51->bits.TXPHASECOMP = BK_TX_DAC_SIGNED_MIN;
	BK7238_RC_REG.REG0x51->bits.TXTY2 = BK_TX_DAC_SIGNED_MIN;

	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = BK_TX_DAC_SIGNED_MIN - 0x200;
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = BK_TX_DAC_SIGNED_MIN - 0x200;
	BK7238_RC_REG.REG0x4C->bits.TESTPATTERN = 1;

	if(tx_phase_imb_cal_mode == TX_PHASE_IMB_CAL)
	{
		CAL_PRT("\r\nbk7011_cal_tx_phase_imbalance: \r\n");
	}
	else
	{
		CAL_PRT("\r\nbk7011_cal_tx_loopback_phase_imbalance: \r\n");
	}

	CAL_PRT("pactrl  = %d\r\n", BK7238_TRX_RAM.REG0xC.bits.pactrl );	  //??
	CAL_PRT("padctrl =%d\r\n",  BK7238_TRX_RAM.REG0xC.bits.padctrl);	  //??

	BK7238_TRX_RAM.REG0x0.bits.enDCcal = 0;
	BK7238_TRX_RAM.REG0x0.bits.tssiIQ_gc = 0;
	BK7238_TRX_RAM.REG0x0.bits.enIQcal = 1;
	BK7238_TRX_RAM.REG0x0.bits.enPcal = 0;
	BK7238_TRX_RAM.REG0xC.bits.Dibias = 1;	//phase
	BK7238_TRX_RAM.REG0xD.bits.entssi = 1;
	BK7238_TRX_RAM.REG0xD.bits.entxsw= 0;
	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 1;
	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = 0xA0;//

	CAL_WR_TRXREGS(0x0);
	CAL_WR_TRXREGS(0xC);
	CAL_WR_TRXREGS(0xD);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	CAL_WR_TRXREGS(0xF);
	bk7011_set_tx_pa(gi_phase_tx_pa_dgainPA30, gi_phase_tx_pa_dgainbuf30, gi_cal_tx_rgm, gi_cal_tx_gmgain);

	CAL_WARN("TX_PHASE:TRX_0=%x,TRX_C=%x,TRX_D=%x,RC_0=%x,RC_4C=%x\r\n",
			BK7238_TRX_REG.REG0x0->value,
			BK7238_TRX_REG.REG0xC->value,
			BK7238_TRX_REG.REG0xD->value,
			BK7238_RC_REG.REG0x0->value,
			BK7238_RC_REG.REG0x4C->value);


	index=bk7011_cal_zero_point(256, BK_TX_DAC_UNSIGNED_MASK - 256, 0,bk7011_get_phase);
		
	BK7238_RC_REG.REG0x51->bits.TXPHASECOMP = index;

	if(tx_phase_imb_cal_mode == TX_PHASE_IMB_CAL)
	{
		gcali_result.gtx_phase_comp =  BK7238_RC_REG.REG0x51->bits.TXPHASECOMP;
		gcali_result.gtx_phase_ty2 = BK7238_RC_REG.REG0x51->bits.TXTY2;

		CAL_WARN("gtx_phase_comp:0x%x\r\n", gcali_result.gtx_phase_comp);
		CAL_WARN("gtx_phase_ty2:0x%x\r\n", gcali_result.gtx_phase_ty2);
	}

	/* restore changed registers, 20210507 except REG0xC/REG0xD to avoid large signal */
	BK7238_TRX_RAM.REG0x0.bits.tssiIQ_gc = 1;
	BK7238_TRX_RAM.REG0xC.bits.Dibias = 6;
	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 0;

	CAL_WR_TRXREGS(0x0);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	CAL_WR_TRXREGS(0xC);
	CAL_WR_TRXREGS(0xF);
	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = 0x200;//
	BK7238_RC_REG.REG0x52->bits.TXIQSWAP = 1; /* I/Q SWAP*/
	bk7011_cal_saradc_runorstop(cali_saradc_desc, 0);
	return 0;
}
#else
INT32 bk7011_cal_tx_phase_imbalance(INT32 tx_phase_imb_cal_mode, INT32 set_pregain )
{
	INT16 index=0;

	bk7011_cal_saradc_runorstop(cali_saradc_desc, 1);

	//if(tx_phase_imb_cal_mode == TX_PHASE_IMB_CAL)
	{
		BK7238_RC_REG.REG0x4F->bits.TXIDCCOMP = gcali_result.gtx_i_dc_comp;
		BK7238_RC_REG.REG0x4F->bits.TXQDCCOMP = gcali_result.gtx_q_dc_comp;
		BK7238_RC_REG.REG0x50->bits.TXIGAINCOMP = gcali_result.gtx_i_gain_comp;
		BK7238_RC_REG.REG0x50->bits.TXQGAINCOMP = gcali_result.gtx_q_gain_comp;
		BK7238_TRX_RAM.REG0xD.value = TRX_REG_0XD_TX_IQ_VAL_GAIN_PHASE;//wyg//BK7011TRXREG0xD;//0214 close the TX switch to ellimite the antenna infect
		CAL_WR_TRXREGS(0xD);
		BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	}

	BK7238_RC_REG.REG0x52->bits.TXIQSWAP = 0; /* I/Q SWAP*/
	BK7238_RC_REG.REG0x51->bits.TXPHASECOMP = BK_TX_DAC_SIGNED_MIN;
	BK7238_RC_REG.REG0x51->bits.TXTY2 = BK_TX_DAC_SIGNED_MIN;

	BK7238_RC_REG.REG0x4C->bits.ICONSTANT = BK_TX_DAC_SIGNED_MIN - 0x200;
	BK7238_RC_REG.REG0x4C->bits.QCONSTANT = BK_TX_DAC_SIGNED_MIN - 0x200;
	BK7238_RC_REG.REG0x4C->bits.TESTPATTERN = 1;

	if(tx_phase_imb_cal_mode == TX_PHASE_IMB_CAL)
	{
		CAL_PRT("\r\nbk7011_cal_tx_phase_imbalance: \r\n");
	}
	else
	{
		CAL_PRT("\r\nbk7011_cal_tx_loopback_phase_imbalance: \r\n");
	}

	CAL_PRT("pactrl  = %d\r\n", BK7238_TRX_RAM.REG0xC.bits.pactrl );	  //??
	CAL_PRT("padctrl =%d\r\n",  BK7238_TRX_RAM.REG0xC.bits.padctrl);	  //??

	BK7238_TRX_RAM.REG0x0.bits.enDCcal = 0;
	BK7238_TRX_RAM.REG0x0.bits.tssiIQ_gc = 0;
	BK7238_TRX_RAM.REG0x0.bits.enIQcal = 1;
	BK7238_TRX_RAM.REG0x0.bits.enPcal = 0;
	BK7238_TRX_RAM.REG0xC.bits.Dibias = 7;	//phase
	BK7238_TRX_RAM.REG0xD.bits.entssi = 1;
	BK7238_TRX_RAM.REG0xD.bits.entxsw= 0;
	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 1;
	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = set_pregain;//

	CAL_WR_TRXREGS(0x0);
	CAL_WR_TRXREGS(0xC);
	CAL_WR_TRXREGS(0xD);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	CAL_WR_TRXREGS(0xF);
	bk7011_set_tx_pa(gi_phase_tx_pa_dgainPA30, gi_phase_tx_pa_dgainbuf30, gi_cal_tx_rgm, gi_cal_tx_gmgain);

	CAL_WARN("TX_PHASE:TRX_0=%x,TRX_C=%x,TRX_D=%x,RC_43=%x,RC_4C=%x\r\n",
			BK7238_TRX_REG.REG0x0->value,
			BK7238_TRX_REG.REG0xC->value,
			BK7238_TRX_REG.REG0xD->value,
			BK7238_RC_REG.REG0x43->value,
			BK7238_RC_REG.REG0x4C->value);


	index=bk7011_cal_zero_point(0x800 - 256, 0x800 + 256, 0,bk7011_get_phase);

	BK7238_RC_REG.REG0x51->bits.TXPHASECOMP = index;

	if(tx_phase_imb_cal_mode == TX_PHASE_IMB_CAL)
	{
		gcali_result.gtx_phase_comp =  BK7238_RC_REG.REG0x51->bits.TXPHASECOMP;
		gcali_result.gtx_phase_ty2 = BK7238_RC_REG.REG0x51->bits.TXTY2;

		CAL_WARN("gtx_phase_comp:0x%x\r\n", gcali_result.gtx_phase_comp);
		CAL_WARN("gtx_phase_ty2:0x%x\r\n", gcali_result.gtx_phase_ty2);
	}

	/* restore changed registers, 20210507 except REG0xC/REG0xD to avoid large signal */
	BK7238_TRX_RAM.REG0x0.bits.tssiIQ_gc = 1;
	BK7238_TRX_RAM.REG0xC.bits.Dibias = 6;
	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 0;

	CAL_WR_TRXREGS(0x0);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	CAL_WR_TRXREGS(0xC);
	CAL_WR_TRXREGS(0xF);
	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = 0x200;//
	BK7238_RC_REG.REG0x52->bits.TXIQSWAP = 1; /* I/Q SWAP*/
	bk7011_cal_saradc_runorstop(cali_saradc_desc, 0);
	return 0;
}
#endif

static float bk7011_get_tx_filter_i_ratio(INT16 lpf)
{
	INT32 rx_avg_i_14M, rx_avg_i_500K;
	float rx_avg_ratio;

	BK7238_TRX_RAM.REG0x6.bits.lpfcapcali50 = lpf & 0x3F;
	BK7238_TRX_RAM.REG0x7.bits.lpfcapcali = (lpf >> 6) & 0x3;
	CAL_WR_TRXREGS(0x6);
	CAL_WR_TRXREGS(0x7);
	BK7238_RC_REG.REG0x4D->bits.TXSINF = 250; // 9.7MHz
	cal_delay_100us(3*gcali_context.gst_rx_adc);
	rx_avg_i_14M = bk7011_get_rx_i_avg_signed();
	BK7238_RC_REG.REG0x4D->bits.TXSINF = 125; // 4.85MHz;
	cal_delay_100us(3*gcali_context.gst_rx_adc);
	rx_avg_i_500K = bk7011_get_rx_i_avg_signed();
	CAL_TIM_PRT("rx_avg_i_14M=%d,rx_avg_i_500K=%d\r\n", rx_avg_i_14M, rx_avg_i_500K);
//	if(rx_avg_i_14M > 0)
	{
		rx_avg_ratio = (1.0 * rx_avg_i_500K / rx_avg_i_14M - 1.377);
		return rx_avg_ratio;
	}
}

static float bk7011_get_tx_filter_q_ratio(INT16 lpf)
{
	INT32 rx_avg_q_14M = 0, rx_avg_q_500K = 0;
	float rx_avg_ratio;
	BK7238_TRX_RAM.REG0x6.bits.lpfcapcalq50 = lpf & 0x3F;
	BK7238_TRX_RAM.REG0x7.bits.lpfcapcalq = (lpf >> 6) & 0x3;
	CAL_WR_TRXREGS(0x6);
	CAL_WR_TRXREGS(0x7);
	BK7238_RC_REG.REG0x4D->bits.TXSINF = 250; // 9.7MHz;
	cal_delay_100us(3*gcali_context.gst_rx_adc);
	rx_avg_q_14M = bk7011_get_rx_q_avg_signed();
	BK7238_RC_REG.REG0x4D->bits.TXSINF = 125; // 4.85MHz;
	cal_delay_100us(3*gcali_context.gst_rx_adc);
	rx_avg_q_500K = bk7011_get_rx_q_avg_signed();
//	if(rx_avg_i_14M > 0)
	CAL_TIM_PRT("rx_avg_q_14M=%d,rx_avg_q_500K=%d\r\n", rx_avg_q_14M, rx_avg_q_500K);
	{
		rx_avg_ratio = (1.0 * rx_avg_q_500K / rx_avg_q_14M - 1.377);
		return rx_avg_ratio;
	}
}

void bk7011_get_tx_filter_corner(INT32 *tx_ifilter_corner, INT32 *tx_qfilter_corner)
{
	*tx_ifilter_corner = gcali_result.gtx_ifilter_corner;
	*tx_qfilter_corner = gcali_result.gtx_qfilter_corner;
}

void bk7011_get_tx_dc_comp(INT32 *tx_i_dc_comp, INT32 *tx_q_dc_comp)
{
	*tx_i_dc_comp = gcali_result.gtx_i_dc_comp;
	*tx_q_dc_comp = gcali_result.gtx_q_dc_comp;
}

void bk7011_get_tx_gain_comp(INT32 *tx_i_gain_comp, INT32 *tx_q_gain_comp)
{
	*tx_i_gain_comp = gcali_result.gtx_i_gain_comp;
	*tx_q_gain_comp = gcali_result.gtx_q_gain_comp;
}

void bk7011_get_tx_phase(INT32 *tx_phase_comp, INT32 *tx_phase_ty2)
{
	*tx_phase_comp = gcali_result.gtx_phase_comp;
	*tx_phase_ty2 = gcali_result.gtx_phase_ty2;
}

void bk7011_get_rx_err_wr(INT32 *rx_amp_err_wr, INT32 *rx_phase_err_wr, INT32 *rx_dc_gain_tab)
{
	*rx_phase_err_wr = gcali_result.grx_phase_err_wr;
	*rx_amp_err_wr = gcali_result.grx_amp_err_wr;
	os_memcpy(rx_dc_gain_tab, gcali_result.g_rx_dc_gain_tab, sizeof(gcali_result.g_rx_dc_gain_tab));
}

void bk7011_get_tx_tssi_thred(INT32 *power_cali_shift_b, INT32 *power_cali_shift_g, INT32
                              *power_cali_shift_n20, INT32 *power_cali_shift_n40)
{
    *power_cali_shift_b = gcali_context.power_cali_shift_b;
    *power_cali_shift_g = gcali_context.power_cali_shift_g;
    (void)power_cali_shift_n20;
    (void)power_cali_shift_n40;
}

INT32 bk7011_cal_tx_filter_corner()
{
	INT16 index;

	BK7238_RC_REG.REG0x52->bits.TXIQSWAP = 0; /* I/Q SWAP*/
	BK7238_RC_REG.REG0x1C->bits.FRXON = 1;
	// I CAL
	BK7238_TRX_RAM.REG0x6.bits.capcal_sel = 0;
	BK7238_TRX_RAM.REG0x6.bits.lpfcapcali50 = 0x00;

	BK7238_TRX_RAM.REG0x7.bits.lpfcapcali = 0x02;
	BK7238_TRX_RAM.REG0x7.bits.abws_en = 0x0;

	BK7238_TRX_RAM.REG0x12.bits.fictrl30 = 0x0;
	BK7238_TRX_RAM.REG0x12.bits.cgmbs = 1;

	BK7238_TRX_RAM.REG0xD.value = TRX_REG_0XD_TX_FILTER_IQ_VAL;//BK7011TRXREG0xD;//0xE00F02B9;//0xFC4E03B9;//
	CAL_WR_TRXREGS(0x7);
	CAL_WR_TRXREGS(0x6);
	CAL_WR_TRXREGS(0xD);
	CAL_WR_TRXREGS(0x12);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;

	//12/10/2014 for D version
	//BK7238_TRX_RAM.REG0x0->bits.tssi_statectrl = 1;
	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 0;
	BK7238_TRX_RAM.REG0xF.bits.sinad_rx_en = 0;
	CAL_WR_TRXREGS(0x0);
	CAL_WR_TRXREGS(0xF);

	BK7238_RC_REG.REG0x4C->bits.TESTPATTERN = 2;
	BK7238_RC_REG.REG0x4D->bits.TXSINMODE = 1;
	BK7238_RC_REG.REG0x4D->bits.TXSINAMP = 5; //yiming20211022 6->2 to avoid saturation; shuguang20220628 2->5
	BK7238_RC_REG.REG0x3C->bits.RXDCCALEN = 1;
	BK7238_RC_REG.REG0x3C->bits.RXAVGMODE = 1;

	CAL_WARN("TX_FILTER_I:TRX_0=%x,TRX_6=%x,TRX_7=%x,TRX_C=%x,TRX_D=%x,RC_0=%x,RC_4C=%x\r\n",
			BK7238_TRX_REG.REG0x0->value,
			BK7238_TRX_REG.REG0x6->value,
			BK7238_TRX_REG.REG0x7->value,
			BK7238_TRX_REG.REG0xC->value,
			BK7238_TRX_REG.REG0xD->value,
			BK7238_RC_REG.REG0x0->value,
			BK7238_RC_REG.REG0x4C->value);



	index=bk7011_cal_zero_point_float(0, 255, 0, bk7011_get_tx_filter_i_ratio);
	gcali_result.gtx_ifilter_corner = index;


	// Q CAL
	//BK7238_TRX_RAM.REG0x6.bits.lpfcapcali50 = 0x00;
	//BK7238_TRX_RAM.REG0x7.bits.lpfcapcali = 0x00;
	BK7238_TRX_RAM.REG0x7.bits.lpfcapcalq = 0x02;
	CAL_WR_TRXREGS(0x6);
	CAL_WR_TRXREGS(0x7);

	BK7238_RC_REG.REG0x4D->bits.TXSINMODE = 2;

	CAL_WARN("TX_FILTER_Q:TRX_0=%x,TRX_6=%x,TRX_7=%x,TRX_C=%x,TRX_D=%x,RC_0=%x,RC_4C=%x\r\n",
			BK7238_TRX_REG.REG0x0->value,
			BK7238_TRX_REG.REG0x6->value,
			BK7238_TRX_REG.REG0x7->value,
			BK7238_TRX_REG.REG0xC->value,
			BK7238_TRX_REG.REG0xD->value,
			BK7238_RC_REG.REG0x0->value,
			BK7238_RC_REG.REG0x4C->value);


	index=bk7011_cal_zero_point_float(0, 255, 0, bk7011_get_tx_filter_q_ratio);
	gcali_result.gtx_qfilter_corner = index;

	rwnx_cal_set_lpfcap_iq(gcali_result.gtx_ifilter_corner, gcali_result.gtx_qfilter_corner);
	//gtx_qfilter_corner = gtx_ifilter_corner;
	CAL_WARN("gtx_ifilter_corner over: 0x%x\r\n", gcali_result.gtx_ifilter_corner);
	CAL_WARN("gtx_qfilter_corner over: 0x%x\r\n", gcali_result.gtx_qfilter_corner);

	BK7238_TRX_RAM.REG0x12.bits.fictrl30 = 0x1;
	BK7238_TRX_RAM.REG0x12.bits.cgmbs = 0;
	CAL_WR_TRXREGS(0x12);

	/* restore changed registers */
	//rwnx_cal_set_lpfcap_iq(0, 0);
	BK7238_RC_REG.REG0x52->bits.TXIQSWAP = 1; /* I/Q SWAP*/

	return 0;
}

void bk7011_rx_cal_en(void)
{
	BK7238_RC_REG.REG0x3E->bits.RXCOMPEN = 0;

	BK7238_RC_REG.REG0x1C->bits.FRXON = 1;
	BK7238_RC_REG.REG0x1C->bits.FTXON = 0;

	BK7238_RC_REG.REG0x0->bits.forceenable = 1;
	cpu_delay(1);
	BK7238_RC_REG.REG0x19->bits.FCH0SHDN = 1;
	BK7238_RC_REG.REG0x19->bits.FCH0TXEN = 0;
	BK7238_RC_REG.REG0x19->bits.FCH0RXEN = 1;
	BK7238_RC_REG.REG0x19->bits.FCH0EN = 1;

	// ADC clock change to 40M
	BK7238_TRX_RAM.REG0xF.bits.clkadc_sel = 0;
	CAL_WR_TRXREGS(0xF);
}

void bk7011_cal_rx_adc_dlym()
{
	UINT32 REG0x0_value;
	UINT32 REG0x5_value;
	UINT32 REG0x19_value;
	UINT32 REG0x1C_value;
	INT32 retry_count = 5;
	UINT32 stateI = 0;
	UINT32 stateQ = 0;
	UINT32 trx_0xc = 0;
	UINT32 pwtbl_0x34 = 0;

	bk7011_update_tx_power_when_cal_dpll(1, &trx_0xc, &pwtbl_0x34);

	/* backup regs and force rx mode */
	REG0x0_value = BK7238_RC_REG.REG0x0->value;
	BK7238_RC_REG.REG0x0->bits.forceenable = 1;

	REG0x19_value = BK7238_RC_REG.REG0x19->value;
	BK7238_RC_REG.REG0x19->bits.FCH0SHDN = 1;
	BK7238_RC_REG.REG0x19->bits.FCH0TXEN = 0;
	BK7238_RC_REG.REG0x19->bits.FCH0RXEN = 1;
	BK7238_RC_REG.REG0x19->bits.FCH0EN = 1;

	REG0x1C_value = BK7238_RC_REG.REG0x1C->value;
	BK7238_RC_REG.REG0x1C->bits.FRXON = 1;
	BK7238_RC_REG.REG0x1C->bits.FTXON = 0;

	for (; retry_count > 0; retry_count--)
	{
		// calibrate rx_adc
		BK7238_TRX_RAM.REG0x12.bits.calen = 0;
		CAL_WR_TRXREGS(0x12);
		delay05us(10);
		BK7238_TRX_RAM.REG0x12.bits.calen = 1;
		CAL_WR_TRXREGS(0x12);

		//check Q/I-path adc code, range is [0,63], should be [9, 54]
		BK7238_TRX_RAM.REG0x12.bits.flagsel = 0;
		CAL_WR_TRXREGS(0x12);

		stateI = REG_READ(SCTRL_ANALOG_STATE);
		stateI = (stateI >> 9) & 0x3F;

		if (stateI <= 6)
		{
			//[0,8], decrease dlypc
			if (BK7238_TRX_RAM.REG0x12.bits.dlypc > 0)
			{
				BK7238_TRX_RAM.REG0x12.bits.dlypc--;
			}
			else
			{
			}
			CAL_WARN("retry_count=%d,stateI=%d,dlypc=%d\r\n", retry_count, stateI, BK7238_TRX_RAM.REG0x12.bits.dlypc);
			continue;
		}
		else if (stateI >= 57)
		{
			//[55,63], increase dlypc
			if (BK7238_TRX_RAM.REG0x12.bits.dlypc < 3)
			{
				BK7238_TRX_RAM.REG0x12.bits.dlypc++;
			}
			else
			{
			}
			CAL_WARN("retry_count=%d,stateI=%d,dlypc=%d\r\n", retry_count, stateI, BK7238_TRX_RAM.REG0x12.bits.dlypc);
			continue;
		}

		//check Q/I-path adc code, range is [0,63], should be [9, 54]
		BK7238_TRX_RAM.REG0x12.bits.flagsel = !BK7238_TRX_RAM.REG0x12.bits.flagsel;
		CAL_WR_TRXREGS(0x12);

		stateQ = REG_READ(SCTRL_ANALOG_STATE);
		stateQ = (stateQ >> 9) & 0x3F;

		if (stateQ <= 6)
		{
			//[0,8], decrease dlypc
			if (BK7238_TRX_RAM.REG0x12.bits.dlypc > 0)
			{
				BK7238_TRX_RAM.REG0x12.bits.dlypc--;
			}
			else
			{
			}
			CAL_WARN("retry_count=%d,stateQ=%d,dlypc=%d\r\n", retry_count, stateQ, BK7238_TRX_RAM.REG0x12.bits.dlypc);
			continue;
		}
		else if (stateQ >= 57)
		{
			//[55,63], increase dlypc
			if (BK7238_TRX_RAM.REG0x12.bits.dlypc < 3)
			{
				BK7238_TRX_RAM.REG0x12.bits.dlypc++;
			}
			else
			{
			}
			CAL_WARN("retry_count=%d,stateQ=%d,dlypc=%d\r\n", retry_count, stateQ, BK7238_TRX_RAM.REG0x12.bits.dlypc);
			continue;
		}
	}

	BK7238_RC_REG.REG0x0->value = REG0x0_value;
	BK7238_RC_REG.REG0x19->value = REG0x19_value;
	BK7238_RC_REG.REG0x1C->value = REG0x1C_value;

	CAL_WARN("retry_count=%d,stateI=%d,stateQ=%d\r\n", retry_count, stateI, stateQ);

	//calibrate RFPLL
	REG0x5_value = BK7238_TRX_REG.REG0x5->bits.chspi;
	BK7238_TRX_RAM.REG0x5.bits.chspi = REG0x5_value - 1; //change from 2400 to chspi-1 by qunshan
	CAL_WR_TRXREGS(0x5);
	delay100us(1);//delay 100us for RFPLL

	BK7238_TRX_RAM.REG0x5.bits.chspi = REG0x5_value;
	CAL_WR_TRXREGS(0x5);
	delay100us(1);//delay 100us for RFPLL

	//calibrate RFPLL for ble
	if (get_ate_mode_state()) {
		#if (CFG_SUPPORT_BLE == 1)
		//ble_ctrl(CMD_BLE_TRIG_RFPLL, NULL);
		#endif
	}

	bk7011_update_tx_power_when_cal_dpll(0, &trx_0xc, &pwtbl_0x34);
}

INT32 bk7011_cal_rx_dc(void)
{
	INT32 index = 0;
	INT32 i, j, k, t, curr, value;

	BK7238_TRX_RAM.REG0x7.bits.dig_dcoen = 1; //dco input using digital
	BK7238_TRX_RAM.REG0x7.bits.autorxifgen = 1;
	CAL_WR_TRXREGS(0x7);

	BK7238_TRX_RAM.REG0x9.bits.agcrxfeEn = 0;
	BK7238_TRX_RAM.REG0x9.bits.grxlnaspi10 = 1;
	BK7238_TRX_RAM.REG0x9.bits.grxi2vspi10 = 0;
	BK7238_TRX_RAM.REG0x9.bits.gopt = 1;
	CAL_WR_TRXREGS(0x9);

	/*step 2*/
	BK7238_RC_REG.REG0x3C->bits.RXDCCALEN = 1;
	BK7238_RC_REG.REG0x3C->bits.RXAVGMODE = 0;
	BK7238_RC_REG.REG0x19->bits.FCH0RXHP = 0; //huaming.jiang 20141017
	BK7238_RC_REG.REG0x1C->bits.FTXON = 0;
	BK7238_RC_REG.REG0x1C->bits.FRXON = 1;

	BK7238_RC_REG.REG0x52->bits.TXIQSWAP = 0; /* I/Q SWAP*/

	BK7238_TRX_RAM.REG0xE.value = 0xD801BCF0;//0xD8013CF0;//0xDA01BCF0; /// D801BCF0;//170217
	CAL_WR_TRXREGS(0xE);

	for(i = 0; i < 16; i ++)
	{
		BK7238_RC_REG.REG0x19->bits.FCH0B = (0x70 | i);
		for(j = 0; j < 2; j ++)
		{
			index = 128;
			k = 6;
			do
			{
				//set dc offset
				value = (*((volatile unsigned long *)(TRX_BEKEN_BASE + (0x14 + i / 2) * 4)));
				curr = ~(0xff << (16 * (i % 2) + 8 * j));
				value &= curr;
				curr = (index << (16 * (i % 2) + 8 * j));
				value |= curr;
				(*((volatile unsigned long *)(TRX_BEKEN_BASE + (0x14 + i / 2) * 4))) = value;
				while(BK7238_RC_REG.REG0x1->value & 0xfffffff);
				delay100us(gcali_context.gst_rx_adc * 3);

				//read dc avg, and calc mean
				value = 0;
				for(t = 0; t < 1; t ++)
				{
					if(j == 0)  curr = BK7238_RC_REG.REG0x3C->bits.RXAVGIRD;
					else		curr = BK7238_RC_REG.REG0x3C->bits.RXAVGQRD;

					if(curr >= 2048) curr -= 4096;
					value += curr;
					cpu_delay(100);
				}
				curr = value / 1;
				CAL_RX_PRT(" RXAVG[%d][%c]=0x%x\n", i, (j ==0) ? 'I' : 'Q', curr);
				//calc new dc offset
				if(curr > 0) index += (0x1 << k);
				else		 index -= (0x1 << k);
				k --;
			}
			while((k >= 0) && ((curr >= 16) || (curr <= -16)));
			if(k < 0)
			{
				value = (*((volatile unsigned long *)(TRX_BEKEN_BASE + (0x14 + i / 2) * 4)));

				curr = ~(0xff << (16 * (i % 2) + 8 * j));
				value &= curr;

				curr = (index << (16 * (i % 2) + 8 * j));
				value |= curr;

				(*((volatile unsigned long *)(TRX_BEKEN_BASE + (0x14 + i / 2) * 4))) = value;
				while(BK7238_RC_REG.REG0x1->value & 0xfffffff);
			}
		}
	}

	BK7238_TRX_RAM.REG0x14.value = BK7238_TRX_REG.REG0x14->value;
	BK7238_TRX_RAM.REG0x15.value = BK7238_TRX_REG.REG0x15->value;
	BK7238_TRX_RAM.REG0x16.value = BK7238_TRX_REG.REG0x16->value;
	BK7238_TRX_RAM.REG0x17.value = BK7238_TRX_REG.REG0x17->value;
	BK7238_TRX_RAM.REG0x18.value = BK7238_TRX_REG.REG0x18->value;
	BK7238_TRX_RAM.REG0x19.value = BK7238_TRX_REG.REG0x19->value;
	BK7238_TRX_RAM.REG0x1A.value = BK7238_TRX_REG.REG0x1A->value;
	BK7238_TRX_RAM.REG0x1B.value = BK7238_TRX_REG.REG0x1B->value;

	CAL_WARN("%d:g_rx_dc_gain_tab 0 over: 0x%x\r\n", __LINE__,BK7238_TRX_RAM.REG0x14.value);
	CAL_WARN("%d:g_rx_dc_gain_tab 1 over: 0x%x\r\n", __LINE__,BK7238_TRX_RAM.REG0x15.value);
	CAL_WARN("%d:g_rx_dc_gain_tab 2 over: 0x%x\r\n", __LINE__,BK7238_TRX_RAM.REG0x16.value);
	CAL_WARN("%d:g_rx_dc_gain_tab 3 over: 0x%x\r\n", __LINE__,BK7238_TRX_RAM.REG0x17.value);
	CAL_WARN("%d:g_rx_dc_gain_tab 4 over: 0x%x\r\n", __LINE__,BK7238_TRX_RAM.REG0x18.value);
	CAL_WARN("%d:g_rx_dc_gain_tab 5 over: 0x%x\r\n", __LINE__,BK7238_TRX_RAM.REG0x19.value);
	CAL_WARN("%d:g_rx_dc_gain_tab 6 over: 0x%x\r\n", __LINE__,BK7238_TRX_RAM.REG0x1A.value);
	CAL_WARN("%d:g_rx_dc_gain_tab 7 over: 0x%x\r\n", __LINE__,BK7238_TRX_RAM.REG0x1B.value);

	BK7238_RC_REG.REG0x3C->bits.RXDCCALEN = 0;

	BK7238_TRX_RAM.REG0x9.bits.gopt = 0;
	BK7238_TRX_RAM.REG0x9.bits.agcrxfeEn = 1;
	BK7238_TRX_RAM.REG0x9.bits.grxlnaspi10 = 3;
	BK7238_TRX_RAM.REG0x9.bits.grxi2vspi10 = 3;
	CAL_WR_TRXREGS(0x9);

	BK7238_TRX_RAM.REG0x7.bits.dig_dcoen = 1;
	BK7238_TRX_RAM.REG0x7.bits.autorxifgen = 1;
	CAL_WR_TRXREGS(0x7);

	BK7238_RC_REG.REG0x52->bits.TXIQSWAP = 1; /* I/Q SWAP*/
	return 0;
}

INT32 bk7011_cal_rx_dc_dump(INT32 count)
{
	INT32 index = 0;
	INT32 i, j, k, t, curr, value;

	BK7238_TRX_RAM.REG0x7.bits.dig_dcoen = 1; //dco input using digital
	BK7238_TRX_RAM.REG0x7.bits.autorxifgen = 1;
	CAL_WR_TRXREGS(0x7);

	BK7238_TRX_RAM.REG0x9.bits.agcrxfeEn = 0;
	BK7238_TRX_RAM.REG0x9.bits.grxlnaspi10 = 1;
	BK7238_TRX_RAM.REG0x9.bits.grxi2vspi10 = 0;
	CAL_WR_TRXREGS(0x9);

	BK7238_TRX_RAM.REG0x5.bits.chspi = 0x5A;//2400MHz, 20181120 from 0x64 to 0x0;
	CAL_WR_TRXREGS(0x5);
	delay100us(1);//delay 100us for RFPLL

	/*step 2*/
	BK7238_RC_REG.REG0x3C->bits.RXDCCALEN = 1;
	BK7238_RC_REG.REG0x3C->bits.RXAVGMODE = 0;
	BK7238_RC_REG.REG0x19->bits.FCH0RXHP = 0; //huaming.jiang 20141017
	BK7238_RC_REG.REG0x1C->bits.FTXON = 0;
	BK7238_RC_REG.REG0x1C->bits.FRXON = 1;

	BK7238_RC_REG.REG0x52->bits.TXIQSWAP = 0; /* I/Q SWAP*/


	BK7238_TRX_RAM.REG0xE.value = 0xD801BCF0;//0xD8013CF0;//0xDA01BCF0; /// D801BCF0;//170217
	CAL_WR_TRXREGS(0xE);

	for(i = 15; i < 16; i ++)
	{
		BK7238_RC_REG.REG0x19->bits.FCH0B = (0x70 | i);
		for(j = 0; j < 2; j ++)
		{
			CAL_WARN("%s\r\n", j ? "q" : "i");
			index = 128;
			k = 6;
			do
			{
				//set dc offset
				value = (*((volatile unsigned long *)(TRX_BEKEN_BASE + (0x14 + i / 2) * 4)));
				curr = ~(0xff << (16 * (i % 2) + 8 * j));
				value &= curr;
				curr = (index << (16 * (i % 2) + 8 * j));
				value |= curr;
				(*((volatile unsigned long *)(TRX_BEKEN_BASE + (0x14 + i / 2) * 4))) = value;
				while(BK7238_RC_REG.REG0x1->value & 0xfffffff);
				cal_delay_100us(gcali_context.gst_rx_adc);

				//read dc avg, and calc mean
				value = 0;
				for(t = 0; t < count; t ++)
				{
					if(j == 0)  curr = BK7238_RC_REG.REG0x3C->bits.RXAVGIRD;
					else		curr = BK7238_RC_REG.REG0x3C->bits.RXAVGQRD;

					if(curr >= 2048) curr -= 4096;
					value = curr;
					cpu_delay(100);
					CAL_WARN("%x\r\n", (UINT32)curr);
				}
				curr = value / 1;
				//calc new dc offset
				if(curr > 0) index += (0x1 << k);
				else		 index -= (0x1 << k);
				k --;
			}
			while((k >= 0) && ((curr >= 16) || (curr <= -16)));
			if(k < 0)
			{
				value = (*((volatile unsigned long *)(TRX_BEKEN_BASE + (0x14 + i / 2) * 4)));

				curr = ~(0xff << (16 * (i % 2) + 8 * j));
				value &= curr;

				curr = (index << (16 * (i % 2) + 8 * j));
				value |= curr;

				(*((volatile unsigned long *)(TRX_BEKEN_BASE + (0x14 + i / 2) * 4))) = value;
				while(BK7238_RC_REG.REG0x1->value & 0xfffffff);
			}
		}
	}

	BK7238_RC_REG.REG0x3C->bits.RXDCCALEN = 0;

	BK7238_TRX_RAM.REG0x9.bits.agcrxfeEn = 1;
	BK7238_TRX_RAM.REG0x9.bits.grxlnaspi10 = 3;
	BK7238_TRX_RAM.REG0x9.bits.grxi2vspi10 = 3;
	CAL_WR_TRXREGS(0x9);

	BK7238_TRX_RAM.REG0x7.bits.dig_dcoen = 1;
	BK7238_TRX_RAM.REG0x7.bits.autorxifgen = 1;
	CAL_WR_TRXREGS(0x7);

	BK7238_RC_REG.REG0x52->bits.TXIQSWAP = 1; /* I/Q SWAP*/
	return 0;
}

INT32 bk7011_cal_rx_iq()
{
	//INT32 rx_dc_i_rd, rx_dc_q_rd;
	INT32 rx_amp_err_rd, rx_phase_err_rd, rx_ty2_rd;
	INT32 rx_amp_err_wr;
	INT32 rx_phase_err_wr;
	float amp_err, phase_err, ty2_err;
	INT32 gold_index = 0;
	INT32 i, curr, value, value1, value2;
	//bk7011_load_rxiq_init_cfg(); //v1.5

	/*step 1*/
	BK7238_RC_REG.REG0x1C->bits.FRXON = 1;
	BK7238_RC_REG.REG0x1C->bits.FTXON = 1;

	BK7238_TRX_RAM.REG0xF.bits.tssi_cal_en = 0;
	BK7238_TRX_RAM.REG0xF.bits.sinad_rx_en = 0;
	CAL_WR_TRXREGS(0xF);

	BK7238_TRX_RAM.REG0xE.value = TRX_REG_0XE_RXIQ_VAL;
	CAL_WR_TRXREGS(0xE);
  //BK7238_TRX_RAM.REG0xC.value = TRX_REG_0XC_RXIQ_VAL;
	bk7011_set_tx_pa(gi_cal_rx_iq_pa_dgainPA30, gi_cal_rx_iq_pa_dgainbuf30, gi_cal_tx_rgm, gi_cal_tx_gmgain);

	BK7238_RC_REG.REG0x19->bits.FCH0B = 0x1a;//decrease 6dB


	/*searching...*/
	BK7238_RC_REG.REG0x3E->bits.RXCALEN = 1;
	BK7238_RC_REG.REG0x4C->bits.TESTPATTERN = 2;
	BK7238_RC_REG.REG0x4D->bits.TXSINMODE = 0;
	BK7238_RC_REG.REG0x4D->bits.TXSINAMP = 0x04;  //  increase 6dB
	BK7238_RC_REG.REG0x4D->bits.TXSINF = 179; // 7MHz;
	cal_delay_100us(6*gcali_context.gst_rx_adc);
	cpu_delay(500 * DELAY1US);

	BK7238_RC_REG.REG0x41->bits.RXDCIWR = 0x0;
	BK7238_RC_REG.REG0x41->bits.RXDCQWR = 0x0;

	value = 0;
	value1 = 0;
	value2 = 0;
	for(i = 0; i < 2; i ++)
	{
		curr = BK7238_RC_REG.REG0x3F->bits.RXAMPERRRD;
		value += curr - ((curr < BK_TX_DAC_SIGNED_MIN) ? 0: BK_TX_DAC_UNSIGNED_MAX);
		curr = BK7238_RC_REG.REG0x3F->bits.RXPHASEERRRD;
		value1 += curr - ((curr < BK_TX_DAC_SIGNED_MIN) ? 0: BK_TX_DAC_UNSIGNED_MAX);
		curr = BK7238_RC_REG.REG0x40->bits.RXTY2RD;
		value2 += curr - ((curr < BK_TX_DAC_SIGNED_MIN) ? 0: BK_TX_DAC_UNSIGNED_MAX);
		cpu_delay(gcali_context.gst_rx_adc);
	}
	rx_amp_err_rd = value / 2;
	rx_phase_err_rd = value1 / 2;
	rx_ty2_rd = value2 / 2;

	if (1)	  // by gwf
	{
		int rx_amp_err_rd_temp;
		int rx_phase_err_rd_temp;
		int rx_ty2_rd_temp;
		if (rx_amp_err_rd & 0x200)
		{
			rx_amp_err_rd_temp = rx_amp_err_rd | 0xFFFFFC00;
		}
		else
		{
			rx_amp_err_rd_temp = rx_amp_err_rd & 0x000003FF;
		}
		if (rx_phase_err_rd & 0x200)
		{
			rx_phase_err_rd_temp = rx_phase_err_rd | 0xFFFFFC00;
		}
		else
		{
			rx_phase_err_rd_temp = rx_phase_err_rd & 0x000003FF;
		}
		if (rx_ty2_rd & 0x200)
		{
			rx_ty2_rd_temp = rx_ty2_rd | 0xFFFFFC00;
		}
		else
		{
			rx_ty2_rd_temp = rx_ty2_rd & 0x000003FF;
		}
		gcali_result.rx_amp_err_rd = rx_amp_err_rd_temp;
		gcali_result.rx_phase_err_rd = rx_phase_err_rd_temp;
		gcali_result.rx_ty2_rd = rx_ty2_rd_temp;
	}
	else
	{
		CAL_FATAL("[rx_iq]rx_amp_err_rd: 0x%03x\r\n", rx_amp_err_rd );
		CAL_FATAL("[rx_iq]rx_phase_err_rd: 0x%03x\r\n", rx_phase_err_rd );
		CAL_FATAL("[rx_iq]rx_ty2_rd: 0x%03x\r\n", rx_ty2_rd );
	}

	amp_err = 1.0 * rx_amp_err_rd / 1024;
	phase_err = 1.0 * rx_phase_err_rd / 1024;
	ty2_err = 1.0 * rx_ty2_rd / 1024;

	rx_amp_err_wr = (INT32) (512 * (ty2_err + 1) / (amp_err + 1));
	rx_phase_err_wr = (INT32) (512 * phase_err * (ty2_err + 1));



	BK7238_RC_REG.REG0x42->bits.RXPHASEERRWR = rx_phase_err_wr;
	BK7238_RC_REG.REG0x42->bits.RXAMPERRWR = rx_amp_err_wr;
	BK7238_RC_REG.REG0x3E->bits.RXCOMPEN = 1;
	BK7238_RC_REG.REG0x3E->bits.RXCALEN = 0;

	gcali_result.grx_amp_err_wr = rx_amp_err_wr;
	gcali_result.grx_phase_err_wr = rx_phase_err_wr;

	CAL_WARN("grx_amp_err_wr:0x%03x\r\n", rx_amp_err_wr);
	CAL_WARN("grx_phase_err_wr:0x%03x\r\n", rx_phase_err_wr);

	gold_index = (rx_amp_err_wr << 16 ) + rx_phase_err_wr;
	/* restore changed registers */
	BK7238_TRX_RAM.REG0xC.value = TRX_REG_0XC_VAL;
	BK7238_TRX_RAM.REG0x9.bits.agcrxfeEn = 1; //enable agc
	BK7238_TRX_RAM.REG0x7.bits.autorxifgen = 1;//ensable agc

	CAL_WR_TRXREGS(0x7);
	CAL_WR_TRXREGS(0x9);
	CAL_WR_TRXREGS(0xC);

	return gold_index;
}

void bk7011_set_rx_avg_dc(void)
{
	INT32 rx_dc_i_rd, rx_dc_q_rd;

	BK7238_RC_REG.REG0x3E->bits.RXCOMPEN = 0;
	BK7238_RC_REG.REG0x3C->bits.RXAVGMODE = 0;
	BK7238_RC_REG.REG0x3C->bits.RXDCCALEN = 1;
	cal_delay_100us(gcali_context.gst_rx_adc);
	BK7238_RC_REG.REG0x3C->bits.RXDCCALEN = 0;

	rx_dc_i_rd = BK7238_RC_REG.REG0x3C->bits.RXAVGIRD;
	rx_dc_q_rd = BK7238_RC_REG.REG0x3C->bits.RXAVGQRD;
	BK7238_RC_REG.REG0x41->bits.RXDCIWR = rx_dc_i_rd;
	BK7238_RC_REG.REG0x41->bits.RXDCQWR = rx_dc_q_rd;

	BK7238_RC_REG.REG0x3E->bits.RXCOMPEN = 1;

	return;
}

INT32 bk7011_load_calibration_cfg(void)
{
	BK7238_RC_REG.REG0x0->value  = BK7238_RC_REG.REG0x0->value;
	BK7238_RC_REG.REG0x1->value  = BK7238_RC_REG.REG0x1->value;
	BK7238_RC_REG.REG0x5->value  = BK7238_RC_REG.REG0x5->value ;
	BK7238_RC_REG.REG0x8->value  = BK7238_RC_REG.REG0x8->value;
	BK7238_RC_REG.REG0xB->value  = BK7238_RC_REG.REG0xB->value;
	BK7238_RC_REG.REG0x11->value = BK7238_RC_REG.REG0x11->value;
	BK7238_RC_REG.REG0x19->value = BK7238_RC_REG.REG0x19->value;
	BK7238_RC_REG.REG0x1E->value = BK7238_RC_REG.REG0x1E->value;

	/**********NEW ADDED************/
	BK7238_RC_REG.REG0x3C->value = BK7238_RC_REG.REG0x3C->value;
	BK7238_RC_REG.REG0x3E->value = BK7238_RC_REG.REG0x3E->value;
	BK7238_RC_REG.REG0x3F->value = BK7238_RC_REG.REG0x3F->value;
	BK7238_RC_REG.REG0x40->value = BK7238_RC_REG.REG0x40->value;
	BK7238_RC_REG.REG0x41->value = BK7238_RC_REG.REG0x41->value;
	BK7238_RC_REG.REG0x42->value = BK7238_RC_REG.REG0x42->value ;
	BK7238_RC_REG.REG0x4C->value = BK7238_RC_REG.REG0x4C->value;
	BK7238_RC_REG.REG0x4D->value = BK7238_RC_REG.REG0x4D->value;
	BK7238_RC_REG.REG0x4F->value = BK7238_RC_REG.REG0x4F->value;
	BK7238_RC_REG.REG0x50->value = BK7238_RC_REG.REG0x50->value;
	BK7238_RC_REG.REG0x51->value = BK7238_RC_REG.REG0x51->value;
	BK7238_RC_REG.REG0x52->value = BK7238_RC_REG.REG0x52->value;
	BK7238_RC_REG.REG0x54->value = BK7238_RC_REG.REG0x54->value;
	BK7238_RC_REG.REG0x5C->value = BK7238_RC_REG.REG0x5C->value;

	while(BK7238_RC_REG.REG0x1->value & 0x0FFFFFFF)
	{
		cpu_delay(1);
	}

	CAL_WR_TRXREGS(0x0);
	CAL_WR_TRXREGS(0x1);
	CAL_WR_TRXREGS(0x2);
	CAL_WR_TRXREGS(0x3);
	CAL_WR_TRXREGS(0x4);
	CAL_WR_TRXREGS(0x5);
	CAL_WR_TRXREGS(0x6);
	CAL_WR_TRXREGS(0x7);
	CAL_WR_TRXREGS(0x8);
	CAL_WR_TRXREGS(0x9);
	CAL_WR_TRXREGS(0xA);
	CAL_WR_TRXREGS(0xB);
	CAL_WR_TRXREGS(0xC);
	CAL_WR_TRXREGS(0xD);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	CAL_WR_TRXREGS(0xE);
	CAL_WR_TRXREGS(0xF);
	CAL_WR_TRXREGS(0x10);
	CAL_WR_TRXREGS(0x11);
	CAL_WR_TRXREGS(0x12);
	CAL_WR_TRXREGS(0x13);
	CAL_WR_TRXREGS(0x14);
	CAL_WR_TRXREGS(0x15);
	CAL_WR_TRXREGS(0x16);
	CAL_WR_TRXREGS(0x17);
	CAL_WR_TRXREGS(0x18);
	CAL_WR_TRXREGS(0x19);
	CAL_WR_TRXREGS(0x1A);
	CAL_WR_TRXREGS(0x1B);

	BK7238_TRX_RAM.REG0x7.bits.autorxifgen = 1;
	BK7238_TRX_RAM.REG0x7.bits.dig_dcoen = 1;
	BK7238_TRX_RAM.REG0x7.bits.spilpfrxg30 = 5;
	CAL_WR_TRXREGS(0x7);

	CAL_PRT("[%s:%d]v=0x%x,0x%x\n", __FUNCTION__, __LINE__, gcali_result.gtx_ifilter_corner, gcali_result.gtx_qfilter_corner);
	rwnx_cal_set_lpfcap_iq(gcali_result.gtx_ifilter_corner, gcali_result.gtx_qfilter_corner);

	bk7011_set_rx_avg_dc(); // 11/11/2014

	return 0;
}

void bk7011_set_tx_after_cal(void)
{
	BK7238_RC_REG.REG0x0->bits.forceenable = 0;
	cpu_delay(1);
	BK7238_RC_REG.REG0x19->bits.FCH0EN = 1;
	BK7238_RC_REG.REG0x19->bits.FCH0SHDN = 1;
	BK7238_RC_REG.REG0x19->bits.FCH0RXEN = 0;
	BK7238_RC_REG.REG0x19->bits.FCH0TXEN = 1;
	BK7238_RC_REG.REG0x1C->bits.FRXON = 0;
	BK7238_RC_REG.REG0x1C->bits.FTXON = 1;
	BK7238_RC_REG.REG0x4C->bits.TESTPATTERN = 0;
}

void bk7011_set_rx_hpf_bypass(UINT8 bypass)
{
	BK7238_RC_RAM.REG0x3C.bits.RXHPFBYPASS = bypass;
	BK7238_RC_REG.REG0x3C->bits.RXHPFBYPASS = bypass;
	BK7238_TRX_RAM.REG0x12.bits.vrefs = bypass; //cunliang20211206 avoid spur in ble
	CAL_WR_TRXREGS(0x12);
}

void bk7011_set_rx_after_cal(void)
{
	BK7238_RC_RAM.REG0x3C.bits.RXHPFBYPASS = 0;
	BK7238_TRX_RAM.REG0xE.value = 0xDA01BCF0;
	CAL_WR_TRXREGS(0xE);
}

#if CAL_RESULT_TO_FLASH
void write_cal_result_to_flash(void)
{
	UINT32 param;
	UINT32 param1;
	char cTemp[sizeof(BK7238_RC_RAM) + sizeof(BK7238_TRX_RAM)];
	char cTemp1[sizeof(BK7238_RC_RAM) + sizeof(BK7238_TRX_RAM)];

	CAL_FLASH_PRT("write cal result to flash\r\n");

//	flash_ctrl(CMD_FLASH_READ_SR, &param);
//	CAL_FLASH_PRT("param = 0x%x\r\n", param);
	#if CFG_SUPPORT_ALIOS
	hal_flash_dis_secure(0, 0, 0);
	#else
	bk_flash_enable_security(NONE);
	#endif
//	CAL_FLASH_PRT("param1 = 0x%x\r\n", param1);

//	param = CAL_RESULT_FLASH_ADDR;
//	flash_ctrl(CMD_FLASH_ERASE_SECTOR, &param);
	flash_erase_sector(CAL_RESULT_FLASH_ADDR);

	memcpy(cTemp, BK7238_RC_RAM, sizeof(BK7238_RC_RAM));
	memcpy(cTemp+sizeof(BK7238_RC_RAM), BK7238_TRX_RAM, sizeof(BK7238_TRX_RAM));
//	memset(cTemp, 0, sizeof(cTemp));
	flash_write(cTemp, sizeof(cTemp), CAL_RESULT_FLASH_ADDR);
	flash_read(cTemp1, sizeof(cTemp1), CAL_RESULT_FLASH_ADDR);
	if (memcmp(cTemp, cTemp1,  sizeof(cTemp1)) == 0)
	{
		CAL_FLASH_PRT("memcmp OK\r\n");
	}
	else
	{
		CAL_FLASH_PRT("memcmp fail\r\n");
	}

//	param = 2 | ((param&0x00FFFF)<<8);
	#if CFG_SUPPORT_ALIOS
	hal_flash_enable_secure(0, 0, 0);
	#else
	bk_flash_enable_security(FLASH_UNPROTECT_LAST_BLOCK);
	#endif
//	param = 0;
//	flash_ctrl(CMD_FLASH_READ_SR, &param);
//	CAL_FLASH_PRT("param = 0x%x\r\n", param);

	CAL_FLASH_PRT("write cal result to flash OK\r\n");
}
#endif

char read_cal_result_from_flash(void)
{
#if CAL_RESULT_TO_FLASH
	char cTemp[sizeof(BK7238_RC_RAM) + sizeof(BK7238_TRX_RAM)];

	CAL_FLASH_PRT("read_cal_result_from_flash\r\n");
	memset(cTemp, 0, sizeof(cTemp));
	flash_read(cTemp, sizeof(cTemp), CAL_RESULT_FLASH_ADDR);
	if ((cTemp[0] == 0xFF) && (cTemp[4] == 0xFF) && (cTemp[8] == 0xFF) && (cTemp[12] == 0xFF))
	{
		return 0;
	}
	else
	{
		memcpy(BK7238_RC_RAM, cTemp, sizeof(BK7238_RC_RAM));
		memcpy(BK7238_TRX_RAM, cTemp+sizeof(BK7238_RC_RAM), sizeof(BK7238_TRX_RAM));
		rwnx_cal_load_default_result();
		rwnx_cal_load_trx_rcbekn_reg_val();
//		printf_trx_rc_value();
		CAL_FLASH_PRT("read cal result from flash OK\r\n");
		return 1;
	}
#else
	return 0;
#endif
}

void load_reg (void)
{
	BK7238_RC_REG.REG0x0->value  = BK7238_RC_RAM.REG0x0.value;
	BK7238_RC_REG.REG0x1->value  = BK7238_RC_RAM.REG0x1.value | 0xFFFFFFF;
	BK7238_RC_REG.REG0x5->value  = BK7238_RC_RAM.REG0x5.value;
	BK7238_RC_REG.REG0x8->value  = BK7238_RC_RAM.REG0x8.value;
	BK7238_RC_REG.REG0xB->value  = BK7238_RC_RAM.REG0xB.value;
	BK7238_RC_REG.REG0xE->value  = BK7238_RC_RAM.REG0xE.value;
	BK7238_RC_REG.REG0x11->value = BK7238_RC_RAM.REG0x11.value;
	BK7238_RC_REG.REG0x19->value = BK7238_RC_RAM.REG0x19.value;
	BK7238_RC_REG.REG0x1C->value = BK7238_RC_RAM.REG0x1C.value;
	BK7238_RC_REG.REG0x1E->value = BK7238_RC_RAM.REG0x1E.value;

	/**********NEW ADDED************/
	BK7238_RC_REG.REG0x3C->value = BK7238_RC_RAM.REG0x3C.value;
	BK7238_RC_REG.REG0x3E->value = BK7238_RC_RAM.REG0x3E.value;
	BK7238_RC_REG.REG0x3F->value = BK7238_RC_RAM.REG0x3F.value;
	BK7238_RC_REG.REG0x40->value = BK7238_RC_RAM.REG0x40.value;
	BK7238_RC_REG.REG0x41->value = BK7238_RC_RAM.REG0x41.value;
	BK7238_RC_REG.REG0x42->value = BK7238_RC_RAM.REG0x42.value;
	BK7238_RC_REG.REG0x4C->value = BK7238_RC_RAM.REG0x4C.value;
	BK7238_RC_REG.REG0x4D->value = BK7238_RC_RAM.REG0x4D.value;
	BK7238_RC_REG.REG0x4F->value = BK7238_RC_RAM.REG0x4F.value;
	BK7238_RC_REG.REG0x50->value = BK7238_RC_RAM.REG0x50.value;
	BK7238_RC_REG.REG0x51->value = BK7238_RC_RAM.REG0x51.value;
	BK7238_RC_REG.REG0x52->value = BK7238_RC_RAM.REG0x52.value;
	BK7238_RC_REG.REG0x54->value = BK7238_RC_RAM.REG0x54.value;
	BK7238_RC_REG.REG0x55->value = BK7238_RC_RAM.REG0x55.value;
	BK7238_RC_REG.REG0x5C->value = BK7238_RC_RAM.REG0x5C.value;

	BK7238_RC_REG.REG0x4E->value = BK7238_RC_RAM.REG0x4E.value;
	BK7238_RC_REG.REG0x5A->value = BK7238_RC_RAM.REG0x5A.value;
	BK7238_RC_REG.REG0x5B->value = BK7238_RC_RAM.REG0x5B.value;
	BK7238_RC_REG.REG0x6A->value = BK7238_RC_RAM.REG0x6A.value;

	while(BK7238_RC_REG.REG0x1->value & 0x0FFFFFFF)
	{
		cpu_delay(1);
	}

	BK7238_TRX_REG.REG0x0->value = BK7238_TRX_RAM.REG0x0.value;
	BK7238_TRX_REG.REG0x1->value = BK7238_TRX_RAM.REG0x1.value;
	BK7238_TRX_REG.REG0x2->value = BK7238_TRX_RAM.REG0x2.value;
	BK7238_TRX_REG.REG0x3->value = BK7238_TRX_RAM.REG0x3.value;
	BK7238_TRX_REG.REG0x4->value = BK7238_TRX_RAM.REG0x4.value;
	BK7238_TRX_REG.REG0x5->value = BK7238_TRX_RAM.REG0x5.value;
	BK7238_TRX_REG.REG0x6->value = BK7238_TRX_RAM.REG0x6.value;
	BK7238_TRX_REG.REG0x7->value = BK7238_TRX_RAM.REG0x7.value;
	BK7238_TRX_REG.REG0x8->value = BK7238_TRX_RAM.REG0x8.value;
	BK7238_TRX_REG.REG0x9->value = BK7238_TRX_RAM.REG0x9.value;
	BK7238_TRX_REG.REG0xA->value = BK7238_TRX_RAM.REG0xA.value;
	BK7238_TRX_REG.REG0xB->value = BK7238_TRX_RAM.REG0xB.value;
	BK7238_TRX_REG.REG0xC->value = BK7238_TRX_RAM.REG0xC.value;
	BK7238_TRX_REG.REG0xD->value = BK7238_TRX_RAM.REG0xD.value;
	BK7238_TRX_REG.REG0xE->value = BK7238_TRX_RAM.REG0xE.value;
	BK7238_TRX_REG.REG0xF->value = BK7238_TRX_RAM.REG0xF.value;
	BK7238_TRX_REG.REG0x10->value = BK7238_TRX_RAM.REG0x10.value;
	BK7238_TRX_REG.REG0x11->value = BK7238_TRX_RAM.REG0x11.value;
	BK7238_TRX_REG.REG0x12->value = BK7238_TRX_RAM.REG0x12.value;
	BK7238_TRX_REG.REG0x13->value = BK7238_TRX_RAM.REG0x13.value;
	BK7238_TRX_REG.REG0x14->value = BK7238_TRX_RAM.REG0x14.value;
	BK7238_TRX_REG.REG0x15->value = BK7238_TRX_RAM.REG0x15.value;
	BK7238_TRX_REG.REG0x16->value = BK7238_TRX_RAM.REG0x16.value;
	BK7238_TRX_REG.REG0x17->value = BK7238_TRX_RAM.REG0x17.value;
	BK7238_TRX_REG.REG0x18->value = BK7238_TRX_RAM.REG0x18.value;
	BK7238_TRX_REG.REG0x19->value = BK7238_TRX_RAM.REG0x19.value;
	BK7238_TRX_REG.REG0x1A->value = BK7238_TRX_RAM.REG0x1A.value;
	BK7238_TRX_REG.REG0x1B->value = BK7238_TRX_RAM.REG0x1B.value;

	while(BK7238_RC_REG.REG0x1->value & 0x0FFFFFFF)
	{
		cpu_delay(1);
	}
	return ;
}

void rwnx_cal_apply_reg_patch(UINT32 device_id)
{
}

void sctrl_dpll_int_open(void);
void calibration_main(void)
{
	INT32 result;
	INT32 pregain_data;
	bk7011_get_rfcali_mode();

	//cunliang20230616 MDMDSSS_FEBCNTL<11:10> 3->2
	UINT32 value = REG_READ(REG_MDM_CFG_BASE_ADDR + 0xC00 * 4) & (~0xC00);
	REG_WRITE((REG_MDM_CFG_BASE_ADDR + 0xC00 * 4), value | 0x800);

	gcali_context.device_id = sctrl_ctrl(CMD_GET_DEVICE_ID, NULL);
	os_printf("device_id=0x%x\r\n", gcali_context.device_id);
	gcali_context.device_id &= DEVICE_ID_MASK;

	//bk7011_set_power_gain(0xE0B318E0);

	memcpy(&BK7238_TRX_RAM, BK7238_TRX_ROM, sizeof(BK7238_TRX_RAM));
	memcpy(&BK7238_RC_RAM, BK7238_RC_ROM, sizeof(BK7238_RC_RAM));
	rwnx_cal_apply_reg_patch(gcali_context.device_id);

	//REG_WRITE((0x0802800 + (18 * 4)), 0x02);
	BK7238_RC_REG.REG0x4C->bits.TXCOMPDIS = 0;
	rwnx_cal_load_trx_rcbekn_reg_val();

	bk7011_cal_ready();
	bk7011_cal_bias();

	bk7011_cal_dpll();
	sctrl_dpll_int_open();

	BK7238_TRX_RAM.REG0xA.value = TRX_REG_0XA_VAL;
	CAL_WR_TRXREGS(0xA);
	BK7238_TRX_RAM.REG0xC.value = TRX_REG_0XC_VAL;
	CAL_WR_TRXREGS(0xC);
	BK7238_RC_REG.REG0x3C->bits.RXHPFBYPASS = 1;// Disable HPF for calibration


	if (read_cal_result_from_flash() == 1)
	{
		rwnx_cal_apply_reg_patch(gcali_context.device_id);
		return;
	}

	BK7238_TRX_RAM.REG0x5.bits.chspi = 0x00;//2496MHz  descrease the external interference
	CAL_WR_TRXREGS(0x5);
	delay100us(1);//delay 100us for RFPLL

	bk7011_tx_cal_en();

#if CFG_BK7238_WORKAROUND
	bk8011_update_bias_shift(CALI_BIAS_TX);//zhangheng20220529: force bias_shift for signaling evm
#else
	bk7011_cal_bias();
#endif

	result = bk7011_cal_tx_dc(TX_DC_CAL);
	if (result == 0x880880)
	{
		gi_dc_tx_pa_dgainPA30 = 0x1;
		bk7011_cal_tx_dc(TX_DC_CAL);
	}

#if READ_TSSI_AFTER_PA
	bk7011_cal_tx_output_power(TX_IQ_POWER_CAL);  // First cal just to enable BK7231 TX work for temp. balance
	bk7011_cal_tx_gain_imbalance(TX_GAIN_IMB_CAL);
#else
	pregain_data = bk7011_cal_tx_output_power(TX_IQ_POWER_CAL, PREGAIN_2ND_IQCAL_P);
	bk7011_cal_tx_gain_imbalance(TX_GAIN_IMB_CAL, pregain_data);
#endif

#if CFG_BK7238_WORKAROUND
	bk8011_update_bias_shift(CALI_BIAS_PHASE);//shuguang20220622: phase bias -4
#else
	bk7011_cal_bias();
#endif

#if READ_TSSI_AFTER_PA
	bk7011_cal_tx_phase_imbalance(TX_PHASE_IMB_CAL);
#else
	bk7011_cal_tx_phase_imbalance(TX_PHASE_IMB_CAL, pregain_data);
#endif

#if CFG_BK7238_WORKAROUND
	bk8011_update_bias_shift(CALI_BIAS_TX);//zhangheng20220529: force bias_shift for signaling evm
#else
	bk7011_cal_bias();
#endif

	bk7011_cal_rx_adc_dlym();//add by donghui
	bk7011_cal_tx_filter_corner();

	if(bk7011_is_rfcali_mode_auto())
	{
        bk7011_get_txpwr_config_reg();
		bk7011_cal_auto_tx_power();
	}

	bk7011_set_tx_after_cal();
	rwnx_tx_cal_save_cal_result();//by yiming 20170315

	BK7238_TRX_RAM.REG0x5.bits.chspi = 0x5A;//2490MHz;
	CAL_WR_TRXREGS(0x5);
	delay100us(1);//delay 100us for RFPLL

	bk7011_rx_cal_en();
	//bk7011_cal_rx_adc_dlym();//add by donghui
	bk7011_cal_rx_dc();

	bk7011_tx_cal_en();

	BK7238_TRX_RAM.REG0x5.bits.chspi = 0xc;
	CAL_WR_TRXREGS(0x5);
	delay100us(1);//delay 100us for RFPLL

	bk7011_cal_bias();
	bk7011_cal_pll();
	delay100us(1);//delay 100us for RFPLL

	bk7011_load_calibration_cfg();
	bk7011_set_rx_after_cal();

	//rwnx_rx_cal_save_cal_result();
	rwnx_cal_load_default_result();
	BK7238_RC_REG.REG0x4C->bits.TXCOMPDIS = 0;

	rwnx_tx_cal_save_cal_result();//by yiming 20170315
	rwnx_cal_load_trx_rcbekn_reg_val();

#if CALI_DPD_TEST
	bk7211_cal_tx_dpd_load();
#endif
	bk7011_cal_dpll();
	sctrl_dpll_int_open();
/*
	cpu_delay(100);
	*goldval = bk7011_cal_tx_output_power(TX_WANTED_POWER_CAL);  //
*/
#if CAL_RESULT_TO_FLASH
	write_cal_result_to_flash();
//	printf_trx_rc_value();
#endif

	bk7011_cal_saradc_close(cali_saradc_desc);

	bk_printf("calibration_main over\n");

	BK7238_TRX_RAM.REG0x0.bits.tssi_atten = 0x2;
	BK7238_TRX_RAM.REG0x0.value = BK7238_TRX_ROM[0];
	CAL_WR_TRXREGS(0x0);
    BK7238_TRX_RAM.REG0x7.value = BK7238_TRX_ROM[7];
    CAL_WR_TRXREGS(0x7);
	BK7238_TRX_RAM.REG0xC.value = TRX_REG_0XC_VAL;
	CAL_WR_TRXREGS(0xC);
	BK7238_TRX_RAM.REG0xD.value = TRX_REG_0XD_VAL;
	CAL_WR_TRXREGS(0xD);
	BK7238_RC_REG.REG0x1A->value = BK7238_TRX_RAM.REG0xD.value;
	BK7238_RC_RAM.REG0x43.bits.PRE_GAIN_2ND = PRE_GAIN_2ND_DEFAULT;
	BK7238_RC_REG.REG0x43->bits.PRE_GAIN_2ND = PRE_GAIN_2ND_DEFAULT;
	rwnx_cal_apply_reg_patch(gcali_context.device_id);

	// cunliang20220505 improve rx sensitvity 0.7dB, qunshan20230131 gopt always 1
	BK7238_TRX_RAM.REG0x9.bits.gopt = 1;
	if (get_ate_mode_state())
	{
		BK7238_TRX_RAM.REG0x9.bits.inr = 0;
	}
	CAL_WR_TRXREGS(0x9);
#if 0//CFG_BK7238_WORKAROUND
	bk8011_update_bias_shift(CALI_BIAS_TX);//zhangheng20220529: force bias_shift for signaling evm
#endif
	return ;
}

void turnoff_PA_in_temp_dect(void)
{
	power_save_wake_rf_if_in_sleep();
	//dgainpga = BK7238_TRX_REG.REG0xC->bits.dgainpga;
	//BK7238_TRX_RAM.REG0xC->bits.dgainpga = 0;

	//CAL_WR_TRXREGS(0xC);
	power_save_check_clr_rf_prevent_flag();
}

void turnon_PA_in_temp_dect(void)
{
	power_save_wake_rf_if_in_sleep();
	//BK7238_TRX_RAM.REG0xC.bits.dgainpga = dgainpga;
	//CAL_WR_TRXREGS(0xC);
	power_save_check_clr_rf_prevent_flag();
}

void bk7011_max_rxsens_setting(void)
{
	// cunliang20210407 keep signal/unsignal register the same, qunshan confirmed
	if (get_ate_mode_state())
	{
		return;
	}
	BK7238_TRX_RAM.REG0x9.bits.isrxref10 = 3;
	//BK7238_TRX_RAM.REG0x8.bits.isrxlna30 = 15;
	CAL_WR_TRXREGS(0x9);
}

void bk7011_normal_rxsens_setting(void)
{
	// cunliang20210407 keep signal/unsignal register the same, qunshan confirmed
	if (get_ate_mode_state())
	{
		return;
	}
	BK7238_TRX_RAM.REG0x9.bits.isrxref10 = 2;
	//BK7238_TRX_RAM.REG0x8.bits.isrxlna30 = 7;
	CAL_WR_TRXREGS(0x9);
}

void bk7011_default_rxsens_setting(void)
{
	// cunliang20210407 keep signal/unsignal register the same, qunshan confirmed
	if (get_ate_mode_state())
	{
		return;
	}
	BK7238_TRX_RAM.REG0x9.bits.isrxref10 = 2;
	//BK7238_TRX_RAM.REG0x8.bits.isrxlna30 = 7;
	CAL_WR_TRXREGS(0x9);
}

#if 1//CFG_CLI_UART
#define MPB_ADDR_BASE  (0x01060000)
#define SCTRL_BASE	 (0x00800000)
#define LA_ADDR		(0x00808000)
void bk_dump_start(void);
void bk_dump_stop(void);
void bk_dump(const char *fmt, ...);
#include "wdt_pub.h"
void bk7011_la_sample_print(UINT32 isrx)
{
	 UINT32 reg_val, i, len;
	UINT8 *buf = NULL;

	//INT32 try_count = 10000;

	// power on LA
	reg_val = REG_READ(ICU_PERI_CLK_PWD);
	REG_WRITE(ICU_PERI_CLK_PWD, reg_val & (~(1 << 16)));
	// please do tx / rx  before call the function
	// tx, use txevm
	// rx, use rxsens

	#define LA_SAMPLE_BUF_LEN		   (128 *1024)
	for (len = LA_SAMPLE_BUF_LEN; (NULL == buf) && (len > 4096); len -= 1024) {
	    buf = os_malloc(len);
	}
	if(!buf) {
		os_printf("la_sample_print no buffer\r\n");
		return;
	}
	os_printf("la_sample_print with %dKB buffer\r\n", len / 1024);
	len = len / 4;

	REG_WRITE((LA_ADDR + 0x4*4), (UINT32)buf);

	sddev_control(WDT_DEV_NAME, WCMD_POWER_DOWN, NULL);
	if(1 == isrx)
	{
		//RX ADC Data
		REG_WRITE((SCTRL_BASE + 0xd*4), 0x00040000);
		REG_WRITE((LA_ADDR + 0x2*4), 0x0a000000);
		REG_WRITE((LA_ADDR + 0x1*4), 0x0a000000);
		BK7238_RC_REG.REG0x3C->bits.RXHPFBYPASS = 1;
	}
	else if(2 == isrx)
	{
		//RX DAC Data
		REG_WRITE((SCTRL_BASE + 0xd*4), 0x00040000);
		REG_WRITE((LA_ADDR + 0x2*4), 0x0c000000);
		REG_WRITE((LA_ADDR + 0x1*4), 0x0c000000);
		BK7238_RC_REG.REG0x3C->bits.RXHPFBYPASS = 1;
	}
	else if(3 == isrx)
	{
		//RX DAC2 Data
		REG_WRITE((SCTRL_BASE + 0xd*4), 0x00050000);
		REG_WRITE((LA_ADDR + 0x2*4), 0x0c000000);
		REG_WRITE((LA_ADDR + 0x1*4), 0x0c000000);
		BK7238_RC_REG.REG0x3C->bits.RXHPFBYPASS = 1;
	}
	else
	{
		//TX DAC Data
		REG_WRITE((SCTRL_BASE + 0xd*4), 0x00030000);
		REG_WRITE((LA_ADDR + 0x2*4), 0x00700000);
		REG_WRITE((LA_ADDR + 0x1*4), 0x00600000);

		BK7238_TRX_RAM.REG0xF.bits.clkdac_inv = 0;
		CAL_WR_TRXREGS(0xC);
	}

	reg_val = 0x15;
	reg_val |= (len << 12);
	REG_WRITE((LA_ADDR + 0x0*4), reg_val);

	do
	{
		 reg_val = REG_READ((LA_ADDR + 0x0*4));
		 os_printf("abc:%x\r\n",reg_val&0x8);
		 //if (try_count-- <= 0) goto exit;
	} while((reg_val & 0x8) != 0x8);

	delay100us(100);

	reg_val = REG_READ((LA_ADDR + 0x0*4));
	reg_val = (reg_val & (~0x3)) | 0x00;
	REG_WRITE((LA_ADDR + 0x0*4), reg_val);

    bk_dump_start();
	for(i = 0; i < len; i ++)
	{
		bk_dump("%08x\r\n", *((uint32_t *)(buf+i*4)));
	}
	bk_dump_stop();

//exit:
	os_free(buf);
}

#include "str_pub.h"
static int rfcali_cfg_tssi_b(int argc, char **argv)
{
    float power_shift;
    int   index_shift;

    if(argc != 2)
    {
        os_printf("rfcali_cfg_tssi -8~8dB(for %c)\r\n", 'b');
        return 0;
    }

    power_shift = (float)strtof(argv[1], NULL);
    index_shift = (int)(power_shift * POWER_TABLE_11B_1DB_STEP);

    os_printf("cmd set %c_power_shift:%d step, %f dB\r\n", 'b', index_shift, power_shift);

    bk7011_set_rf_config_tssithred_b(index_shift);
    return 0;
}

static int rfcali_cfg_tssi_g(int argc, char **argv)
{
    float power_shift;
    int   index_shift;

    if(argc != 2)
    {
        os_printf("rfcali_cfg_tssi -8~8dB(for %c)\r\n", 'g');
        return 0;
    }

    power_shift = (float)strtof(argv[1], NULL);
    index_shift = (int)(power_shift * POWER_TABLE_11G_1DB_STEP);

    os_printf("cmd set %c_power_shift:%d step, %f dB\r\n", 'g', index_shift, power_shift);

    bk7011_set_rf_config_tssithred_g(index_shift);
    return 0;
}

static int rfcali_cfg_rate_dist(int argc, char **argv)
{
	int dist_b, dist_g, dist_n40, dist_ble;

	if(argc != 5)
	{
		os_printf("rfcali_cfg_rate_dist b g n40 ble (0-31)\r\n");
		return 0;
	}

	dist_b = os_strtoul(argv[1], NULL, 10);
	dist_g = os_strtoul(argv[2], NULL, 10);
	dist_n40 = os_strtoul(argv[3], NULL, 10);
	dist_ble = os_strtoul(argv[4], NULL, 10);

	if((dist_b > 31) || (dist_g > 31) || (dist_n40 > 31) || (dist_ble > 31))
	{
		os_printf("rate_dist range:-31 - 31\r\n");
		return 0;
	}

	if((dist_b < -31) || (dist_g < -31) || (dist_n40 < -31) || (dist_ble < -31))
	{
		os_printf("rate_dist range:-31 - 31\r\n");
		return 0;
	}

	//manual_cal_set_rate_dist_for_txpwr(dist_b, dist_g, dist_n40, dist_ble);

	return 0;
}

static int rfcali_cfg_mode(int argc, char **argv)
{
	int rfcali_mode = 0;

	if(argc != 2)
	{
		os_printf("rfcali_mode 0/1\r\n");
		return 0;
	}

	rfcali_mode = os_strtoul(argv[1], NULL, 10);

	if((rfcali_mode != CALI_MODE_AUTO) && (rfcali_mode != CALI_MODE_MANUAL))
	{
		os_printf("rfcali_mode 0/1, %d\r\n", rfcali_mode);
		return 0;
	}

	bk7011_set_rfcali_mode(rfcali_mode);

	return 0;
}

static int rfcali_show_data(int argc, char **argv)
{
	manual_cal_show_txpwr_tab();

	return 0;
}

void bk_cal_initialize()
{
	if (NULL != cali_saradc_desc)
	{
		return ;
	}
	bk7011_cal_saradc_open();
	bk7011_tx_cal_en();
}

void bk_cal_finalize()
{
	if (NULL == cali_saradc_desc)
	{
		return ;
	}
	bk7011_cal_saradc_close(cali_saradc_desc);
	cali_saradc_desc = NULL;
}

#if CFG_SUPPORT_RTT
FINSH_FUNCTION_EXPORT_ALIAS(rfcali_cfg_tssi_b, __cmd_rfcali_cfg_tssi_b, rfcali cfg tssi);
FINSH_FUNCTION_EXPORT_ALIAS(rfcali_cfg_mode, __cmd_rfcali_cfg_mode, rfcali cfg mode);
FINSH_FUNCTION_EXPORT_ALIAS(rfcali_cfg_rate_dist, __cmd_rfcali_cfg_rate_dist, rfcali cfg rate_dist);
FINSH_FUNCTION_EXPORT_ALIAS(rfcali_cfg_tssi_g, __cmd_rfcali_cfg_tssi_g, rfcali cfg tssi);
FINSH_FUNCTION_EXPORT_ALIAS(rfcali_show_data, __cmd_rfcali_show_data, rfcali show data);
#else
void cmd_rfcali_cfg_mode(char *pcWriteBuffer, int xWriteBufferLen, int argc, char **argv)
{
	rfcali_cfg_mode(argc, argv);
}

void cmd_rfcali_cfg_rate_dist(char *pcWriteBuffer, int xWriteBufferLen, int argc, char **argv)
{
	rfcali_cfg_rate_dist(argc, argv);
}

void cmd_rfcali_cfg_tssi_g(char *pcWriteBuffer, int xWriteBufferLen, int argc, char **argv)
{
	rfcali_cfg_tssi_g(argc, argv);
}

void cmd_rfcali_cfg_tssi_b(char *pcWriteBuffer, int xWriteBufferLen, int argc, char **argv)
{
	rfcali_cfg_tssi_b(argc, argv);
}

void cmd_rfcali_show_data(char *pcWriteBuffer, int xWriteBufferLen, int argc, char **argv)
{
	rfcali_show_data(argc, argv);
}

void cmd_rfcali(char *pcWriteBuffer, int xWriteBufferLen, int argc, char **argv)
{
	UINT32 param1 = 0;
	INT32 pregain_data;
	if (0 == strcmp("dc", argv[1])) {
		bk_cal_initialize();
		bk7011_cal_tx_dc(0);
		bk_cal_finalize();
	} else if (0 == strcmp("setdc", argv[1])) {
		gcali_result.gtx_i_dc_comp = atoi(argv[2]);
		gcali_result.gtx_q_dc_comp = atoi(argv[3]);
		bk_printf("gtx_i_dc_comp=0x%x,gtx_q_dc_comp=0x%x\r\n", gcali_result.gtx_i_dc_comp, gcali_result.gtx_q_dc_comp);
	} else if (0 == strcmp("gain", argv[1])) {
		bk_cal_initialize();
		pregain_data = bk7011_cal_tx_output_power(TX_IQ_POWER_CAL, PREGAIN_2ND_IQCAL_P);
		bk7011_cal_tx_gain_imbalance(0,pregain_data);
		bk_cal_finalize();
	} else if (0 == strcmp("setpwr", argv[1])) {
		INT32 const_iqcal_p = atoi(argv[2]);
		bk7011_set_const_iqcal_p(const_iqcal_p);
		bk_printf("const_iqcal_p=0x%x\r\n", const_iqcal_p);
	} else if (0 == strcmp("pwr", argv[1])) {
		bk_cal_initialize();
		bk7011_cal_tx_output_power(1,PREGAIN_2ND_IQCAL_P);
		bk_cal_finalize();
	} else if (0 == strcmp("filter", argv[1])) {
		bk_cal_initialize();
		bk7011_cal_tx_filter_corner();
		bk_cal_finalize();
	} else if (0 == strcmp("open", argv[1])) {
		bk_cal_initialize();
	} else if (0 == strcmp("close", argv[1])) {
		bk_cal_finalize();
	} else if (0 == strcmp("loop", argv[1])) {
		if (argc > 2) {
			param1 = atoi(argv[2]);
		}
		calibration_auto_test(param1);
	} else if (0 == strcmp("rxdc", argv[1])) {
		if (argc > 2) {
			param1 = atoi(argv[2]);
		} else {
			param1 = 100;
		}
		bk_cal_initialize();
		bk7011_rx_cal_en();

		BK7238_TRX_RAM.REG0xC.bits.pamapen = 0;
		CAL_WR_TRXREGS(0xC);
		BK7238_TRX_RAM.REG0x5.bits.chspi = 0x5A;//2490MHz;
		CAL_WR_TRXREGS(0x5);
		delay100us(1);//delay 100us for RFPLL
		bk7011_cal_rx_dc();
		BK7238_TRX_RAM.REG0xC.bits.pamapen = 1;
		CAL_WR_TRXREGS(0xC);
		bk_cal_finalize();
	}
}

void cmd_la(char *pcWriteBuffer, int xWriteBufferLen, int argc, char **argv)
{
	UINT32 isrx = 3;
	if (argc > 1)
	{
		isrx = atoi(argv[1]);
	}
	bk7011_la_sample_print(isrx);
}

#endif

#include "sys_ctrl.h"
void bk_dump_regs()
{
	bk_printf("RCB_00_19: 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x\n",
	BK7238_RC_REG.REG0x0->value,
	BK7238_RC_REG.REG0x1->value,
	BK7238_RC_REG.REG0x5->value,
	BK7238_RC_REG.REG0x8->value,
	BK7238_RC_REG.REG0xB->value,
	BK7238_RC_REG.REG0xE->value,
	BK7238_RC_REG.REG0x11->value,
	BK7238_RC_REG.REG0x19->value);
	bk_printf("RCB_1A_41: 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x\n",
	BK7238_RC_REG.REG0x1A->value,
	BK7238_RC_REG.REG0x1C->value,
	BK7238_RC_REG.REG0x1E->value,
	BK7238_RC_REG.REG0x3C->value,
	BK7238_RC_REG.REG0x3E->value,
	BK7238_RC_REG.REG0x3F->value,
	BK7238_RC_REG.REG0x40->value,
	BK7238_RC_REG.REG0x41->value);
	bk_printf("RCB_42_51: 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x\n",
	BK7238_RC_REG.REG0x42->value,
	BK7238_RC_REG.REG0x43->value,
	BK7238_RC_REG.REG0x4C->value,
	BK7238_RC_REG.REG0x4D->value,
	BK7238_RC_REG.REG0x4E->value,
	BK7238_RC_REG.REG0x4F->value,
	BK7238_RC_REG.REG0x50->value,
	BK7238_RC_REG.REG0x51->value);
	bk_printf("RCB_52_6A: 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x\n",
	BK7238_RC_REG.REG0x52->value,
	BK7238_RC_REG.REG0x53->value,
	BK7238_RC_REG.REG0x54->value,
	BK7238_RC_REG.REG0x55->value,
	BK7238_RC_REG.REG0x5C->value,
	BK7238_RC_REG.REG0x5A->value,
	BK7238_RC_REG.REG0x5B->value,
	BK7238_RC_REG.REG0x6A->value);

	bk_printf("TRX_00_07: 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x\n",
		BK7238_TRX_REG.REG0x0->value,
		BK7238_TRX_REG.REG0x1->value,
		BK7238_TRX_REG.REG0x2->value,
		BK7238_TRX_REG.REG0x3->value,
		BK7238_TRX_REG.REG0x4->value,
		BK7238_TRX_REG.REG0x5->value,
		BK7238_TRX_REG.REG0x6->value,
		BK7238_TRX_REG.REG0x7->value);
	bk_printf("TRX_08_0F: 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x\n",
		BK7238_TRX_REG.REG0x8->value,
		BK7238_TRX_REG.REG0x9->value,
		BK7238_TRX_REG.REG0xA->value,
		BK7238_TRX_REG.REG0xB->value,
		BK7238_TRX_REG.REG0xC->value,
		BK7238_TRX_REG.REG0xD->value,
		BK7238_TRX_REG.REG0xE->value,
		BK7238_TRX_REG.REG0xF->value);
	bk_printf("TRX_10_17: 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x\n",
		BK7238_TRX_REG.REG0x10->value,
		BK7238_TRX_REG.REG0x11->value,
		BK7238_TRX_REG.REG0x12->value,
		BK7238_TRX_REG.REG0x13->value,
		BK7238_TRX_REG.REG0x14->value,
		BK7238_TRX_REG.REG0x15->value,
		BK7238_TRX_REG.REG0x16->value,
		BK7238_TRX_REG.REG0x17->value);
	bk_printf("TRX_18_1C: 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x\n",
		BK7238_TRX_REG.REG0x18->value,
		BK7238_TRX_REG.REG0x19->value,
		BK7238_TRX_REG.REG0x1A->value,
		BK7238_TRX_REG.REG0x1B->value,
		BK7238_TRX_REG.REG0x1C->value, 0, 0, 0);

	bk_printf("ANA_00_06: 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x\n",
		sctrl_analog_get(SCTRL_ANALOG_CTRL0),
		sctrl_analog_get(SCTRL_ANALOG_CTRL1),
		sctrl_analog_get(SCTRL_ANALOG_CTRL2),
		sctrl_analog_get(SCTRL_ANALOG_CTRL3),
		sctrl_analog_get(SCTRL_ANALOG_CTRL4),
		sctrl_analog_get(SCTRL_ANALOG_CTRL5),
		sctrl_analog_get(SCTRL_ANALOG_CTRL6),
		0);
}
#endif

#endif  /* CONFIG_CALI */

#endif //  (CFG_SOC_NAME == SOC_BK7238)
