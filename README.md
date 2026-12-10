# ImageKey    [![Ask DeepWiki](https://deepwiki.com/badge.svg)](https://deepwiki.com/MindFarter/ImageKey)

Version 0.0.7

Home: https://github.com/MindFarter/ImageKey
Questions, problems and ideas: https://github.com/MindFarter/ImageKey/issues

ImageKey is a free, open-source USB security key with a small screen. It is made
for people who find passwords hard: people with memory problems, older people,
and anyone who is not confident with computers.

* There are no passwords to remember. The key signs you in to sites that support
  passkeys (FIDO2).
* Before it says yes, the key shows the name of the site and a picture for it.
  Recognising a familiar picture is much easier than remembering a password.
* You press one button to say yes. If you do nothing for 60 seconds, the answer
  is no.

Licence: AGPL-3.0, the same as Pico FIDO, which ImageKey is built on. Anyone may
build it, change it, or make and sell kits, as long as the licence is kept.
Copyright (C) 2026 MindFarter.

Getting the files:

    git clone https://github.com/MindFarter/ImageKey

or download a release zip from https://github.com/MindFarter/ImageKey/releases.


## Credit: built on Pico FIDO

ImageKey is built on Pico FIDO by Pol Henarejos:
https://github.com/polhenarejos/pico-fido

All the security key work is Pico FIDO's: FIDO2 and passkeys, PINs, key storage,
the master key, the USB connection and secure boot. Full credit for all of that
goes to Pol Henarejos and the Pico FIDO contributors. ImageKey only adds the screen,
the site pictures and the browser extension on top. Please support the original
project.

ImageKey also uses, through Pico FIDO or LCD Wizard:

* Pico Keys SDK, by Pol Henarejos
* Mbed TLS (cryptography)
* TinyUSB (USB)
* LVGL (screen graphics)
* LCD Wizard (screen design)

The ESP32 version was inspired by esp32_u2f by jocover
(https://github.com/jocover/esp32_u2f). None of its code is used.

See section 13 for the full list.


## Contents

1. How it works
2. The parts of the project
3. The boards you can build it on
4. The firmware (shared by all boards)
5. The secure chip: M5Stack Unit ID
6. Building for the Pico 2 or RP2350-One
7. Building for the ESP32-S3-LCD-1.47
8. The browser extension
9. How the extension talks to the key
10. Security
11. Tools and tests
12. Things to know
13. Credits and licences


## 1. How it works

1. You plug the key in. Once the computer has set it up, the key shows a green
   thumbs up and "Ready".
2. You sign in to a site. The site asks the key for a passkey.
3. The key shows "Sign into:", the site's name, its picture and a 60 second
   countdown, with "Press Button to say YES".
4. You press the button to say yes, or do nothing and it says no after 60 seconds.
5. The key shows a green thumbs up and "Unlocked", or a red thumbs down and
   "Denied", for three seconds, then goes back to "Ready".

Each site's picture is one of two kinds:

* Made by the key: a Mandelbrot pattern worked out from the site's name. Every
  site gets a different one with no setup. A fake site with a look-alike name,
  such as g00gle.com instead of google.com, gets a completely different picture.
* Chosen by the owner: a picture put on the key with the browser extension.
  For example a photo of the owner's cat for the bank, or a sunflower for the
  doctor's surgery.

Pictures must never show a person, and never any ID card, bank card or document.
Use a pet, a plant, a place or a favourite object. A key can be lost, and a
picture of a person or an ID on it would give a stranger personal information.

Inside the key:

* Pico FIDO does all the FIDO2 work: passkeys, PINs, and talking to sites.
* LCD Wizard makes the screens.
* ImageKey connects the two, makes the pictures, and stores the owner's pictures.


## 2. The parts of the project

| Folder or file   | What it is                                                              |
|------------------|--------------------------------------------------------------------------|
| src/             | The ImageKey firmware code, shared by every board                        |
| docs/            | LCD-WIZARD-SETUP.md (the screen design) and GITHUB-SETUP.md (GitHub)     |
| patches/         | Small changes to Pico FIDO that ImageKey needs                           |
| upstream/        | The ML-DSA change as pull request files for Pico FIDO (see its README)   |
| imagekey.cmake   | Build settings for the Pico 2 and RP2350-One                             |
| esp32/           | Everything for the ESP32-S3-LCD-1.47 build (it has its own README)       |
| extension/       | The browser extension (it has its own README)                            |
| tools/           | Picture preview and tests                                                |
| LICENSE          | AGPL-3.0                                                                 |
| VERSION          | The version number (0.0.7)                                               |
| CHANGELOG.md     | What changed in each version                                             |


## 3. The boards you can build it on

| Build | Board                       | Screen                         | Yes button        |
|-------|-----------------------------|--------------------------------|-------------------|
| A     | Raspberry Pi Pico 2         | Waveshare Pico-LCD-1.44        | Key on the screen |
| B     | Waveshare RP2350-LCD-1.47   | Built in, 1.47 inch            | BOOT button       |
| C     | Waveshare ESP32-S3-LCD-1.47 | Built in, 1.47 inch            | BOOT button       |

The BOOT button on every board also works as the yes button. The site picture is
100 x 100 pixels on every board, the size of the Image_brot widget in the design.

Every build can have the M5Stack Unit ID secure chip plugged in (section 5).

Build C keeps the owner's pictures on its micro SD card, so it can hold pictures
for hundreds of accounts. Builds A and B keep up to 16 in the key's own memory.


## 4. The firmware (shared by all boards)

All the firmware code is in src/:

| File                   | What it does                                                          |
|------------------------|------------------------------------------------------------------------|
| imagekey_mandelbrot.c  | Makes a site's picture from the SHA-256 hash of its name               |
| imagekey_ui.c          | Shows the Approve and Result screens and sends back yes or no          |
| imagekey_store.c       | Stores up to 16 owner's pictures in the key's flash (boards with no SD card) |
| imagekey_store_sd.c    | Stores owner's pictures on the micro SD card: thousands of them (ESP32) |
| imagekey_app.c         | The application the browser extension talks to                         |
| imagekey_se.c          | Talks to the M5Stack Unit ID secure chip (section 5)                   |
| imagekey_board.cpp     | Connects ImageKey to the ImageKeyUI design made in LCD Wizard          |

### The screen design (ImageKeyUI)

The design is one screen with three panels:

| Panel  | Widgets                                       | Shows                                      |
|--------|-----------------------------------------------|--------------------------------------------|
| Panel1 | Icon_ok1, ImageKey, Label_ready               | Green thumbs up and "Ready" once the computer has set up the key |
| Panel3 | Label_signin, Label_URL, Image_brot, Timer1, Bar1, Label_press | "Sign into:", the site, its picture, the 60 second countdown, "Press Button to say YES" |
| Panel2 | LabelUnlocked, Icon_ok2, Icon_fail            | "Unlocked" with a green thumbs up, or "Denied" with a red thumbs down |

The firmware does not move or draw widgets itself (apart from the picture). It
sets seven LCD Wizard variables, and the design's bindings show and hide
everything. docs/LCD-WIZARD-SETUP.md says exactly what to set on every widget.
Follow it step by step: if a variable is missing or misnamed, the build stops
with "var_ik..._set was not declared", which tells you which one.

### Changes to Pico FIDO (patches/)

Apply them in this order: pico-fido-mldsa.patch, then pico-fido.patch, then
pico-keys-sdk.patch (inside pico-keys-sdk).

* patches/pico-fido-mldsa.patch
    * Post-quantum ML-DSA-44 and ML-DSA-65 passkeys (section 10). This is the
      same file as the pull request in upstream/, so once Pico FIDO includes it,
      this step goes away.
* patches/pico-keys-sdk.patch
    * A yes on the screen counts the same as pressing the button.
    * The time to say yes can be set. ImageKey uses 60 seconds.
    * Declares the screen task.
    * Lets the secure chip change the master key as the key starts
      (picokeys_otp_key_hook in otp.c).
    * ESP32: 24 KB more stack for Pico FIDO's two tasks when ML-DSA is on.
* patches/pico-fido.patch
    * Adds the ImageKey build files when IMAGEKEY_DIR is given.
    * Turns ML-DSA on (ENABLE_PQC) for ImageKey builds.
    * "Pick the strongest offered": when a site accepts several algorithms, the
      key uses the strongest of them, not just the site's first (section 10).

The patches were made against Pico FIDO version
b97372c307cecc9136927cdd7cae133ee8702908.


## 5. The secure chip: M5Stack Unit ID

The M5Stack Unit ID (U124) is a small plug-in module with a Microchip
ATECC608B-TNGTLS secure element. ImageKey uses it to protect Pico FIDO's master
key, the key that unlocks every passkey on the board.

### What it does

* The chip holds a private key in its slot 2. That key was made inside the chip
  and can never be read out.
* Each time ImageKey starts, it asks the chip for one answer worked out from that
  key (an ECDH result with a fixed point). Only this chip can give that answer.
* ImageKey mixes the answer into the board's own master key (HKDF-SHA256) before
  Pico FIDO uses it. Pico FIDO then works exactly as before, with the mixed key.
* Result: someone who copies the board's flash and its one-time memory still
  can not read the passkeys without this exact chip.
* If the chip is missing or does not answer, the key does not start at all and
  the screen says "Secure chip not found". It never falls back to the unmixed
  key, which would quietly make passkeys with a different key.

### Wiring

The Unit ID comes with a 4-wire HY2.0-4P (Grove-style) cable.

| Cable wire | Unit ID | ESP32-S3-LCD-1.47 | RP2350-LCD-1.47 / Pico 2 |
|------------|---------|-------------------|--------------------------|
| Red        | VCC     | 3V3               | 3V3                      |
| Black      | GND     | GND               | GND                      |
| Yellow     | SDA     | GPIO4             | GPIO4                    |
| White      | SCL     | GPIO5             | GPIO5                    |

* Use 3V3, not 5V, even though M5Stack lists the Unit as 5V. The chip itself
  works from 2.0 to 5.5 V. Any pull-up resistors on the Unit go to its VCC pin,
  so at 5V they would pull SDA and SCL to 5V, which the ESP32-S3 and RP2350
  pins are not made for. Check M5Stack's schematic for the Unit ID if unsure.
* Cut the cable and solder or crimp the wires to the header pins, or use a
  Grove-to-female-jumper cable.
* Other pins: build with -DIMAGEKEY_SE_SDA=n -DIMAGEKEY_SE_SCL=n.
* No chip yet: build with -DIMAGEKEY_SE=OFF. Everything else works, without the
  extra protection.

### Before you rely on it

* Adding the chip changes the master key. Passkeys made before the chip was
  added stop working, so add the chip first, then reset the key and register it
  with your sites again.
* The chip is now part of the key. Keep it plugged in and fixed inside the case.
  Lose the chip, and the passkeys on that key are gone: keep a second way into
  every account (section 10).
* ImageKey only uses slot 2 and never regenerates or locks it. The factory key
  in slot 2 is used as it comes.
* The chip makes copying the stored keys useless; it does not protect against
  someone who has both the board and the chip and can run their own firmware on
  it. Secure boot (ESP32 guide) closes that gap.


## 6. Building for the Pico 2 or RP2350-One

### Install the tools (Ubuntu)

    sudo apt install cmake gcc-arm-none-eabi libnewlib-arm-none-eabi build-essential python3-pil
    git clone https://github.com/raspberrypi/pico-sdk
    git -C pico-sdk submodule update --init

### Get Pico FIDO and add the patches

    git clone https://github.com/polhenarejos/pico-fido
    cd pico-fido
    git checkout b97372c307cecc9136927cdd7cae133ee8702908
    git submodule update --init --recursive
    git apply /path/to/ImageKey/patches/pico-fido-mldsa.patch
    git apply /path/to/ImageKey/patches/pico-fido.patch
    git -C pico-keys-sdk apply /path/to/ImageKey/patches/pico-keys-sdk.patch

### Start the display

On these boards, imagekey_board.cpp also has to start the display, the same way the
LCD Wizard export does but without the export's own main(). Pico FIDO runs the
main loop. The build stops with a message until this is done.

### Build

    mkdir build
    cd build
    PICO_SDK_PATH=/path/to/pico-sdk cmake .. -DPICO_BOARD=pico2 -DIMAGEKEY_DIR=/path/to/ImageKey -DLCDWIZARD_DIR=/path/to/lcdwizard-export -DUSB_VID=0x1234 -DUSB_PID=0x5678
    make

| Build                       | PICO_BOARD            |
|-----------------------------|-----------------------|
| A: Pico 2 + Pico-LCD-1.44   | pico2                 |
| B: RP2350-LCD-1.47          | the board's own, or pico2 |

ML-DSA is on. The first build downloads mldsa-native into
pico-keys-sdk/third-party, so it needs the internet once. Add -DENABLE_PQC=OFF to
build without ML-DSA. On the RP2350, ML-DSA has not been tried on the board yet:
it needs about 18 KB of stack for signing, so check it signs in before relying
on it.

Add -DIMAGEKEY_SE=OFF if the secure chip is not plugged in. Without it plugged
in, an IMAGEKEY_SE build stops at start-up (on these boards there is no screen
message yet, because the display is not started until later).

Use a USB VID and PID you are allowed to use. Open-source projects can get one
free from https://pid.codes.

If the LCD Wizard export does not include LVGL, add
-DLVGL_DIR=/path/to/lvgl -DLV_CONF_PATH=/path/to/lv_conf.h

### Flash

Hold BOOT, plug the board in, and copy build/pico_fido.uf2 onto the drive that
appears.


## 7. Building for the ESP32-S3-LCD-1.47

The ESP32 build has its own step-by-step guide: esp32/README.md

In short:

* LCD Wizard's ESP-IDF export runs the board and the screen.
* ImageKey uses LCD Wizard's "Your own code" hooks to start Pico FIDO and run the
  screens. Nothing has to be copied into the export.
* BOOT is the yes button. 60 seconds with no press means no.
* It needs ESP-IDF 5.5.5.
* The secure chip is on by default (-DIMAGEKEY_SE=OFF to build without it).
* Optional hardening (Secure Boot V2 and flash encryption) is described there.


## 8. The browser extension

The extension puts the owner's own pictures on the key. Its guide is
extension/README.md.

* Works in Chrome, Edge, Opera, Vivaldi and Brave. Not in Firefox, which has no
  WebUSB.
* Large text and a few simple steps.
* Reminds the owner to use a pet, a plant or an object, never a person or an ID.
* Every change has to be confirmed by pressing the button on the key, which shows
  the new picture and the site name first.


## 9. How the extension talks to the key

The extension uses WebUSB. Pico FIDO has a WebUSB interface (USB class 0xFF) that
carries smart-card (CCID) messages. Inside them go short commands (APDUs) for the
ImageKey application.

* Application ID: F0 49 4D 47 4B 45 59 ("IMGKEY")
* Class byte: 0x80
* Site names are the name the key shows at sign-in (the site's rpId), in lower case,
  up to 64 characters.
* Pictures are one byte per pixel, using a fixed palette of 252 colours:
  6 levels of red, 7 of green and 6 of blue. Index = red x 42 + green x 6 + blue.

| Command (INS) | Sends                         | The key does                                                  |
|---------------|-------------------------------|----------------------------------------------------------------|
| 01 INFO       | nothing                       | Returns version (1 byte), then picture size, maximum and number stored (2 bytes each). A maximum of 65535 means "as many as the SD card holds" |
| 10 BEGIN      | site name                     | Gets ready for a new picture for that site                     |
| 11 DATA       | P1 P2 = offset, picture bytes | Adds the next part of the picture, in order                    |
| 12 COMMIT     | nothing                       | Shows the picture and site, waits up to 60 s for the button, then saves it |
| 13 REMOVE     | site name                     | Shows the site, waits for the button, then removes its picture |
| 14 LIST       | P1 P2 = number                | Returns the name of that stored picture                        |

| Answer | Meaning                                       |
|--------|-----------------------------------------------|
| 9000   | Done                                          |
| 6985   | Not confirmed: the button was not pressed     |
| 6A84   | The key is full (16 pictures without an SD card) |
| 6A82   | No picture for that site                      |
| 6700   | Wrong name or wrong amount of data            |

While the key waits for the button, it keeps the USB connection alive with CCID
"time extension" messages.


## 10. Security

What protects the owner:

* Every sign-in needs a button press. The key never says yes on its own.
* Every change to the pictures needs a button press, after the key has shown the
  new picture and the site name. Harmful software on the computer can not quietly
  give a fake site a familiar picture.
* Pictures on the micro SD card are encrypted and sealed (AES-256-GCM) with a key
  that only this ImageKey has, made from Pico FIDO's master key. Each file is tied
  to its site's name. If someone copies a picture file to another site's name,
  changes a file, or puts in a card from another key, the key refuses that file
  and the site shows its own pattern instead. A lost card shows nothing readable.
* Passkeys are stored encrypted with a master key that Pico FIDO makes on first
  start and keeps in the chip's one-time memory.
* With the M5Stack Unit ID plugged in, that master key is also mixed with a
  secret only the secure element can produce (section 5).
* Optional hardening on each chip: secure boot (only signed firmware runs),
  flash encryption on the ESP32-S3, and debug ports turned off.

What ImageKey is not:

* It is not a commercial-grade key. Even with the Unit ID, the main chip does the
  FIDO2 work, so someone with the whole key, lab equipment and time could attack
  it directly. A commercial key would do all of its signing inside the secure
  element.
* Keep a second way into every account, such as a second key or a recovery code
  kept with a family member, in case the key is lost.
* Some browsers or sites may still ask for the key's PIN. Choose one you can
  remember, and keep it written down somewhere safe at home.

The ESP32 guide has the details for that chip, including how to turn the
hardening on.

### Algorithms: bigger keys and post-quantum

Each passkey is made with one signature algorithm. The website lists the ones it
accepts when the passkey is made, and the key picks one. ImageKey supports:

| Algorithm              | COSE number | Kind                          |
|------------------------|-------------|-------------------------------|
| ES256 (P-256)          | -7          | Classic, used by almost every site |
| ES384 (P-384)          | -35         | Classic, stronger              |
| ES512 (P-521)          | -36         | Classic, strongest             |
| ML-DSA-44              | -48         | Post-quantum (FIPS 204)        |
| ML-DSA-65              | -49         | Post-quantum (FIPS 204), stronger |

Ed25519, Ed448 and the Brainpool curves also work when Pico FIDO is built with
them.

Pick the strongest offered: Pico FIDO normally uses the first algorithm in the
site's list, and almost every site lists P-256 first. ImageKey instead uses the
strongest one the site accepts, in this order: ML-DSA-65, ML-DSA-44, P-521,
Ed448, P-384, Brainpool 512, Brainpool 384, Ed25519, P-256. It only ever picks
an algorithm the site has said it accepts. Most sites only accept P-256 (and RSA,
which ImageKey does not do), so on most sites nothing changes.

Post-quantum (ML-DSA):

* ML-DSA is the signature standard NIST chose to resist future quantum
  computers. RFC 9964 (May 2026) gives it the COSE numbers -48, -49 and -50
  that WebAuthn uses.
* The key makes ML-DSA keys from the same protected master key as all its other
  keys (and so from the M5Stack secure chip, when fitted). Nothing extra is
  stored.
* ML-DSA keys and signatures are large: an ML-DSA-65 public key is 1,952 bytes
  and each signature 3,309 bytes, against 64 and about 70 for P-256. Each
  resident ML-DSA passkey uses about 2 KB of the key's flash.
* Very few sites accept ML-DSA yet, and browser support is still arriving.
  webauthn.io lets you choose ML-DSA under its advanced settings to try it.
* Only ML-DSA-44 and ML-DSA-65. An ML-DSA-87 registration (2,592-byte key plus
  4,627-byte signature) comes close to the 7,609-byte limit of one USB message,
  so it is left out for now.
* The M5Stack Unit ID only does P-256, but it never signs for websites: it only
  protects the master key (section 5), so it works the same for ML-DSA passkeys.
  A secure element that could hold the ML-DSA keys itself would be the next step.

Tested: the ML-DSA code was run on Pico FIDO's emulation build on Linux, and every
signature was checked with a separate ML-DSA implementation (tools/pqc). It has
not yet been tried on the ESP32-S3 or RP2350 boards.


## 11. Tools and tests

All in tools/:

| Tool                 | What it does                                               | How to run it |
|----------------------|------------------------------------------------------------|---------------|
| preview.py           | Shows site pictures on your computer, from the same code as the key | python3 preview.py github.com google.com -o preview.png |
| test_mandelbrot.c    | Checks the pictures and the colour palette                  | cc -O2 -I../src test_mandelbrot.c ../src/imagekey_mandelbrot.c -lm -o test_mandelbrot and then ./test_mandelbrot |
| test_extension.mjs   | Checks the extension's colours and USB messages             | node test_extension.mjs |
| test_store_sd.sh     | Checks the SD card store: pictures come back intact, and changed or copied files are refused | ./test_store_sd.sh /path/to/pico-fido /path/to/mbedtls |
| test_se.sh           | Checks the secure chip code against a pretend chip: packets, checksums, the master key mix, and "no chip" | MBEDTLS_DIR=/path/to/mbedtls ./test_se.sh |
| pqc/                 | ML-DSA and "strongest offered" tests against Pico FIDO's emulation build | see tools/pqc/README.md |


## 12. Things to know

* The site name on the key is the name the site gives (its rpId). It is usually
  the address without "www.", but not always. When choosing a picture, use the
  name the key shows when you sign in.
* With the micro SD card (ESP32 board), the key holds as many owner's pictures as
  the card has room for: about 30 KB each, so a 32 GB card holds far more than
  anyone needs. Without an SD card it holds 16. Every other site shows its own
  pattern.
* Never use a picture of a person or of any ID. Use a pet, a plant or an object.
* The WebUSB interface the extension uses is there while Pico FIDO's OATH or OTP
  application is on. Both are on unless you turn them off when building.
* The C files also work in C++ projects. imagekey_board.cpp is C++ because LCD
  Wizard writes the design's variables in C++ (app_logic.cpp).
* "Ready" means the computer has set the key up over USB. The key can not see web
  pages, so it can not know that a sign-in page is open: the site asking for the
  key is what brings up "Sign into:". Unplugged, the key has no power and shows
  nothing.
* Browsers do not let an extension open by itself when a USB device is plugged
  in, and the extension is not needed to sign in. Pin it to the toolbar and open
  it only to add or change pictures.


## 13. Credits and licences

| Project                 | By                          | Used for                                     | Licence    |
|-------------------------|-----------------------------|----------------------------------------------|------------|
| Pico FIDO               | Pol Henarejos               | All FIDO2 and passkey work, the security key itself | AGPL-3.0 |
| Pico Keys SDK           | Pol Henarejos               | Flash storage, USB, master key, secure boot   | AGPL-3.0   |
| Mbed TLS                | The Mbed TLS project        | Cryptography (through Pico FIDO)              | Apache-2.0 |
| TinyUSB                 | Ha Thach and contributors   | USB (through Pico FIDO)                       | MIT        |
| LVGL                    | LVGL LLC and contributors   | Screen graphics                               | MIT        |
| LCD Wizard              | LCD Wizard                  | Designing the screens                         | see lcdwizard.com |
| mldsa-native            | PQ Code Package (Linux Foundation) | ML-DSA, fetched by pico-keys-sdk        | Apache-2.0 / ISC / MIT |
| dilithium-py            | Giacomo Pope                | Checking ML-DSA signatures in tools/pqc only  | MIT        |
| ATECC608B / CryptoAuthLib docs | Microchip            | The secure chip's command format (no code used) | -        |
| M5Stack Unit ID         | M5Stack                     | The secure chip module                        | -          |
| ESP-IDF                 | Espressif                   | ESP32 build system and drivers                | Apache-2.0 |
| Raspberry Pi Pico SDK   | Raspberry Pi                | Pico 2 and RP2350 builds                      | BSD-3-Clause |
| esp32_u2f               | jocover                     | Inspiration for the ESP32 version (no code used) | GPL-3.0 |

ImageKey's own code is AGPL-3.0, so it can be combined with Pico FIDO. The full
licence is in the LICENSE file.

    ImageKey
    Copyright (C) 2026 MindFarter <https://github.com/MindFarter/ImageKey>

    This program is free software: you can redistribute it and/or modify it
    under the terms of the GNU Affero General Public License as published by the
    Free Software Foundation, version 3.

    This program is distributed in the hope that it will be useful, but WITHOUT
    ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
    FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License
    for more details.

Each of ImageKey's own files starts with an SPDX line naming its licence and
copyright. The patches in patches/ and upstream/ change Pico FIDO's files, which
stay Pol Henarejos's work under Pico FIDO's own licence.

Putting ImageKey on GitHub, and sending the ML-DSA change to Pico FIDO, are
explained step by step in docs/GITHUB-SETUP.md.
