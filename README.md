# esp32_ble_wifi_example

Example for putting together simple_nimble_core and simple_wifi_core

## Build

use esp-idf, use `idf.py menuconfig` to
* in **Serial flasher config** activate **Detect flash size when flashing bootloader** 
* in **Component config** -> **Bluetooth** enable bluetooth with **Host (NimBLE - BLE only)**
* in **Partition table** set partition table to **Single factory app (large), no OTA**
* in **Component config** -> **ESP System Settings** set **Main task stack size** to 4096

For encrypted NVS to hide stored WiFi access data

* in **Security features** -> **Enable flash encryption on boot**, check **Flash Encryption Key Source**: should be **eFuse Key Block** and **Enable usage mode** should be **Development**
* in **Partition Table** choose **Single factory app (large), no OTA, encrypted NVS**
* in **Partition Table** -> set **Offset of Partition table** to **0xA000**
 
If encryption is enabled you have to use `idf.py encrypted-flash` instead of `flash`

There are two sdkconfig files:
* `sdkconfig`: without encryption
* `sdkconfig.encryption` with encryption. Use it with `idf.py -DSDKCONFIG=sdkconfig.encryption ...`

Because the sdkconfig file is stored in the build data you have to run a `idf.py fullclean` to switch back to unencrypted builds.

* add dependecies
	idf.py add-dependency espressif/mdns
	idf.py add-dependency cjson
	idf.py update-dependencies


