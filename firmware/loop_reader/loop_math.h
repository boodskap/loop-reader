// Arithmetic and rules of the 4-20 mA loop reader. It uses no Arduino code, so it can also be
// tested on a computer.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace loop420 {

constexpr int32_t kZeroUa = 4000;   // the sender's lowest value
constexpr int32_t kSpanUa = 16000;  // and 16 mA more its highest
constexpr int32_t kSenseOhm = 100;

// Outside this range the current is no reading: a cut wire, no power, a short, or a sender that
// reports its own fault. Senders after NAMUR NE 43 use 3.6 mA and below or 21 mA and above for that.
constexpr int32_t kLowestUa = 3600;
constexpr int32_t kHighestUa = 21000;
constexpr int32_t kShortUa = 23000;  // switch our 15 V off at once
constexpr int32_t kStillUa = 40;     // two looks this close together: the current has settled
// With our 15 V off, less than this means that no other supply feeds the loop. A sender with its own
// supply gives some milliamps even when it reports a fault. A few microamps can leak in.
constexpr int32_t kOutsideUa = 500;

// Mean of the middle half of the readings. Leaves out strays, and evens out the step-up board's
// ripple. Sorts the list in place.
inline uint16_t middleMean(uint16_t* values, size_t count) {
  if (count == 0) return 0;
  for (size_t i = 1; i < count; i++) {
    const uint16_t v = values[i];
    size_t j = i;
    for (; j > 0 && values[j - 1] > v; j--) values[j] = values[j - 1];
    values[j] = v;
  }
  const size_t from = count / 4, to = count - from;
  uint32_t sum = 0;
  for (size_t i = from; i < to; i++) sum += values[i];
  return static_cast<uint16_t>((sum + (to - from) / 2) / (to - from));
}

// 12 bits over 3.0 V, across the sense resistor. perMille is the correction from the calibration.
inline int32_t microamps(uint16_t raw, int32_t perMille) {
  const int64_t v = static_cast<int64_t>(raw) * (3000 * 1000 / kSenseOhm) * perMille;
  const int64_t ua = (v + 2048 * 1000) / (4096 * 1000);
  return ua > INT32_MAX ? INT32_MAX : static_cast<int32_t>(ua);
}

inline bool plausible(int32_t ua) { return ua > kLowestUa && ua < kHighestUa; }

// The sender's own value, in hundredths. at20 may be the smaller one.
inline int32_t valueOf(int32_t ua, int32_t at4, int32_t at20) {
  const int64_t top = static_cast<int64_t>(ua - kZeroUa) * (static_cast<int64_t>(at20) - at4);
  return static_cast<int32_t>(at4 + (top + (top < 0 ? -kSpanUa : kSpanUa) / 2) / kSpanUa);
}

// Hundredths of a milliamp, as reported
inline int32_t centiMilliamps(int32_t ua) { return (ua + 5) / 10; }

// How long until the next look, from how long our 15 V were on for the last one.
inline uint32_t lookAgainMs(uint32_t onMs, uint32_t outsideMs, uint32_t poweredMs, uint32_t restPerOn) {
  if (onMs == 0) return outsideMs;
  const uint32_t rest = onMs * restPerOn;
  return rest > poweredMs ? rest : poweredMs;
}

// Says yes once the value has stayed below the low or above the high limit for a while. It ends when
// the value is back inside by a fiftieth of the sender's range, or by a quarter of the way between
// the limits if that is less.
class LimitWatch {
 public:
  bool update(int32_t value, int32_t low, int32_t high, int32_t range, uint32_t delayMs, uint32_t now) {
    if (low >= high) {
      outside_ = alarm_ = false;
      return false;
    }
    int64_t back = (range < 0 ? -static_cast<int64_t>(range) : range) / 50;
    const int64_t quarter = (static_cast<int64_t>(high) - low) / 4;
    if (back > quarter) back = quarter;
    if (alarm_) {
      if (value >= low + back && value <= high - back) outside_ = alarm_ = false;
    } else if (value >= low && value <= high) {
      outside_ = false;
    } else {
      if (!outside_) since_ = now;
      outside_ = true;
      alarm_ = now - since_ >= delayMs;
    }
    return alarm_;
  }
  // Without a good reading there is nothing to say about the value.
  void unknown() { outside_ = alarm_ = false; }
  bool alarm() const { return alarm_; }

 private:
  bool outside_ = false, alarm_ = false;
  uint32_t since_ = 0;
};

// Two bad looks in a row make a fault, and one good look ends it.
class FaultWatch {
 public:
  bool update(bool good) {
    bad_ = good ? 0 : bad_ < 2 ? bad_ + 1 : 2;
    return fault();
  }
  bool fault() const { return bad_ >= 2; }

 private:
  uint8_t bad_ = 0;
};

// Decides when the current can be believed, from one short mean after another.
class Settling {
 public:
  // Returns true when the look is over.
  bool add(int32_t ua, uint32_t sinceStartMs, uint32_t warmUpMs, uint32_t longestMs) {
    const int32_t change = any_ ? (ua > last_ ? ua - last_ : last_ - ua) : INT32_MAX;
    last_ = ua;
    any_ = true;
    if (ua >= kShortUa) return true;
    if (sinceStartMs >= longestMs) return true;
    return sinceStartMs >= warmUpMs && change <= kStillUa;
  }
  int32_t microamps() const { return last_; }

 private:
  bool any_ = false;
  int32_t last_ = 0;
};

}  // namespace loop420
