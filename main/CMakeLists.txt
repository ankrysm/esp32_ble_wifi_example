idf_component_register(
	SRCS "main.c"
    PRIV_REQUIRES 
    	console efuse spi_flash nvs_flash esp_timer cjson 
    	bt simple_nimble_core 
    	esp_wifi esp_http_server mdns simple_wifi_core 
    	#comm_status_monitor
    EMBED_FILES webcontent/index.html webcontent/favicon.ico
    INCLUDE_DIRS "."
)
