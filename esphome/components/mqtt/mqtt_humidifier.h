#pragma once
#include "esphome/core/defines.h"
#if defined(USE_MQTT) && defined(USE_HUMIDIFIER)
#include "esphome/components/humidifier/humidifier.h"
#include "mqtt_component.h"

namespace esphome::mqtt {
class MQTTHumidifierComponent final : public MQTTComponent {
 public:
  explicit MQTTHumidifierComponent(humidifier::Humidifier *device) : device_(device) {}
  MQTT_COMPONENT_CUSTOM_TOPIC(target_humidity, command)
  MQTT_COMPONENT_CUSTOM_TOPIC(target_humidity, state)
  MQTT_COMPONENT_CUSTOM_TOPIC(current_humidity, state)
  MQTT_COMPONENT_CUSTOM_TOPIC(mode, command)
  MQTT_COMPONENT_CUSTOM_TOPIC(mode, state)
  MQTT_COMPONENT_CUSTOM_TOPIC(action, state)
  void setup() override;
  void send_discovery(JsonObject root, SendDiscoveryConfig &config) override;
  bool send_initial_state() override;
  const char *component_type() const override;

 protected:
  const EntityBase *get_entity() const override { return this->device_; }
  bool publish_state_();
  std::string mode_reset_payload_() const;
  humidifier::Humidifier *device_;
};
}  // namespace esphome::mqtt
#endif
