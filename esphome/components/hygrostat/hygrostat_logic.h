#pragma once
#include <cmath>
#include <cstdint>

namespace esphome::hygrostat {
// Invalid readings and explicit OFF always bypass the minimum run time.
class HygrostatLogic {
 public:
  HygrostatLogic(float low, float high, uint32_t min_on, uint32_t min_off)
      : low_(low), high_(high), min_on_(min_on), min_off_(min_off) {}
  bool update(uint32_t now, bool enabled, float humidity, float target) {
    bool safe = enabled && std::isfinite(humidity) && humidity >= 0 && humidity <= 100 && std::isfinite(target);
    bool next = active_;
    if (!safe)
      next = false;
    else if (active_ && humidity >= target + high_ && uint32_t(now - changed_) >= min_on_)
      next = false;
    // If thresholds coincide (including float rounding), equality belongs to OFF.
    else if (!active_ && (humidity < target - low_ || (humidity == target - low_ && target - low_ < target + high_)) &&
             uint32_t(now - changed_) >= min_off_)
      next = true;
    if (next != active_) {
      active_ = next;
      changed_ = now;
    }
    return active_;
  }
  void reset(uint32_t now) {
    active_ = false;
    changed_ = now;
  }

 private:
  float low_, high_;
  uint32_t min_on_, min_off_, changed_{0};
  bool active_{false};
};
}  // namespace esphome::hygrostat
