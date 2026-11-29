#include "../programs.h"

// Moving rainbow: full hue cycle every 256 frames (~5 s at 20 ms/frame).
uint16_t rainbow(Adafruit_NeoPixel& strip, uint32_t frame) {
  strip.rainbow(frame * 256);  // truncation to uint16 hue wraps the cycle, as intended
  return 20;
}
