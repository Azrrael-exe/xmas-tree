#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

#include "programs.h"
#include "runner.h"

// Calibration knobs: adjust to the real strip.
constexpr uint16_t NUM_LEDS = 50;    // ponytail: placeholder until the pixels are counted
constexpr int16_t DATA_PIN = 7;
constexpr neoPixelType PIXEL_TYPE = NEO_RGB + NEO_KHZ800;  // WS2811 order varies (NEO_RGB/GRB/BRG): see boot check
constexpr uint8_t BRIGHTNESS = 80;   // 0-255; keeps current draw low until PSU limits are known

Adafruit_NeoPixel strip(NUM_LEDS, DATA_PIN, PIXEL_TYPE);
Runner runner(strip);

void setup() {
  strip.begin();
  strip.setBrightness(BRIGHTNESS);  // set once: NeoPixel brightness is lossy, not for animating

  // Boot check: strip should show red, green, blue in that order.
  // Wrong colours -> fix PIXEL_TYPE order. Unlit tail / extra pixels -> fix NUM_LEDS.
  for (uint32_t c : {Adafruit_NeoPixel::Color(255, 0, 0), Adafruit_NeoPixel::Color(0, 255, 0),
                     Adafruit_NeoPixel::Color(0, 0, 255)}) {
    strip.fill(c);
    strip.show();
    delay(1000);  // blocking is fine here: the runner has not started yet
  }

  runner.play(duel);
}

void loop() {
  runner.tick();  // non-blocking: other work can run here too
}
