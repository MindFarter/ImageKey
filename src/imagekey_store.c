// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
#include "imagekey_store.h"

#include <string.h>
#include "picokeys.h"
#include "file.h"

#define FID_BASE 0xA700   // 0xA700-0xA70F; Pico FIDO uses none of these

static file_t *slot(uint8_t i) {
    file_t *ef = file_search((uint16_t)(FID_BASE + i));
    return ef && file_has_data(ef) ? ef : NULL;
}

static file_t *slot_for(const uint8_t hash[32]) {
    for (uint8_t i = 0; i < IMAGEKEY_MAX_PICTURES; i++) {
        file_t *ef = slot(i);
        if (ef && file_get_size(ef) == IMAGEKEY_RECORD_SIZE && memcmp(file_get_data(ef), hash, 32) == 0) {
            return ef;
        }
    }
    return NULL;
}

const uint8_t *imagekey_store_find(const uint8_t hash[32]) {
    file_t *ef = slot_for(hash);
    return ef ? file_get_data(ef) + IMAGEKEY_RECORD_HEADER : NULL;
}

int imagekey_store_put(const uint8_t *record) {
    file_t *ef = slot_for(record);
    for (uint8_t i = 0; !ef && i < IMAGEKEY_MAX_PICTURES; i++) {
        if (!slot(i)) ef = file_new((uint16_t)(FID_BASE + i));
    }
    if (!ef) return PICOKEYS_ERR_NO_MEMORY;
    int r = file_put_data(ef, CONST_BYTE_ARRAY(record, IMAGEKEY_RECORD_SIZE));
    if (r == PICOKEYS_OK) flash_commit();
    return r;
}

int imagekey_store_remove(const uint8_t hash[32]) {
    file_t *ef = slot_for(hash);
    return ef ? file_delete(ef) : PICOKEYS_ERR_FILE_NOT_FOUND;
}

int imagekey_store_name(uint16_t index, char out[IMAGEKEY_NAME_MAX + 1]) {
    for (uint8_t i = 0; i < IMAGEKEY_MAX_PICTURES; i++) {
        file_t *ef = slot(i);
        if (ef && file_get_size(ef) == IMAGEKEY_RECORD_SIZE && index-- == 0) {
            const uint8_t *rec = file_get_data(ef);
            uint8_t n = rec[32] <= IMAGEKEY_NAME_MAX ? rec[32] : IMAGEKEY_NAME_MAX;
            memcpy(out, rec + 33, n);
            out[n] = 0;
            return 0;
        }
    }
    return -1;
}

uint16_t imagekey_store_count(void) {
    uint16_t n = 0;
    for (uint8_t i = 0; i < IMAGEKEY_MAX_PICTURES; i++) {
        if (slot(i)) n++;
    }
    return n;
}
