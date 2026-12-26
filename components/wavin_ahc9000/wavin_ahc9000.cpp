#include "wavin_ahc9000.h"

#include <algorithm>
#include <cstdio>

namespace esphome {
namespace wavin_ahc9000 {

static constexpr uint32_t INTER_FRAME_DELAY_MS = 25;
static constexpr size_t MAX_TX_QUEUE_SIZE = 96;

uint16_t WavinAHC9000Component::crc16_(const uint8_t *frame, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; i++) {
    crc ^= frame[i];
    for (uint8_t j = 0; j < 8; j++) {
      bool lsb = (crc & 0x0001) != 0;
      crc >>= 1;
      if (lsb)
        crc ^= 0xA001;
    }
  }
  return crc;
}

float WavinAHC9000Component::decode_rssi_byte_(uint8_t raw_byte) {
  // AC-116 manual 1.3.11: signed 8-bit value, 0x00 = -74.0 dBm, 1 LSB = 0.5 dBm
  int8_t signed_steps = static_cast<int8_t>(raw_byte);
  return -74.0f + (static_cast<float>(signed_steps) * 0.5f);
}

uint16_t WavinAHC9000Component::feature_to_mask_(SwitchFeature feature) {
  switch (feature) {
    case SwitchFeature::CHILD_LOCK:
      return PACKED_CFG_CTRL_LOCK_MASK;
    case SwitchFeature::SERVICE_LOCK:
      return PACKED_CFG_INT_LOCK_MASK;
    case SwitchFeature::ADAPTIVE_MODE:
      return PACKED_CFG_ADAPT_MODE_MASK;
    case SwitchFeature::FLOOR_SENSOR_ENABLE:
      return PACKED_CFG_FLOOR_ENA_MASK;
  }
  return 0;
}

const ChannelState &WavinAHC9000Component::get_channel_data(uint8_t channel) const {
  static const ChannelState empty_state{};
  if (channel >= 1 && channel <= MAX_CHANNELS) {
    return this->channels_[channel - 1];
  }
  return empty_state;
}

#ifdef USE_SENSOR
void WavinAHC9000Component::set_channel_temperature_sensor(uint8_t ch, sensor::Sensor *s) {
  if (ch >= 1 && ch <= MAX_CHANNELS)
    this->channel_sensors_[ch - 1].temperature = s;
}
void WavinAHC9000Component::set_channel_floor_temperature_sensor(uint8_t ch, sensor::Sensor *s) {
  if (ch >= 1 && ch <= MAX_CHANNELS)
    this->channel_sensors_[ch - 1].floor_temperature = s;
}
void WavinAHC9000Component::set_channel_dew_point_sensor(uint8_t ch, sensor::Sensor *s) {
  if (ch >= 1 && ch <= MAX_CHANNELS)
    this->channel_sensors_[ch - 1].dew_point = s;
}
void WavinAHC9000Component::set_channel_humidity_sensor(uint8_t ch, sensor::Sensor *s) {
  if (ch >= 1 && ch <= MAX_CHANNELS)
    this->channel_sensors_[ch - 1].humidity = s;
}
void WavinAHC9000Component::set_channel_battery_sensor(uint8_t ch, sensor::Sensor *s) {
  if (ch >= 1 && ch <= MAX_CHANNELS)
    this->channel_sensors_[ch - 1].battery = s;
}
void WavinAHC9000Component::set_channel_rssi_sensor(uint8_t ch, sensor::Sensor *s) {
  if (ch >= 1 && ch <= MAX_CHANNELS)
    this->channel_sensors_[ch - 1].rssi = s;
}
void WavinAHC9000Component::set_channel_rssi_element_sensor(uint8_t ch, sensor::Sensor *s) {
  if (ch >= 1 && ch <= MAX_CHANNELS)
    this->channel_sensors_[ch - 1].rssi_element = s;
}
void WavinAHC9000Component::set_channel_current_sensor(uint8_t ch, sensor::Sensor *s) {
  if (ch >= 1 && ch <= MAX_CHANNELS)
    this->channel_sensors_[ch - 1].current = s;
}
void WavinAHC9000Component::set_channel_power_sensor(uint8_t ch, sensor::Sensor *s) {
  if (ch >= 1 && ch <= MAX_CHANNELS)
    this->channel_sensors_[ch - 1].power = s;
}
void WavinAHC9000Component::set_channel_desired_temperature_sensor(uint8_t ch, sensor::Sensor *s) {
  if (ch >= 1 && ch <= MAX_CHANNELS)
    this->channel_sensors_[ch - 1].desired_temperature = s;
}

void WavinAHC9000Component::publish_sensor_if_changed_(sensor::Sensor *s, float value, float epsilon) {
  if (s == nullptr || std::isnan(value))
    return;
  if (!s->has_state() || std::abs(s->state - value) >= epsilon) {
    s->publish_state(value);
  }
}
#endif

#ifdef USE_BINARY_SENSOR
void WavinAHC9000Component::set_channel_paired_sensor(uint8_t ch, binary_sensor::BinarySensor *s) {
  if (ch >= 1 && ch <= MAX_CHANNELS)
    this->channel_binary_sensors_[ch - 1].paired = s;
}
void WavinAHC9000Component::set_channel_online_sensor(uint8_t ch, binary_sensor::BinarySensor *s) {
  if (ch >= 1 && ch <= MAX_CHANNELS)
    this->channel_binary_sensors_[ch - 1].online = s;
}
void WavinAHC9000Component::set_channel_lost_sensor(uint8_t ch, binary_sensor::BinarySensor *s) {
  if (ch >= 1 && ch <= MAX_CHANNELS)
    this->channel_binary_sensors_[ch - 1].lost = s;
}
void WavinAHC9000Component::set_channel_low_battery_sensor(uint8_t ch, binary_sensor::BinarySensor *s) {
  if (ch >= 1 && ch <= MAX_CHANNELS)
    this->channel_binary_sensors_[ch - 1].low_battery = s;
}
void WavinAHC9000Component::set_channel_overcurrent_sensor(uint8_t ch, binary_sensor::BinarySensor *s) {
  if (ch >= 1 && ch <= MAX_CHANNELS)
    this->channel_binary_sensors_[ch - 1].overcurrent = s;
}
void WavinAHC9000Component::set_channel_frost_alarm_sensor(uint8_t ch, binary_sensor::BinarySensor *s) {
  if (ch >= 1 && ch <= MAX_CHANNELS)
    this->channel_binary_sensors_[ch - 1].frost_alarm = s;
}
void WavinAHC9000Component::set_channel_blocked_sensor(uint8_t ch, binary_sensor::BinarySensor *s) {
  if (ch >= 1 && ch <= MAX_CHANNELS)
    this->channel_binary_sensors_[ch - 1].blocked = s;
}
void WavinAHC9000Component::set_channel_floor_sensor_present_sensor(uint8_t ch, binary_sensor::BinarySensor *s) {
  if (ch >= 1 && ch <= MAX_CHANNELS)
    this->channel_binary_sensors_[ch - 1].floor_sensor_present = s;
}
void WavinAHC9000Component::add_heating_demand_sensor(std::vector<uint8_t> channels, binary_sensor::BinarySensor *s) {
  if (s != nullptr && !channels.empty()) {
    this->heating_demand_sensors_.push_back({std::move(channels), s});
  }
}

void WavinAHC9000Component::publish_binary_if_changed_(binary_sensor::BinarySensor *s, bool value) {
  if (s == nullptr)
    return;
  if (!s->has_state() || s->state != value) {
    s->publish_state(value);
  }
}
#endif

void WavinAHC9000Component::setup() {
  ESP_LOGCONFIG(TAG, "Setting up Wavin AHC9000 Modbus RTU hub...");
  this->rx_buf_.reserve(64);
  if (this->flow_control_pin_ != nullptr) {
    this->flow_control_pin_->setup();
    this->flow_control_pin_->digital_write(false);
  }
  // Read controller INFO registers (0x00..0x04) on startup
  this->queue_read_(0, CAT_INFO, 0, INFO_ADDRESS_L, 5);
}

void WavinAHC9000Component::dump_config() {
  ESP_LOGCONFIG(TAG, "Wavin AHC9000 hub:");
  ESP_LOGCONFIG(TAG, "  Modbus address: 0x%02X", this->address_);
  ESP_LOGCONFIG(TAG, "  Receive timeout: %u ms", this->receive_timeout_ms_);
  LOG_PIN("  Flow control pin: ", this->flow_control_pin_);
  LOG_UPDATE_INTERVAL(this);
  if (this->gateway_.has_info) {
    ESP_LOGCONFIG(TAG, "  Controller model: %s", this->gateway_.device_name.c_str());
    ESP_LOGCONFIG(TAG, "  Hardware version: %s", this->gateway_.hardware_version.c_str());
    ESP_LOGCONFIG(TAG, "  Software version: %s", this->gateway_.software_version.c_str());
  }
}

void WavinAHC9000Component::update() {
  // Prevent unbounded queue growth when RS-485 bus is slow or disconnected
  if (!this->tx_queue_.empty()) {
    ESP_LOGW(TAG, "Previous Modbus poll cycle still active (%u queued); skipping cycle",
             static_cast<unsigned>(this->tx_queue_.size()));
    return;
  }

  if (!this->gateway_.has_info) {
    this->queue_read_(0, CAT_INFO, 0, INFO_ADDRESS_L, 5);
  }

  if (this->poll_main_) {
    // Read MAIN registers 0x08..0x11 (STATUS_L through TOTAL_CURRENT_H) in 1 frame
    this->queue_read_(0, CAT_MAIN, 0, MAIN_STATUS_L, 10);
  }

  // Read CHANNELS registers 0x00..0x02 (TIMER_EVENT, CURRENT_CONSUMPTION, PRIMARY_ELEMENT)
  // in 1 frame per channel. Paired channels dynamically queue ELEMENTS + PACKED reads.
  for (uint8_t ch = 1; ch <= MAX_CHANNELS; ch++) {
    this->queue_read_(ch, CAT_CHANNELS, ch - 1, CH_TIMER_EVENT, 3);
  }
}

void WavinAHC9000Component::queue_read_(uint8_t channel, uint8_t category, uint8_t page, uint8_t index, uint8_t count,
                                        bool front) {
  if (this->tx_queue_.size() >= MAX_TX_QUEUE_SIZE) {
    ESP_LOGW(TAG, "Modbus TX queue full; dropping read (cat=0x%02X page=%u idx=0x%02X)", category, page, index);
    return;
  }
  ModbusTransaction tx{};
  tx.function_code = FC_READ;
  tx.channel = channel;
  tx.category = category;
  tx.page = page;
  tx.index = index;
  tx.count = count;
  tx.retries_left = 0;
  if (front) {
    this->tx_queue_.push_front(tx);
  } else {
    this->tx_queue_.push_back(tx);
  }
}

void WavinAHC9000Component::queue_write_(uint8_t channel, uint8_t category, uint8_t page, uint8_t index,
                                         uint16_t value) {
  ModbusTransaction tx{};
  tx.function_code = FC_WRITE;
  tx.channel = channel;
  tx.category = category;
  tx.page = page;
  tx.index = index;
  tx.count = 1;
  tx.write_data = value;
  tx.retries_left = MAX_WRITE_RETRIES;
  this->tx_queue_.push_front(tx);
}

void WavinAHC9000Component::queue_write_masked_(uint8_t channel, uint8_t category, uint8_t page, uint8_t index,
                                                uint16_t keep_mask, uint16_t data) {
  ModbusTransaction tx{};
  tx.function_code = FC_WRITE_MASKED;
  tx.channel = channel;
  tx.category = category;
  tx.page = page;
  tx.index = index;
  tx.count = 1;
  tx.write_data = data;
  tx.write_mask = keep_mask;
  tx.retries_left = MAX_WRITE_RETRIES;
  this->tx_queue_.push_front(tx);
}

void WavinAHC9000Component::write_setpoint(const std::vector<uint8_t> &channels, float celsius,
                                           bool ensure_manual_mode) {
  float clamped = std::max(5.0f, std::min(35.0f, celsius));
  uint16_t raw_temp = static_cast<uint16_t>(std::lround(clamped * 10.0f));
  for (uint8_t ch : channels) {
    if (ch < 1 || ch > MAX_CHANNELS)
      continue;
    if (ensure_manual_mode) {
      // Queue mode switch (executed after setpoint or before; push_front reverses order)
      this->queue_write_masked_(ch, CAT_PACKED, ch - 1, PACKED_CONFIGURATION, PACKED_CFG_MODE_KEEP_MASK,
                                WAVIN_MODE_MANUAL);
    }
    this->queue_write_(ch, CAT_PACKED, ch - 1, PACKED_MANUAL_TEMPERATURE, raw_temp);
  }
}

void WavinAHC9000Component::write_wavin_mode(const std::vector<uint8_t> &channels, uint8_t wavin_mode) {
  // Always clear SCHED_ENA (bit 3) along with MODE[2:0] via 0xFFF0 so we never enter
  // the forbidden SCHED_ENA=1, MODE=01 (TEMPORARY STANDBY) state.
  uint16_t data = static_cast<uint16_t>(wavin_mode & PACKED_CFG_MODE_MASK);
  for (uint8_t ch : channels) {
    if (ch < 1 || ch > MAX_CHANNELS)
      continue;
    this->queue_write_masked_(ch, CAT_PACKED, ch - 1, PACKED_CONFIGURATION, PACKED_CFG_MODE_KEEP_MASK, data);
  }
}

void WavinAHC9000Component::write_config_bit(const std::vector<uint8_t> &channels, uint16_t bit_mask, bool enabled) {
  if (bit_mask == 0)
    return;
  uint16_t keep_mask = static_cast<uint16_t>(~bit_mask);
  uint16_t data = enabled ? bit_mask : 0x0000;
  for (uint8_t ch : channels) {
    if (ch < 1 || ch > MAX_CHANNELS)
      continue;
    this->queue_write_masked_(ch, CAT_PACKED, ch - 1, PACKED_CONFIGURATION, keep_mask, data);
  }
}

void WavinAHC9000Component::transmit_transaction_(const ModbusTransaction &tx) {
  uint8_t frame[12];
  size_t payload_len = 0;

  frame[0] = this->address_;
  frame[1] = tx.function_code;
  frame[2] = tx.category;
  frame[3] = tx.index;
  frame[4] = tx.page;
  frame[5] = tx.count;

  if (tx.function_code == FC_READ) {
    payload_len = 6;
  } else if (tx.function_code == FC_WRITE) {
    frame[6] = static_cast<uint8_t>(tx.write_data >> 8);
    frame[7] = static_cast<uint8_t>(tx.write_data & 0xFF);
    payload_len = 8;
  } else if (tx.function_code == FC_WRITE_MASKED) {
    // AC-116 manual 4.5 (p. 41): 2 bytes Data (Hi, Lo) followed by 2 bytes Mask (Hi, Lo)
    frame[6] = static_cast<uint8_t>(tx.write_data >> 8);
    frame[7] = static_cast<uint8_t>(tx.write_data & 0xFF);
    frame[8] = static_cast<uint8_t>(tx.write_mask >> 8);
    frame[9] = static_cast<uint8_t>(tx.write_mask & 0xFF);
    payload_len = 10;
  } else {
    return;
  }

  uint16_t crc = crc16_(frame, payload_len);
  frame[payload_len] = static_cast<uint8_t>(crc & 0xFF);
  frame[payload_len + 1] = static_cast<uint8_t>(crc >> 8);

  // Drain any stale RX bytes before transmitting on half-duplex RS-485
  while (this->available()) {
    uint8_t discard = 0;
    this->read_byte(&discard);
  }
  this->rx_buf_.clear();

  if (this->flow_control_pin_ != nullptr) {
    this->flow_control_pin_->digital_write(true);
  }
  this->write_array(frame, payload_len + 2);
  this->flush();
  if (this->flow_control_pin_ != nullptr) {
    delayMicroseconds(200);
    this->flow_control_pin_->digital_write(false);
  }
}

void WavinAHC9000Component::loop() {
  while (this->available()) {
    uint8_t b = 0;
    this->read_byte(&b);
    if (this->fsm_state_ == FSMState::WAITING) {
      this->rx_buf_.push_back(b);
    }
  }

  uint32_t now = millis();

  if (this->fsm_state_ == FSMState::IDLE) {
    if (!this->tx_queue_.empty() && (now - this->last_rx_done_time_ >= INTER_FRAME_DELAY_MS)) {
      this->current_tx_ = this->tx_queue_.front();
      this->tx_queue_.pop_front();
      this->transmit_transaction_(this->current_tx_);
      this->last_tx_time_ = now;
      this->fsm_state_ = FSMState::WAITING;
    }
    return;
  }

  // FSMState::WAITING
  uint8_t expected_fc = this->current_tx_.function_code;
  uint8_t exception_fc = static_cast<uint8_t>(expected_fc | 0x80);

  // Strip leading noise bytes until [address, expected_fc | exception_fc]
  while (this->rx_buf_.size() >= 2) {
    if (this->rx_buf_[0] == this->address_ && (this->rx_buf_[1] == expected_fc || this->rx_buf_[1] == exception_fc)) {
      break;
    }
    this->rx_buf_.erase(this->rx_buf_.begin());
  }

  // Handle 5-byte Modbus exception frames immediately (AC-116 manual 4.1-4.5)
  if (this->rx_buf_.size() >= 5 && this->rx_buf_[1] == exception_fc) {
    if (crc16_(this->rx_buf_.data(), 5) == 0) {
      uint8_t exc_code = this->rx_buf_[2];
      ESP_LOGW(TAG, "Modbus exception 0x%02X for FC=0x%02X cat=0x%02X page=%u idx=0x%02X", exc_code, expected_fc,
               this->current_tx_.category, this->current_tx_.page, this->current_tx_.index);
      this->rx_buf_.clear();
      this->fsm_state_ = FSMState::IDLE;
      this->last_rx_done_time_ = now;
      this->handle_transaction_failure_(this->current_tx_, "exception");
      return;
    }
  }

  // Handle normal response frames: [addr, fc, byte_cnt, data..., crc_lo, crc_hi]
  if (this->rx_buf_.size() >= 5 && this->rx_buf_[1] == expected_fc) {
    uint8_t byte_cnt = this->rx_buf_[2];
    uint8_t expected_byte_cnt = static_cast<uint8_t>(this->current_tx_.count * 2);
    if (byte_cnt != expected_byte_cnt) {
      // Malformed header byte count; drop leading byte and resync
      this->rx_buf_.erase(this->rx_buf_.begin());
    } else {
      size_t expected_len = 5 + static_cast<size_t>(byte_cnt);
      if (this->rx_buf_.size() >= expected_len) {
        if (crc16_(this->rx_buf_.data(), expected_len) == 0) {
          std::vector<uint16_t> registers;
          registers.reserve(this->current_tx_.count);
          for (size_t i = 0; i + 1 < byte_cnt; i += 2) {
            uint16_t val = (static_cast<uint16_t>(this->rx_buf_[3 + i]) << 8) | this->rx_buf_[3 + i + 1];
            registers.push_back(val);
          }
          this->rx_buf_.clear();
          this->fsm_state_ = FSMState::IDLE;
          this->last_rx_done_time_ = now;
          this->handle_response_(this->current_tx_, registers);
          return;
        }
        ESP_LOGW(TAG, "Modbus CRC error for FC=0x%02X cat=0x%02X page=%u idx=0x%02X", expected_fc,
                 this->current_tx_.category, this->current_tx_.page, this->current_tx_.index);
        this->rx_buf_.clear();
        this->fsm_state_ = FSMState::IDLE;
        this->last_rx_done_time_ = now;
        this->handle_transaction_failure_(this->current_tx_, "crc_error");
        return;
      }
    }
  }

  if (now - this->last_tx_time_ > this->receive_timeout_ms_) {
    ESP_LOGD(TAG, "Modbus timeout (%u ms) for FC=0x%02X cat=0x%02X page=%u idx=0x%02X", this->receive_timeout_ms_,
             expected_fc, this->current_tx_.category, this->current_tx_.page, this->current_tx_.index);
    this->rx_buf_.clear();
    this->fsm_state_ = FSMState::IDLE;
    this->last_rx_done_time_ = now;
    this->handle_transaction_failure_(this->current_tx_, "timeout");
  }
}

void WavinAHC9000Component::handle_transaction_failure_(const ModbusTransaction &tx, const char *reason) {
  if (tx.function_code != FC_READ && tx.retries_left > 0) {
    ModbusTransaction retry = tx;
    retry.retries_left--;
    ESP_LOGW(TAG, "Retrying Modbus write (reason=%s, retries_left=%u, ch=%u, idx=0x%02X)", reason, retry.retries_left,
             retry.channel, retry.index);
    this->tx_queue_.push_front(retry);
  }
}

void WavinAHC9000Component::handle_response_(const ModbusTransaction &tx, const std::vector<uint16_t> &regs) {
  if (regs.empty())
    return;

  // Write ACK: schedule a read-back once no more writes are queued for this channel
  if (tx.function_code == FC_WRITE || tx.function_code == FC_WRITE_MASKED) {
    ESP_LOGD(TAG, "Modbus write confirmed (ch=%u, cat=0x%02X, idx=0x%02X, written=0x%04X)", tx.channel, tx.category,
             tx.index, regs[0]);
    bool has_more_writes_for_channel =
        !this->tx_queue_.empty() && this->tx_queue_.front().function_code != FC_READ &&
        this->tx_queue_.front().channel == tx.channel;
    if (!has_more_writes_for_channel && tx.channel >= 1 && tx.channel <= MAX_CHANNELS) {
      this->queue_read_(tx.channel, CAT_PACKED, tx.channel - 1, PACKED_MANUAL_TEMPERATURE, 17, true);
    }
    return;
  }

  // INFO category (0x07): 5 registers (0x00..0x04)
  if (tx.category == CAT_INFO && tx.index == INFO_ADDRESS_L && regs.size() >= 5) {
    this->gateway_.physical_address = static_cast<uint32_t>(regs[0]) | (static_cast<uint32_t>(regs[1]) << 16);

    char buf[24];
    uint8_t hw_num = static_cast<uint8_t>(regs[2] & 0x7F);
    std::snprintf(buf, sizeof(buf), "MC110%02u", hw_num);
    this->gateway_.hardware_version = buf;

    // AC-116 manual 1.9.5: SWVERS[7:0] is BCD in bits 11:4, BETA[3:0] in bits 3:0
    uint8_t sw_bcd = static_cast<uint8_t>((regs[3] >> 4) & 0xFF);
    uint8_t sw_beta = static_cast<uint8_t>(regs[3] & 0x0F);
    if (sw_beta != 0) {
      std::snprintf(buf, sizeof(buf), "MC610%02Xb%02u", sw_bcd, sw_beta);
    } else {
      std::snprintf(buf, sizeof(buf), "MC610%02X", sw_bcd);
    }
    this->gateway_.software_version = buf;

    std::snprintf(buf, sizeof(buf), "AC-%u", static_cast<unsigned>(regs[4]));
    this->gateway_.device_name = buf;

    this->gateway_.has_info = true;
    ESP_LOGI(TAG, "Connected to %s (HW: %s, SW: %s, addr: 0x%08X)", this->gateway_.device_name.c_str(),
             this->gateway_.hardware_version.c_str(), this->gateway_.software_version.c_str(),
             static_cast<unsigned>(this->gateway_.physical_address));
    this->publish_info_entities_();
    return;
  }

  // MAIN category (0x00): 10 registers (0x08..0x11)
  if (tx.category == CAT_MAIN && tx.index == MAIN_STATUS_L && regs.size() >= 10) {
    uint16_t status_l = regs[0];
    this->gateway_.global_standby = (status_l & MAIN_STATUS_L_GLOB_STBY_MASK) != 0;
    this->gateway_.inlet_sensor_present = (status_l & MAIN_STATUS_L_INLET_SENS_MASK) != 0;
    this->gateway_.dhw_sensor_present = (status_l & MAIN_STATUS_L_DHW_SENS_MASK) != 0;

    uint16_t dhw_raw = regs[MAIN_DHW_SENSOR - MAIN_STATUS_L];
    uint16_t inlet_raw = regs[MAIN_INLET_SENSOR - MAIN_STATUS_L];
    this->gateway_.dhw_temp_c =
        (this->gateway_.dhw_sensor_present && dhw_raw != INVALID_TEMP_SENTINEL)
            ? (static_cast<int16_t>(dhw_raw) / 10.0f)
            : NAN;
    this->gateway_.inlet_temp_c =
        (this->gateway_.inlet_sensor_present && inlet_raw != INVALID_TEMP_SENTINEL)
            ? (static_cast<int16_t>(inlet_raw) / 10.0f)
            : NAN;

    uint32_t total_curr_raw = static_cast<uint32_t>(regs[MAIN_TOTAL_CURRENT_L - MAIN_STATUS_L]) |
                              (static_cast<uint32_t>(regs[MAIN_TOTAL_CURRENT_H - MAIN_STATUS_L]) << 16);
    this->gateway_.total_current_ma = static_cast<float>(total_curr_raw) * CURRENT_MA_PER_LSB;
    this->gateway_.total_power_w = (ACTUATOR_VOLTAGE_V * this->gateway_.total_current_ma) / 1000.0f;
    this->gateway_.has_main = true;
    this->publish_gateway_entities_();
    return;
  }

  if (tx.channel < 1 || tx.channel > MAX_CHANNELS)
    return;
  auto &st = this->channels_[tx.channel - 1];

  // CHANNELS category (0x03): 3 registers (0x00..0x02)
  if (tx.category == CAT_CHANNELS && tx.index == CH_TIMER_EVENT && regs.size() >= 3) {
    uint16_t timer_event = regs[0];
    uint16_t current_raw = regs[1];
    uint16_t primary_elem = regs[2];

    st.overcurrent = (timer_event & CH_TIMER_EVENT_OVER_CURR_MASK) != 0;
    st.frost_alarm = (timer_event & CH_TIMER_EVENT_FROST_ALARM_MASK) != 0;
    st.blocked = (timer_event & CH_TIMER_EVENT_BLKD_MASK) != 0;
    st.heating = (timer_event & CH_TIMER_EVENT_OUTP_ON_MASK) != 0;

    st.current_ma = static_cast<float>(current_raw) * CURRENT_MA_PER_LSB;
    st.power_w = (ACTUATOR_VOLTAGE_V * st.current_ma) / 1000.0f;

    st.primary_index = static_cast<uint8_t>(primary_elem & CH_PRIMARY_ELEMENT_ELEMENT_MASK);
    st.all_tp_lost = (primary_elem & CH_PRIMARY_ELEMENT_ALL_TP_LOST_MASK) != 0;
    st.paired = (st.primary_index > 0);
    st.has_channel_data = true;

    // Only poll ELEMENTS and PACKED DATA for paired channels (eliminates wasted traffic on empty channels)
    if (st.paired) {
      uint8_t elem_page = st.primary_index - 1;
      this->queue_read_(tx.channel, CAT_ELEMENTS, elem_page, ELEM_AIR_TEMPERATURE, 7);
      this->queue_read_(tx.channel, CAT_PACKED, tx.channel - 1, PACKED_MANUAL_TEMPERATURE, 17);
    }

    this->publish_channel_entities_(tx.channel);
    return;
  }

  // ELEMENTS category (0x01): 7 registers (0x04..0x0A)
  if (tx.category == CAT_ELEMENTS && tx.index == ELEM_AIR_TEMPERATURE && regs.size() >= 7) {
    if (regs[0] != INVALID_TEMP_SENTINEL) {
      st.current_temp_c = static_cast<int16_t>(regs[0]) / 10.0f;
    }
    if (regs[1] != INVALID_TEMP_SENTINEL) {
      st.floor_temp_c = static_cast<int16_t>(regs[1]) / 10.0f;
    } else {
      st.floor_temp_c = NAN;
    }
    if (regs[2] != INVALID_TEMP_SENTINEL) {
      st.dew_point_c = static_cast<int16_t>(regs[2]) / 10.0f;
    } else {
      st.dew_point_c = NAN;
    }
    if (regs[3] != INVALID_TEMP_SENTINEL) {
      uint16_t raw_hum = regs[3];
      st.humidity_pct = (raw_hum <= 100) ? static_cast<float>(raw_hum) : (static_cast<float>(raw_hum) / 10.0f);
    } else {
      st.humidity_pct = NAN;
    }

    uint16_t elem_status = regs[4];
    st.elem_alive = (elem_status & ELEM_STATUS_ALIVE_MASK) != 0;
    st.elem_lost = (elem_status & ELEM_STATUS_LOST_MASK) != 0;
    st.low_battery = (elem_status & ELEM_STATUS_LOW_BATT_MASK) != 0;

    uint16_t rssi_reg = regs[5];
    st.rssi_el_dbm = decode_rssi_byte_(static_cast<uint8_t>((rssi_reg >> 8) & 0xFF));
    st.rssi_cu_dbm = decode_rssi_byte_(static_cast<uint8_t>(rssi_reg & 0xFF));

    uint8_t batt_steps = static_cast<uint8_t>(regs[6] & 0x000F);
    if (batt_steps > 10)
      batt_steps = 10;
    st.battery_pct = batt_steps * 10;
    st.has_battery = true;
    st.has_element_data = true;

    ESP_LOGD(TAG, "Ch %u element: temp=%.1f C, batt=%u%%, low_batt=%d, rssi_cu=%.1f dBm, alive=%d", tx.channel,
             st.current_temp_c, st.battery_pct, st.low_battery, st.rssi_cu_dbm, st.elem_alive);

    this->publish_channel_entities_(tx.channel);
    return;
  }

  // PACKED DATA category (0x02): 17 registers (0x00..0x10)
  if (tx.category == CAT_PACKED && tx.index == PACKED_MANUAL_TEMPERATURE && regs.size() >= 17) {
    if (regs[PACKED_MANUAL_TEMPERATURE] != INVALID_TEMP_SENTINEL && regs[PACKED_MANUAL_TEMPERATURE] != 0) {
      st.manual_temp_c = static_cast<int16_t>(regs[PACKED_MANUAL_TEMPERATURE]) / 10.0f;
    }
    if (regs[PACKED_DESIRED_TEMPERATURE] != INVALID_TEMP_SENTINEL && regs[PACKED_DESIRED_TEMPERATURE] != 0) {
      st.desired_temp_c = static_cast<int16_t>(regs[PACKED_DESIRED_TEMPERATURE]) / 10.0f;
    }

    // Prefer live DESIRED_TEMPERATURE (reflects active schedule/preset/manual target)
    if (!std::isnan(st.desired_temp_c)) {
      st.setpoint_c = st.desired_temp_c;
    } else if (!std::isnan(st.manual_temp_c)) {
      st.setpoint_c = st.manual_temp_c;
    }

    if (regs[PACKED_MINIMUM_TEMPERATURE] != INVALID_TEMP_SENTINEL && regs[PACKED_MINIMUM_TEMPERATURE] != 0) {
      st.min_temp_c = static_cast<int16_t>(regs[PACKED_MINIMUM_TEMPERATURE]) / 10.0f;
    }
    if (regs[PACKED_MAXIMUM_TEMPERATURE] != INVALID_TEMP_SENTINEL && regs[PACKED_MAXIMUM_TEMPERATURE] != 0) {
      st.max_temp_c = static_cast<int16_t>(regs[PACKED_MAXIMUM_TEMPERATURE]) / 10.0f;
    }

    uint16_t cfg = regs[PACKED_CONFIGURATION];
    st.configuration = cfg;
    st.floor_sensor_present = (cfg & PACKED_CFG_FLOOR_SENS_MASK) != 0;
    st.schedule_enabled = (cfg & PACKED_CFG_SCHED_ENA_MASK) != 0;
    st.raw_mode = static_cast<uint8_t>(cfg & PACKED_CFG_MODE_MASK);
    st.has_packed_data = true;

    this->publish_channel_entities_(tx.channel);
  }
}

void WavinAHC9000Component::publish_info_entities_() {
#ifdef USE_TEXT_SENSOR
  if (!this->gateway_.has_info)
    return;
  if (this->device_name_sensor_ != nullptr)
    this->device_name_sensor_->publish_state(this->gateway_.device_name);
  if (this->hardware_version_sensor_ != nullptr)
    this->hardware_version_sensor_->publish_state(this->gateway_.hardware_version);
  if (this->software_version_sensor_ != nullptr)
    this->software_version_sensor_->publish_state(this->gateway_.software_version);
#endif
}

void WavinAHC9000Component::publish_gateway_entities_() {
  if (!this->gateway_.has_main)
    return;
#ifdef USE_SENSOR
  publish_sensor_if_changed_(this->total_current_sensor_, this->gateway_.total_current_ma, 0.1f);
  publish_sensor_if_changed_(this->total_power_sensor_, this->gateway_.total_power_w, 0.01f);
  publish_sensor_if_changed_(this->inlet_temperature_sensor_, this->gateway_.inlet_temp_c, 0.05f);
  publish_sensor_if_changed_(this->dhw_temperature_sensor_, this->gateway_.dhw_temp_c, 0.05f);
#endif
#ifdef USE_BINARY_SENSOR
  publish_binary_if_changed_(this->global_standby_sensor_, this->gateway_.global_standby);
#endif
}

void WavinAHC9000Component::publish_channel_entities_(uint8_t channel) {
  if (channel < 1 || channel > MAX_CHANNELS)
    return;
  const auto &st = this->channels_[channel - 1];

#ifdef USE_SENSOR
  const auto &cs = this->channel_sensors_[channel - 1];
  if (st.has_channel_data) {
    publish_sensor_if_changed_(cs.current, st.current_ma, 0.1f);
    publish_sensor_if_changed_(cs.power, st.power_w, 0.01f);
  }
  if (st.has_element_data) {
    publish_sensor_if_changed_(cs.temperature, st.current_temp_c, 0.05f);
    publish_sensor_if_changed_(cs.floor_temperature, st.floor_temp_c, 0.05f);
    publish_sensor_if_changed_(cs.dew_point, st.dew_point_c, 0.05f);
    publish_sensor_if_changed_(cs.humidity, st.humidity_pct, 0.5f);
    if (st.has_battery) {
      publish_sensor_if_changed_(cs.battery, static_cast<float>(st.battery_pct), 0.5f);
    }
    publish_sensor_if_changed_(cs.rssi, st.rssi_cu_dbm, 0.1f);
    publish_sensor_if_changed_(cs.rssi_element, st.rssi_el_dbm, 0.1f);
  }
  if (st.has_packed_data) {
    publish_sensor_if_changed_(cs.desired_temperature, st.desired_temp_c, 0.05f);
  }
#endif

#ifdef USE_BINARY_SENSOR
  const auto &cb = this->channel_binary_sensors_[channel - 1];
  if (st.has_channel_data) {
    publish_binary_if_changed_(cb.paired, st.paired);
    publish_binary_if_changed_(cb.overcurrent, st.overcurrent);
    publish_binary_if_changed_(cb.frost_alarm, st.frost_alarm);
    publish_binary_if_changed_(cb.blocked, st.blocked);

    if (!st.paired || st.all_tp_lost || st.has_element_data) {
      bool is_online = st.is_online();
      publish_binary_if_changed_(cb.online, is_online);
      publish_binary_if_changed_(cb.lost, !is_online);
    }
  }
  if (st.has_element_data) {
    publish_binary_if_changed_(cb.low_battery, st.paired && st.low_battery);
  }
  if (st.has_packed_data) {
    publish_binary_if_changed_(cb.floor_sensor_present, st.floor_sensor_present);
  }

  for (const auto &entry : this->heating_demand_sensors_) {
    if (std::find(entry.channels.begin(), entry.channels.end(), channel) == entry.channels.end())
      continue;
    bool any_heating = false;
    bool any_data = false;
    for (uint8_t ch : entry.channels) {
      const auto &ch_st = this->get_channel_data(ch);
      if (ch_st.has_channel_data) {
        any_data = true;
        if (ch_st.heating) {
          any_heating = true;
          break;
        }
      }
    }
    if (any_data) {
      publish_binary_if_changed_(entry.sensor, any_heating);
    }
  }
#endif

#ifdef USE_CLIMATE
  for (auto *clim : this->climates_) {
    if (clim->watches_channel(channel)) {
      clim->update_from_hub();
    }
  }
#endif

#ifdef USE_SWITCH
  for (auto *sw : this->switches_) {
    if (sw->watches_channel(channel)) {
      sw->update_from_hub();
    }
  }
#endif
}

// ============================================================================
// WavinZoneClimate
// ============================================================================
#ifdef USE_CLIMATE
WavinZoneClimate::WavinZoneClimate(WavinAHC9000Component *parent, std::vector<uint8_t> channels, bool enable_presets)
    : parent_(parent), channels_(std::move(channels)), enable_presets_(enable_presets) {
  this->target_temperature = NAN;
  this->current_temperature = NAN;
  this->mode = climate::CLIMATE_MODE_HEAT;
  this->action = climate::CLIMATE_ACTION_IDLE;
}

bool WavinZoneClimate::watches_channel(uint8_t channel) const {
  return std::find(this->channels_.begin(), this->channels_.end(), channel) != this->channels_.end();
}

climate::ClimateTraits WavinZoneClimate::traits() {
  auto traits = climate::ClimateTraits();
  traits.set_visual_min_temperature(5.0f);
  traits.set_visual_max_temperature(35.0f);
  traits.set_visual_target_temperature_step(0.5f);
  traits.set_visual_current_temperature_step(0.1f);
  traits.add_feature_flags(climate::CLIMATE_SUPPORTS_CURRENT_TEMPERATURE | climate::CLIMATE_SUPPORTS_ACTION);
  traits.set_supported_modes({climate::CLIMATE_MODE_HEAT, climate::CLIMATE_MODE_OFF});
  if (this->enable_presets_) {
    traits.set_supported_presets({
        climate::CLIMATE_PRESET_NONE,
        climate::CLIMATE_PRESET_ECO,
        climate::CLIMATE_PRESET_COMFORT,
        climate::CLIMATE_PRESET_BOOST,
        climate::CLIMATE_PRESET_AWAY,
    });
  }
  return traits;
}

void WavinZoneClimate::control(const climate::ClimateCall &call) {
  if (this->parent_ == nullptr || this->channels_.empty())
    return;

  bool has_mode = call.get_mode().has_value();
  bool has_temp = call.get_target_temperature().has_value();
  bool has_preset = this->enable_presets_ && call.get_preset().has_value();

  if (has_mode) {
    climate::ClimateMode new_mode = *call.get_mode();
    this->mode = new_mode;
    if (new_mode == climate::CLIMATE_MODE_OFF) {
      this->parent_->write_wavin_mode(this->channels_, WAVIN_MODE_STANDBY);
      this->action = climate::CLIMATE_ACTION_OFF;
    } else if (!has_preset) {
      this->parent_->write_wavin_mode(this->channels_, WAVIN_MODE_MANUAL);
      if (this->enable_presets_) {
        this->preset = climate::CLIMATE_PRESET_NONE;
      }
    }
  }

  if (has_preset) {
    climate::ClimatePreset new_preset = *call.get_preset();
    this->preset = new_preset;
    uint8_t wavin_mode = WAVIN_MODE_MANUAL;
    switch (new_preset) {
      case climate::CLIMATE_PRESET_ECO:
        wavin_mode = WAVIN_MODE_ECO;
        break;
      case climate::CLIMATE_PRESET_COMFORT:
        wavin_mode = WAVIN_MODE_COMFORT;
        break;
      case climate::CLIMATE_PRESET_BOOST:
        wavin_mode = WAVIN_MODE_PARTY;
        break;
      case climate::CLIMATE_PRESET_AWAY:
        wavin_mode = WAVIN_MODE_HOLIDAY;
        break;
      default:
        wavin_mode = WAVIN_MODE_MANUAL;
        break;
    }
    this->mode = climate::CLIMATE_MODE_HEAT;
    this->parent_->write_wavin_mode(this->channels_, wavin_mode);
  }

  if (has_temp) {
    float temp = *call.get_target_temperature();
    this->target_temperature = temp;
    this->mode = climate::CLIMATE_MODE_HEAT;
    if (this->enable_presets_) {
      this->preset = climate::CLIMATE_PRESET_NONE;
    }
    // Setting a manual target temperature switches to MANUAL mode unless mode/preset already set it
    this->parent_->write_setpoint(this->channels_, temp, !has_preset && !has_mode);
  }

  this->has_published_ = true;
  this->publish_state();
}

void WavinZoneClimate::update_from_hub() {
  if (this->channels_.empty() || this->parent_ == nullptr)
    return;

  const auto &st = this->parent_->get_channel_data(this->channels_[0]);
  if (!st.has_element_data || !st.has_packed_data)
    return;

  bool changed = !this->has_published_;

  if (!std::isnan(st.current_temp_c)) {
    if (std::isnan(this->current_temperature) || std::abs(this->current_temperature - st.current_temp_c) > 0.05f) {
      this->current_temperature = st.current_temp_c;
      changed = true;
    }
  }

  if (!std::isnan(st.setpoint_c)) {
    if (std::isnan(this->target_temperature) || std::abs(this->target_temperature - st.setpoint_c) > 0.05f) {
      this->target_temperature = st.setpoint_c;
      changed = true;
    }
  }

  climate::ClimateMode new_mode =
      (st.raw_mode == WAVIN_MODE_STANDBY) ? climate::CLIMATE_MODE_OFF : climate::CLIMATE_MODE_HEAT;
  if (this->mode != new_mode) {
    this->mode = new_mode;
    changed = true;
  }

  if (this->enable_presets_) {
    climate::ClimatePreset new_preset = climate::CLIMATE_PRESET_NONE;
    switch (st.raw_mode) {
      case WAVIN_MODE_ECO:
        new_preset = climate::CLIMATE_PRESET_ECO;
        break;
      case WAVIN_MODE_COMFORT:
        new_preset = climate::CLIMATE_PRESET_COMFORT;
        break;
      case WAVIN_MODE_PARTY:
        new_preset = climate::CLIMATE_PRESET_BOOST;
        break;
      case WAVIN_MODE_HOLIDAY:
        new_preset = climate::CLIMATE_PRESET_AWAY;
        break;
      default:
        new_preset = climate::CLIMATE_PRESET_NONE;
        break;
    }
    if (!this->preset.has_value() || *this->preset != new_preset) {
      this->preset = new_preset;
      changed = true;
    }
  }

  climate::ClimateAction new_action = climate::CLIMATE_ACTION_IDLE;
  if (this->mode == climate::CLIMATE_MODE_OFF) {
    new_action = climate::CLIMATE_ACTION_OFF;
  } else {
    bool any_heating = false;
    for (uint8_t ch : this->channels_) {
      if (this->parent_->get_channel_data(ch).heating) {
        any_heating = true;
        break;
      }
    }
    new_action = any_heating ? climate::CLIMATE_ACTION_HEATING : climate::CLIMATE_ACTION_IDLE;
  }

  if (this->action != new_action) {
    this->action = new_action;
    changed = true;
  }

  if (changed && !std::isnan(this->current_temperature) && !std::isnan(this->target_temperature)) {
    this->has_published_ = true;
    this->publish_state();
  }
}
#endif

// ============================================================================
// WavinChannelSwitch
// ============================================================================
#ifdef USE_SWITCH
WavinChannelSwitch::WavinChannelSwitch(WavinAHC9000Component *parent, std::vector<uint8_t> channels,
                                       SwitchFeature feature)
    : parent_(parent), channels_(std::move(channels)), feature_(feature) {}

bool WavinChannelSwitch::watches_channel(uint8_t channel) const {
  return std::find(this->channels_.begin(), this->channels_.end(), channel) != this->channels_.end();
}

void WavinChannelSwitch::write_state(bool state) {
  if (this->parent_ == nullptr || this->channels_.empty())
    return;
  uint16_t mask = 0;
  switch (this->feature_) {
    case SwitchFeature::CHILD_LOCK:
      mask = PACKED_CFG_CTRL_LOCK_MASK;
      break;
    case SwitchFeature::SERVICE_LOCK:
      mask = PACKED_CFG_INT_LOCK_MASK;
      break;
    case SwitchFeature::ADAPTIVE_MODE:
      mask = PACKED_CFG_ADAPT_MODE_MASK;
      break;
    case SwitchFeature::FLOOR_SENSOR_ENABLE:
      mask = PACKED_CFG_FLOOR_ENA_MASK;
      break;
  }
  this->parent_->write_config_bit(this->channels_, mask, state);
  this->publish_state(state);
}

void WavinChannelSwitch::update_from_hub() {
  if (this->parent_ == nullptr || this->channels_.empty())
    return;
  const auto &st = this->parent_->get_channel_data(this->channels_[0]);
  if (!st.has_packed_data)
    return;

  uint16_t mask = 0;
  switch (this->feature_) {
    case SwitchFeature::CHILD_LOCK:
      mask = PACKED_CFG_CTRL_LOCK_MASK;
      break;
    case SwitchFeature::SERVICE_LOCK:
      mask = PACKED_CFG_INT_LOCK_MASK;
      break;
    case SwitchFeature::ADAPTIVE_MODE:
      mask = PACKED_CFG_ADAPT_MODE_MASK;
      break;
    case SwitchFeature::FLOOR_SENSOR_ENABLE:
      mask = PACKED_CFG_FLOOR_ENA_MASK;
      break;
  }
  bool live_state = (st.configuration & mask) != 0;
  if (!this->has_state() || this->state != live_state) {
    this->publish_state(live_state);
  }
}
#endif

}  // namespace wavin_ahc9000
}  // namespace esphome
