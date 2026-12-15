/*
 * SPDX-FileCopyrightText: 2010-2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#include "main.h"

static char *TAG="MAIN";

static int cnt=0;

int data_proc_cb(const char *data) {
	ESP_LOGI(TAG, "%s: received data '%s'", __func__, data?data:"");

	char txt[BLE_MESSAGE_LEN];
	snprintf(txt, sizeof(txt), "%d:%s", cnt++, data);

	ESP_LOGI(TAG, "%s: message sent '%s'", __func__, txt);

	snc_send_string_to_client(txt);

	return 0;
}

void app_main(void) {
	ESP_LOGI(TAG, "%s: Hello world!", __func__);

	// **** Print chip information ****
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

	// **** Application Init *************************
	ESP_LOGI(TAG, "%s: heap size: free:%"PRIu32" bytes, minimum:%"PRIu32" bytes"
			, __func__
			, esp_get_free_heap_size()
			, esp_get_minimum_free_heap_size()
	);

	esp_err_t ret = nvs_flash_init();
	if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
		ESP_ERROR_CHECK(nvs_flash_erase());
		ret = nvs_flash_init();
	}
	if (ret != ESP_OK) {
		ESP_LOGE(TAG, "failed to initialize nvs flash, error code: %d ", ret);
		return;
	}

	ESP_LOGI(TAG, "%s: after nvs_flash_init, heap size: free:%"PRIu32" bytes, minimum:%"PRIu32" bytes"
			, __func__
			, esp_get_free_heap_size()
			, esp_get_minimum_free_heap_size()
	);


	// ***** Init Bluetooth ******************
	snc_config_t config={
			.callback = data_proc_cb,
			//.device_name = strdup(txt),
			.session_timeout_millies = 60000, // shutdown session after 60 sec of inactivitiy
			.server_timeout_millies = 120000 // shutdown server if no cennection is established within 120 secs
	};

	uint8_t mac[6];
    ESP_ERROR_CHECK(esp_efuse_read_field_blob(ESP_EFUSE_MAC_FACTORY, &mac, sizeof(mac) * 8));
	snprintf(config.device_name, sizeof(config.device_name), "ESP_%02X%02X%02X", mac[3], mac[4], mac[5]);
//	snprintf(config.device_name, sizeof(config.device_name), "BLE_MONKEY");

	ESP_LOGI(TAG, "%s: BLE device name:'%s'", __func__, config.device_name);

	snc_init(&config);
	snc_send_string_to_client("welcome");



	// **** MAIN LOOP ****************
	int delay = 10000; // 10 sec
	while(1) {
		ESP_LOGI(TAG, "%s: heap size: free:%"PRIu32" bytes, minimum:%"PRIu32" bytes"
				, __func__
				, esp_get_free_heap_size()
				, esp_get_minimum_free_heap_size()
		);
		vTaskDelay( pdMS_TO_TICKS(delay) );

	}
}
