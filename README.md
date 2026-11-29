# xmas-tree

Animated lights for a Christmas tree decorated with Star Wars ships: a WS2811 LED string driven
by an Arduino UNO R4 WiFi, with laser-battle effects. Built with
[PlatformIO](https://platformio.org/) and
[Adafruit NeoPixel](https://github.com/adafruit/Adafruit_NeoPixel).

## Hardware

- Arduino UNO R4 WiFi
- WS2811 LED string or strip (5 V or 12 V)
- Power supply matching the strip voltage (do not power the strip from the Arduino)
- 220–470 Ω resistor (330 Ω typical) in series with the data line
- ~1000 µF capacitor across the strip power input

```
UNO R4  D7  ──[330 Ω]──────────►  DIN  (first pixel)
UNO R4  GND ───────────────────►  GND  ◄── PSU −
                                  +V   ◄── PSU +     (1000 µF between +V and GND)
```

- Put the resistor at the strip end of the data wire, close to the first pixel, and keep the
  wire short.
- The Arduino and the strip power supply must share GND.
- Power the strip before or together with the Arduino: never send data to an unpowered strip,
  it can damage the first pixel.
- The UNO R4 uses 5 V logic, so no level shifter is needed.

## Build and upload

Install PlatformIO (CLI or the VS Code extension), connect the board over USB and run:

```sh
pio run               # build
pio run -t upload     # build and flash
```

## First boot: calibrate the strip

On power-up the whole strip shows **red, green, blue** (1 s each), then the selected program
starts. Use it to check your strip settings in `src/main.cpp`:

- Colours appear in a different order → change the colour order in `PIXEL_TYPE`
  (`NEO_RGB`, `NEO_GRB`, `NEO_BRG`, ...). WS2811 strings vary between makers.
- Pixels at the end stay dark, or the count looks wrong → set `NUM_LEDS` to the number of
  addressable pixels. On 12 V WS2811 strips one chip often drives 3 LEDs, so count chips, not
  LEDs.

## Programs

| Program | File | Effect | FPS |
|---|---|---|---|
| `duel` (default) | `src/programs/duel.cpp` | A blue laser crosses the whole strip in 1 s, a red one comes back; the cycle repeats. Random white explosions burst at a point and flash the whole strip white. | 25 |
| `battle` | `src/programs/battle.cpp` | Red (imperial) and blue (rebel) lasers fire from random points in both directions; random white explosions. | 5 |
| `rainbow` | `src/programs/rainbow.cpp` | Moving rainbow. Handy as a strip test. | 50 |

## How it works

```
main.cpp  ──►  Runner (src/runner.h)  ──►  programs (src/programs/*.cpp)
strip setup     decides WHEN to draw        decide WHAT to draw
```

- `loop()` only calls `runner.tick()`. It returns immediately unless the next frame is due, so
  the animation never blocks the rest of the sketch (cooperative scheduling, no `delay()`).
- A **program** is a plain function:

  ```cpp
  uint16_t program(Adafruit_NeoPixel& strip, uint32_t frame);
  ```

  It draws frame number `frame` into `strip` and returns the milliseconds to wait before the
  next frame. `frame` restarts at 0 every time the program is started with `runner.play()`.
- Program rules:
  1. Do not call `strip.show()`: the Runner does it.
  2. Do not use `delay()` or busy loops: draw the frame and return. To pause, return a longer
     wait.
  3. Use `strip.numPixels()`, not `NUM_LEDS` (that constant lives in `main.cpp`).

## Common modifications

### Adapt to your strip

All in `src/main.cpp`:

| Constant | Default | Meaning |
|---|---|---|
| `NUM_LEDS` | `50` | Number of addressable pixels |
| `DATA_PIN` | `7` | Arduino pin connected to the strip DIN |
| `PIXEL_TYPE` | `NEO_RGB + NEO_KHZ800` | Colour order + data speed |
| `BRIGHTNESS` | `80` | Global brightness, 0–255. Keeps current draw low; raise only if your PSU allows it |

`BRIGHTNESS` is applied once at boot. With Adafruit NeoPixel it is lossy, so do not change it
every frame to animate; scale colours inside the program instead.

### Choose which program runs

In `setup()` in `src/main.cpp`:

```cpp
runner.play(duel);   // or battle, rainbow
```

`runner.play()` can be called at any time, for example to rotate programs every minute:

```cpp
void loop() {
  runner.tick();

  static uint32_t lastSwitch = 0;
  static bool showBattle = false;
  if (millis() - lastSwitch > 60000) {
    lastSwitch = millis();
    showBattle = !showBattle;
    runner.play(showBattle ? battle : duel);
  }
}
```

### Tune an effect

Each program has its knobs at the top of its file. In `duel` and `battle` the knobs are in real
time (seconds, LEDs per second, events per second): changing `FPS` only makes the animation
smoother or choppier, it does not change the pace. Impossible combinations (for example more
than one explosion per frame) fail at compile time with a clear message.

`duel` (`src/programs/duel.cpp`):

| Knob | Default | Meaning |
|---|---|---|
| `FPS` | `25` | Frames per second |
| `PASS_SECONDS` | `1.0` | Time for one laser to cross the whole strip |
| `LASER_TAIL` | `4` | Fading LEDs behind the laser head |
| `BLUE_LASER` / `RED_LASER` | `{40, 120, 255}` / `{255, 0, 0}` | Laser colours (R, G, B) |
| `BLASTS_PER_SEC` | `0.5` | Average explosions per second |
| `BLAST_SECONDS` | `0.6` | Explosion lifetime |
| `BLAST_RADIUS` | `3` | Explosion size, LEDs on each side |
| `FLASH_SECONDS` | `0.3` | Whole-strip white flash fade time |
| `FLASH_LEVEL` | `120` | Whole-strip flash peak, 0–255 |

`battle` (`src/programs/battle.cpp`):

| Knob | Default | Meaning |
|---|---|---|
| `FPS` | `5` | Frames per second |
| `LASER_SPEED` | `15` | LEDs per second (15 = 3 LEDs per frame at 5 FPS) |
| `SHOTS_PER_SEC` | `0.3` | New lasers per second |
| `LASER_TAIL` | `2` | Fading LEDs behind the laser head |
| `MAX_BOLTS` | `6` | Maximum lasers on screen |
| `BLASTS_PER_SEC` | `0.5` | New explosions per second |
| `BLAST_SECONDS` | `1.0` | Explosion lifetime |
| `BLAST_RADIUS` | `3` | Explosion size, LEDs on each side |
| `MAX_BLASTS` | `2` | Maximum explosions at once |

`battle` laser colours are set in `drawBolt()`.

If a laser moves faster than `FPS` LEDs per second it hops several LEDs per frame; a tail at
least as long as the hop keeps it looking continuous.

### Add a new program

1. Create `src/programs/chase.cpp`:

   ```cpp
   #include "../programs.h"

   // One red pixel running along the strip.
   uint16_t chase(Adafruit_NeoPixel& strip, uint32_t frame) {
     strip.clear();
     strip.setPixelColor(frame % strip.numPixels(), Adafruit_NeoPixel::Color(255, 0, 0));
     return 50;  // 20 frames per second
   }
   ```

2. Declare it in `src/programs.h`:

   ```cpp
   uint16_t chase(Adafruit_NeoPixel& strip, uint32_t frame);
   ```

3. Run it with `runner.play(chase);` in `src/main.cpp`.

PlatformIO compiles everything under `src/`, so no build configuration changes are needed.

### Keep state between frames

From simplest to most flexible:

1. **Derive everything from `frame`** (preferred). `rainbow` and the lasers in `duel` work this
   way: nothing to reset, and the program is correct after switching away and back.
2. **File-private `static` state**, reset when `frame == 0` (a `static` keeps its value across
   `runner.play()` calls). `battle` and the explosions in `duel` use fixed-size arrays in an
   anonymous namespace.
3. **Avoid reading colours back** with `getPixelColor()`: with `setBrightness()` the stored
   values are scaled and lossy, and errors accumulate frame after frame. Keep your own state
   instead.

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| Only the first LED flickers or shows odd colours | Missing series resistor on the data line (signal ringing). Fit the 330 Ω resistor; a lower FPS also makes it less frequent |
| Colours swapped (red shows as green, ...) | Colour order in `PIXEL_TYPE` |
| Random glitches along the whole strip, or nothing lights | No common GND, wrong `DATA_PIN`, or loose data wire |
| Animation freezes for a while | Something blocking in `loop()` (e.g. a long network call); keep `loop()` non-blocking |
| Supply overheats or LEDs dim and turn reddish/brownish | Too much current: lower `BRIGHTNESS` or use a bigger supply |

## Project layout

```
platformio.ini            board, framework and library
src/main.cpp              strip settings, boot colour check, program selection
src/runner.h              Program type and the non-blocking Runner
src/programs.h            list of available programs
src/programs/*.cpp        one file per program
```
