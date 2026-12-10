# ImageKey on the Waveshare ESP32-S3-LCD-1.47

Version 0.0.7

This folder turns the Waveshare ESP32-S3-LCD-1.47 board into an ImageKey: a FIDO2
passkey with a screen.

* When the computer has set the key up, the screen shows "Ready".
* When a site asks you to sign in, the screen shows the site name and its picture.
* Press the BOOT button to say yes.
* If nothing is pressed within 60 seconds, the answer is no.

The main README in the folder above explains the whole project. This page is only
the ESP32 build, step by step.

ImageKey is built on Pico FIDO by Pol Henarejos
(https://github.com/polhenarejos/pico-fido). All the security key work is Pico
FIDO's; full credit goes to its developers.


## What you need

* Waveshare ESP32-S3-LCD-1.47 board
* A micro SD card for the owner's pictures (the 32 GB card that comes with the
  board is fine), formatted as FAT32
* A computer running Ubuntu (other Linux systems work too)
* LCD Wizard, with the ESP-IDF toolchain
* ESP-IDF version 5.5.5
* Recommended: an M5Stack Unit ID (U124) secure chip and its cable. Without it,
  build with -DIMAGEKEY_SE=OFF (Step 5).


## Step 1: Put the folders side by side

Some paths depend on this layout, so keep the three folders next to each other:

    workspace/
        pico-fido/           Pico FIDO, with the ImageKey patches
        ImageKey/            this project
        lcdwizard-export/    your LCD Wizard export

Get ImageKey into the workspace:

    mkdir -p ~/workspace
    cd ~/workspace
    git clone https://github.com/MindFarter/ImageKey

(or unzip a release from https://github.com/MindFarter/ImageKey/releases there).


## Step 2: Make the design in LCD Wizard

Create a new project with the ESP-IDF toolchain. Start from
"Custom / breadboard wiring" and set the hardware:

| Setting        | Value                                           |
|----------------|-------------------------------------------------|
| Chip           | ESP32-S3, 16 MB flash, 8 MB PSRAM (octal)       |
| Display        | ST7789, 172 x 320, SPI                          |
| MOSI           | GPIO 45                                         |
| SCLK           | GPIO 40                                         |
| CS             | GPIO 42                                         |
| DC             | GPIO 41                                         |
| Reset          | GPIO 39                                         |
| Backlight      | GPIO 48                                         |
| Column offset  | 34 (change it if the picture looks shifted)     |

Save it under "My boards" so you can use it again.

Then set up the ImageKeyUI design exactly as docs/LCD-WIZARD-SETUP.md says
(in the ImageKey folder). It covers every widget: the variables, the bindings,
the Hidden settings, the picture, the timer and the thumbs up and down icons.
In short, the design settings that matter here:

1. Target: ESP-IDF (not Arduino).
2. File, then Project settings, then Your own code: turn on
   "My own code: setup and loop hooks".
3. Turn off SD card / file storage, auto-format and USB serial (CDC) in the
   design. ImageKey uses the SD card itself, and Pico FIDO uses the USB port.
4. Do not add the BOOT button (GPIO0) as an input in the design. Pico FIDO reads
   it.
5. Export the project into the lcdwizard-export folder.

You do not copy anything into the export. ImageKey's files are added when you
build, so you can export again whenever you change the design.


## Step 3: Connect the secure chip (M5Stack Unit ID)

Do this with the board unplugged.

| Cable wire | Unit ID | Board pin |
|------------|---------|-----------|
| Red        | VCC     | 3V3       |
| Black      | GND     | GND       |
| Yellow     | SDA     | GPIO4     |
| White      | SCL     | GPIO5     |

Use 3V3, not 5V (the main README, section 5, says why). GPIO4 and GPIO5 are on
the board's side header. Other pins: add -DIMAGEKEY_SE_SDA=n -DIMAGEKEY_SE_SCL=n
when building.

If the chip is missing or wired wrongly, the key does not start and the screen
says "Secure chip not found". Check the wires, then plug the board in again.


## Step 4: Install ESP-IDF 5.5.5

Follow Espressif's install guide for ESP-IDF 5.5.5. In every new terminal, load it:

    . ~/esp/esp-idf/export.sh


## Step 5: Get Pico FIDO and add the ImageKey patches

    cd workspace
    git clone https://github.com/polhenarejos/pico-fido
    cd pico-fido
    git checkout b97372c307cecc9136927cdd7cae133ee8702908
    git submodule update --init --recursive
    git apply ../ImageKey/patches/pico-fido-mldsa.patch
    git apply ../ImageKey/patches/pico-fido.patch
    git -C pico-keys-sdk apply ../ImageKey/patches/pico-keys-sdk.patch

The three patches must go on in this order. The first one adds post-quantum
ML-DSA passkeys to Pico FIDO (the main README, section 10, explains them).


## Step 6: Build

    cd workspace/pico-fido
    idf.py set-target esp32s3
    idf.py -DIMAGEKEY_DIR=$PWD/../ImageKey -DLCDWIZARD_DIR=$PWD/../lcdwizard-export build

Without the secure chip, add -DIMAGEKEY_SE=OFF to the last line.

ML-DSA passkeys are on. The first build downloads mldsa-native (the ML-DSA
code) into pico-keys-sdk/third-party, so it needs the internet once. To build
without ML-DSA, add -DENABLE_PQC=OFF to the last line.

If the build stops with "var_ikState_set was not declared" (or another var_ik
name), that variable is missing or misspelt in the design: see
docs/LCD-WIZARD-SETUP.md, export again and rebuild.

If you change any settings file later, delete the file pico-fido/sdkconfig before
building again.


## Step 7: Flash

1. Hold the BOOT button and plug the board in.
2. Run:

       idf.py -p /dev/ttyACM0 flash

3. Unplug the board and plug it in again. It is now a security key.

The board no longer shows up as a serial port, because the key uses the USB port.
To flash it again later, hold BOOT while you plug it in.


## Step 8: Put in the micro SD card

The owner's pictures are kept on the micro SD card, so the key can hold pictures
for hundreds of accounts.

1. Format the card as FAT32 on your computer. (The card that comes with the board
   usually is already.)
2. Put it in the board's card slot before plugging the key in.
3. Leave it in. The key makes a folder called imagekey on the card.

Things to know:

* Each picture is about 30 KB, so even a small card holds thousands.
* The files are encrypted and sealed with a key only this ImageKey has. Another
  ImageKey, or a computer, can not read them or swap them around.
* If the card is missing, the key still works. Every site shows its own pattern.
* If the key is lost or replaced, put the pictures on again with the extension.
  A new key can not read the old card's files.


## Step 9: Try it

1. Plug the key in. After a few seconds the left panel shows a green thumbs up
   and "Ready".
2. Go to https://webauthn.io, register, then sign in.
3. The middle panel shows "Sign into:", webauthn.io, its picture and the
   countdown. Press BOOT. The right panel shows "Unlocked" and a green thumbs up.
4. Try again and do not press anything: after 60 seconds it shows "Denied" and a
   red thumbs down.
5. To use your own picture for a site, install the browser extension
   (see extension/README.md).


## Security

### What Pico FIDO already does on this chip

* On first start it makes a random master key and stores it in the chip's eFuse
  memory, where it can not be changed.
* Passkeys are stored encrypted with that master key.
* Locking the key with Pico FIDO's tools turns off the debug ports.

### What ImageKey adds

* Every sign-in needs a BOOT press. The key never says yes on its own.
* Every change to the pictures needs a BOOT press too. The key shows the new
  picture and the site name first.
* When a site accepts several algorithms, the key uses the strongest of them:
  ML-DSA-65, ML-DSA-44, P-521, P-384, then P-256. Most sites only accept P-256.
* Post-quantum ML-DSA-44 and ML-DSA-65 passkeys, for sites that ask for them.
  ML-DSA signing needs about 18 KB of stack; the pico-keys-sdk patch gives Pico
  FIDO's two tasks 24 KB more for it. This has been tested on Pico FIDO's
  emulation build, not yet on this board: after flashing, try webauthn.io with
  only ML-DSA chosen under its advanced settings.
* With the M5Stack Unit ID, the master key is mixed with a secret only that
  chip can make, so a copy of the flash and eFuses is not enough to read the
  passkeys.
* Pictures on the SD card are encrypted and sealed (AES-256-GCM) with a key made
  from Pico FIDO's master key. A file that was changed, copied to another site's
  name, or made by another key is refused.
* Optional hardening, turned on with -DIMAGEKEY_SECURE=ON (settings in
  sdkconfig.secure):
    * Secure Boot V2: the chip only runs firmware signed with your key.
    * Flash encryption: copying the flash chip gives nothing readable, including
      the passkeys. (The SD card pictures are always encrypted, with or
      without this.)
    * Secure download mode: the USB download mode can not read the flash.

### What this chip can not do

* The ESP32-S3 still does the FIDO2 signing itself; the Unit ID only guards
  the master key. Running firmware can ask the Unit ID for its secret, so secure
  boot, flash encryption and the disabled debug ports are what stop anyone else
  running code that reads it.
* Physical attacks on the chip, such as voltage glitching, have been shown in
  research on ESP32 chips. ImageKey is not designed to resist those.
* A later improvement: the chip's HMAC hardware could keep the master key where
  even the firmware can not read it. That needs a change to Pico FIDO.

### Turning the hardening on

WARNING: this is permanent. The first start burns settings into the chip that
can never be undone, and the board can never be flashed again afterwards. Only
do this with firmware you have finished testing. Practise on a spare board first.

1. Make a signing key, once, in the workspace folder. Keep a backup copy safe:

       espsecure.py generate_signing_key --version 2 --scheme rsa3072 imagekey_signing_key.pem

2. Build with the hardening on:

       cd pico-fido
       rm -f sdkconfig
       idf.py -DIMAGEKEY_DIR=$PWD/../ImageKey -DLCDWIZARD_DIR=$PWD/../lcdwizard-export -DIMAGEKEY_SECURE=ON build

3. Flash with the commands the build prints at the end.
4. On its first start the key encrypts its flash. This takes about a minute.
   Do not unplug it while it does this.


## Files in this folder

| File                        | What it does                                                         |
|-----------------------------|----------------------------------------------------------------------|
| src/imagekey_esp32.c        | Uses LCD Wizard's hooks: checks the secure chip, mounts the SD card, starts Pico FIDO, runs the screens |
| imagekey_esp32.cmake        | Adds the LCD Wizard export to the Pico FIDO build                     |
| imagekey_esp32_after.cmake  | Adds the ImageKey files to the export's code at build time            |
| sdkconfig.imagekey          | Board settings: 16 MB flash, PSRAM, partition table, long file names  |
| sdkconfig.secure            | Optional hardening (Secure Boot V2, flash encryption)                 |
| partitions.csv              | 3 MB for the program, 4 MB for passkeys and pictures                  |
