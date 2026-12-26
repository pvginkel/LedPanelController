# LedPanelController: the display firmware

The firmware for an ESP32-S3 that drives a chain of WS2812B panels. It does six things: it shows
the screen published to one retained MQTT topic, sets its brightness by the room's light, keeps
within the supply's current, publishes the lux to Home Assistant, takes its configuration and its
updates from IoT Support, and, when the configuration enables them, now and then plays an easter
egg, a short animation, over the screen. No other effects or animation, no web interface; no API
but the topic. It knows nothing of whoever publishes the screen.

It is built on the operator's esp-libs: an `Application` deriving from esp-mdm's `ApplicationBase`
(IoT Support, OTA, coredumps, the log sink), esp-mqtt-support for MQTT and Home Assistant's
discovery, esp-sensor-support's `LDR` for the lux, and `espressif/led_strip` over RMT for the
panels. Its shape follows ToiletAutomation's.

## The hardware

- **The board**: the GestureDevice's board, a Waveshare ESP32-S3-Tiny (ESP32-S3FH4R2: 4 MB flash,
  2 MB quad PSRAM), repurposed. Its own RGB LED is left alone. The pins are in
  `main/board/BoardConfig.h`.
- **LED data on GPIO 12**, through about 330 Ω to the first panel's DIN. RMT, with DMA, so that a
  long chain's transmission does not hang on refill interrupts that Wi-Fi's interrupts delay.
- **The LDR on GPIO 1** (ADC1), wired as the GestureDevice's: from 3.3 V to the pin, 20 kΩ from the
  pin to ground, a capacitor on the pin. Converted with the GestureDevice's constants: 25 kΩ at
  10 lux, γ 0.75. It reports the mean of a second's samples. It should see the room, not the
  panels.
- **The panels**: 8x8 WS2812B. The bench panel's pitch, measured from one LED's centre to the
  next: 8.03 mm across, 8.5 mm down.
- **Power**: 5 V 1 A into the panels' supply and the board's 5 V pin, about 1000 µF across the
  panels' supply.

At boot, before the network, the firmware blanks the strip (480 LEDs, the longest chain a layout
describes): a WS2812B keeps its last frame through a restart of the ESP32.

## The screen topic

```
led_panel_controller/<device_id>/screen
```

`<device_id>` is esp-mqtt-support's, `0x` and the Wi-Fi MAC in hex. The firmware logs the topic at
boot: `Application: Screen topic: led_panel_controller/0x…/screen`. Publishers retain it, so a
restart finds the last screen.

```json
{"width": 8, "height": 8, "pixels": "1FBD59FF1FBD5966…"}
```

- `pixels` has eight hex digits per pixel, either case, row by row from the top left: red, green,
  blue, and a brightness from 0 to 255 that scales the three.
- `width` and `height` must be the layout's screen size.
- An **empty payload blanks** the screen.
- Anything else is **ignored**, the previous screen stays, and one warning says why, for example
  `Screen ignored: it is 16x8, where the layout's screen is 8x8` or
  `Screen ignored: pixels has 'G' at character 11 (pixel 1), not a hex digit`.
- The first screen after boot is logged at INFO; later ones are only counted, for `status`.

**The size bound.** A screen has at most **480 pixels**. esp-mqtt-support takes MQTT packets of at
most 4096 bytes and no message in chunks. 480 pixels are 3840 hex digits, which leaves 256 bytes
for the rest of the packet: the fixed header (3), the topic and its length (44), the publisher's
MQTT 5 properties (tens of bytes) and the JSON around the hex (about 40). Four 8x8 panels are 256
pixels, 2048 hex digits. A larger screen needs esp-mqtt-support's limit raised.

A payload over the limit never reaches the firmware's log: the device announces 4096 as its MQTT 5
maximum packet size, and a broker that honours it drops the message for this subscriber silently.
Should a broker send it anyway, esp-mqtt would hand it over in chunks, and esp-mqtt-support's
`handle_data` aborts on a chunk.

## The configuration

IoT Support's device configuration, top level, beside the base class's own fields. Every field is
optional. A field that is missing takes its default; one of the wrong type or out of range takes
its default too, with a warning that names it, such as
`Device configuration: currentBudgetMa is 99, out of its range 100 to 10000; taking the default 600`.
The device reads its configuration at boot, and a change saved in IoT Support restarts it.

| Field | Type and range | Default |
|---|---|---|
| `layout` | object, below | one 8x8 panel |
| `luxSensor` | bool | `true` |
| `brightnessCurve` | array of `{"lux": > 0, "factor": 0–1}`, at least one, no two at the same lux | `[{"lux": 1, "factor": 0.15}, {"lux": 100, "factor": 0.35}, {"lux": 1000, "factor": 0.6}]` |
| `brightnessSmoothingSeconds` | number 0–300 | `10` |
| `fixedBrightness` | number 0–1 | `0.4` |
| `currentBudgetMa` | integer 100–10000 | `600` |
| `easterEggs` | object, below | off |

**The layout and the curve are taken whole or not at all.** One refused part, a panel's rotation or
a point's lux, and the whole of it takes its default, with one warning: half a layout lights the
wrong LEDs. A point has no default lux or factor, so a point without either is refused.

### The layout

| Field | Type and range | Default |
|---|---|---|
| `panelWidth`, `panelHeight` | integer 1–64 | `8`, `8` |
| `panelsAcross`, `panelsDown` | integer ≥ 1 (the firmware refuses over 480) | `1`, `1` |
| `panels` | array, in the chain's order | `[{"column": 0, "row": 0, "rotation": 0, "serpentine": false}]` |
| `panels[].column`, `panels[].row` | integer ≥ 0 (the firmware refuses over 479) | `0` |
| `panels[].rotation` | 0, 90, 180 or 270, clockwise | `0` |
| `panels[].serpentine` | bool | `false` |

In a panel's own frame, at rotation 0, LED 0 is the top-left and the rows run left to right; with
`serpentine`, every second row runs back. `rotation` is how far the panel is turned clockwise as
mounted: at 90, its LED 0 is at the top-right and its rows run down the screen. The screen is the
grid's pixels, `panelsAcross × panelWidth` by `panelsDown × panelHeight`.

A layout is valid when the panels number `panelsAcross × panelsDown`, each cell of the grid has
exactly one, only square panels are turned by 90 or 270, and the screen has at most 480 pixels.
Otherwise it falls back to one 8x8 panel, with a warning such as
`Device configuration: layout has 3 panels, where 2 across by 2 down need 4; taking the default
layout, one 8x8 panel`.

Four panels in a square, the chain along the top and back along the bottom upside down:

```json
{
  "layout": {
    "panelsAcross": 2, "panelsDown": 2,
    "panels": [
      {"column": 0, "row": 0, "rotation": 0},
      {"column": 1, "row": 0, "rotation": 0},
      {"column": 1, "row": 1, "rotation": 180},
      {"column": 0, "row": 1, "rotation": 180}
    ]
  }
}
```

`pattern orientation` on the console checks a layout by eye.

### The easter eggs

| Field | Type and range | Default |
|---|---|---|
| `enabled` | bool | `false` |
| `durationSeconds` | number 1–3600: how long one play lasts | `30` |
| `intervalStartMinutes`, `intervalEndMinutes` | number 1–1440, fractions too, the end not below the start | `20`, `30` |
| `sets` | array of set names: `christmas`, `winter`, `stories` | `[]` |

Unlike the layout, the easter eggs are taken field by field: a refused field takes its default and
the others stay. An `easterEggs` that is not an object takes the defaults. The interval's two ends
are a pair: when the end is below the start, both take their defaults, with one warning, such as
`Device configuration: easterEggs.intervalEndMinutes is 10, below intervalStartMinutes 15; taking
the defaults 20 and 30`. A start alone above 30 meets the default end, so it needs an end beside it.
In `sets`, an item that is not a string, or not a known set, or a set named a second time, is
skipped with a warning, such as `Device configuration: easterEggs.sets[0] is "easter", not a known
set; skipping it`, and the rest are kept; a `sets` that is not an array is `[]`.

```json
{
  "easterEggs": {
    "enabled": true, "sets": ["christmas", "winter", "stories"],
    "durationSeconds": 30, "intervalStartMinutes": 20, "intervalEndMinutes": 30
  }
}
```

## The brightness

Each frame, on the app task:

1. **The room's factor.** With the sensor, the curve's factor at the lux: interpolated over the
   logarithm of the lux between the points around it, flat beyond both ends. The LDR reads 0 in
   the dark, and 0 or less takes the first point; so does the time before the first reading. The
   curve's highest point is the brightest the device gets. Without the sensor, `fixedBrightness`.
2. **The smoothing.** The applied factor follows the curve's, the target, by an exponential
   smoothing with `brightnessSmoothingSeconds` as its time constant, stepped 20 times a second on
   the time that passed: 63 % of the way after one time constant, 95 % after three. A passing
   shadow barely moves it. The first reading is taken at once. 0 takes every reading at once.
3. **The gamma.** Each channel `c` of a pixel with brightness `a` becomes
   `c × (a / 255 × factor)^2.2`, rounded. The gamma is on the brightness, so half looks half as
   bright, and a colour stays the colour published. At the default curve's darkest, 0.15, a full
   channel is 4 and a channel under 33 rounds to nothing.
4. **The current cap**, below.
5. **The chain.** Each pixel goes to its LED through the layout.
6. The frame goes to the strip only when its LEDs changed.

What is published means the same whatever the room; only the device's log shows the factor.

### The current cap

The frame's current is estimated as 1.1 mA idle for every LED of the chain, plus 8 mA for each
channel at full, pro rata: 64 LEDs at full white are 1.54 A and 70 mA idle. Both are measured on the
bench's 8x8 panel, the channel's 7.6 mA rounded up so that the estimate errs high. When the estimate
passes `currentBudgetMa`, every channel is scaled alike, and rounded down, so that the channels'
part fits the budget less the idle part. It guards the supply, not the look: a frame with a few lit
pixels stays within the budget and keeps their full brightness. A chain whose idle draw alone passes
the budget shows nothing.

The cap logs when it starts to act and once a minute while it keeps acting, no sooner than 5 s
apart: `Application: Current cap: the frame's 1606 mA pass the 600 mA budget, so its channels are
scaled by 0.345, to 594 mA`.

## The calibration log line

For the agent that calibrates the curve from the log in Elasticsearch, a stable INFO line:

```
Application: Brightness: lux 123.4, target 0.412, applied 0.398
```

`lux` is the LDR's last reading, `target` the curve's factor at it, `applied` the smoothed factor the
frame uses. Before the first reading, or without the sensor, `lux none`, with the reason in
parentheses at the line's end. The line goes out at boot, once a minute, and on a meaningful change:
the lux 10 % and at least 1 lx from the last line's, or either factor 0.01 from it, no sooner than
5 s after the last line. The LDR's own line for each reading is turned down to WARN, so the
log sink is not flooded.

## The easter eggs

Short animations that now and then play over the published screen, by set:

| Set | Animation | Frames |
|---|---|---|
| `christmas` | `booty-shake`: a stick-figure Santa swinging his hips | 8 |
| `christmas` | `santa-head`: a Santa head swaying and bobbing | 4 |
| `winter` | `snowman`: snow piles up into a snowman, who melts in the sun | 30 |
| `stories` | `cat`: a cat walks in, sits down for a while and walks out | 30 |
| `stories` | `mouse`: a small mouse eats a piece of cheese and dashes off | 30 |
| `stories` | `fish`: a clownfish swims in, blows a bubble and swims out | 30 |
| `stories` | `ghost`: a ghost fades in, looks around, says boo and fades out | 31 |

**The art** is `docs/easter-eggs.md` for the `christmas` set and `docs/easter-eggs-winter-stories.md`
for the other two, made in the simulator, `assets/LED panel 8x8.html`: each frame an 8x8 grid of
palette keys, `.` an LED fully off. `main/eggs/Animations.cpp` holds the grids themselves as
strings, and the palette by key; a host test reads the docs and holds every frame to its grid, key
for key. Each frame shows for 200 ms, a constant per animation such as
`SNOWMAN_FRAME_MS`; the frames play in order and wrap from the last to the first. The empty and the
repeated frames are the stories' pauses. A story is 6 s long, 6.2 s for the ghost's.

**On the screen**, each axis is placed on its own: on a screen at least 8 along it, the art is
centred, `(size − 8) / 2` rounded down from the start; on a smaller one it starts at 0 and is
cropped. The pixels around it are off. A pixel of the art is its palette colour at brightness 255,
and the frame renders like any screen: the room's factor, the gamma, the current cap and the chain.
No colour is corrected for the LEDs; the palette is the docs'. At the default curve's darkest, 0.15,
the darker channels round away: boot brown is 2, 1, 0, skin 4, 3, 2, and the ghost's faintest white
0, 0, 1. At the default budget, the current cap acts on the ghost's boo above a factor of 0.71 and on
the snowman at his whitest above 0.76, both over the default curve's top, 0.6.

**The schedule.** With `enabled` and an animation in the enabled sets, the first play is planned a
uniformly random time between `intervalStartMinutes` and `intervalEndMinutes` after the
configuration loads, and each next one as far after the end of the play before. A play shows an
animation chosen at random from the enabled sets', never the one of the play before while there is
another, loops it, and ends when `durationSeconds` are up, mid-loop or not. The random source is
`esp_random()`.

**The buttons.** Each animation has a button in Home Assistant (below). A press plays its animation
from now for `durationSeconds`, whether or not the eggs are enabled and its set is in `sets`. It
takes the place of the egg that plays, the console's too, or of the planned one, and gets its full
duration, also when the same button is pressed again. At its end the schedule plans its next play,
as after any play.

**What shows.** The console's pattern, over an easter egg, over the published screen. While an egg
plays, the screens that come on the topic are kept and counted as ever, and the latest shows when
it ends. Under a pattern, the egg's time runs on, and whatever frame is due shows when the pattern
goes. The egg command's play (below) takes the place of the scheduled one. The app task steps at
each frame's time as well as every 50 ms, so a frame shows within a loop's pass, 10 ms, of its
time, and the wrap is a frame like any other. A frame goes to the strip in one transmission.

**The log**, at INFO:

```
Application: Easter eggs: enabled true, durationSeconds 30, intervalStartMinutes 20, intervalEndMinutes 30, sets christmas; the next plays in 24.6 min
Application: Easter egg: santa-head, of the christmas set, for 30 s
Application: Easter egg: santa-head ended; the next plays in 21.3 min
Application: Easter egg: booty-shake, of the christmas set, from the console, until egg off
Application: Easter egg: booty-shake ended, by egg off from the console; the next plays in 27.0 min
Application: Easter egg: snowman, from its button in Home Assistant
Application: Easter egg: snowman, of the winter set, for 30 s
```

The first goes out at boot, after the configuration's line, at WARN when the eggs are enabled with
nothing to play, an empty `sets` for one: `…, sets none; none is planned: the enabled sets hold no
animation`.

## Home Assistant

Through esp-mqtt-support's discovery, on the device's retained state topic, its availability from
the last will:

- **Illuminance**, only with `luxSensor`: device class `illuminance`, `lx`, state class
  `measurement`, from the state's `{"lux": 12.3}`, to a tenth of a lux; `null` before the first
  reading. It goes out at do_ready, and on a change of 5 % of the last published lux and at least
  1 lx, no sooner than 5 s after the last.
- **Restart**, a button.
- **Booty shake**, **Santa head**, **Snowman**, **Cat**, **Mouse**, **Fish** and **Ghost**, a button
  for each animation the firmware has, which plays it ("The easter eggs"). The label and the object
  id, `egg_santa_head`, come from the animation's name, so a new animation brings its button.

Nothing else. Without the sensor, esp-mqtt-support prunes the Illuminance an earlier boot published.

## The console

USB-Serial-JTAG, the board's USB-C, prompt `panel> `. The bench drives it.

- `status`: the layout and its panels, the screen topic, the screens received since boot, the
  pattern and the easter egg, the lux, the target and applied factor, and the last frame's
  estimated current, budget and cap scale.
- `pattern <orientation|white|off>`: a pattern over the published screen and any easter egg, until
  `pattern off`. `orientation` lights the top-left pixel red, the rest of the top row green fading
  to the right, and the rest of the left column blue fading down, so a panel's rotation and place
  read off it.
  `white` is full white at brightness 255, through the factor and the cap, to exercise the cap.
  Each prints `status` after.
- `egg [<animation>|off]`: `egg booty-shake`, `egg snowman` and so on play the animation now, looping
  until `egg off`, whatever the configuration says, in the place of a scheduled play; a pattern
  still holds over it. A button pressed in Home Assistant takes its place. `egg off` ends whatever
  egg plays, the console's, a button's or the schedule's, and the schedule plans its next play from
  then. `egg` alone prints the animations by set, the configuration, and what plays or when the next
  play is. A play or an `off` prints the egg's line after. The bench looks at the colours this way,
  without waiting for the schedule.
- `version`, `heap`, `help`.

## The code

- `main/Application.{h,cpp}`: the app on esp-mdm, its own task with an 8 KB stack running
  `process()`. It is the only task that touches the app's state; the MQTT client, the LDR and the
  console hand it closures through `get_queue()`.
- `main/Console.{h,cpp}`, `main/board/` (the pins, the strip).
- The pure logic, standard C++ only, under the host tests in `test/` (GoogleTest; the test build's
  configure fails on any other include): `main/config/` (the configuration and the value
  abstraction the Application adapts cJSON to), `main/display/` (the layout and its pixel-to-LED
  map, the screen payload, the renderer with the gamma and the cap, the patterns),
  `main/brightness/` (the curve, the smoother, and the gates on the log line and Home Assistant),
  and `main/eggs/` (the easter eggs' art and palette, a frame's place on the screen, and the
  schedule).

The gates, from the repository: `kc project build` (`idf.py build`; it fails when the image passes
1.75 MiB), `kc project test` (the build, then the host tests), `kc project lint` (clang-format over
`main/` and `test/`). A push to `main` builds and releases through Jenkins, Firmware/LedPanelController.
