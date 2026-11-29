#include "../programs.h"

// Space battle: blue (rebel) and red (imperial) laser bolts fly in both
// directions from random points on the tree; white explosions flare up at random.
namespace {

// Tuning knobs, all in real time: changing FPS only changes smoothness,
// not the pace of the battle.
constexpr uint8_t FPS = 5;
constexpr uint8_t LASER_SPEED = 15;    // LEDs per second; 15 = 3 LEDs per frame at 5 FPS
                                       // (above FPS lasers hop LEDs; LASER_TAIL fills the hop)
constexpr float SHOTS_PER_SEC = 0.3;   // new lasers per second
constexpr uint8_t LASER_TAIL = 2;      // fading LEDs behind the laser head
constexpr uint8_t MAX_BOLTS = 6;
constexpr float BLASTS_PER_SEC = 0.5;  // new explosions per second
constexpr float BLAST_SECONDS = 1.0;   // explosion lifetime
constexpr uint8_t BLAST_RADIUS = 3;    // LEDs each side of the centre at full size
constexpr uint8_t MAX_BLASTS = 2;

// Derived per-frame values (computed at compile time).
constexpr uint16_t FRAME_MS = 1000 / FPS;
constexpr uint16_t SHOT_PERMILLE = SHOTS_PER_SEC * 1000 / FPS;    // chance per frame, in 1/1000
constexpr uint16_t BLAST_PERMILLE = BLASTS_PER_SEC * 1000 / FPS;  // chance per frame, in 1/1000
constexpr uint8_t BLAST_FRAMES = BLAST_SECONDS * FPS >= 1 ? BLAST_SECONDS * FPS : 1;
constexpr int32_t ONE_LED = 256;                                 // fixed-point position unit
constexpr int32_t LASER_STEP = LASER_SPEED * ONE_LED / FPS;      // movement per frame

static_assert(FPS > 0, "FPS must be positive");
static_assert(SHOTS_PER_SEC <= FPS && BLASTS_PER_SEC <= FPS, "at most one spawn per frame");
static_assert(BLAST_SECONDS * FPS <= 255, "explosion too long for this FPS");
static_assert(LASER_STEP > 0, "laser too slow for this FPS");

struct Bolt {
  int32_t pos;  // fixed point: LED index * ONE_LED
  int8_t dir;   // +1 or -1
  bool rebel;
  bool alive;
};

struct Blast {
  int16_t center;
  uint8_t age;  // frames since it started
  bool alive;
};

Bolt bolts[MAX_BOLTS];
Blast blasts[MAX_BLASTS];

void put(Adafruit_NeoPixel& strip, int16_t i, uint8_t r, uint8_t g, uint8_t b) {
  if (i >= 0 && i < (int16_t)strip.numPixels()) strip.setPixelColor(i, r, g, b);
}

void update(int16_t n) {
  for (Bolt& b : bolts) {
    if (!b.alive) continue;
    b.pos += b.dir * LASER_STEP;
    b.alive = b.pos >= 0 && b.pos < (int32_t)n * ONE_LED;  // gone once it leaves the strip
  }
  for (Blast& x : blasts) {
    if (x.alive && ++x.age >= BLAST_FRAMES) x.alive = false;
  }

  if (random(1000) < SHOT_PERMILLE) {
    for (Bolt& b : bolts) {
      if (b.alive) continue;
      b.pos = random(n) * ONE_LED + ONE_LED / 2;  // centre of a random LED
      b.dir = random(2) ? 1 : -1;
      b.rebel = random(2);
      b.alive = true;
      break;
    }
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

void drawBlast(Adafruit_NeoPixel& strip, const Blast& x) {
  // Grows during the first half of its life, fades out over the whole of it.
  int16_t radius = BLAST_RADIUS * 2 * x.age / BLAST_FRAMES;
  if (radius > BLAST_RADIUS) radius = BLAST_RADIUS;
  int16_t heat = 255 * (BLAST_FRAMES - x.age) / BLAST_FRAMES;
  for (int16_t d = -radius; d <= radius; d++) {
    int16_t dist = d < 0 ? -d : d;
    uint8_t level = heat * (radius + 1 - dist) / (radius + 1);  // brighter at the centre
    put(strip, x.center + d, level, level, level);               // white
  }
}

void drawBolt(Adafruit_NeoPixel& strip, const Bolt& b) {
  int16_t head = b.pos / ONE_LED;
  for (int16_t t = 0; t <= LASER_TAIL; t++) {
    uint8_t level = 255 >> (2 * t);  // head 255, tail 63, 15
    put(strip, head - t * b.dir, b.rebel ? 0 : level, 0, b.rebel ? level : 0);  // blue / red
  }
}

}  // namespace

uint16_t battle(Adafruit_NeoPixel& strip, uint32_t frame) {
  if (frame == 0) {  // fresh battle on every play()
    for (Bolt& b : bolts) b.alive = false;
    for (Blast& x : blasts) x.alive = false;
  }

  update(strip.numPixels());

  strip.clear();
  for (const Blast& x : blasts) {
    if (x.alive) drawBlast(strip, x);
  }
  for (const Bolt& b : bolts) {
    if (b.alive) drawBolt(strip, b);  // lasers fly over explosions
  }
  return FRAME_MS;
}
