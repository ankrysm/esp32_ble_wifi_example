# esp32_ble_wifi_example

Example for putting together simple_nimble_core and simple_wifi_core

## Build

use esp-idf, use `idf.py menuconfig` to
* in **Serial flasher config** activate **Detect flash size when flashing bootloader** 
* in **Component config** -> **Bluetooth** enable bluetooth with **Host (NimBLE - BLE only)**
* in **Partition table** set partition table to **Single factory app (large), no OTA**
* in **Component config** -> **ESP System Settings** set **Main task stack size** to 4096


* add dependecies
	idf.py add-dependency espressif/mdns
	idf.py add-dependency cjson
	idf.py update-dependencies


