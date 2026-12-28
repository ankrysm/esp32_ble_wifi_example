/*
 * snc_service.h
 *
 *  Created on: 08.12.2026
 *      Author: andreas
 */

#ifndef COMPONENTS_SIMPLE_NIMBLE_CORE_SNC_SERVICE_H_
#define COMPONENTS_SIMPLE_NIMBLE_CORE_SNC_SERVICE_H_


/* Includes */
/* STD APIs */
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

/* ESP APIs */
#include "esp_log.h"
#include "sdkconfig.h"

/* FreeRTOS APIs */
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

/* NimBLE stack APIs */
#include "host/ble_hs.h"
#include "host/ble_uuid.h"
#include "host/util/util.h"
#include "nimble/ble.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"

/* NimBLE GAP APIs */
#include "host/ble_gap.h"
#include "services/gap/ble_svc_gap.h"

/* NimBLE GATT APIs */
#include "host/ble_gatt.h"
#include "services/gatt/ble_svc_gatt.h"

/* Defines */
#define BLE_GAP_APPEARANCE_GENERIC_TAG 0x0200
#define BLE_GAP_LE_ROLE_PERIPHERAL 0x00

#define BLE_MESSAGE_LEN 256 // TODO max. payload in NimBLE is 27 bytes??

// bits for connection status
typedef enum {
	snc_srv_sts_none      =0x0000,
	snc_srv_sts_is_up     =0x0001,
	snc_srv_sts_connected =0x0002,
} snc_service_status_t;

typedef enum {
	snc_cb_connected,
	snc_cb_disconnected,
	snc_cb_data_received,
} snc_callback_todo_t;

typedef int (*data_processing)(snc_callback_todo_t todo, const char *data);

typedef struct snc_config {
	data_processing callback;
	char device_name[CONFIG_BT_NIMBLE_GAP_DEVICE_NAME_MAX_LEN];

	int session_timeout_millies;// if > 0 : disconnect session after inactivity
	int server_timeout_millies;// if > 0 : shutdown server if no connection is established within the timeout period
} snc_config_t;


/* Prototypes */
esp_err_t snc_init(snc_config_t *config);
void snc_cleanup();

void snc_send_string_to_client(const char *str);

void get_snc_config(snc_config_t *config);
snc_service_status_t get_snc_status();
void snc_keep_server();

#endif /* COMPONENTS_SIMPLE_NIMBLE_CORE_SNC_SERVICE_H_ */
