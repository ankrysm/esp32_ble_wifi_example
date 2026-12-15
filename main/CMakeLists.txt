idf_component_register(
	SRCS "main.c"
    PRIV_REQUIRES efuse spi_flash bt nvs_flash simple_nimble_core
    INCLUDE_DIRS ""
)
