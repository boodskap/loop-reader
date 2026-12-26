// Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include "../firmware/loop_reader/loop_math.h"

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static uint16_t rawOf(double mv) { return mv >= 3000 ? 4095 : mv <= 0 ? 0 : static_cast<uint16_t>(mv * 4096 / 3000); }

int main() {
  using namespace loop420;
  const uint32_t MIN = 60000;

  // Current from the voltage across 100 ohm, and the correction
  CHECK(std::abs(microamps(rawOf(400), 1000) - 4000) <= 8);
  CHECK(std::abs(microamps(rawOf(2000), 1000) - 20000) <= 8);
  CHECK(std::abs(microamps(rawOf(2000), 1010) - 20200) <= 8);
  CHECK(microamps(4095, 1000) > kShortUa);
  CHECK(microamps(4095, 1000000) == 29992676);  // the largest correction does not overflow
  CHECK(microamps(0, 1000) == 0);

  // What is a reading and what a fault
  CHECK(!plausible(0) && !plausible(3600) && plausible(3601) && plausible(3800) && plausible(20500) && plausible(20999) && !plausible(21000));
  // An uncut D0 pin: 10 k to 3.3 V against 47 k + 100 ohm, with no loop at all
  CHECK(!plausible(microamps(rawOf(3300.0 * 47100 / 57100), 1000)));
  CHECK(microamps(rawOf(3300.0 * 47100 / 57100), 1000) >= kOutsideUa);

  // The sender's own value, also upside down, negative and very large
  CHECK(valueOf(4000, 0, 1000) == 0 && valueOf(20000, 0, 1000) == 1000 && valueOf(12000, 0, 1000) == 500);
  CHECK(valueOf(4000, -5000, 15000) == -5000 && valueOf(12000, -5000, 15000) == 5000);
  CHECK(valueOf(8000, 1000, 0) == 750 && valueOf(20000, 1000, 0) == 0);
  CHECK(valueOf(3800, 0, 1600) == -20 && valueOf(20500, 0, 1600) == 1650);
  CHECK(valueOf(20000, -100000000, 100000000) == 100000000 && valueOf(12000, -100000000, 100000000) == 0);
  CHECK(valueOf(12000, 700, 700) == 700);
  CHECK(centiMilliamps(12345) == 1235 && centiMilliamps(4000) == 400);

  // Mean of the middle half
  uint16_t list[8] = {100, 4095, 102, 0, 101, 99, 100, 100};
  CHECK(middleMean(list, 8) == 100);
  CHECK(middleMean(list, 0) == 0);

  // How often to look
  CHECK(lookAgainMs(0, 60000, 300000, 99) == 60000);
  CHECK(lookAgainMs(1200, 60000, 300000, 99) == 300000);
  CHECK(lookAgainMs(10000, 60000, 300000, 99) == 990000);
  CHECK(lookAgainMs(62000, 60000, 300000, 99) == 6138000);

  {  // Limits: both, with the delay and the way back
    LimitWatch w;
    CHECK(!w.update(500, 0, 0, 1000, 10 * MIN, 0));       // off at first
    CHECK(!w.update(100, 200, 800, 1000, 10 * MIN, 0));
    CHECK(!w.update(100, 200, 800, 1000, 10 * MIN, 9 * MIN));
    CHECK(w.update(100, 200, 800, 1000, 10 * MIN, 10 * MIN));
    CHECK(w.update(210, 200, 800, 1000, 10 * MIN, 11 * MIN));   // not yet far enough back
    CHECK(!w.update(220, 200, 800, 1000, 10 * MIN, 12 * MIN));
    CHECK(!w.update(900, 200, 800, 1000, 10 * MIN, 13 * MIN));
    CHECK(!w.update(500, 200, 800, 1000, 10 * MIN, 14 * MIN));  // a short peak starts over
    CHECK(!w.update(900, 200, 800, 1000, 10 * MIN, 20 * MIN));
    CHECK(w.update(900, 200, 800, 1000, 10 * MIN, 30 * MIN));
    CHECK(w.update(790, 200, 800, -1000, 10 * MIN, 31 * MIN));  // the same for an upside-down sender
    CHECK(!w.update(780, 200, 800, -1000, 10 * MIN, 32 * MIN));
    w.update(900, 200, 800, 1000, 0, 33 * MIN);
    CHECK(w.alarm());
    w.unknown();
    CHECK(!w.alarm());
  }
  {  // Limits close together can still end a warning
    LimitWatch w;
    CHECK(w.update(100, 500, 510, 10000, 0, 0));
    CHECK(!w.update(505, 500, 510, 10000, 0, 1));
  }
  {  // The delay also holds when the clock starts again at 0
    LimitWatch w;
    const uint32_t t = UINT32_MAX - MIN;
    CHECK(!w.update(0, 200, 800, 1000, 5 * MIN, t));
    CHECK(w.update(0, 200, 800, 1000, 5 * MIN, t + 5 * MIN));
  }
  {
    FaultWatch f;
    CHECK(!f.update(false) && f.update(false) && f.update(false) && !f.update(true) && !f.update(false));
  }
  {  // A sender that starts slowly, one that never holds still, and a short
    Settling s;
    CHECK(!s.add(6000, 100, 1000, 3000) && !s.add(6000, 200, 1000, 3000));
    CHECK(!s.add(9000, 1000, 1000, 3000) && s.add(9030, 1100, 1000, 3000));
    CHECK(s.microamps() == 9030);
    Settling n;
    CHECK(!n.add(5000, 2900, 1000, 3000) && n.add(9000, 3000, 1000, 3000));
    Settling x;
    CHECK(x.add(kShortUa, 50, 1000, 3000));
    Settling o;  // a loop with its own supply: two looks are enough
    CHECK(!o.add(12000, 80, 0, 2000) && o.add(12010, 160, 0, 2000));
  }

  if (failures == 0) std::printf("All loop reader checks passed\n");
  return failures ? 1 : 0;
}
