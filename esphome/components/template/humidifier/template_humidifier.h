#pragma once
#include <cmath>
#include <cstring>
#include "esphome/core/component.h"
#include "esphome/components/humidifier/humidifier.h"
#ifdef USE_SWITCH
#include "esphome/components/switch/switch.h"
#endif
#ifdef USE_SENSOR
#include "esphome/components/sensor/sensor.h"
#endif
#ifdef USE_NUMBER
#include "esphome/components/number/number.h"
#endif
#ifdef USE_SELECT
#include "esphome/components/select/select.h"
#endif
#ifdef USE_BINARY_SENSOR
#include "esphome/components/binary_sensor/binary_sensor.h"
#endif

namespace esphome::template_ {
class TemplateHumidifier final : public Component, public humidifier::Humidifier {
 public:
#ifdef USE_SWITCH
  void set_power(switch_::Switch *v) { power_ = v; }
#endif
#ifdef USE_SENSOR
  void set_current_humidity_sensor(sensor::Sensor *v) { current_ = v; }
#endif
#ifdef USE_NUMBER
  void set_target_humidity_number(number::Number *v) { target_ = v; }
#endif
#ifdef USE_SELECT
  void set_mode_select(select::Select *v) { mode_select_ = v; }
#endif
#ifdef USE_BINARY_SENSOR
  void set_active_binary_sensor(binary_sensor::BinarySensor *v) { active_sensor_ = v; }
#endif
  void setup() override {
#ifdef USE_SELECT
    if (mode_select_)
      mode_select_->add_on_state_callback([this](size_t) { this->sync_(); });
#endif
#ifdef USE_SENSOR
    if (current_)
      current_->add_on_state_callback([this](float) { this->sync_(); });
#endif
#ifdef USE_NUMBER
    if (target_)
      target_->add_on_state_callback([this](float) { this->sync_(); });
#endif
#ifdef USE_BINARY_SENSOR
    if (active_sensor_)
      active_sensor_->add_on_state_callback([this](bool) { this->sync_(); });
#endif
#ifdef USE_SWITCH
    if (power_) {
      power_->add_on_state_callback([this](bool) { this->sync_(); });
      this->sync_();
    }
#endif
  }
  void loop() override {
    const bool was_ready = traits_ready_;
    const bool ready = this->check_traits_();
    if (ready != was_ready) {
      if (ready) {
        this->status_clear_warning();
      } else {
        this->status_set_warning("linked entity traits do not match the humidifier");
      }
      traits_ready_ = ready;
    }
    if (ready && !was_ready)
      this->sync_();
  }

 protected:
  bool check_traits_() {
#ifdef USE_NUMBER
    if (target_ && (target_->traits.get_min_value() != this->traits.get_min_humidity() ||
                    target_->traits.get_max_value() != this->traits.get_max_humidity() ||
                    target_->traits.get_step() != this->traits.get_humidity_step())) {
      return false;
    }
#endif
#ifdef USE_SELECT
    if (mode_select_) {
      const auto &options = mode_select_->traits.get_options();
      const auto &modes = this->traits.get_modes();
      if (options.size() != modes.size()) {
        return false;
      }
      for (size_t i = 0; i < options.size(); i++) {
        if (strcmp(modes[i], options[i]) != 0) {
          return false;
        }
      }
    }
#endif
    return !this->is_failed();
  }
  void sync_() {
    if (!this->check_traits_()) {
      traits_ready_ = false;
      return;
    }
#ifdef USE_SWITCH
    if (!power_ || !power_->has_state())
      return;
    this->set_on(power_->state);
#ifdef USE_NUMBER
    if (target_ && target_->has_state())
      this->set_target_humidity(target_->state);
#endif
#ifdef USE_SELECT
    if (mode_select_ && mode_select_->has_state()) {
      const auto index = mode_select_->active_index();
      if (index && mode_select_->has_index(*index)) {
        this->set_mode(*index);
      } else {
        this->set_mode(this->traits.get_modes().size());
      }
    } else if (mode_select_) {
      this->set_mode(this->traits.get_modes().size());
    }
#endif
#ifdef USE_SENSOR
    if (current_ && current_->has_state())
      this->set_current_humidity(current_->state);
#endif
#ifdef USE_BINARY_SENSOR
    this->set_active(active_sensor_ != nullptr && active_sensor_->has_state() && active_sensor_->state);
#endif
    this->publish_state();
#endif
  }
  void control(const humidifier::HumidifierCall &call) override {
    if (!this->check_traits_()) {
      traits_ready_ = false;
      return;
    }
#ifdef USE_SWITCH
    if (power_) {
      auto state = call.get_state();
      if (state.has_value())
        power_->control(*state);
#ifdef USE_NUMBER
      if (!std::isnan(call.get_target_humidity()) && target_)
        target_->make_call().set_value(call.get_target_humidity()).perform();
#endif
#ifdef USE_SELECT
      if (call.has_mode() && mode_select_)
        mode_select_->make_call().set_index(call.get_mode_index()).perform();
#endif
      return;
    }
#endif
    // Legacy standalone simulation deliberately remains optimistic.
    auto state = call.get_state();
    if (state.has_value())
      this->set_on(*state);
    if (!std::isnan(call.get_target_humidity()))
      this->set_target_humidity(call.get_target_humidity());
    if (call.has_mode())
      this->set_mode(call.get_mode_index());
    this->publish_state();
  }
  bool traits_ready_{false};
#ifdef USE_SWITCH
  switch_::Switch *power_{nullptr};
#endif
#ifdef USE_SENSOR
  sensor::Sensor *current_{nullptr};
#endif
#ifdef USE_NUMBER
  number::Number *target_{nullptr};
#endif
#ifdef USE_SELECT
  select::Select *mode_select_{nullptr};
#endif
#ifdef USE_BINARY_SENSOR
  binary_sensor::BinarySensor *active_sensor_{nullptr};
#endif
};
}  // namespace esphome::template_
