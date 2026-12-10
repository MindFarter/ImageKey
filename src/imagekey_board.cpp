// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
// Connects ImageKey to the ImageKeyUI design made in LCD Wizard.
// docs/LCD-WIZARD-SETUP.md says how to set the design up; this file only fills in
// the design's variables (the bindings do the rest) and hands back the picture.
//
// LCD Wizard variables (Data tab, Source "(set by events only)"):
//   ikState   Integer   0 starting, 1 ready, 2 asking, 3 approved, 4 denied, 5 no chip
//   ikAsking  Boolean   on while a site is asking (Panel3, Timer1)
//   ikSeconds Integer   seconds left to answer (Bar1, Timer1)
//   ikAction  Text 48   "Sign into:" (Label_signin)
//   ikSite    Text 64   the site, e.g. "github.com" (Label_URL)
//   ikStatus  Text 48   "Ready" / "Secure chip not found" (Label_ready)
//   ikResult  Text 48   "Unlocked" / "Denied" (LabelUnlocked)
// Widget: Image_brot (Image, 100 x 100, Scale 256) gets the picture from code.
//
// C++ because LCD Wizard writes the variables in app_logic.cpp.
#include "imagekey_ui.h"

#if __has_include("ui/ui.h")
#include "ui/ui.h"          // ESP-IDF export: main/src/ui/ui.h
#else
#include "src/ui/ui.h"      // Arduino / PlatformIO export
#endif
#if __has_include("app_logic.h")
#include "app_logic.h"
#else
#include "src/app_logic.h"
#endif

#include <stdio.h>

// Text setters get a writable copy, whether LCD Wizard declares them with char * or const char *.
#define SET_TEXT(setter, text) do { static char b_[64]; snprintf(b_, sizeof b_, "%s", (text)); setter(b_); } while (0)

#if !defined(ESP_PLATFORM)
#error "Pico builds: start the display and LVGL here the way the LCD Wizard export does, without its loop, then delete this line."
#endif

extern "C" lv_obj_t *imagekey_board_init(void) {
    return ui_Image_brot;
}

extern "C" void imagekey_board_show(imagekey_state_t state, const char *action, const char *site) {
    bool asking = state == IMAGEKEY_ASKING;
    if (asking) {
        SET_TEXT(var_ikAction_set, action);
        SET_TEXT(var_ikSite_set, site);
    }
    SET_TEXT(var_ikStatus_set, state == IMAGEKEY_NO_CHIP ? "Secure chip not found" : "Ready");
    SET_TEXT(var_ikResult_set, state == IMAGEKEY_DENIED ? "Denied" : "Unlocked");
    var_ikAsking_set(asking);
    var_ikState_set((int32_t)state);
}

extern "C" void imagekey_board_seconds(int seconds_left) {
    var_ikSeconds_set((int32_t)seconds_left);
}
