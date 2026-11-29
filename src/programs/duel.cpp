#include "../programs.h"

// Duel: a blue (rebel) laser crosses the whole strip, then a red (imperial)
// one comes back; the cycle repeats forever. Independently, white explosions
// burst at random points and make the whole strip flash white.
namespace {

struct Rgb {
  uint8_t r, g, b;
};

// Tuning knobs, all in real time: changing FPS only changes smoothness.
constexpr uint8_t FPS = 25;
constexpr float PASS_SECONDS = 1.0;      // one laser crossing the whole strip
constexpr uint8_t LASER_TAIL = 4;        // fading LEDs behind the head
constexpr Rgb BLUE_LASER{40, 120, 255};  // Star Wars-like electric blue; tune on the real bulbs
constexpr Rgb RED_LASER{255, 0, 0};
constexpr float BLASTS_PER_SEC = 0.5;    // ~1 per out-and-back cycle
constexpr float BLAST_SECONDS = 0.6;     // local burst lifetime
constexpr uint8_t BLAST_RADIUS = 3;      // LEDs each side of the centre at full size
constexpr float FLASH_SECONDS = 0.3;     // whole-strip white flash fade time
constexpr uint8_t FLASH_LEVEL = 120;     // flash peak (0-255), below the burst so its origin shows
constexpr uint8_t MAX_BLASTS = 2;

// Derived per-frame values (computed at compile time).
constexpr uint16_t FRAME_MS = 1000 / FPS;
constexpr uint16_t PASS_FRAMES = PASS_SECONDS * FPS;
constexpr uint8_t BLAST_FRAMES = BLAST_SECONDS * FPS;
constexpr uint8_t FLASH_FRAMES = FLASH_SECONDS * FPS;
constexpr uint16_t BLAST_PERMILLE = BLASTS_PER_SEC * 1000 / FPS;  // chance per frame, in 1/1000

static_assert(FPS > 0, "FPS must be positive");
static_assert(PASS_FRAMES >= 2, "pass too short for this FPS");
static_assert(BLAST_SECONDS * FPS >= 1 && BLAST_SECONDS * FPS <= 255, "explosion length out of range");
static_assert(FLASH_FRAMES >= 1 && FLASH_FRAMES <= BLAST_FRAMES, "flash must fit inside the explosion");
static_assert(BLASTS_PER_SEC <= FPS, "at most one explosion per frame");

struct Blast {
  int16_t center;
  uint8_t age;  // frames since it started
  bool alive;
};

Blast blasts[MAX_BLASTS];

void updateBlasts(int16_t n) {
  for (Blast& x : blasts) {
    if (x.alive && ++x.age >= BLAST_FRAMES) x.alive = false;
  }
  if (random(1000) < BLAST_PERMILLE) {
    for (Blast& x : blasts) {
      if (x.alive) continue;
      x.center = random(n);
      x.age = 0;
      x.alive = true;
      break;
    }
  }
}

uint8_t sat8(uint16_t v) { return v > 255 ? 255 : v; }

}  // namespace

uint16_t duel(Adafruit_NeoPixel& strip, uint32_t frame) {
  if (frame == 0) {  // fresh start on every play()
    for (Blast& x : blasts) x.alive = false;
  }
  const int16_t n = strip.numPixels();
  updateBlasts(n);

  // Laser position is a pure function of the frame: blue goes out during the
  // first pass, red comes back during the second. Always 1 pass per PASS_SECONDS,
  // whatever the strip length.
  uint16_t c = frame % (2 * PASS_FRAMES);
  bool out = c < PASS_FRAMES;
  uint16_t step = out ? c : c - PASS_FRAMES;  // 0 .. PASS_FRAMES-1
  int16_t travelled = (int32_t)step * (n - 1) / (PASS_FRAMES - 1);
  int16_t head = out ? travelled : n - 1 - travelled;
  int8_t dir = out ? 1 : -1;
  const Rgb& laser = out ? BLUE_LASER : RED_LASER;

  // Whole-strip flash, driven by the youngest explosion.
  uint8_t flash = 0;
  for (const Blast& x : blasts) {
    if (!x.alive || x.age >= FLASH_FRAMES) continue;
    uint8_t f = FLASH_LEVEL * (FLASH_FRAMES - x.age) / FLASH_FRAMES;
    if (f > flash) flash = f;
  }

  // One additive pass per LED: flash + laser + bursts, so no layer punches
  // dark holes in another (and no lossy getPixelColor reads).
  for (int16_t i = 0; i < n; i++) {
    uint16_t r = flash, g = flash, b = flash;

    int16_t behind = (head - i) * dir;  // LEDs behind the head, along the travel direction
    if (behind >= 0 && behind <= LASER_TAIL) {
      r += laser.r >> behind;  // tail halves per LED: 255, 127, 63, 31, 15
      g += laser.g >> behind;
      b += laser.b >> behind;
    }

    for (const Blast& x : blasts) {
      if (!x.alive) continue;
      int16_t radius = BLAST_RADIUS * 2 * x.age / BLAST_FRAMES;  // grows in the first half
      if (radius > BLAST_RADIUS) radius = BLAST_RADIUS;
      int16_t dist = i < x.center ? x.center - i : i - x.center;
      if (dist > radius) continue;
      uint16_t heat = 255 * (BLAST_FRAMES - x.age) / BLAST_FRAMES;  // fades over its life
      uint16_t level = heat * (radius + 1 - dist) / (radius + 1);   // brighter at the centre
      r += level;
      g += level;
      b += level;
    }

    strip.setPixelColor(i, sat8(r), sat8(g), sat8(b));
  }
  return FRAME_MS;
}
