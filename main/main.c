/*
 * SPDX-FileCopyrightText: 2010-2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#include <stdio.h>
#include <inttypes.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_system.h"
#include "esp_log.h"


static char *TAG="MAIN";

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
