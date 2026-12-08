#pragma once
#include <Adafruit_NeoPixel.h>

// Catalogue of LED programs: one implementation per file in src/programs/.
// Each matches the Program signature in runner.h.

uint16_t rainbow(Adafruit_NeoPixel& strip, uint32_t frame);
uint16_t battle(Adafruit_NeoPixel& strip, uint32_t frame);
uint16_t duel(Adafruit_NeoPixel& strip, uint32_t frame);
uint16_t neon(Adafruit_NeoPixel& strip, uint32_t frame);
