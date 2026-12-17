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

#ifdef WITH_SNC

static int snc_cnt=0;

/**
 * callback for BLE stack
 */
int data_proc_cb(const char *data) {
	ESP_LOGI(TAG, "%s: received data '%s'", __func__, data?data:"");

	char txt[BLE_MESSAGE_LEN];
	snprintf(txt, sizeof(txt), "%d:%s", snc_cnt++, data);

	ESP_LOGI(TAG, "%s: message sent '%s'", __func__, txt);

	snc_send_string_to_client(txt);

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
	ESP_LOGI(TAG, "%s: uri '%s' called, count=%d", __func__, req->uri, count);


	if(strcmp(req->uri, HTTP_URL_FAVICON) == 0){
		const size_t favicon_size = favicon_ico_end - favicon_ico_start;

		// Set content type for ICO files
		httpd_resp_set_type(req, "image/x-icon");

		// Send the binary data
		httpd_resp_send(req, (const char *)favicon_ico_start, favicon_size);

	} else if ( swc_get_handler(req)) {
		//  was for simple wifi core

	} else if( strcmp(req->uri, HTTP_URL_ROOT) == 0 || strcmp(req->uri, HTTP_URL_MAIN) == 0){

		// main page
		// httpd_resp_set_hdr(req, HTTP_CACHE_CONTROL_HEADER, HTTP_CACHE_CONTROL_DATA);
		httpd_resp_set_type(req, "text/html");
		httpd_resp_send(req, (char*)index_html_start, index_html_end - index_html_start);

	} else {
		httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "nothing found here\n");
	}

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

    swc_connection_data_t swc_data;
	get_wifi_connection_data(&swc_data);

    start_webserver();

    mdns_start_service(swc_data.cfg_sys.hostname);
#endif

	// **** MAIN LOOP ****************
	int delay = 10000; // 10 sec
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
