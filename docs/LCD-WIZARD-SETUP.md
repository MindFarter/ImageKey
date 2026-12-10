# Setting up the ImageKeyUI design in LCD Wizard

ImageKey version 0.0.5

This guide sets up the ImageKeyUI design so that it works with the ImageKey
firmware. Follow it in order. Every name in it must be typed exactly as shown,
capital letters included, because the firmware looks for these names.

LCD Wizard's own pages for the parts used here:

* Widgets: https://lcdwizard.com/docs/widgets
* Variables and bindings: https://lcdwizard.com/docs/data
* Timer: https://lcdwizard.com/docs/widget-timer
* Image: https://lcdwizard.com/docs/widget-image
* Label: https://lcdwizard.com/docs/widget-label


## Contents

1. How the design and the firmware work together
2. The design settings to change first
3. The widgets and their names
4. Make the seven variables
5. Panel1 (left): "Ready"
6. Panel3 (middle): the site, the picture and the countdown
7. Panel2 (right): "Unlocked" or "Denied"
8. Check every screen in Preview
9. Export and build
10. If something does not show


## 1. How the design and the firmware work together

The firmware never moves, shows or hides widgets itself. It only writes seven
LCD Wizard variables. The design's bindings turn those variables into what is on
the screen. The one exception is the site picture, which the firmware draws
straight into the Image_brot widget, because a picture made on the key can not
come through a variable.

| Variable  | Type    | Length | The firmware writes                                      |
|-----------|---------|--------|----------------------------------------------------------|
| ikState   | Integer | -      | What the key is doing: see the table below               |
| ikAsking  | Boolean | -      | On while a site is waiting for the button, off otherwise |
| ikSeconds | Integer | -      | Seconds left to press the button: 60, 59, 58 ... 0       |
| ikAction  | Text    | 48     | "Sign into:", or "New picture for" / "Remove picture for" when the extension changes a picture |
| ikSite    | Text    | 64     | The site asking, for example "github.com"                |
| ikStatus  | Text    | 48     | "Ready", or "Secure chip not found"                      |
| ikResult  | Text    | 48     | "Unlocked" or "Denied"                                   |

The values of ikState:

| ikState | Means                                                                  | Left panel        | Middle panel | Right panel             |
|---------|------------------------------------------------------------------------|-------------------|--------------|-------------------------|
| 0       | Starting: powered, but the computer has not set the key up yet         | "ImageKey" only   | hidden       | hidden                  |
| 1       | Ready: the computer has set the key up                                 | thumbs up, Ready  | hidden       | hidden                  |
| 2       | A site is asking                                                       | thumbs up, Ready  | shown        | hidden                  |
| 3       | Approved: the button was pressed                                       | thumbs up, Ready  | hidden       | thumbs up, "Unlocked"   |
| 4       | Denied: 60 seconds passed, or the site gave up                         | thumbs up, Ready  | hidden       | thumbs down, "Denied"   |
| 5       | The secure chip (M5Stack Unit ID) is missing or not answering          | "Secure chip not found" | hidden | hidden                |

States 3 and 4 last three seconds, then the key goes back to 1.

How the firmware writes them: imagekey_board.cpp calls the functions LCD Wizard
makes for each variable, var_ikState_set(), var_ikAsking_set() and so on (they
are listed in the export's app_logic.h). LCD Wizard checks the variables and
updates the bindings every 100 ms, so the screen follows within a tenth of a
second.

Two things the key can not do, so the design should not promise them:

* It can not see web pages, so it can not know that a login page is open.
  "Ready" means the computer has set up the key over USB. The middle panel
  appears when a site actually asks for the key.
* It can not open the browser extension. Browsers do not allow that, and the
  extension is only needed for adding pictures, never for signing in.


## 2. The design settings to change first

Open the design and change these before anything else. Each one stops the build
or the key from working if it is left as it is.

| Setting                         | Set it to                      | Why                                                       |
|---------------------------------|--------------------------------|-----------------------------------------------------------|
| Target / toolchain              | ESP-IDF                        | ImageKey is built with ESP-IDF; the Arduino export can not be used |
| SD card / file storage          | Off                            | ImageKey mounts the SD card itself for the owner's pictures |
| Auto-format the SD card         | Off                            | Formatting would erase the owner's pictures              |
| USB serial (CDC)                | Off                            | Pico FIDO uses the USB port to be the security key        |
| Digital input BOOTButton (GPIO0)| Delete it                      | Pico FIDO reads the BOOT button itself                    |
| Your own code: setup and loop hooks | On                         | ImageKey runs from these hooks                            |
| Wi-Fi, Bluetooth                | Off                            | Not used; they would only take memory                     |

"Your own code" is under File, then Project settings, then Your own code.


## 3. The widgets and their names

The firmware and the bindings find widgets by their Inspector name. The design
should have exactly this (other widgets can be added, but these names must stay):

    Screen1
        Panel1                 left
            Icon_ok1           green thumbs up
            ImageKey           label "ImageKey" (always shown)
            Label_ready        "Ready"
        Panel3                 middle
            Label_signin       "Sign into:"
            Label_URL          the site name
            Image_brot         the site picture
            Timer1             the countdown
            Bar1               the countdown bar
            Label_press        "Press Button to say YES"
        Panel2                 right
            LabelUnlocked      "Unlocked" or "Denied"
            Icon_ok2           green thumbs up
            Icon_fail          red thumbs down

Only one name is used by the firmware's code: Image_brot. If it is spelt
differently, the build stops with "ui_Image_brot was not declared".

The order of the widgets inside Panel3 is up to you. The suggested order from
top to bottom is: Label_signin, Label_URL, Image_brot, Timer1, Bar1, Label_press.

Leave "Hidden" unticked in the Inspector for every widget in this guide. The
bindings set Hidden themselves within a tenth of a second of starting, and
unticked widgets are easier to see while you edit.


## 4. Make the seven variables

On the Data tab, add these variables. For every one of them set Source to
"(set by events only)". That Source is for a variable that your own code writes
with `var_NAME_set()` (NAME is the variable's name), which is what ImageKey does.

| Name      | Type    | Text length | Start value |
|-----------|---------|-------------|-------------|
| ikState   | Integer | -           | 0           |
| ikAsking  | Boolean | -           | off (0)     |
| ikSeconds | Integer | -           | 60          |
| ikAction  | Text    | 48          | Sign into:  |
| ikSite    | Text    | 64          | (empty)     |
| ikStatus  | Text    | 48          | Ready       |
| ikResult  | Text    | 48          | Unlocked    |

Check:

* The names start with a small "ik" and have no spaces. LCD Wizard turns a
  name into a function name (ikState becomes var_ikState_set), so a space or a
  different capital letter gives a different function, and the build stops with
  "var_ikState_set was not declared".
* ikSite must be 64 long, not the default 48. Site names can be long.
* The start values only matter in the editor and Preview; the firmware sets
  every variable as soon as it starts.


## 5. Panel1 (left): "Ready"

### Icon_ok1 (green thumbs up)

Shown in every state except 0 (starting) and 5 (no secure chip).

* Pick the thumbs up icon and make it green, as it is now.
* Add a binding:
    * Variable: ikState
    * Drives: Hidden
    * Formula: `raw == 0 || raw == 5`

### ImageKey (label)

No binding. It is always shown, so the screen is never blank while the key is
starting.

### Label_ready

Shows "Ready", or "Secure chip not found" in state 5. Hidden in state 0.

* Label mode: Wrap (so "Secure chip not found" fits on two lines).
* Add a binding for the words:
    * Variable: ikStatus
    * Drives: Text
    * (Text variables are shown whole; no format is needed.)
* Add a second binding for showing and hiding:
    * Variable: ikState
    * Drives: Hidden
    * Formula: `raw == 0`


## 6. Panel3 (middle): the site, the picture and the countdown

### Panel3 itself: shown only while a site is asking

Binding the panel hides or shows everything inside it at once, so the six
widgets inside need no Hidden binding of their own.

* Add a binding to Panel3:
    * Variable: ikAsking
    * Drives: Hidden
    * Formula: `!raw`

(ikAsking is on while a site waits for the button, so !raw is true, and the
panel hidden, the rest of the time.)

### Label_signin: "Sign into:"

* Add a binding:
    * Variable: ikAction
    * Drives: Text

It normally says "Sign into:". When the browser extension is adding a picture,
the key shows "New picture for" or "Remove picture for" here instead, so the owner knows what the button
press will do. With no binding, the label would always say "Sign into:", which
would be wrong at those times.

### Label_URL: the site name, scrolling when long

* Label mode: Scroll circular. Long names such as accounts.example-bank.co.uk
  then move along slowly and come round again, so the whole name can be read.
* Width: a fixed number, the width of the panel less a little (for example 150).
  Do not use "fit": a label sized to fit its text never scrolls.
* Height: one line of text.
* Text alignment: centre.
* Add a binding:
    * Variable: ikSite
    * Drives: Text

### Image_brot: the site picture

This is the one widget the firmware draws into itself. When a site asks, the key
works out the site's Mandelbrot picture from the SHA-256 of its name (or loads
the owner's own picture for that site) and puts it straight into Image_brot.

For the picture to appear, all of these must be true:

1. The Inspector name is exactly Image_brot.
2. Source: "A picture". Choose any small asset as the starting picture (the
   placeholder you have now is fine). The firmware replaces it as the key starts,
   so the asset is never seen on the key.
3. Size: 100 x 100. The firmware's picture is exactly 100 x 100 pixels.
   (LCD Wizard sets the size to the asset's size when you choose an asset, so
   set it back to 100 x 100 after choosing one.)
4. Scale: 256. 256 means 100%. The design had 200, which would draw the
   picture at 78% and leave a gap; 512 would draw it at double size and cut it
   off.
5. Rotation: 0. Pivot X and Y: 0. Inner Align: Default.
6. No binding on Image_brot, no "From a formula" source, and no event that uses
   Set Property on it. Any of those would put LCD Wizard's picture back over the
   site picture.
7. Do not bind Hidden on Image_brot. It is shown and hidden with Panel3. For
   key actions with no site (resetting the key), the firmware hides the picture
   itself.

What the firmware does with it, for reference (src/imagekey_ui.c):

* At start: lv_image_set_src(ui_Image_brot, ...) points the widget at the key's
  own 100 x 100 picture memory. The widget's size, scale and place from the
  design are kept.
* When a site asks: it fills that memory with the site's picture, a few rows at
  a time so the USB connection keeps running, and redraws the widget. The
  picture appears in well under a second.

If the build used a different picture size (IMAGEKEY_PIC_SIZE), Image_brot must
be that size instead. The ESP32 build sets 100.

### Timer1: the countdown in numbers

The LCD Wizard Timer counts by itself. These settings make it start when the
site asks, count down from the key's own number of seconds, and stop when the
answer is in.

| Timer1 setting                    | Set it to                    |
|-----------------------------------|------------------------------|
| It                                | Counts down to nothing       |
| Counts down from                  | 60                           |
| Or from a variable                | ikSeconds                    |
| Shows                             | Seconds (shows 60, 59 ... 0), or Minutes and seconds (01:00 ... 00:00) |
| It runs                           | While a variable is on       |
| While                             | ikAsking                     |
| Held while                        | (none)                       |
| From the beginning each time      | On                           |
| Running when the design starts    | Off                          |
| Label mode                        | Clip                         |

How it stays in step with the key:

* The firmware sets ikSeconds to 60 first, then turns ikAsking on. The Timer
  reads ikSeconds when it starts from the beginning, so it always starts from the
  key's real time limit.
* It runs only while ikAsking is on. When the button is pressed, or time runs
  out, the firmware turns ikAsking off, so the Timer stops and Panel3 hides.
* "From the beginning each time" makes the next site start again from 60.
* Do not add a Finished event that does anything. The key itself decides when
  time is up, and says no; the Timer only shows it.

### Bar1: the countdown bar

* Range: minimum 0, maximum 60 (as the design has now).
* Start value: 60.
* Add a binding:
    * Variable: ikSeconds
    * Drives: Value
    * Formula: `raw`

The firmware lowers ikSeconds once a second, so the bar shrinks from full to
empty over the 60 seconds.

### Label_press: "Press Button to say YES"

No binding. Its text stays as it is. It is shown with Panel3.


## 7. Panel2 (right): "Unlocked" or "Denied"

### Panel2 itself: shown only for the answer

* Add a binding:
    * Variable: ikState
    * Drives: Hidden
    * Formula: `raw != 3 && raw != 4`

### LabelUnlocked

* Add a binding:
    * Variable: ikResult
    * Drives: Text

The firmware sets ikResult to "Unlocked" after the button is pressed and to
"Denied" when time runs out, so the one label serves both.

(Optional: make "Denied" red by adding a second binding: Variable ikState,
Drives Text colour, Formula raw == 4 ? 0xE53935 : 0x43A047.)

### Icon_ok2 (green thumbs up)

* Add a binding:
    * Variable: ikState
    * Drives: Hidden
    * Formula: `raw != 3`

### Icon_fail (red thumbs down)

* Add a binding:
    * Variable: ikState
    * Drives: Hidden
    * Formula: `raw != 4`

Icon_ok2 and Icon_fail can sit on top of each other in the same place: only one
of them is ever shown.


## 8. Check every screen in Preview

In Preview you can change variable values by hand (Preview data). Set these and
check each screen before exporting:

| Set these in Preview data                                         | You should see                                                     |
|-------------------------------------------------------------------|--------------------------------------------------------------------|
| ikState 0, ikAsking off                                           | Only "ImageKey" on the left. Middle and right empty                 |
| ikState 1, ikAsking off, ikStatus Ready                           | Green thumbs up and "Ready" on the left                             |
| ikState 2, ikSeconds 60, ikAsking on, ikSite accounts.example-bank.co.uk | Middle panel: "Sign into:", the name scrolling, the picture box, Timer1 counting down from 60, Bar1 full, "Press Button to say YES" |
| ikSeconds 30 (still asking)                                       | Bar1 half full (Timer1 keeps its own count in Preview)              |
| ikState 3, ikAsking off, ikResult Unlocked                        | Middle panel gone. Right: green thumbs up and "Unlocked"            |
| ikState 4, ikAsking off, ikResult Denied                          | Right: red thumbs down and "Denied"                                  |
| ikState 5, ikAsking off, ikStatus Secure chip not found           | Left: "Secure chip not found" with no thumbs up                     |

In Preview, Image_brot shows the placeholder asset. The site picture only
appears on the key, because the key makes it.


## 9. Export and build

1. Export with the ESP-IDF target into the lcdwizard-export folder.
2. Nothing from ImageKey has to be copied into the export. The build adds
   ImageKey's files (including imagekey_board.cpp, which writes the variables).
3. Build as described in esp32/README.md, Step 6.

Re-export whenever the design changes, then build again. If you add, remove or
rename a variable, delete pico-fido/build first so the new app_logic.h is used.


## 10. If something does not show

| What you see                                    | Check                                                                 |
|-------------------------------------------------|-----------------------------------------------------------------------|
| Build stops: "var_ikXxx_set was not declared"   | That variable is missing or spelt differently (section 4)              |
| Build stops: "ui_Image_brot was not declared"   | The Image's Inspector name is not exactly Image_brot                   |
| Build stops: "app_logic.h: No such file"        | The design has no variables yet, so LCD Wizard did not write app_logic files. Add the variables and export again |
| Everything shows at once, all the time          | The Hidden bindings are missing, or bound to the wrong variable        |
| "Ready" never appears                           | The computer has not set the key up: try another USB port, without a hub. Check the design has USB serial (CDC) off |
| Middle panel appears but the picture box is empty or shows the placeholder | Image_brot has a binding, a formula source or a Set Property event (section 6, point 6) |
| Picture is smaller than its box or cut off       | Image_brot Scale is not 256, or its size is not 100 x 100              |
| Site name is cut off instead of scrolling        | Label_URL is not Scroll circular, or its width is "fit"                |
| Timer1 does not move                             | "It runs" is not "While a variable is on" with ikAsking                |
| Timer1 starts from the wrong number              | "Or from a variable" is not ikSeconds                                  |
| Bar1 does not move                               | Bar1 range is not 0 to 60, or its Value binding is not ikSeconds       |
| "Secure chip not found"                          | The M5Stack Unit ID is unplugged or wired wrongly (esp32/README.md, Step 3), or the build should use -DIMAGEKEY_SE=OFF |
| Both thumbs show on the right                    | Icon_ok2 and Icon_fail have the same formula; one must be raw != 3, the other raw != 4 |
