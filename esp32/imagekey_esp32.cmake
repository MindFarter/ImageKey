# SPDX-License-Identifier: AGPL-3.0-only
# SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
# ImageKey for the Waveshare ESP32-S3-LCD-1.47. Pico FIDO's CMakeLists includes this
# just before project() when idf.py is run with -DIMAGEKEY_DIR=... (patches/pico-fido.patch).

if(NOT LCDWIZARD_DIR)
    message(FATAL_ERROR "ImageKey: add -DLCDWIZARD_DIR=/path/to/your LCD Wizard ESP-IDF export")
endif()
set(IMAGEKEY_ESP32_DIR ${CMAKE_CURRENT_LIST_DIR})

# The export's main/ folder joins the build as the "main" component; its main.c owns app_main.
list(APPEND EXTRA_COMPONENT_DIRS ${LCDWIZARD_DIR}/main)
list(APPEND COMPONENTS main fatfs esp_driver_i2c)   # fatfs: pictures on the SD card; i2c: secure chip

# Later files win: Pico FIDO's settings, then the export's (flash, PSRAM), then ImageKey's.
set(SDKCONFIG_DEFAULTS
    "pico-keys-sdk/config/esp32/sdkconfig.defaults"
    "${LCDWIZARD_DIR}/sdkconfig.defaults"
    "${IMAGEKEY_ESP32_DIR}/sdkconfig.imagekey"
)
if(IMAGEKEY_SECURE)
    list(APPEND SDKCONFIG_DEFAULTS "${IMAGEKEY_ESP32_DIR}/sdkconfig.secure")
endif()

idf_build_set_property(COMPILE_OPTIONS "-I${LCDWIZARD_DIR}/config" APPEND)   # LVGL finds the export's lv_conf.h
idf_build_set_property(COMPILE_DEFINITIONS "FORCE_BUTTON_WAIT=1" APPEND)       # always ask; never approve silently
idf_build_set_property(COMPILE_DEFINITIONS "PREFER_STRONGEST_ALG=1" APPEND)    # use the strongest algorithm the site accepts
idf_build_set_property(COMPILE_DEFINITIONS "PICOKEYS_BUTTON_TIMEOUT_MS=60000" APPEND)  # 60 s, then Deny
idf_build_set_property(COMPILE_DEFINITIONS "IMAGEKEY_PIC_SIZE=100" APPEND)     # Image_brot is 100 x 100
idf_build_set_property(COMPILE_DEFINITIONS "IMAGEKEY_MAX_PICTURES=65535" APPEND)  # SD card: as many as fit
# M5Stack Unit ID (ATECC608B secure element). -DIMAGEKEY_SE=OFF builds without it.
option(IMAGEKEY_SE "Use the M5Stack Unit ID secure element" ON)
set(IMAGEKEY_SE_SDA 4 CACHE STRING "GPIO for the Unit ID's SDA (yellow) wire")
set(IMAGEKEY_SE_SCL 5 CACHE STRING "GPIO for the Unit ID's SCL (white) wire")
if(IMAGEKEY_SE)
    idf_build_set_property(COMPILE_DEFINITIONS "IMAGEKEY_SE=1" APPEND)
    idf_build_set_property(COMPILE_DEFINITIONS "IMAGEKEY_SE_SDA=${IMAGEKEY_SE_SDA}" APPEND)
    idf_build_set_property(COMPILE_DEFINITIONS "IMAGEKEY_SE_SCL=${IMAGEKEY_SE_SCL}" APPEND)
endif()
idf_build_set_property(LINK_OPTIONS "-Wl,-u,imagekey_esp32_link" APPEND)      # see imagekey_esp32.c
