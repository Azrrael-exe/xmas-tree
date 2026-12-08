#include "../programs.h"

// Neon: a sunset palette (hot pink, magenta, violet, cyan, orange) scrolls
// along the strip like a neon sign at dusk. Every so often one pixel
// flickers to a bright glow, like a tube about to fail.
namespace {

struct Rgb {
  uint8_t r, g, b;
};

// Tuning knobs.
constexpr uint16_t LEDS = 50;
constexpr uint8_t BANDS = 5;                 // palette bands visible on the strip at once
constexpr uint16_t FRAME_MS = 40;            // 25 FPS
constexpr uint8_t GLOW = 90;                 // extra brightness on the flickering pixel
constexpr uint16_t FLICKER_EVERY_MS = 1500;  // time between flickers

constexpr Rgb PALETTE[] = {
    {255, 20, 147},  // hot pink
    {255, 0, 255},   // magenta
    {123, 47, 247},  // violet
    {0, 229, 255},   // cyan
    {255, 140, 66},  // sunset orange
};
constexpr uint8_t PALETTE_SIZE = sizeof(PALETTE) / sizeof(PALETTE[0]);

uint32_t nextFlicker = 0;

}  // namespace

uint16_t neon(Adafruit_NeoPixel& strip, uint32_t frame) {
  uint32_t* colors = new uint32_t[LEDS];
  uint16_t band = LEDS / BANDS;

  for (uint8_t i = 0; i < LEDS; i++) {
    uint32_t pos = i + frame / 2;  // scroll one LED every two frames
    const Rgb& c = PALETTE[(pos / band) % PALETTE_SIZE];
    colors[i] = Adafruit_NeoPixel::Color(c.r, c.g, c.b);
    strip.setPixelColor(i, colors[i]);
  }

  if (millis() > nextFlicker) {
    nextFlicker = millis() + FLICKER_EVERY_MS;
    uint16_t p = random(LEDS);
    uint32_t base = strip.getPixelColor(p);
    uint8_t r = (uint8_t)(base >> 16) + GLOW;
    uint8_t g = (uint8_t)(base >> 8) + GLOW;
    uint8_t b = (uint8_t)base + GLOW;
    strip.setPixelColor(p, r, g, b);
    strip.show();
    delay(30);  // neon stutter: hold the flash before the next frame
  }

  strip.show();
  return FRAME_MS;
}
