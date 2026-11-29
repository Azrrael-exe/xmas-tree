#pragma once
#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

// A program draws frame `frame` into the strip (without calling show()) and
// returns the milliseconds to wait before the next frame. `frame` restarts at 0
// whenever the program is started with Runner::play().
using Program = uint16_t (*)(Adafruit_NeoPixel& strip, uint32_t frame);

// Cooperative scheduler: call tick() from loop() as often as possible; it
// returns immediately unless the current program's next frame is due.
// ponytail: a blocking call elsewhere in loop() freezes the animation; move
// tick() into a FreeRTOS task if that ever matters.
class Runner {
 public:
  explicit Runner(Adafruit_NeoPixel& strip) : strip_(strip) {}

  void play(Program program) {
    program_ = program;
    frame_ = 0;
    next_ = millis();
  }

  void tick() {
    uint32_t now = millis();
    // Signed difference stays correct across the ~49-day millis() wrap.
    if (!program_ || (int32_t)(now - next_) < 0) return;
    uint16_t wait = program_(strip_, frame_++);
    strip_.show();
    next_ = now + wait;  // from now, so a slow frame never triggers catch-up bursts
  }

 private:
  Adafruit_NeoPixel& strip_;
  Program program_ = nullptr;
  uint32_t frame_ = 0;
  uint32_t next_ = 0;
};
