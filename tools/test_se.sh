#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-only
# SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
# Builds and runs tools/test_se.c. MBEDTLS_DIR: an mbedtls checkout with library/libmbedcrypto.a built.
set -e
cd "$(dirname "$0")/.."
: "${MBEDTLS_DIR:?set MBEDTLS_DIR to an mbedtls folder with library/libmbedcrypto.a}"
cc -std=c11 -Wall -Wextra -Werror -Isrc -I"$MBEDTLS_DIR/include" -o /tmp/test_se tools/test_se.c src/imagekey_se.c "$MBEDTLS_DIR/library/libmbedcrypto.a"
/tmp/test_se
cc -std=c11 -Wall -Wextra -Werror -DNO_CHIP -Isrc -I"$MBEDTLS_DIR/include" -o /tmp/test_se_nochip tools/test_se.c src/imagekey_se.c "$MBEDTLS_DIR/library/libmbedcrypto.a"
/tmp/test_se_nochip
