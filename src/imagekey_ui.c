// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
// Pico FIDO waits for user presence and emits signals from its own task. LVGL is not
// thread-safe, so the signal handlers only record what happened; imagekey_ui_poll(),
// run on the LVGL task, does all the drawing through imagekey_board.cpp. Approve sets
// touch_accept_button, Deny sets cancel_button; the BOOT button approves through Pico FIDO.
#include "imagekey_ui.h"
#include "imagekey_mandelbrot.h"

#include <string.h>
#include "picokeys.h"
#include "pico_time.h"
#include "button.h"
#include "signal.h"
#include "mbedtls/sha256.h"

#ifdef IMAGEKEY_SE
#include "imagekey_se.h"
#endif

extern char *rp_id;        // the site asking, from Pico FIDO (not NUL-terminated)
extern size_t rp_id_len;
extern bool tud_mounted(void);   // TinyUSB: the computer has set the key up

#define RESULT_MS 3000     // how long Approved / Denied stays up
#define ROWS_PER_TICK 4    // picture rows drawn per pass, so USB keeps running

// Written by the signal handlers (Pico FIDO's task), read by imagekey_ui_poll().
static char req_site[64];          // must fit the ikSite Text variable (length 64)
static char req_action[48];        // must fit ikAction (length 48)
static const uint8_t *req_owner;   // owner's picture (palette indices) for this site, or NULL
static uint8_t req_hash[32];
static bool req_has_site;
static uint32_t req_timeout_s;
static bool done_ok;
static bool asked;                 // handler side: a request was shown
static uint32_t req_seq, done_seq; // bumped with release ordering after the fields above

// UI side only.
static lv_obj_t *picture;
static uint32_t seen_req, seen_done;
static uint16_t pixels[IMAGEKEY_PIC_SIZE * IMAGEKEY_PIC_SIZE];
static lv_image_dsc_t picture_dsc;
static imagekey_mandel_t mandel;
static bool drawing, showing_request;
static uint32_t deadline_ms, result_until_ms;
static int shown_state = -1, shown_seconds = -1;

static uint32_t now_ms(void) { return board_millis(); }

static void copy_text(char *dst, size_t size, const char *src, size_t len) {
    if (len > size - 1) len = size - 1;
    memcpy(dst, src, len);
    dst[len] = 0;
}

static int on_request(signal_code_t code, void *data) {
    (void)code;
    const signal_user_presence_request_data_t *req = data;
    req_timeout_s = req ? req->timeout : 60;
    req_has_site = rp_id && rp_id_len;
    req_owner = NULL;
    const char *action = imagekey_action ? imagekey_action : "Sign into:";
    if (req_has_site) {
        copy_text(req_action, sizeof(req_action), action, strlen(action));
        copy_text(req_site, sizeof(req_site), rp_id, rp_id_len);
        mbedtls_sha256((const uint8_t *)rp_id, rp_id_len, req_hash, 0);
        req_owner = imagekey_preview ? imagekey_preview : imagekey_store_find(req_hash);
    } else {
        // Key operations with no site (reset, choosing a key): no picture to show.
        copy_text(req_action, sizeof(req_action), "Confirm on", 10);
        copy_text(req_site, sizeof(req_site), "this key", 8);
    }
    asked = true;
    __atomic_add_fetch(&req_seq, 1, __ATOMIC_RELEASE);
    return 0;
}

static int on_done(signal_code_t code, void *data) {
    (void)data;
    if (!asked) return 0;   // presence granted without asking (Pico FIDO policy): nothing to show
    asked = false;
    done_ok = code == SIGNAL_USER_PRESENCE_COMPLETED;
    __atomic_add_fetch(&done_seq, 1, __ATOMIC_RELEASE);
    return 0;
}

void imagekey_approve(void) {
    if (is_req_button_pending()) touch_accept_button = true;
}

void imagekey_deny(void) {
    if (is_req_button_pending()) cancel_button = true;
}

static void set_state(imagekey_state_t st) {
    shown_state = st;
    imagekey_board_show(st, req_action, req_site);
}

static void show_request(void) {
    deadline_ms = now_ms() + req_timeout_s * 1000;
    result_until_ms = 0;
    showing_request = true;
    shown_seconds = (int)req_timeout_s;
    imagekey_board_seconds(shown_seconds);   // before ASKING: Timer1 reads it when it starts
    if (req_has_site && req_owner) {
        for (uint32_t i = 0; i < IMAGEKEY_PIXELS; i++) pixels[i] = imagekey_palette565(req_owner[i]);
        drawing = false;
        lv_image_cache_drop(&picture_dsc);
    } else if (req_has_site) {
        imagekey_mandel_begin(&mandel, req_hash, IMAGEKEY_PIC_SIZE, IMAGEKEY_PIC_SIZE, pixels);
        drawing = true;
    } else {
        drawing = false;
    }
    if (picture) {
        if (req_has_site) lv_obj_remove_flag(picture, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(picture, LV_OBJ_FLAG_HIDDEN);
        lv_obj_invalidate(picture);
    }
    set_state(IMAGEKEY_ASKING);
}

static void show_result(bool ok) {
    drawing = false;
    showing_request = false;
    set_state(ok ? IMAGEKEY_APPROVED : IMAGEKEY_DENIED);
    result_until_ms = now_ms() + RESULT_MS;
}

// Starting, Ready or no chip: what the screen shows when nothing is asking.
static imagekey_state_t resting_state(void) {
#ifdef IMAGEKEY_SE
    if (!imagekey_se_ready()) return IMAGEKEY_NO_CHIP;
#endif
    return tud_mounted() ? IMAGEKEY_READY : IMAGEKEY_STARTING;
}

void imagekey_ui_start(void) {
    picture = imagekey_board_init();
    imagekey_app_register();

    picture_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    picture_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
    picture_dsc.header.w = IMAGEKEY_PIC_SIZE;
    picture_dsc.header.h = IMAGEKEY_PIC_SIZE;
    picture_dsc.header.stride = IMAGEKEY_PIC_SIZE * 2;
    picture_dsc.data_size = sizeof(pixels);
    picture_dsc.data = (const uint8_t *)pixels;
    // The design's Image keeps its size, scale and place; only the picture is replaced.
    if (picture) lv_image_set_src(picture, &picture_dsc);

    signal_add(SIGNAL_USER_PRESENCE_REQUEST, SIGNAL_FLAG_ERROR_CONTINUE, on_request);
    signal_add(SIGNAL_USER_PRESENCE_COMPLETED, SIGNAL_FLAG_ERROR_CONTINUE, on_done);
    signal_add(SIGNAL_USER_PRESENCE_CANCELLED, SIGNAL_FLAG_ERROR_CONTINUE, on_done);
    signal_add(SIGNAL_USER_PRESENCE_TIMEOUT, SIGNAL_FLAG_ERROR_CONTINUE, on_done);

    set_state(resting_state());
}

void imagekey_ui_poll(void) {
    uint32_t r = __atomic_load_n(&req_seq, __ATOMIC_ACQUIRE);
    if (r != seen_req) {
        seen_req = r;
        show_request();
    }
    uint32_t d = __atomic_load_n(&done_seq, __ATOMIC_ACQUIRE);
    if (d != seen_done) {
        seen_done = d;
        show_result(done_ok);
    }
    if (drawing && imagekey_mandel_step(&mandel, ROWS_PER_TICK)) {
        drawing = false;
        lv_image_cache_drop(&picture_dsc);   // same buffer, new pixels
        if (picture) lv_obj_invalidate(picture);
    }
    uint32_t now = now_ms();
    if (showing_request) {
        int left = now < deadline_ms ? (int)((deadline_ms - now + 999) / 1000) : 0;
        if (left != shown_seconds) {
            shown_seconds = left;
            imagekey_board_seconds(left);
        }
    }
    if (result_until_ms && now > result_until_ms) result_until_ms = 0;
    if (!showing_request && !result_until_ms) {
        imagekey_state_t st = resting_state();
        if ((int)st != shown_state) set_state(st);
    }
}

#ifndef ESP_PLATFORM
// Pico builds: Pico FIDO's core 0 loop drives LVGL (ENABLE_LVGL_UI).
void platform_ui_task(void) {
    static bool started;
    if (!started) {
        started = true;
        lv_tick_set_cb(now_ms);
        imagekey_ui_start();
    }
    imagekey_ui_poll();
    lv_timer_handler();
}
#endif
