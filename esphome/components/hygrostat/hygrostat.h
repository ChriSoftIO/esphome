#pragma once
#include "esphome/core/component.h"
#include "esphome/core/automation.h"
#include "esphome/core/preferences.h"
#include "esphome/components/humidifier/humidifier.h"
#include "esphome/components/sensor/sensor.h"
#include "hygrostat_logic.h"

namespace esphome::hygrostat {
class Hygrostat : public humidifier::Humidifier, public Component {
 public:
  void set_sensor(sensor::Sensor *sensor) { sensor_ = sensor; }
  void set_default_target(float target) { default_target_ = target; }
  void set_tolerances(float low, float high) {
    low_ = low;
    high_ = high;
  }
  void set_times(uint32_t on, uint32_t off) {
    min_on_ = on;
    min_off_ = off;
  }
  void set_restore_state(bool restore) { restore_ = restore; }
  void set_sensor_timeout(uint32_t timeout) { sensor_timeout_ = timeout; }
  Trigger<> *get_humidify_trigger() { return &humidify_trigger_; }
  Trigger<> *get_idle_trigger() { return &idle_trigger_; }
  void setup() override;
  void loop() override;

 protected:
  void control(const humidifier::HumidifierCommand &command) override { publish_confirmed_state(command); }
  struct Saved {
    float target;
    bool on;
  };
  void evaluate_();
  sensor::Sensor *sensor_{nullptr};
  float default_target_{50}, low_{2}, high_{2}, reading_{NAN};
  uint32_t min_on_{0}, min_off_{0}, sensor_timeout_{300000}, last_reading_{0};
  bool restore_{false}, evaluating_{false}, fresh_{false};
  HygrostatLogic logic_{2, 2, 0, 0};
  ESPPreferenceObject preference_;
  Trigger<> humidify_trigger_, idle_trigger_;
};
}  // namespace esphome::hygrostat
