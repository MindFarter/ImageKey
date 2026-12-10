# SPDX-License-Identifier: AGPL-3.0-only
# SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
# Runs just after project(): the components exist now.

# LCD Wizard's main.c has app_main, so Pico FIDO's is renamed; ImageKey calls it.
idf_component_get_property(picokeys_lib pico-keys-sdk COMPONENT_LIB)
target_compile_definitions(${picokeys_lib} PRIVATE app_main=picokeys_app_main)

# ImageKey's files are built into the export's main component, so re-exporting
# from LCD Wizard never touches them and nothing has to be copied.
idf_component_get_property(main_lib main COMPONENT_LIB)
target_sources(${main_lib} PRIVATE
    ${IMAGEKEY_DIR}/src/imagekey_mandelbrot.c
    ${IMAGEKEY_DIR}/src/imagekey_ui.c
    ${IMAGEKEY_DIR}/src/imagekey_store_sd.c
    ${IMAGEKEY_DIR}/src/imagekey_app.c
    ${IMAGEKEY_DIR}/src/imagekey_board.cpp
    ${IMAGEKEY_ESP32_DIR}/src/imagekey_esp32.c
)
target_include_directories(${main_lib} PRIVATE ${IMAGEKEY_DIR}/src ${LCDWIZARD_DIR}/main/src)
target_link_libraries(${main_lib} PRIVATE ${picokeys_lib})   # Pico FIDO headers for imagekey_ui.c

if(IMAGEKEY_SE)
    target_sources(${main_lib} PRIVATE ${IMAGEKEY_DIR}/src/imagekey_se.c)
    idf_component_get_property(i2c_lib esp_driver_i2c COMPONENT_LIB)
    target_link_libraries(${main_lib} PRIVATE ${i2c_lib})
endif()

# The SD card: FAT file system and the SDMMC driver.
foreach(comp fatfs sdmmc esp_driver_sdmmc)
    idf_component_get_property(lib ${comp} COMPONENT_LIB)
    target_link_libraries(${main_lib} PRIVATE ${lib})
endforeach()
