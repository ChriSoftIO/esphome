#include "hygrostat.h"
#include "esphome/core/hal.h"

namespace esphome::hygrostat {
void Hygrostat::setup() {
  logic_ = HygrostatLogic(low_, high_, min_on_, min_off_);
  logic_.reset(millis());
  // Drive the output safe even when the previous boot left it energized.
  idle_trigger_.trigger();
  humidifier::HumidifierCommand cmd;
  cmd.target_humidity = default_target_;
  cmd.on = false;
  model_.apply(cmd);
  if (restore_) {
    preference_ = make_entity_preference<Saved>();
    Saved saved{};
    if (preference_.load(&saved)) {
      cmd.target_humidity = saved.target;
      cmd.on = saved.on;
      model_.apply(cmd);  // Invalid saved target rejects the complete restore.
    }
  }
  add_on_state_callback([this]() {
    if (evaluating_)
      return;
    if (restore_) {
      Saved saved{target_humidity(), is_on()};
      preference_.save(&saved);
    }
    evaluate_();
  });
  sensor_->add_on_state_callback([this](float value) {
    reading_ = value;
    last_reading_ = millis();
    fresh_ = std::isfinite(value) && value >= 0 && value <= 100;
    evaluating_ = true;
    set_current_humidity(value);
    evaluating_ = false;
    evaluate_();
  });
  // A cached value has no trustworthy age; wait for a new sensor publication.
  reading_ = NAN;
  evaluating_ = true;
  set_current_humidity(reading_);
  evaluating_ = false;
  evaluate_();
  publish_state();
}
void Hygrostat::loop() { evaluate_(); }
void Hygrostat::evaluate_() {
  if (evaluating_)
    return;
  evaluating_ = true;
  const uint32_t now = millis();
  if (fresh_ && uint32_t(now - last_reading_) >= sensor_timeout_) {
    fresh_ = false;
    reading_ = NAN;
    set_current_humidity(NAN);
  }
  bool active = logic_.update(now, is_on() && fresh_, reading_, target_humidity());
  if (active != is_active()) {
    humidify_trigger_.stop_action();
    idle_trigger_.stop_action();
    if (active)
      humidify_trigger_.trigger();
    else
      idle_trigger_.trigger();
    set_active(active);
  }
  evaluating_ = false;
}
}  // namespace esphome::hygrostat
