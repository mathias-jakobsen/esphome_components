#pragma once

#include "esphome/core/component.h"
#include "esphome/core/gpio.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"
#include "esphome/components/uart/uart.h"

#ifdef USE_CLIMATE
#include "esphome/components/climate/climate.h"
#endif
#ifdef USE_SENSOR
#include "esphome/components/sensor/sensor.h"
#endif
#ifdef USE_BINARY_SENSOR
#include "esphome/components/binary_sensor/binary_sensor.h"
#endif
#ifdef USE_SWITCH
#include "esphome/components/switch/switch.h"
#endif
#ifdef USE_TEXT_SENSOR
#include "esphome/components/text_sensor/text_sensor.h"
#endif

#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

namespace esphome {
namespace wavin_ahc9000 {

static const char *const TAG = "wavin_ahc9000";

// Wavin AHC9000 / Jablotron AC-116 Modbus RTU protocol constants
static constexpr uint8_t FC_READ = 0x43;
static constexpr uint8_t FC_WRITE = 0x44;
static constexpr uint8_t FC_WRITE_MASKED = 0x45;

static constexpr uint8_t CAT_MAIN = 0x00;
static constexpr uint8_t CAT_ELEMENTS = 0x01;
static constexpr uint8_t CAT_PACKED = 0x02;
static constexpr uint8_t CAT_CHANNELS = 0x03;
static constexpr uint8_t CAT_INFO = 0x07;

// Main category (0x00) registers
static constexpr uint8_t MAIN_STATUS_L = 0x08;
static constexpr uint16_t MAIN_STATUS_L_GLOB_STBY_MASK = 0x8000;
static constexpr uint16_t MAIN_STATUS_L_INLET_SENS_MASK = 0x0800;
static constexpr uint16_t MAIN_STATUS_L_DHW_SENS_MASK = 0x0400;
static constexpr uint8_t MAIN_DHW_SENSOR = 0x0E;
static constexpr uint8_t MAIN_INLET_SENSOR = 0x0F;
static constexpr uint8_t MAIN_TOTAL_CURRENT_L = 0x10;
static constexpr uint8_t MAIN_TOTAL_CURRENT_H = 0x11;

// Elements category (0x01) registers
static constexpr uint8_t ELEM_AIR_TEMPERATURE = 0x04;
static constexpr uint8_t ELEM_FLOOR_TEMPERATURE = 0x05;
static constexpr uint8_t ELEM_DEW_POINT_TEMPERATURE = 0x06;
static constexpr uint8_t ELEM_RELATIVE_HUMIDITY = 0x07;
static constexpr uint8_t ELEM_STATUS = 0x08;
static constexpr uint8_t ELEM_RSSI = 0x09;
static constexpr uint8_t ELEM_BATTERY_STATUS = 0x0A;

static constexpr uint16_t ELEM_STATUS_ALIVE_MASK = 0x8000;
static constexpr uint16_t ELEM_STATUS_LOST_MASK = 0x0800;
static constexpr uint16_t ELEM_STATUS_LOW_BATT_MASK = 0x0400;

// Packed data category (0x02) registers
static constexpr uint8_t PACKED_MANUAL_TEMPERATURE = 0x00;
static constexpr uint8_t PACKED_COMFORT_TEMPERATURE = 0x01;
static constexpr uint8_t PACKED_ECO_TEMPERATURE = 0x02;
static constexpr uint8_t PACKED_HOLIDAY_TEMPERATURE = 0x03;
static constexpr uint8_t PACKED_STANDBY_TEMPERATURE = 0x04;
static constexpr uint8_t PACKED_PARTY_TEMPERATURE = 0x05;
static constexpr uint8_t PACKED_CONFIGURATION = 0x07;
static constexpr uint8_t PACKED_MINIMUM_TEMPERATURE = 0x08;
static constexpr uint8_t PACKED_MAXIMUM_TEMPERATURE = 0x09;
static constexpr uint8_t PACKED_DESIRED_TEMPERATURE = 0x10;

static constexpr uint16_t PACKED_CFG_FLOOR_SENS_MASK = 0x8000;
static constexpr uint16_t PACKED_CFG_FLOOR_ENA_MASK = 0x4000;
static constexpr uint16_t PACKED_CFG_COOL_MODE_MASK = 0x2000;
static constexpr uint16_t PACKED_CFG_ADAPT_MODE_MASK = 0x1000;
static constexpr uint16_t PACKED_CFG_INT_LOCK_MASK = 0x0800;
static constexpr uint16_t PACKED_CFG_CTRL_LOCK_MASK = 0x0400;
static constexpr uint16_t PACKED_CFG_HOTEL_MODE_MASK = 0x0200;
static constexpr uint16_t PACKED_CFG_SCHED_ENA_MASK = 0x0008;
static constexpr uint16_t PACKED_CFG_MODE_MASK = 0x0007;
static constexpr uint16_t PACKED_CFG_MODE_KEEP_MASK = 0xFFF0;  // Clears SCHED_ENA + MODE[2:0]

static constexpr uint8_t WAVIN_MODE_MANUAL = 0x00;
static constexpr uint8_t WAVIN_MODE_STANDBY = 0x01;
static constexpr uint8_t WAVIN_MODE_ECO = 0x02;
static constexpr uint8_t WAVIN_MODE_COMFORT = 0x03;
static constexpr uint8_t WAVIN_MODE_PARTY = 0x04;
static constexpr uint8_t WAVIN_MODE_HOLIDAY = 0x05;

// Channels category (0x03) registers
static constexpr uint8_t CH_TIMER_EVENT = 0x00;
static constexpr uint8_t CH_CURRENT_CONSUMPTION = 0x01;
static constexpr uint8_t CH_PRIMARY_ELEMENT = 0x02;

static constexpr uint16_t CH_TIMER_EVENT_OVER_CURR_MASK = 0x8000;
static constexpr uint16_t CH_TIMER_EVENT_FROST_ALARM_MASK = 0x4000;
static constexpr uint16_t CH_TIMER_EVENT_BLKD_MASK = 0x1000;
static constexpr uint16_t CH_TIMER_EVENT_LOST_MASK = 0x0800;
static constexpr uint16_t CH_TIMER_EVENT_OUTP_ON_MASK = 0x0010;

static constexpr uint16_t CH_PRIMARY_ELEMENT_ALL_TP_LOST_MASK = 0x0400;
static constexpr uint16_t CH_PRIMARY_ELEMENT_ELEMENT_MASK = 0x003F;

// Info category (0x07) registers
static constexpr uint8_t INFO_ADDRESS_L = 0x00;

static constexpr uint16_t INVALID_TEMP_SENTINEL = 0x7FFF;
static constexpr float CURRENT_MA_PER_LSB = 0.54f;
static constexpr float ACTUATOR_VOLTAGE_V = 24.0f;
static constexpr uint8_t MAX_CHANNELS = 16;
static constexpr uint8_t MAX_WRITE_RETRIES = 2;

enum class SwitchFeature : uint8_t {
  CHILD_LOCK = 0,
  SERVICE_LOCK = 1,
  ADAPTIVE_MODE = 2,
  FLOOR_SENSOR_ENABLE = 3,
};

struct ChannelState {
  uint8_t primary_index{0};
  bool has_channel_data{false};
  bool has_element_data{false};
  bool has_packed_data{false};

  bool paired{false};
  bool all_tp_lost{false};
  bool elem_alive{false};
  bool elem_lost{false};
  bool low_battery{false};
  bool heating{false};
  bool overcurrent{false};
  bool frost_alarm{false};
  bool blocked{false};
  bool floor_sensor_present{false};

  float current_temp_c{NAN};
  float floor_temp_c{NAN};
  float dew_point_c{NAN};
  float humidity_pct{NAN};
  float manual_temp_c{NAN};
  float desired_temp_c{NAN};
  float setpoint_c{NAN};
  float min_temp_c{5.0f};
  float max_temp_c{35.0f};

  uint8_t battery_pct{0};
  bool has_battery{false};
  float rssi_cu_dbm{NAN};
  float rssi_el_dbm{NAN};
  float current_ma{NAN};
  float power_w{NAN};

  uint16_t configuration{0};
  uint8_t raw_mode{WAVIN_MODE_MANUAL};
  bool schedule_enabled{false};

  bool is_online() const {
    if (!paired)
      return false;
    if (all_tp_lost)
      return false;
    if (has_element_data)
      return elem_alive && !elem_lost;
    return true;
  }
};

struct GatewayState {
  bool has_info{false};
  bool has_main{false};
  uint32_t physical_address{0};
  std::string device_name;
  std::string hardware_version;
  std::string software_version;

  bool global_standby{false};
  bool inlet_sensor_present{false};
  bool dhw_sensor_present{false};
  float inlet_temp_c{NAN};
  float dhw_temp_c{NAN};
  float total_current_ma{NAN};
  float total_power_w{NAN};
};

struct ModbusTransaction {
  uint8_t function_code{FC_READ};
  uint8_t channel{0};  // 1..16 for channel-scoped requests, 0 for main/info
  uint8_t category{0};
  uint8_t page{0};
  uint8_t index{0};
  uint8_t count{1};
  uint16_t write_data{0};
  uint16_t write_mask{0xFFFF};
  uint8_t retries_left{0};
};

class WavinAHC9000Component;

#ifdef USE_CLIMATE
class WavinZoneClimate : public climate::Climate {
 public:
  WavinZoneClimate(WavinAHC9000Component *parent, std::vector<uint8_t> channels, bool enable_presets);
  void update_from_hub();
  bool watches_channel(uint8_t channel) const;

 protected:
  climate::ClimateTraits traits() override;
  void control(const climate::ClimateCall &call) override;

  WavinAHC9000Component *parent_;
  std::vector<uint8_t> channels_;
  bool enable_presets_{true};
  bool has_published_{false};
};
#endif

#ifdef USE_SWITCH
class WavinChannelSwitch : public switch_::Switch {
 public:
  WavinChannelSwitch(WavinAHC9000Component *parent, std::vector<uint8_t> channels, SwitchFeature feature);
  void update_from_hub();
  bool watches_channel(uint8_t channel) const;

 protected:
  void write_state(bool state) override;

  WavinAHC9000Component *parent_;
  std::vector<uint8_t> channels_;
  SwitchFeature feature_;
};
#endif

class WavinAHC9000Component : public PollingComponent, public uart::UARTDevice {
 public:
  WavinAHC9000Component() = default;

  void set_address(uint8_t address) { this->address_ = address; }
  void set_flow_control_pin(GPIOPin *pin) { this->flow_control_pin_ = pin; }
  void set_receive_timeout_ms(uint32_t timeout_ms) { this->receive_timeout_ms_ = timeout_ms; }

  const ChannelState &get_channel_data(uint8_t channel) const;
  const GatewayState &get_gateway_data() const { return this->gateway_; }

  // Entity registrations called from Python codegen
#ifdef USE_CLIMATE
  void register_climate(WavinZoneClimate *climate_entity) { this->climates_.push_back(climate_entity); }
#endif
#ifdef USE_SWITCH
  void register_switch(WavinChannelSwitch *switch_entity) { this->switches_.push_back(switch_entity); }
#endif

#ifdef USE_SENSOR
  void set_channel_temperature_sensor(uint8_t ch, sensor::Sensor *s);
  void set_channel_floor_temperature_sensor(uint8_t ch, sensor::Sensor *s);
  void set_channel_dew_point_sensor(uint8_t ch, sensor::Sensor *s);
  void set_channel_humidity_sensor(uint8_t ch, sensor::Sensor *s);
  void set_channel_battery_sensor(uint8_t ch, sensor::Sensor *s);
  void set_channel_rssi_sensor(uint8_t ch, sensor::Sensor *s);
  void set_channel_rssi_element_sensor(uint8_t ch, sensor::Sensor *s);
  void set_channel_current_sensor(uint8_t ch, sensor::Sensor *s);
  void set_channel_power_sensor(uint8_t ch, sensor::Sensor *s);
  void set_channel_desired_temperature_sensor(uint8_t ch, sensor::Sensor *s);

  void set_total_current_sensor(sensor::Sensor *s) {
    this->total_current_sensor_ = s;
    this->poll_main_ = true;
  }
  void set_total_power_sensor(sensor::Sensor *s) {
    this->total_power_sensor_ = s;
    this->poll_main_ = true;
  }
  void set_inlet_temperature_sensor(sensor::Sensor *s) {
    this->inlet_temperature_sensor_ = s;
    this->poll_main_ = true;
  }
  void set_dhw_temperature_sensor(sensor::Sensor *s) {
    this->dhw_temperature_sensor_ = s;
    this->poll_main_ = true;
  }
#endif

#ifdef USE_BINARY_SENSOR
  void set_channel_paired_sensor(uint8_t ch, binary_sensor::BinarySensor *s);
  void set_channel_online_sensor(uint8_t ch, binary_sensor::BinarySensor *s);
  void set_channel_lost_sensor(uint8_t ch, binary_sensor::BinarySensor *s);
  void set_channel_low_battery_sensor(uint8_t ch, binary_sensor::BinarySensor *s);
  void set_channel_overcurrent_sensor(uint8_t ch, binary_sensor::BinarySensor *s);
  void set_channel_frost_alarm_sensor(uint8_t ch, binary_sensor::BinarySensor *s);
  void set_channel_blocked_sensor(uint8_t ch, binary_sensor::BinarySensor *s);
  void set_channel_floor_sensor_present_sensor(uint8_t ch, binary_sensor::BinarySensor *s);
  void add_heating_demand_sensor(std::vector<uint8_t> channels, binary_sensor::BinarySensor *s);

  void set_global_standby_sensor(binary_sensor::BinarySensor *s) {
    this->global_standby_sensor_ = s;
    this->poll_main_ = true;
  }
#endif

#ifdef USE_TEXT_SENSOR
  void set_device_name_text_sensor(text_sensor::TextSensor *s) { this->device_name_sensor_ = s; }
  void set_hardware_version_text_sensor(text_sensor::TextSensor *s) { this->hardware_version_sensor_ = s; }
  void set_software_version_text_sensor(text_sensor::TextSensor *s) { this->software_version_sensor_ = s; }
#endif

  // Control commands routed through unified Modbus FSM
  void write_setpoint(const std::vector<uint8_t> &channels, float celsius, bool ensure_manual_mode);
  void write_wavin_mode(const std::vector<uint8_t> &channels, uint8_t wavin_mode);
  void write_config_bit(const std::vector<uint8_t> &channels, uint16_t bit_mask, bool enabled);

  void setup() override;
  void dump_config() override;
  void update() override;
  void loop() override;

 protected:
  static uint16_t crc16_(const uint8_t *frame, size_t len);
  static float decode_rssi_byte_(uint8_t raw_byte);
  static uint16_t feature_to_mask_(SwitchFeature feature);

  void queue_read_(uint8_t channel, uint8_t category, uint8_t page, uint8_t index, uint8_t count,
                   bool front = false);
  void queue_write_(uint8_t channel, uint8_t category, uint8_t page, uint8_t index, uint16_t value);
  void queue_write_masked_(uint8_t channel, uint8_t category, uint8_t page, uint8_t index, uint16_t keep_mask,
                           uint16_t data);

  void transmit_transaction_(const ModbusTransaction &tx);
  void handle_response_(const ModbusTransaction &tx, const std::vector<uint16_t> &regs);
  void handle_transaction_failure_(const ModbusTransaction &tx, const char *reason);

  void publish_channel_entities_(uint8_t channel);
  void publish_gateway_entities_();
  void publish_info_entities_();

#ifdef USE_SENSOR
  static void publish_sensor_if_changed_(sensor::Sensor *s, float value, float epsilon = 0.01f);
#endif
#ifdef USE_BINARY_SENSOR
  static void publish_binary_if_changed_(binary_sensor::BinarySensor *s, bool value);
#endif

  enum class FSMState : uint8_t {
    IDLE = 0,
    WAITING = 1,
  };

  uint8_t address_{0x01};
  uint32_t receive_timeout_ms_{250};
  GPIOPin *flow_control_pin_{nullptr};
  bool poll_main_{false};

  FSMState fsm_state_{FSMState::IDLE};
  std::deque<ModbusTransaction> tx_queue_;
  ModbusTransaction current_tx_{};
  std::vector<uint8_t> rx_buf_;
  uint32_t last_tx_time_{0};
  uint32_t last_rx_done_time_{0};

  GatewayState gateway_{};
  std::array<ChannelState, MAX_CHANNELS> channels_{};

#ifdef USE_CLIMATE
  std::vector<WavinZoneClimate *> climates_;
#endif
#ifdef USE_SWITCH
  std::vector<WavinChannelSwitch *> switches_;
#endif

#ifdef USE_SENSOR
  struct ChannelSensors {
    sensor::Sensor *temperature{nullptr};
    sensor::Sensor *floor_temperature{nullptr};
    sensor::Sensor *dew_point{nullptr};
    sensor::Sensor *humidity{nullptr};
    sensor::Sensor *battery{nullptr};
    sensor::Sensor *rssi{nullptr};
    sensor::Sensor *rssi_element{nullptr};
    sensor::Sensor *current{nullptr};
    sensor::Sensor *power{nullptr};
    sensor::Sensor *desired_temperature{nullptr};
  };
  std::array<ChannelSensors, MAX_CHANNELS> channel_sensors_{};
  sensor::Sensor *total_current_sensor_{nullptr};
  sensor::Sensor *total_power_sensor_{nullptr};
  sensor::Sensor *inlet_temperature_sensor_{nullptr};
  sensor::Sensor *dhw_temperature_sensor_{nullptr};
#endif

#ifdef USE_BINARY_SENSOR
  struct ChannelBinarySensors {
    binary_sensor::BinarySensor *paired{nullptr};
    binary_sensor::BinarySensor *online{nullptr};
    binary_sensor::BinarySensor *lost{nullptr};
    binary_sensor::BinarySensor *low_battery{nullptr};
    binary_sensor::BinarySensor *overcurrent{nullptr};
    binary_sensor::BinarySensor *frost_alarm{nullptr};
    binary_sensor::BinarySensor *blocked{nullptr};
    binary_sensor::BinarySensor *floor_sensor_present{nullptr};
  };
  struct HeatingDemandEntry {
    std::vector<uint8_t> channels;
    binary_sensor::BinarySensor *sensor{nullptr};
  };
  std::array<ChannelBinarySensors, MAX_CHANNELS> channel_binary_sensors_{};
  std::vector<HeatingDemandEntry> heating_demand_sensors_;
  binary_sensor::BinarySensor *global_standby_sensor_{nullptr};
#endif

#ifdef USE_TEXT_SENSOR
  text_sensor::TextSensor *device_name_sensor_{nullptr};
  text_sensor::TextSensor *hardware_version_sensor_{nullptr};
  text_sensor::TextSensor *software_version_sensor_{nullptr};
#endif
};

}  // namespace wavin_ahc9000
}  // namespace esphome
