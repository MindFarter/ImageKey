// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
// The APDU application the ImageKey browser extension talks to, over Pico FIDO's
// WebUSB smart-card interface. Every change to the key's pictures must be approved
// with BOOT on the key, which shows the site name and the picture first.
//
// CLA 0x80. All names are the site name as the key shows it at sign-in (the rpId).
//   INS 0x01 INFO                -> version, picture size, max pictures, stored (2 bytes each)
//   INS 0x10 BEGIN   data=name   start sending a picture for this site
//   INS 0x11 DATA    P1P2=offset data=next pixel indices, in order
//   INS 0x12 COMMIT              ask on the key; save if approved (9000) or 6985 if not
//   INS 0x13 REMOVE  data=name   ask on the key; remove if approved
//   INS 0x14 LIST    P1P2=index  -> name of the index-th stored picture, 6A82 past the end
#include "imagekey_store.h"

#include <string.h>
#include "picokeys.h"
#include "apdu.h"
#include "mbedtls/sha256.h"

extern char *rp_id;        // Pico FIDO's "site asking"; borrowed while the key asks
extern size_t rp_id_len;
extern int wait_button_pressed(void);   // Pico FIDO: 0 = approved

#define VERSION 2

const char *volatile imagekey_action;
const uint8_t *volatile imagekey_preview;

static const uint8_t aid[] = { 7, 0xF0, 'I', 'M', 'G', 'K', 'E', 'Y' };   // F0: proprietary AID

static uint8_t staging[IMAGEKEY_RECORD_SIZE];   // the record being received
static uint8_t site[IMAGEKEY_RECORD_HEADER];    // name for REMOVE
static uint32_t staged;
static bool receiving;

// Fill a record header from the APDU data: hash, length, name. Printable ASCII only.
static bool take_name(uint8_t *hdr) {
    if (apdu.nc < 1 || apdu.nc > IMAGEKEY_NAME_MAX) return false;
    for (uint32_t i = 0; i < apdu.nc; i++) {
        if (apdu.data[i] < 0x21 || apdu.data[i] > 0x7E) return false;
    }
    memset(hdr, 0, IMAGEKEY_RECORD_HEADER);
    mbedtls_sha256(apdu.data, apdu.nc, hdr, 0);
    hdr[32] = (uint8_t)apdu.nc;
    memcpy(hdr + 33, apdu.data, apdu.nc);
    return true;
}

// Show the request on the key and wait for BOOT (60 s, then it counts as No).
static bool ask(const char *action, const uint8_t *hdr, const uint8_t *preview) {
    char *saved_id = rp_id;
    size_t saved_len = rp_id_len;
    rp_id = (char *)hdr + 33;
    rp_id_len = hdr[32];
    imagekey_action = action;
    imagekey_preview = preview;
    int r = wait_button_pressed();
    imagekey_action = NULL;
    imagekey_preview = NULL;
    rp_id = saved_id;
    rp_id_len = saved_len;
    return r == 0;
}

static int cmd_info(void) {
    res_APDU[0] = VERSION;
    res_APDU[1] = IMAGEKEY_PIC_SIZE >> 8;
    res_APDU[2] = IMAGEKEY_PIC_SIZE & 0xFF;
    uint16_t stored = imagekey_store_count();
    res_APDU[3] = IMAGEKEY_MAX_PICTURES >> 8;
    res_APDU[4] = IMAGEKEY_MAX_PICTURES & 0xFF;
    res_APDU[5] = stored >> 8;
    res_APDU[6] = stored & 0xFF;
    res_APDU_size = 7;
    return SW_OK();
}

static int cmd_begin(void) {
    if (!take_name(staging)) return SW_WRONG_DATA();
    staged = 0;
    receiving = true;
    return SW_OK();
}

static int cmd_data(void) {
    uint32_t offset = (uint32_t)P1(apdu) << 8 | P2(apdu);
    if (!receiving) return SW_CONDITIONS_NOT_SATISFIED();
    if (offset != staged) return SW_INCORRECT_P1P2();
    if (staged + apdu.nc > IMAGEKEY_PIXELS) return SW_WRONG_LENGTH();
    for (uint32_t i = 0; i < apdu.nc; i++) {
        if (apdu.data[i] > 251) return SW_WRONG_DATA();   // outside the palette
    }
    memcpy(staging + IMAGEKEY_RECORD_HEADER + staged, apdu.data, apdu.nc);
    staged += apdu.nc;
    return SW_OK();
}

static int cmd_commit(void) {
    if (!receiving || staged != IMAGEKEY_PIXELS) return SW_CONDITIONS_NOT_SATISFIED();
    receiving = false;
    if (!ask("New picture for", staging, staging + IMAGEKEY_RECORD_HEADER)) {
        return SW_CONDITIONS_NOT_SATISFIED();
    }
    int r = imagekey_store_put(staging);
    if (r == PICOKEYS_ERR_NO_MEMORY) return SW_FILE_FULL();
    return r == PICOKEYS_OK ? SW_OK() : SW_MEMORY_FAILURE();
}

static int cmd_remove(void) {
    if (!take_name(site)) return SW_WRONG_DATA();
    if (!imagekey_store_find(site)) return SW_FILE_NOT_FOUND();
    if (!ask("Remove picture for", site, NULL)) return SW_CONDITIONS_NOT_SATISFIED();
    return imagekey_store_remove(site) == PICOKEYS_OK ? SW_OK() : SW_MEMORY_FAILURE();
}

static int cmd_list(void) {
    char name[IMAGEKEY_NAME_MAX + 1];
    if (imagekey_store_name((uint16_t)(P1(apdu) << 8 | P2(apdu)), name) != 0) return SW_FILE_NOT_FOUND();
    res_APDU_size = (uint16_t)strlen(name);
    memcpy(res_APDU, name, res_APDU_size);
    return SW_OK();
}

static const cmd_t cmds[] = {
    { 0x01, cmd_info },
    { 0x10, cmd_begin },
    { 0x11, cmd_data },
    { 0x12, cmd_commit },
    { 0x13, cmd_remove },
    { 0x14, cmd_list },
    { 0x00, NULL },
};

static int imagekey_process_apdu(void) {
    if (CLA(apdu) != 0x80) return SW_CLA_NOT_SUPPORTED();
    for (const cmd_t *c = cmds; c->ins; c++) {
        if (c->ins == INS(apdu)) return c->cmd_handler();
    }
    return SW_INS_NOT_SUPPORTED();
}

static int imagekey_unload(void) {
    receiving = false;
    return PICOKEYS_OK;
}

static int imagekey_select(app_t *a, uint8_t force) {
    (void)force;
    a->process_apdu = imagekey_process_apdu;
    a->unload = imagekey_unload;
    res_APDU_size = 0;
    return PICOKEYS_OK;
}

void imagekey_app_register(void) {
    register_app(imagekey_select, aid);
}
