# Review rules

Firmware for an Arduino UNO R4 WiFi driving a WS2811 strip (PlatformIO + Adafruit NeoPixel).
README.md explains the architecture; these rules say what a review must check.

## Always check

- Programs in `src/programs/` follow the rules in README "How it works":
  - no `strip.show()` (the Runner calls it);
  - no `delay()` or busy loops: draw the frame and return the wait;
  - `strip.numPixels()`, never `NUM_LEDS`;
  - no colour read-back with `getPixelColor()` (lossy with `setBrightness()`).
- Integer overflow or truncation in `uint8_t`/`uint16_t` arithmetic, including colour math.
- Time comparisons survive the `millis()` wrap: `millis() - start >= interval` for intervals,
  `(int32_t)(now - deadline) < 0` for deadlines (as in `src/runner.h`); never compare raw
  timestamps.
- No heap allocation or `String` in the per-frame path; static arrays have enforced bounds.
- Division or modulo by a value that can be 0. `strip.numPixels()` is fine (`NUM_LEDS` > 0).
- README tables match every knob, default or program that the PR adds or changes.

## Do not report

- Style or formatting nits.
- Praise, or a summary of what the PR does.
