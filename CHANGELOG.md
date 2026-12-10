# ImageKey changes

## 0.0.7

* ImageKey now lives at https://github.com/MindFarter/ImageKey. The READMEs
  link there for cloning, releases and issues, and the extension's manifest
  has it as its homepage.
* Copyright and licence: every ImageKey file now has SPDX lines naming its
  licence (AGPL-3.0-only) and copyright (2026 MindFarter). The README has the
  full AGPL notice. Pico FIDO's files in the patches stay Pol Henarejos's work.
* New docs/GITHUB-SETUP.md: from nothing to the MindFarter/ImageKey repository
  and release, and forking Pico FIDO and pico-keys-sdk to send the ML-DSA pull
  requests, with every command.
* upstream/: the pull request descriptions are now files
  (pico-fido-PR-description.md, pico-keys-sdk-PR-description.md) that the
  commands send directly.
* New .gitignore (build folders, zips, signing keys) and .gitattributes (keeps
  the patches byte-for-byte).

## 0.0.6

* Post-quantum passkeys: ML-DSA-44 and ML-DSA-65 (FIPS 204, COSE -48 and -49
  from RFC 9964), added to Pico FIDO by the new patches/pico-fido-mldsa.patch.
  On by default in ImageKey builds (-DENABLE_PQC=OFF to leave out). Uses
  mldsa-native, which pico-keys-sdk downloads on the first build.
* "Pick the strongest offered": when a site accepts several algorithms, the
  key uses the strongest (ML-DSA-65, ML-DSA-44, P-521, Ed448, P-384,
  Brainpool, Ed25519, P-256) instead of the site's first. Only algorithms the
  site accepts are ever used. (PREFER_STRONGEST_ALG, in patches/pico-fido.patch.)
* P-384 and P-521 were already supported by Pico FIDO; the README now lists
  every algorithm.
* ESP32: Pico FIDO's two tasks get 24 KB more stack when ML-DSA is on
  (patches/pico-keys-sdk.patch).
* New folder upstream/: the ML-DSA change as pull request files for Pico FIDO
  and pico-keys-sdk, with step-by-step instructions and ready-to-paste titles
  and descriptions.
* New tests in tools/pqc: ML-DSA register and sign-in, credential management,
  restart, and the algorithm choice, against Pico FIDO's emulation build, with
  every signature checked by a separate ML-DSA implementation.
* Patch order is now: pico-fido-mldsa.patch, pico-fido.patch, then
  pico-keys-sdk.patch.

## 0.0.5

* M5Stack Unit ID (ATECC608B-TNGTLS) secure element support, on by default
  (-DIMAGEKEY_SE=OFF to build without it). Its slot-2 key is mixed into Pico
  FIDO's master key with HKDF-SHA256 as the key starts. Without the chip the key
  does not start and the screen says "Secure chip not found". Wiring: 3V3, GND,
  SDA GPIO4, SCL GPIO5 (changeable).
* New Pico FIDO hook in patches/pico-keys-sdk.patch: picokeys_otp_key_hook()
  in otp.c, a weak empty function unless ImageKey's secure chip code is built.
* The screen now uses the single-screen ImageKeyUI design (Panel1 Ready,
  Panel3 site and picture, Panel2 result). The firmware writes seven LCD Wizard
  variables (ikState, ikAsking, ikSeconds, ikAction, ikSite, ikStatus, ikResult)
  and the design's bindings do the showing and hiding.
* New guide: docs/LCD-WIZARD-SETUP.md, every widget, variable and binding.
* imagekey_board.c is now imagekey_board.cpp (LCD Wizard's variables are C++).
* "Ready" appears once the computer has set up the key over USB.
* The countdown is in seconds (ikSeconds); Timer1 and Bar1 follow it.
* Approved / Denied now stays up for three seconds (was one).
* Site pictures are 100 x 100 (the size of Image_brot). Owner's pictures saved
  with 0.0.4 were 172 x 172: put them on again with the extension.
* Adding the secure chip changes the master key: reset the key and register it
  with your sites again.
* New test: tools/test_se.sh (secure chip code against a pretend chip).

## 0.0.4

* ESP32: owner's pictures are kept on the micro SD card, so the key can hold
  pictures for hundreds of accounts. Files are encrypted and sealed (AES-256-GCM)
  with a key only that ImageKey has.
* Extension protocol version 2: picture counts are 2 bytes, LIST takes the number
  in P1 P2.
* Pictures must never show a person or any ID: the README and the extension say so.
* Full credit to Pico FIDO (Pol Henarejos) and the other projects ImageKey uses.
* New test for the SD card store (tools/test_store_sd.sh).

## 0.0.3

* Browser extension (Chrome, Edge, Opera, Vivaldi, Brave) and the firmware
  application it talks to over WebUSB.
* Main README covering every part of the project; ESP32 README rewritten in
  plain text.

## 0.0.2

* ESP32-S3-LCD-1.47 build using LCD Wizard's ESP-IDF export, BOOT to approve,
  60 seconds to answer, optional Secure Boot V2 and flash encryption.

## 0.0.1

* First firmware add-on for Pico FIDO: Mandelbrot site pictures and the
  approval screens.
