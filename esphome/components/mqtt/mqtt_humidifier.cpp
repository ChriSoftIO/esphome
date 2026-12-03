#include "mqtt_humidifier.h"
#if defined(USE_MQTT) && defined(USE_HUMIDIFIER)
#include "esphome/core/log.h"

namespace esphome::mqtt {
ESPHOME_LOG_TAG(TAG, "mqtt.humidifier");

void MQTTHumidifierComponent::send_discovery(JsonObject root, SendDiscoveryConfig &config) {
  root["current_humidity_topic"] = this->get_current_humidity_state_topic();
  root["target_humidity_command_topic"] = this->get_target_humidity_command_topic();
  root["target_humidity_state_topic"] = this->get_target_humidity_state_topic();
  root["action_topic"] = this->get_action_state_topic();
  root["min_humidity"] = this->device_->min_humidity();
  root["max_humidity"] = this->device_->max_humidity();
  if (!this->device_->modes().empty()) {
    root["payload_reset_mode"] = this->mode_reset_payload_();
    root["mode_command_topic"] = this->get_mode_command_topic();
    root["mode_state_topic"] = this->get_mode_state_topic();
    JsonArray modes = root["modes"].to<JsonArray>();
    for (const auto &mode : this->device_->modes())
      modes.add(mode);
  }
}

void MQTTHumidifierComponent::setup() {
  this->subscribe(this->command_topic_source_(), [this](const std::string &, const std::string &payload) {
    humidifier::HumidifierCommand cmd;
    if (payload == "ON")
      cmd.on = true;
    else if (payload == "OFF")
      cmd.on = false;
    else {
      ESP_LOGW(TAG, "Invalid power command: %s", payload.c_str());
      return;
    }
    this->device_->apply(cmd);
  });
  this->subscribe(this->get_target_humidity_command_topic_source(),
                  [this](const std::string &, const std::string &payload) {
                    auto value = parse_number<float>(payload);
                    if (!value.has_value()) {
                      ESP_LOGW(TAG, "Invalid humidity: %s", payload.c_str());
                      return;
                    }
                    humidifier::HumidifierCommand cmd;
                    cmd.target_humidity = *value;
                    if (!this->device_->apply(cmd))
                      ESP_LOGW(TAG, "Humidity out of range or off step: %s", payload.c_str());
                  });
  if (!this->device_->modes().empty()) {
    this->subscribe(this->get_mode_command_topic_source(), [this](const std::string &, const std::string &payload) {
      humidifier::HumidifierCommand cmd;
      cmd.mode = payload;
      if (!this->device_->apply(cmd))
        ESP_LOGW(TAG, "Invalid mode: %s", payload.c_str());
    });
  }
  this->device_->add_on_state_callback([this]() { this->publish_state_(); });
}

std::string MQTTHumidifierComponent::mode_reset_payload_() const {
  std::string result = "None";
  const auto &modes = this->device_->modes();
  while (std::find(modes.begin(), modes.end(), result) != modes.end())
    result += '_';
  return result;
}

bool MQTTHumidifierComponent::send_initial_state() { return this->publish_state_(); }
MQTT_COMPONENT_TYPE(MQTTHumidifierComponent, "humidifier")
bool MQTTHumidifierComponent::publish_state_() {
  char topic[MQTT_DEFAULT_TOPIC_MAX_LEN];
  bool success = this->publish(this->get_state_topic_to_(topic), this->device_->is_on() ? "ON" : "OFF");
  char device_class[MAX_DEVICE_CLASS_LENGTH];
  const bool drying = strcmp(this->device_->get_device_class_to(device_class), "dehumidifier") == 0;
  if (!this->publish(this->get_action_state_topic_to(topic), !this->device_->is_on() ? "off"
                                                             : this->device_->is_active()
                                                                 ? (drying ? "drying" : "humidifying")
                                                                 : "idle"))
    success = false;
  if (std::isnan(this->device_->current_humidity())
          ? !this->publish(this->get_current_humidity_state_topic_to(topic), "None")
          : !this->publish_float_(this->get_current_humidity_state_topic_to(topic), this->device_->current_humidity(),
                                  4))
    success = false;
  if (std::isnan(this->device_->target_humidity())
          ? !this->publish(this->get_target_humidity_state_topic_to(topic), "None")
          : !this->publish_float_(this->get_target_humidity_state_topic_to(topic), this->device_->target_humidity(), 4))
    success = false;
  if (!this->device_->modes().empty() &&
      !this->publish(this->get_mode_state_topic_to(topic), this->device_->mode().empty()
                                                               ? this->mode_reset_payload_().c_str()
                                                               : this->device_->mode().c_str()))
    success = false;
  return success;
}
}  // namespace esphome::mqtt
#endif
