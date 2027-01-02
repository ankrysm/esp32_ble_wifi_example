/*
 * SPDX-FileCopyrightText: 2010-2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#include "main.h"

static char *TAG="MAIN";



/**
 * print some system infos
 */
void system_info_log() {

	esp_chip_info_t chip_info;
	uint32_t flash_size;
	esp_chip_info(&chip_info);
	ESP_LOGI(TAG, "%s: This is %s chip with %d CPU core(s), %s%s%s%s",
			__func__,
			CONFIG_IDF_TARGET,
			chip_info.cores,
			((chip_info.features & CHIP_FEATURE_WIFI_BGN) ? "[WiFi]" : ""),
			((chip_info.features & CHIP_FEATURE_BT) ? "[BT]" : ""),
			((chip_info.features & CHIP_FEATURE_BLE) ? "[BLE]" : ""),
			((chip_info.features & CHIP_FEATURE_IEEE802154) ? "[802.15.4 (Zigbee/Thread)]" : ""));

	unsigned major_rev = chip_info.revision / 100;
	unsigned minor_rev = chip_info.revision % 100;
	ESP_LOGI(TAG, "%s: silicon revision v%d.%d, ", __func__, major_rev, minor_rev);

	if(esp_flash_get_size(NULL, &flash_size) != ESP_OK) {
		ESP_LOGE(TAG, "%s: Get flash size failed", __func__);
	} else {
		ESP_LOGI(TAG, "%s: %" PRIu32 "MB %s flash", __func__, flash_size / (uint32_t)(1024 * 1024),
				 (chip_info.features & CHIP_FEATURE_EMB_FLASH) ? "embedded" : "external");
	}
}

static void timer4restart_cb( TimerHandle_t xTimer ) {
	ESP_LOGI(TAG, "%s: RESTART timer expired", __func__);
	esp_restart();
}

void delayed_restart(int sec) {
	TimerHandle_t timer_handle = xTimerCreate(
			NULL,
			pdMS_TO_TICKS(sec * 1000),
			pdFALSE, // one shot
			( void * ) 0,
			timer4restart_cb
	);
	xTimerStart(timer_handle, 0);
	ESP_LOGI(TAG, "%s: executed", __func__);
}

#ifdef WITH_SNC

#define SNC_USAGE "usage <cmd [param]>, cmd:reset,restart,info,ip,app,ble,help,h. Optional param:ap,sta,sys,keep,down"

static void data_proc_reset(int iparam, char *txt, size_t sz_txt) {
	swc_storage_name_t p = 0;
	do {
		if (!iparam) {
			// not specified - missing it
			//p = swc_storage_cfg_ap | swc_storage_cfg_sta | swc_storage_cfg_sys;
			strlcpy(txt, "failed: missing parameter.", sz_txt);
			break;
		}
		if (iparam & 0x01) {
			// STA
			p |= swc_storage_cfg_sta;
		}
		if (iparam & 0x02) {
			// AP
			p |= swc_storage_cfg_ap;
		}
		if (iparam & 0x04) {
			// SYS
			p = swc_storage_cfg_sys;
		}

		if ( !p ) {
			strlcpy(txt, "failed: wrong parameter.", sz_txt);
			break;
		}

		esp_err_t rc = swc_erase_blob(p);
		if ( rc != ESP_OK ) {
			snprintf(txt, sz_txt, "Reset failed: %s", esp_err_to_name(rc));
			break;
		}

		// initiate restart
		delayed_restart(20); // need a little more time
		strlcpy(txt, "Reset done. Restart initiated.", sz_txt);
	} while(0);

}

static void data_proc_restart(int iparam, char *txt, size_t sz_txt) {
	delayed_restart(20); // need a little more time
	strlcpy(txt, "Restart initiated.", sz_txt);
}

// show interface status
static void data_proc_info(int iparam, char *txt, size_t sz_txt) {
    swc_connection_data_t swc_data;
	get_wifi_connection_data(&swc_data);


	if (!iparam) {
		// not specified - all
		iparam = 0xFF;
	}
	memset(txt, 0, sz_txt);
	char ltxt[128];
	char *tz="";
	if (iparam & 0x01) {
		// STA
		snprintf(ltxt, sizeof(ltxt),"%sSTA:%s/%s/%s"
				, tz
				, swc_data.cfg_sta.sta_ssid
				, wifi_status2text(swc_data.sta_if_status)
				, wifi_status2text(swc_data.sta_connect_status)
		);
		strlcat(txt, ltxt, sz_txt);
		tz=", ";
	}
	if (iparam & 0x02) {
		// AP
		snprintf(ltxt, sizeof(ltxt),"%sAP:%s/%s"
				, tz
				, swc_data.cfg_ap.ap_ssid
				, wifi_status2text(swc_data.ap_if_status)
		);
		strlcat(txt, ltxt, sz_txt);
		tz=", ";
	}
	if (iparam & 0x04) {
		// SYS (2 snprintfs to prevent truncation warnings from compiler
		snprintf(ltxt, sizeof(ltxt),"%sSYS: host:%s jr:%s "
				, tz
				, swc_data.cfg_sys.hostname
				, swc_data.cfg_sys.prefix
		);
		strlcat(txt, ltxt, sz_txt);
		snprintf(ltxt, sizeof(ltxt),HEAP_SIZE_FORMAT_SHORT
				, HEAP_SIZE_VALUES
		);
		strlcat(txt, ltxt, sz_txt);
		tz=", ";
	}
}

static void data_proc_ip(int iparam, char *txt, size_t sz_txt) {
    swc_connection_data_t swc_data;
	get_wifi_connection_data(&swc_data);

	if (!iparam) {
		// not specified - all
		iparam = 0x03; // without SYS
	}

	memset(txt, 0, sz_txt);
	char ltxt[96];
	char *tz="";
	if (iparam & 0x01) {
		// STA
		snprintf(ltxt, sizeof(ltxt),"%sSTA:"IPSTR"/"IPSTR"/"IPSTR
				, tz
				, IP2STR(&swc_data.sta_ip_info.ip)
				, IP2STR(&swc_data.sta_ip_info.netmask)
				, IP2STR(&swc_data.sta_ip_info.gw)
		);
		tz=", ";
		strlcat(txt, ltxt, sz_txt);
	}
	if (iparam & 0x02) {
		// AP
		snprintf(ltxt, sizeof(ltxt),"%sAP:%s/%s/%s/%d"
				, tz
				, DEFAULT_AP_IP
				, DEFAULT_AP_NETMASK
				, DEFAULT_AP_GATEWAY
				, swc_data.cfg_ap.ap_channel
		);
		tz=", ";
		strlcat(txt, ltxt, sz_txt);
	}
	if (iparam & 0x04) {
		// SYS not relevant
		snprintf(ltxt, sizeof(ltxt), "%sSYS:---", tz);
		tz=", ";
		strlcat(txt, ltxt, sz_txt);
	}
}

static void data_proc_appinfo(int iparam, char *txt, size_t sz_txt) {
	const esp_app_desc_t *app_desc = esp_app_get_description();
	snprintf(txt, sz_txt,"APP: %s/%s/%s"
			, app_desc->version
			, app_desc->date
			, app_desc->time
	);
}

static void timer4shutdown_ble_cb( TimerHandle_t xTimer ) {
	ESP_LOGI(TAG, "%s: timer expired", __func__);
	snc_cleanup();
}


/**
 * ble [keep|down]
 * keep - disable server shutdown after inactivity
 * down - shutdown server
 */
static void data_proc_ble(int iparam, char *txt, size_t sz_txt) {

	char *info="";

	if (iparam & 0x08) {
		// keep
		snc_keep_server();
		info = ", keep server";

	} else if (iparam &0x10) {
		// down
		TimerHandle_t timer_handle = xTimerCreate(
				NULL,
				pdMS_TO_TICKS(20 * 1000),
				pdFALSE, // one shot
				( void * ) 0,
				timer4shutdown_ble_cb
		);
		xTimerStart(timer_handle, 0);
		info =", shutdown triggered";
	}
	snc_config_t cfg;
	get_snc_config(&cfg);

	snprintf(txt, sz_txt,"BLE:%s, timeout: session:%d/server:%d%s"
			, cfg.device_name, cfg.session_timeout_millies, cfg.server_timeout_millies, info);


}

static void data_proc_help(int iparam, char *txt, size_t sz_txt) {
	strlcpy(txt, SNC_USAGE, sz_txt);
}

/**
 * callback for BLE stack
 * commands:
 *   reset [ap|sta]- cleare WiFi config
 *   info [ap|sta] - show WiFi status
 *   ip [ap|sta] - show ip address
 *   app - app info
 *   ble [keep|down] - BLE settings
 *   h,help - help
 */
int data_proc_cb(snc_callback_todo_t todo, const char *data) {
	ESP_LOGI(TAG, "%s: received data, todo:%d, data:'%s'", __func__, todo, NVL(data,""));

	if ( todo == snc_cb_connected) {
		ESP_LOGI(TAG, "%s: connected", __func__);

	} else if ( todo == snc_cb_disconnected) {
		ESP_LOGI(TAG, "%s: disconnected", __func__);

	} else if ( todo == snc_cb_data_received) {

		char *s, *tofree, *tok;
		s = tofree = strdup(data);
		tok = NULL;

		char txt[BLE_MESSAGE_LEN] = {0};

		// icmd:                  10       11         12      13    14      15  16     17
		const char *cmdlist[] = {"reset", "restart", "info", "ip", "help", "h", "app", "ble", NULL};
		// iparam(as bits:          0x01   0x02  0x04   0x08    0x10   0x20
		const char *paramlist[] = {"sta", "ap", "sys", "keep", "down", "all", NULL};

		// i..: 0 - not specified, 1 - specified but unknown, 10.... valid values

		enum e_data_proc_icmd {
			icmd_not_specified = 0,
			icmd_unknwon       = 1,
			icmd_param_error   = 2,
			icmd_base          = 10,
		};

		enum e_data_proc_parameter_bits {
			// controlbits
			bit4nothing           = 0x00000,
			bit4unknown_parameter = 0x10000,
			bit4parameter_mask    = 0x0FFFF,
		};

		uint16_t icmd=icmd_not_specified;
		uint16_t iparam = bit4nothing;

		int i=0;
		while((tok=strsep(&s, " \t")) != NULL) {
			if ( !strlen(tok) ) continue;

			if (i == 0) {
				icmd=1;
				for(int n=0; cmdlist[n]; n++) {
					if ( !strcasecmp(cmdlist[n],tok)) {
						icmd = icmd_base + n;
						break;
					}
				}
			} else {
				int n;
				for(n=0; paramlist[n]; n++) {
					if ( !strcasecmp(paramlist[n],tok)) {
						break; // matched
					}
				}
				if ( paramlist[n]) {
					iparam |= 1 << n;
				} else {
					iparam |= bit4unknown_parameter; // control bit: unknown parameter
				}
			}
			i++;
		}

		if ( icmd >= icmd_base) {
			// valid cmd, check param
			if ( iparam & bit4unknown_parameter ) {
				// has a at least one invalid parameter
				icmd = icmd_param_error;
			}
		}

		iparam &= bit4parameter_mask; // remove control bits

		switch(icmd) {
		case icmd_not_specified:
			// shouldn't happen
			strlcpy(txt, "missing cmd, "SNC_USAGE, sizeof(txt));
			break;

		case icmd_base + 0: // reset
			data_proc_reset(iparam, txt, sizeof(txt));
			break;

		case icmd_base + 1: // restart
			data_proc_restart(iparam, txt, sizeof(txt));
			break;

		case icmd_base + 2: // info
			data_proc_info(iparam, txt, sizeof(txt));
			break;

		case icmd_base + 3: // ip
			data_proc_ip(iparam, txt, sizeof(txt));
			break;

		case icmd_base + 4:
		case icmd_base + 5: // help
			data_proc_help(iparam, txt, sizeof(txt));
			break;

		case icmd_base + 6:
			data_proc_appinfo(iparam, txt, sizeof(txt));
			break;

		case icmd_base + 7:
			data_proc_ble(iparam, txt, sizeof(txt));
			break;

		case icmd_param_error: // param error
			strlcpy(txt, "invalid parameter, "SNC_USAGE, sizeof(txt));
			break;

		default:
			// unknown command
			strlcpy(txt, "unknown cmd, "SNC_USAGE, sizeof(txt));

		}

		if (tofree)
			free(tofree);

		ESP_LOGI(TAG, "%s: message sent '%s'", __func__, txt);

		snc_send_string_to_client(txt);

	} else {
		ESP_LOGE(TAG,"%s: unexpected todo:%d", __func__, todo);
	}

	return 0;
}
#endif


#ifdef WITH_SWC

/**
 * functions for WiFi stack
 */

extern const uint8_t favicon_ico_start[] asm("_binary_favicon_ico_start");
extern const uint8_t favicon_ico_end[]   asm("_binary_favicon_ico_end");

extern const uint8_t index_html_start[] asm("_binary_index_html_start");
extern const uint8_t index_html_end[]   asm("_binary_index_html_end");

static int count =0;

// Handler für GET-Anfragen auf die Hauptseite ( root / )
static esp_err_t root_get_handler(httpd_req_t *req) {
	count++;

	ESP_LOGI(TAG, "%s: uri '%s' called, count=%d, check for SWC", __func__, req->uri, count);

//	ESP_LOGI(TAG,"%s: response with main page", __func__);

	// httpd_resp_set_hdr(req, HTTP_CACHE_CONTROL_HEADER, HTTP_CACHE_CONTROL_DATA);
//	httpd_resp_set_type(req, "text/html");
//	httpd_resp_send(req, (char*)index_html_start, index_html_end - index_html_start);

	// *
	if ( swc_get_handler(req)) {
		//  was for simple wifi core, check this first to hide login details
		return ESP_OK;
	}

	ESP_LOGI(TAG, "%s: uri '%s' called, count=%d", __func__, req->uri, count);

	if ( strcmp(req->uri, HTTP_URL_FAVICON) == 0){
		ESP_LOGI(TAG,"%s: favicon requested", __func__);
		const size_t favicon_size = favicon_ico_end - favicon_ico_start;

		// Set content type for ICO files
		httpd_resp_set_type(req, "image/x-icon");

		// Send the binary data
		httpd_resp_send(req, (const char *)favicon_ico_start, favicon_size);

	} else if( strcmp(req->uri, HTTP_URL_ROOT) == 0 || strcmp(req->uri, HTTP_URL_MAIN) == 0){
		// main page
		ESP_LOGI(TAG,"%s: main page requested", __func__);

		// httpd_resp_set_hdr(req, HTTP_CACHE_CONTROL_HEADER, HTTP_CACHE_CONTROL_DATA);
		httpd_resp_set_type(req, "text/html");
		httpd_resp_send(req, (char*)index_html_start, index_html_end - index_html_start);

	} else if (swc_get_url4restart() && strcmp(req->uri, swc_get_url4restart()) == 0) {
		// restart
		ESP_LOGI(TAG,"%s: restart requested", __func__);
		delayed_restart(5);
		swc_send_message_response(req, "RESTART INITIATED");

	} else {
		httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "nothing found here\n");
	}
	// */
	ESP_LOGI(TAG, "%s: uri '%s' called, count=%d, DONE.", __func__, req->uri, count);
    return ESP_OK;
}


// URI-Struktur für die Zuordnung des Handlers
static const httpd_uri_t root_uri_get = {
    .uri       = "*",
    .method    = HTTP_GET,
    .handler   = root_get_handler,
    .user_ctx  = NULL
};


// Startet den HTTP-Server
httpd_handle_t start_webserver(void) {
    httpd_handle_t server = NULL;

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.lru_purge_enable = true;
	config.uri_match_fn = httpd_uri_match_wildcard;


    ESP_LOGI(TAG, "Starte HTTP-Server auf Port: '%d'", config.server_port);
    if (httpd_start(&server, &config) == ESP_OK) {
        // Registrierung der URI-Handler
        httpd_register_uri_handler(server, &root_uri_get);
        return server;
    }

    ESP_LOGI(TAG, "Fehler beim Starten des Servers!");
    return NULL;
}

/**
 * starts the mdns service with a host name from config or a generic host name from the MAC address
 */
esp_err_t mdns_start_service(const char *hostname) {
    //initialize mDNS service

    ESP_LOGI(TAG, "%s: initialise mDNS", __func__);
    esp_err_t err = mdns_init();
    if (err) {
        ESP_LOGE(TAG, "%s: MDNS Init failed: %d", __func__, err);
        return ESP_FAIL;
    }

    mdns_hostname_set(hostname);
    mdns_instance_name_set(hostname);

    ESP_LOGI(TAG, "%s: mDNS for '%s' started", __func__, hostname);

    return ESP_OK;
}
#endif

/**
 * MAIN
 */
void app_main(void) {
	ESP_LOGI(TAG, "%s: INITIAL "HEAP_SIZE_FORMAT
			, __func__, HEAP_SIZE_VALUES
	);

	ESP_LOGI(TAG, "%s: Hello world!", __func__);

	// **** System Init *************************

#ifdef WITH_SWC
	ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
#endif

	esp_err_t ret = nvs_flash_init();
	if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
		ESP_ERROR_CHECK(nvs_flash_erase());
		ret = nvs_flash_init();
	}
	if (ret != ESP_OK) {
		ESP_LOGE(TAG, "failed to initialize nvs flash, error code: %d ", ret);
		return;
	}

	ESP_LOGI(TAG, "%s: after nvs_flash_init, "HEAP_SIZE_FORMAT
			, __func__, HEAP_SIZE_VALUES
	);

	system_info_log();

	int delay = 10000; // 10 sec

#ifdef WITH_SNC
	// ***** Init Bluetooth ******************
	ESP_LOGI(TAG, "%s: INIT BLUETOOTH *******************", __func__);
	snc_config_t config={
			.callback = data_proc_cb,
			//.device_name = strdup(txt),
			.session_timeout_millies = 60000, // shutdown session after 60 sec of inactivitiy
			.server_timeout_millies = 120000 // shutdown server if no cennection is established within 120 secs
	};

	uint8_t mac[6];
    ESP_ERROR_CHECK(esp_efuse_read_field_blob(ESP_EFUSE_MAC_FACTORY, &mac, sizeof(mac) * 8));
	snprintf(config.device_name, sizeof(config.device_name), "ESP_%02X%02X%02X", mac[3], mac[4], mac[5]);

	ESP_LOGI(TAG, "%s: BLE device name:'%s'", __func__, config.device_name);

	snc_init(&config);
	snc_send_string_to_client("welcome");
#endif

#ifdef WITH_SWC
    // ****** Initialize Network (WiFi, http, mdns) **********************
    ESP_LOGI("main", "%s: INIT NETWORK ********************** sz:%d", __func__, sizeof(swc_connection_data_t));

    ESP_ERROR_CHECK(swc_init());

    vTaskDelay( pdMS_TO_TICKS(delay) );

    swc_connection_data_t swc_data;
	get_wifi_connection_data(&swc_data);

    start_webserver();

    mdns_start_service(swc_data.cfg_sys.hostname);
#endif

	// **** MAIN LOOP ****************
	while(1) {

#ifdef WITH_SNC
		snc_service_status_t snc_srv_status = get_snc_status();
#endif

#ifdef WITH_SWC
		//swc_connection_data_t swc_data;
		get_wifi_connection_data(&swc_data);

    	wifi_mode_t wifi_mode=WIFI_MODE_NULL;
    	esp_wifi_get_mode(&wifi_mode);
#endif

    	ESP_LOGI(TAG, "%s: "
#ifdef WITH_SWC
    			"status AP:'%s'/%s, STA:'%s'/%s/%s, MODE:%s, "
#endif
#ifdef WITH_SNC
    			"BLE:%s/%s, "
#endif
    			HEAP_SIZE_FORMAT
    			, __func__
#ifdef WITH_SWC
				, swc_data.cfg_ap.ap_ssid
				, wifi_status2text(swc_data.ap_if_status)

				, swc_data.cfg_sta.sta_ssid
				, wifi_status2text(swc_data.sta_if_status)
				, wifi_status2text(swc_data.sta_connect_status)

				, wifi_mode2text(wifi_mode)
#endif
#ifdef WITH_SNC
				, (snc_srv_status & snc_srv_sts_is_up ? "UP":"DOWN")
				, (snc_srv_status & snc_srv_sts_connected ? "CONNECTED":"NOT_CONNECTED")
#endif
				, HEAP_SIZE_VALUES
    	);

		vTaskDelay( pdMS_TO_TICKS(delay) );

	}
}
