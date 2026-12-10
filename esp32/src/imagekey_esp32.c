// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
// ImageKey on the Waveshare ESP32-S3-LCD-1.47, using LCD Wizard's "Your own code" hooks.
// LCD Wizard's main.c owns the board: panel, LVGL and its task (core 1).
// Pico FIDO is started from user_pre_ui_setup() and runs its own task on core 0.
// Approve = the board's BOOT button (read by Pico FIDO); no press within 60 s = Deny.
// Owners' pictures are kept on the micro SD card (imagekey_store_sd.c).
#include "imagekey_ui.h"
#ifdef IMAGEKEY_SE
#include "imagekey_se.h"
#endif

int picokeys_app_main(void);   // Pico FIDO's app_main, renamed by imagekey_esp32.cmake

// Named in a -u link option so this file is always linked and its hooks replace
// LCD Wizard's weak empty ones.
int imagekey_esp32_link;

void user_pre_ui_setup(void) {
#ifdef IMAGEKEY_SE
    // No secure chip: do not start the key at all. The screen says "Secure chip not found".
    if (!imagekey_se_init()) return;
#endif
    imagekey_sd_mount();       // owners' pictures; without a card, sites show their own pattern
    picokeys_app_main();       // flash, master key (mixed with the chip's secret), USB
}

void user_setup(void) {
    imagekey_ui_start();
}

void user_loop(void) {
    imagekey_ui_poll();
}
