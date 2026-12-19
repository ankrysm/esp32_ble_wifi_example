/*
 * main.h
 *
 *  Created on: 15.12.2026
 *      Author: andreas
 */

#ifndef MAIN_MAIN_H_
#define MAIN_MAIN_H_

#define WITH_SWC 1
#define WITH_SNC 1

#include <stdio.h>
#include <inttypes.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_system.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "esp_efuse.h"
#include "esp_efuse_table.h"

#ifdef WITH_SNC
#include "snc_service.h"
#endif

#ifdef WITH_SWC
#include "swc_service.h"

// for webservice
#include "esp_http_server.h"
#include "protocol_utils.h"
#include "mdns.h"

#define HTTP_URL_ROOT "/"
#define HTTP_URL_FAVICON   HTTP_URL_ROOT"favicon.ico"
#define HTTP_URL_MAIN      HTTP_URL_ROOT"index.html"
#endif


#define HEAP_SIZE_FORMAT "heap_size: free:%"PRIu32" bytes, minimum:%"PRIu32" bytes"
#define HEAP_SIZE_FORMAT_SHORT "HEAP: free:%"PRIu32", min:%"PRIu32
#define HEAP_SIZE_VALUES esp_get_free_heap_size(), esp_get_minimum_free_heap_size()
#endif /* MAIN_MAIN_H_ */
