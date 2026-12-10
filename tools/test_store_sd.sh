#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-only
# SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
# Builds and runs test_store_sd.c on a PC.
#   ./test_store_sd.sh /path/to/pico-fido /path/to/mbedtls   (mbedtls built with "make lib")
set -e
FIDO=$1; MBED=$2; HERE=$(cd "$(dirname "$0")" && pwd)
SD=$(mktemp -d); mkdir -p "$SD/imagekey"
cc -O1 -Wall -DENABLE_EMULATION -DIMAGEKEY_PIC_SIZE=100 -DIMAGEKEY_SD_MOUNT="\"$SD\"" \
   -I"$HERE/stubs" -I"$HERE/../src" -I"$FIDO/pico-keys-sdk/src" -I"$FIDO/pico-keys-sdk/src/fs" \
   -I"$FIDO/pico-keys-sdk/src/otp" -I"$FIDO/pico-keys-sdk/src/rng" -I"$FIDO/pico-keys-sdk/src/usb" -I"$MBED/include" \
   "$HERE/test_store_sd.c" "$HERE/../src/imagekey_store_sd.c" "$MBED/library/libmbedcrypto.a" -o "$SD/test"
"$SD/test"
rm -rf "$SD"
