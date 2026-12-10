# SPDX-License-Identifier: AGPL-3.0-only
# SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
# ImageKey build settings. Pico FIDO's CMakeLists includes this file when
# cmake is run with -DIMAGEKEY_DIR=/path/to/ImageKey (see patches/pico-fido.patch).

set(IMAGEKEY_PIC_SIZE 100 CACHE STRING "Site picture size: the width of the design's Image_brot (100)")
set(LCDWIZARD_DIR "" CACHE PATH "Folder with the code exported from LCD Wizard")
option(IMAGEKEY_SE "Use the M5Stack Unit ID secure element" ON)
set(IMAGEKEY_SE_SDA 4 CACHE STRING "GPIO for the Unit ID's SDA (yellow) wire")
set(IMAGEKEY_SE_SCL 5 CACHE STRING "GPIO for the Unit ID's SCL (white) wire")
set(LVGL_DIR "" CACHE PATH "LVGL v9 source folder, if the LCD Wizard export does not include LVGL")

target_sources(pico_fido PRIVATE
    ${IMAGEKEY_DIR}/src/imagekey_mandelbrot.c
    ${IMAGEKEY_DIR}/src/imagekey_ui.c
    ${IMAGEKEY_DIR}/src/imagekey_store.c
    ${IMAGEKEY_DIR}/src/imagekey_app.c
    ${IMAGEKEY_DIR}/src/imagekey_board.cpp
)
target_include_directories(pico_fido PRIVATE ${IMAGEKEY_DIR}/src)
target_compile_definitions(pico_fido PRIVATE
    ENABLE_LVGL_UI=1                       # Pico FIDO calls platform_ui_task() from its loop
    FORCE_BUTTON_WAIT=1                    # always ask on screen; never approve silently
    PREFER_STRONGEST_ALG=1                 # use the strongest algorithm the site accepts
    PICOKEYS_BUTTON_TIMEOUT_MS=60000       # 60 s to approve before it counts as Deny
    IMAGEKEY_PIC_SIZE=${IMAGEKEY_PIC_SIZE}
)

if(IMAGEKEY_SE)
    target_sources(pico_fido PRIVATE ${IMAGEKEY_DIR}/src/imagekey_se.c)
    target_compile_definitions(pico_fido PRIVATE IMAGEKEY_SE=1 IMAGEKEY_PICO=1
        IMAGEKEY_SE_SDA=${IMAGEKEY_SE_SDA} IMAGEKEY_SE_SCL=${IMAGEKEY_SE_SCL})
    target_link_libraries(pico_fido PRIVATE hardware_i2c)
endif()

if(LCDWIZARD_DIR)
    # shortcut: takes every .c/.cpp in the export except main; replace with the export's own CMake target if it has one
    file(GLOB_RECURSE LCDWIZARD_SOURCES CONFIGURE_DEPENDS ${LCDWIZARD_DIR}/*.c ${LCDWIZARD_DIR}/*.cpp)
    list(FILTER LCDWIZARD_SOURCES EXCLUDE REGEX "/main\\.(c|cpp)$")   # Pico FIDO owns main()
    target_sources(pico_fido PRIVATE ${LCDWIZARD_SOURCES})
    target_include_directories(pico_fido PRIVATE ${LCDWIZARD_DIR})
endif()

if(LVGL_DIR)
    add_subdirectory(${LVGL_DIR} lvgl)     # needs lv_conf.h, e.g. -DLV_CONF_PATH=/path/to/lv_conf.h
    target_link_libraries(pico_fido PRIVATE lvgl)
endif()
