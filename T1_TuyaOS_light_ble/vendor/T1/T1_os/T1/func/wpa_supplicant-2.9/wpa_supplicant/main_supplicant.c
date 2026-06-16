/*
 * WPA Supplicant / main() function for UNIX like OSes and MinGW
 * Copyright (c) 2003-2013, Jouni Malinen <j@w1.fi>
 *
 * This software may be distributed under the terms of the BSD license.
 * See README for more details.
 */
#include "includes.h"
#include "common.h"
#include "wpa_supplicant_i.h"
#include "driver_i.h"
#include "main_none.h"
#include "ps.h"
#include "sys_rtos.h"
#include "rtos_pub.h"
#include "rtos_error.h"
#include "uart_pub.h"
#include "signal.h"
#include "eloop.h"
#include "config.h"
#if CFG_SUPPORT_BSSID_CONNECT
#include "param_config.h"
#endif
#if CFG_WPA_CTRL_IFACE
#include "notifier.h"
#include "wlan_ui_pub.h"
#include "bss.h"
#endif
#include "net.h"
#include "common/wpa_psk_cache.h"
#include "l2_packet/l2_packet.h"
#include "../rsn_supp/wpa_i.h"
#include "../rsn_supp/wpa.h"
#include "../rsn_supp/pmksa_cache.h"
#include "param_config.h"

/* if SQRTMOD_USE_MOD_EXP is not enabled, enlarge stack size to 15K */
#define WPAS_STACK_SZ	4096

static struct wpa_global *wpa_global_ptr = NULL;
beken_thread_t wpas_thread_handle = NULL;
uint32_t wpas_stack_size = WPAS_STACK_SZ;
beken_semaphore_t wpas_sema = NULL;
struct wpa_ssid_value *wpas_connect_ssid = 0;
struct wpa_interface *wpas_ifaces = 0;

extern beken_queue_t wpah_queue;

extern void wpas_thread_start(void);
extern void wpas_thread_stop(void);
extern void wpa_handler_signal(void *arg, u8 vif_idx);

struct wpa_supplicant *wpa_suppliant_ctrl_get_wpas()
{
	if (!wpa_global_ptr)
		return NULL;
	return wpa_global_ptr->ifaces;
}

int wpa_get_psk(char *psk)
{
    struct wpa_config *conf = NULL;

    if(!psk)
    {
        return -1;
    }
    memset(psk, 0, 32);
    conf = wpa_global_ptr->ifaces->conf;
    memcpy(psk, conf->ssid->psk, 32);

    return 0;
}

#if CFG_WPA_CTRL_IFACE
#if CFG_WLAN_FAST_CONNECT_DEAUTH_FIRST
static uint8_t s_tk[16];
#endif
void wlan_store_fci(struct wpa_supplicant *wpa_s)
{
#if CFG_WLAN_FAST_CONNECT
	struct wlan_fast_connect_info fci;
	char temp[4];
	int i;
	unsigned char *psk;
	struct wpa_bss *bss;

	struct wpa_ssid *ssid;
#if CFG_WLAN_FAST_CONNECT_DEAUTH_FIRST
	uint8_t pmf = 0;
#endif
	if (unlikely(!wpa_s || !wpa_s->current_ssid || !wpa_s->current_bss))
		return;

	bss = wpa_s->current_bss;
	ssid = wpa_s->current_ssid;

	os_memset(&fci, 0, sizeof(fci));
	os_memcpy(fci.ssid, bss->ssid, ssid->ssid_len);
	os_memcpy(fci.bssid, bss->bssid, ETH_ALEN);
	ieee80211_freq_to_chan(bss->freq, &fci.channel);
	os_strcpy((char *)fci.pwd, ssid->passphrase);

	if (ssid->psk_set) {
		psk = ssid->psk;
		for(i = 0; i < PMK_LEN; i++) {
			sprintf(temp, "%02x", psk[i]);
			strcat((char *)fci.psk, temp);
		}
	}

#if CFG_WLAN_FAST_CONNECT_WPA3
	if(wpa_s->wpa && wpa_s->wpa->cur_pmksa) {
		struct rsn_pmksa_cache_entry *cur_pmksa = wpa_s->wpa->cur_pmksa;
		fci.pmk_len = cur_pmksa->pmk_len;
		os_memcpy(fci.pmk, cur_pmksa->pmk, cur_pmksa->pmk_len);
		os_memcpy(fci.pmkid, cur_pmksa->pmkid, 16);
		fci.akmp = wpa_s->wpa->key_mgmt;
	}
#endif
#if CFG_WLAN_FAST_CONNECT_WITHOUT_SCAN
	fci.freq = bss->freq;
	fci.caps = bss->caps;
	fci.ie_len = bss->ie_len;
	fci.level = bss->level;
	fci.beacon_int = bss->beacon_int;
	os_memcpy(fci.ies, bss + 1, bss->ie_len);
#endif
#if CFG_WLAN_FAST_CONNECT_DEAUTH_FIRST
	os_memcpy(fci.tk, s_tk, 16);
#ifdef CONFIG_IEEE80211W
	pmf = wpas_get_ssid_pmf(wpa_s, ssid);
	if(pmf != NO_MGMT_FRAME_PROTECTION) {
		const u8 *rsn = wpa_bss_get_ie(bss, WLAN_EID_RSN);
		struct wpa_ie_data ie;
		if(rsn && wpa_parse_wpa_ie(rsn, 2 + rsn[1], &ie) == 0 &&
			ie.capabilities & (WPA_CAPABILITY_MFPC | WPA_CAPABILITY_MFPR)) {
			pmf = MGMT_FRAME_PROTECTION_REQUIRED;
#ifdef CONFIG_OWE
		} else if (!rsn && (ssid->key_mgmt & WPA_KEY_MGMT_OWE) &&
			!ssid->owe_only) {
			pmf = NO_MGMT_FRAME_PROTECTION;
#endif /*CONFIG_OWE*/
		}
	}
#endif /*CONFIG_IEEE80211W*/
	fci.pmf = pmf;
#endif

	/* XXX: security not set */
	if (g_sta_param_ptr) {
		fci.security = g_sta_param_ptr->cipher_suite;
	}
	//print_hex_dump("fci: ", &fci, sizeof(fci));
	wpa_hexdump(MSG_DEBUG, "fci", &fci, sizeof(fci));

	wlan_write_fast_connect_info(&fci);
#endif
}

// XXX: put it wpas task? may be move to sys event task
void wlan_internal_notify_func(void *ctx, int event, int extra)
{
	struct wpa_supplicant *wpa_s = ctx;
	switch (event) {
#if CFG_WLAN_FAST_CONNECT_DEAUTH_FIRST
	case WLAN_EVENT_KEY_INSTALLED:
		os_memcpy(s_tk, wpa_s->wpa->ptk.tk, 16);
		break;
#endif
	case WLAN_EVENT_CONNECTED:
		os_printf("WLAN_EVENT_CONNECTED\n");
		sta_ip_start();
		wlan_store_fci(wpa_s);
		break;
	case WLAN_EVENT_DISCONNECTED:
		os_printf("WLAN_EVENT_DISCONNECTED\n");
		sta_ip_down();
		wpa_s->conf->ssid->mem_only_psk = 1; // set mem_only_psk, let wpas_network_disabled return false
		break;
	case WLAN_EVENT_SCAN_RESULTS:
		//os_printf("WLAN_EVENT_SCAN_RESULTS\n");
		break;
	}
}
#endif

#if !CFG_WPA_CTRL_IFACE
#include "param_config.h"
extern sta_param_t *g_sta_param_ptr;
unsigned char  wlan_sta_disable_flag = 0;
void wlan_sta_disable_eloop_signal_handler(int sig, void *signal_ctx)
{
	int flag = 0;
	GLOBAL_INT_DECLARATION();
	bk_printf("%s\r\n",__FUNCTION__);
	GLOBAL_INT_DISABLE();
	if(wlan_sta_disable_flag)
	{
		flag = 1;
	}
	GLOBAL_INT_RESTORE();

	if(flag)
	{
		net_wlan_remove_netif(&g_sta_param_ptr->own_mac);
    	supplicant_main_exit();
    	wpa_hostapd_release_scan_rst();
		GLOBAL_INT_DISABLE();
		wlan_sta_disable_flag = 0;
		GLOBAL_INT_RESTORE();
	}
}

int wlan_sta_disable(void)
{
	unsigned int delay_total = 0;
	int flag = 0;
	GLOBAL_INT_DECLARATION();

	bk_printf("%s\r\n",__FUNCTION__);
	if(wpa_global_ptr && wpas_ifaces)
	{
		GLOBAL_INT_DISABLE();
		if(wlan_sta_disable_flag == 0)
		{
			wlan_sta_disable_flag = 1;
			flag = 1;
		}
		GLOBAL_INT_RESTORE();
		if(flag)
		{
			eloop_register_signal(SIGABOART,wlan_sta_disable_eloop_signal_handler,NULL);
			eloop_handle_signal(SIGABOART);
			wpa_hostapd_queue_poll(0xFF);
		}
	}
	while(wlan_sta_disable_flag)
	{
		rtos_delay_milliseconds(10);
		delay_total += 10;
		bk_printf("[%s]delay:%d\r\n",__FUNCTION__,delay_total);
	}
	return 0;
}
#endif


int supplicant_main_exit(void)
{
	if (wpa_global_ptr == NULL)
		return 0;

#if CFG_WPA_CTRL_IFACE
	wlan_unregister_notifier(wlan_internal_notify_func, wpa_suppliant_ctrl_get_wpas());
#endif

	if (wpa_global_ptr) {
		wpa_supplicant_deinit(wpa_global_ptr);
		wpa_global_ptr = NULL;
	}

	if (wpas_ifaces) {
		os_free(wpas_ifaces);
		wpas_ifaces = 0;
	}

	if (wpas_connect_ssid) {
		os_free(wpas_connect_ssid);
		wpas_connect_ssid = 0;
	}

	return 0;
}

u8 supplicant_main_is_exit(void)
{
	return (wpa_global_ptr == NULL) ? 1 : 0;
}

int supplicant_main_entry(char *oob_ssid)
{
	int i;
	int iface_count, exitcode = -1;
	struct wpa_params params;
	struct wpa_supplicant *wpa_s = 0;
	struct wpa_interface *iface;

	os_memset(&params, 0, sizeof(params));
	params.wpa_debug_level = MSG_DEBUG;
	params.wpa_debug_show_keys = 1;

	if (0 == wpas_ifaces) {
		wpas_ifaces = os_zalloc(sizeof(struct wpa_interface));
		if (wpas_ifaces == NULL)
			return -1;
	}

	iface = wpas_ifaces;
	iface_count = 1;
	iface->ifname = bss_iface;
	exitcode = 0;

	bk_printf("sizeof(wpa_supplicant)=%d\n", sizeof(*wpa_s));
	wpa_global_ptr = wpa_supplicant_init(&params);
	if (wpa_global_ptr == NULL) {
		wpa_printf(MSG_ERROR, "Failed to initialize wpa_supplicant");
		exitcode = -1;
		goto out;
	} else {
		wpa_printf(MSG_INFO, "Successfully initialized wpa_supplicant");
	}

	for (i = 0; exitcode == 0 && i < iface_count; i++) {
		if (wpas_ifaces[i].ctrl_interface == NULL &&
			wpas_ifaces[i].ifname == NULL) {
			if (iface_count == 1 /* && (params.ctrl_interface || params.dbus_ctrl_interface) */)
				break;

			exitcode = -1;
			break;
		}

		wpa_s = wpa_supplicant_add_iface(wpa_global_ptr, &wpas_ifaces[i], NULL);
		if (wpa_s == NULL) {
			exitcode = -1;
			break;
		}


#if !CFG_WPA_CTRL_IFACE
#if CFG_SUPPORT_BSSID_CONNECT
		if ((NULL == oob_ssid || 0 == os_strlen(oob_ssid))
			&& !is_zero_ether_addr(g_sta_param_ptr->fast_connect.bssid)
			&& !is_broadcast_ether_addr(g_sta_param_ptr->fast_connect.bssid)) {
			ASSERT(0 == wpa_s->ssids_from_scan_req);

			if (0 == wpas_connect_ssid) {
				wpas_connect_ssid = (struct wpa_ssid_value *)os_malloc(sizeof(struct wpa_ssid_value));
				ASSERT(wpas_connect_ssid);
			}

			os_memset(wpas_connect_ssid, 0x00, sizeof(*wpas_connect_ssid));
			os_memcpy(wpas_connect_ssid->bssid, g_sta_param_ptr->fast_connect.bssid, sizeof(wpas_connect_ssid->bssid));

			wpa_s->num_ssids_from_scan_req = 1;
			wpa_s->ssids_from_scan_req = wpas_connect_ssid;
			wpa_s->scan_req = MANUAL_SCAN_REQ;
			os_printf("MANUAL_SCAN_REQ with " MACSTR "\n", MAC2STR(wpas_connect_ssid->bssid));
		} else
#endif
		if (oob_ssid) {
			int len;
			int oob_ssid_len;

			ASSERT(0 == wpa_s->ssids_from_scan_req);
			oob_ssid_len = os_strlen(oob_ssid);

			if (0 == wpas_connect_ssid) {
				wpas_connect_ssid = (struct wpa_ssid_value *)os_malloc(sizeof(struct wpa_ssid_value));
				ASSERT(wpas_connect_ssid);
			}

			len = MIN(SSID_MAX_LEN, oob_ssid_len);

			wpas_connect_ssid->ssid_len = len;
			os_memcpy(wpas_connect_ssid->ssid, oob_ssid, len);

			wpa_s->num_ssids_from_scan_req = 1;
			wpa_s->ssids_from_scan_req = wpas_connect_ssid;
			wpa_s->scan_req = MANUAL_SCAN_REQ;
			os_printf("MANUAL_SCAN_REQ\r\n");
		}
#endif
	}

	if (exitcode) {
		wpa_supplicant_deinit(wpa_global_ptr);
	} else {
		// Add event notifier chain
#if CFG_WPA_CTRL_IFACE
		wlan_register_notifier(wlan_internal_notify_func, wpa_s);
#endif
		wpa_supplicant_run(wpa_global_ptr);

		return 0;
	}

out:
	os_free(wpas_ifaces);
	wpas_ifaces = 0;

	return exitcode;
}

static void wpas_thread_main( void *arg )
{
#ifdef CONFIG_WPA_PSK_CACHE
	wpa_psk_cache_init();
#endif

    eloop_init();

    eloop_run();

	wpas_thread_handle = NULL;

    rtos_deinit_queue(&wpah_queue);
    wpah_queue = NULL;

	rtos_delete_thread(NULL);
}

void wpas_thread_start(void)
{
	OSStatus ret;
	struct l2_packet_head *l2_packet = get_l2_packet_entity();

	if (wpah_queue == NULL) {
		ret = rtos_init_queue(&wpah_queue,
							  "wpah_queue",
							  sizeof(wpah_msg_t),
							  64);
		ASSERT(kNoErr == ret);
	}

	if (NULL == wpas_thread_handle) {
		ret = rtos_create_thread(&wpas_thread_handle,
								 THD_WPAS_PRIORITY,
								 "wpas_thread",
								 (beken_thread_function_t)wpas_thread_main,
								 (unsigned short)wpas_stack_size,
								 (beken_thread_arg_t)NULLPTR);
		ASSERT(kNoErr == ret);
	}
	rtos_init_mutex(&l2_packet->l2_mutex);
}

void wpas_thread_stop(void)
{
	struct l2_packet_head *l2_packet = get_l2_packet_entity();

    wpa_handler_signal((void*)SIGTERM, 0xff);

	while(wpas_thread_handle != NULL) {
		rtos_delay_milliseconds(10);
	}
	rtos_deinit_mutex(&l2_packet->l2_mutex);
}

void wpa_supplicant_poll(void *param)
{
    OSStatus ret;

	if(wpas_sema)
	{
    	ret = rtos_set_semaphore(&wpas_sema);
	}

	(void)ret;
}

int wpa_sem_wait(uint32_t ms)
{
	if(NULL == wpas_sema)
	{
		return kTimeoutErr;
	}

	return rtos_get_semaphore(&wpas_sema, ms);
}

u8* wpas_get_sta_psk(void)
{
	return wpa_global_ptr->ifaces->conf->ssid->psk;
}
// eof

