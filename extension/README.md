# ImageKey browser extension

The extension lets the owner of an ImageKey put their own picture on the key for a
site, for example a photo of their cat for their bank. Sites without an owner's
picture show their own pattern, made by the key.

Never use a photo of a person, and never a picture of any ID card, bank card or
document. Use a pet, a plant, a place or a favourite object. A key can be lost,
and a stranger should learn nothing personal from it.

It works in Chromium-based browsers: Chrome, Edge, Opera, Vivaldi and Brave.
Firefox can not use it, because Firefox has no WebUSB.


## Install it (until it is in the browser's web store)

1. Open the browser's extensions page (for Chrome: chrome://extensions).
2. Turn on "Developer mode".
3. Press "Load unpacked" and choose this extension folder.
4. Pin the ImageKey icon to the toolbar.


## Use it

1. Go to the site, for example your bank.
2. Press the ImageKey icon. It shows the name of the site.
3. Press "Choose a picture for this site". The ImageKey page opens.
4. Press "Connect" and choose your key in the list.
5. Check the site name. It must be the name your key shows when you sign in.
6. Choose a photo. The page shows how it will look on the key.
7. Press "Put this picture on my key".
8. Look at the key. It shows the new picture and the site name.
   Press BOOT to say yes. If you do nothing for 60 seconds, nothing changes.

"See my pictures" lists the pictures on the key. Each one has a Remove button.
Removing also has to be confirmed with BOOT on the key.


## Why the key asks before every change

The key only shows a picture you have approved on the key itself. If harmful
software on the computer tried to put a familiar picture on a fake site, the key
would show you that fake site's name and wait for BOOT. Nothing changes unless you
press it.


## How many pictures

* On the ESP32-S3-LCD-1.47, pictures go on the key's micro SD card: as many as
  the card holds (about 30 KB each).
* On boards without an SD card, the key holds 16.

## How it talks to the key

* Pico FIDO has a WebUSB interface (USB class 0xFF) that carries smart-card
  messages (CCID). The browser's USB chooser shows the key.
* Inside those messages go short commands (APDUs) for the ImageKey application in
  the firmware. They are listed in the main README.
* Pictures are sent in the key's colours: 252 colours, one byte per pixel, with
  dithering so photos still look natural.
* The extension needs only the "activeTab" permission, to read the name of the site
  you are on when you press its icon.

Note: the WebUSB interface is only there while Pico FIDO's OATH or OTP application
is switched on. Both are on unless you turn them off when building.


## Files

| File             | What it does                                                    |
|------------------|-----------------------------------------------------------------|
| manifest.json    | The extension's settings                                         |
| popup.html/.js   | The small window from the toolbar icon                           |
| page.html/.js    | The ImageKey page: connect, choose a photo, send, remove         |
| imagekey-usb.js  | Talks to the key over WebUSB                                      |
| dither.js        | Turns a photo into the key's 252 colours                          |
| style.css        | Large, high-contrast look                                         |

The test in tools/test_extension.mjs checks the colours and the USB messages
without a browser or a key: run "node test_extension.mjs" in the tools folder.
