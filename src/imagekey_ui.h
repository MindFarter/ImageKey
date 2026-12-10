// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
// ImageKey: connects Pico FIDO's sign-in approvals to the LCD Wizard design.
#ifndef IMAGEKEY_UI_H
#define IMAGEKEY_UI_H

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "imagekey_store.h"   // IMAGEKEY_PIC_SIZE and the owner's pictures

// What the screen shows. The numbers are the values of the LCD Wizard variable
// ikState; the Hidden bindings in docs/LCD-WIZARD-SETUP.md test for them.
typedef enum {
    IMAGEKEY_STARTING = 0,   // powered, the computer has not set up the USB key yet
    IMAGEKEY_READY    = 1,   // the computer has the key; waiting for a site
    IMAGEKEY_ASKING   = 2,   // a site is asking: picture, site name, countdown
    IMAGEKEY_APPROVED = 3,   // the owner pressed the button
    IMAGEKEY_DENIED   = 4,   // time ran out, or the site gave up
    IMAGEKEY_NO_CHIP  = 5,   // secure chip (M5Stack Unit ID) missing or not answering
} imagekey_state_t;

// Answer the waiting sign-in from a touch button (the BOOT button needs nothing).
void imagekey_approve(void);
void imagekey_deny(void);

// Start ImageKey (once) and run it (every pass). Both must run on the LVGL task.
// The ESP32 build calls them from LCD Wizard's user_setup() and user_loop().
void imagekey_ui_start(void);
void imagekey_ui_poll(void);

// Pico builds: called by Pico FIDO's core 0 loop when ENABLE_LVGL_UI is defined.
void platform_ui_task(void);

// The board file (imagekey_board.cpp) connects these to the LCD Wizard design.
// imagekey_board_init returns the Image widget for the site picture.
lv_obj_t *imagekey_board_init(void);
void imagekey_board_show(imagekey_state_t state, const char *action, const char *site);
void imagekey_board_seconds(int seconds_left);

#ifdef __cplusplus
}
#endif

#endif
