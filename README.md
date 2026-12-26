# Wavin AHC9000 / Jablotron AC-116 ESPHome component

ESPHome external component for integrating **Wavin AHC9000** and **Jablotron AC-116** underfloor heating controllers over RS485 Modbus RTU (`38400 bps`, `8N1`).

Built for modern ESPHome (2026+) including native sub-devices (`relation: via`), multi-register Modbus RTU reads, unified non-blocking read/write queue handling, and low memory overhead for ESP8266 (`esp01_1m`) and ESP32.

---

## Features

- **Unified non-blocking Modbus RTU engine**: Routes all reads (`0x43`), writes (`0x44`), and masked writes (`0x45`) through one finite state machine with priority write queuing, CRC16 verification, exception handling, retry support, and queue-overflow protection.
- **Efficient multi-register polling**: Reads channel blocks (`0x03`), element blocks (`0x01`), and packed-data blocks (`0x02`) in single frames and automatically skips element/packed reads for unpaired channels.
- **Native sub-device support**: Works cleanly with ESPHome `esphome.devices` (`relation: via`) and `device_id` so each room thermostat appears as its own Home Assistant device.
- **Full climate support**: Reports `current_temperature`, `target_temperature`, `mode` (`HEAT` / `OFF`), `action` (`HEATING` / `IDLE` / `OFF`), and optional presets (`none`, `eco`, `comfort`, `boost`, `away`).
- **Rich diagnostic & control platforms**: Exposes temperature, floor temperature, dew point, humidity, battery, RSSI (controller and thermostat side), actuator current/power, online/lost/low-battery/overcurrent/frost alarms, child lock/service lock/adaptive mode switches, and controller HW/SW info.

---

## Installation

Reference a tagged release in your ESPHome YAML configuration:

```yaml
external_components:
  - source: github://mathias-jakobsen/esphome_components@v1.0.0-beta01
    components: [wavin_ahc9000]
```

See [components/wavin_ahc9000/wavin_example.yaml](components/wavin_ahc9000/wavin_example.yaml) for a full configuration example.

---

## Hub configuration

```yaml
uart:
  id: uart_wavin
  tx_pin: GPIO1
  rx_pin: GPIO3
  baud_rate: 38400
  stop_bits: 1
  data_bits: 8
  parity: NONE

wavin_ahc9000:
  id: wavin_hub
  uart_id: uart_wavin
  address: 0x01          # Optional, default 0x01 (1..247)
  update_interval: 10s   # Optional, default 10s
  receive_timeout: 250ms # Optional, default 250ms
  # flow_control_pin: GPIO5  # Optional RS485 DE/RE direction pin
```

---

## Supported platforms & entity types

### Climate (`climate`)
- Requires either `channel: <1..16>` or `channels: [<1..16>, ...]`.
- Optional `enable_presets: true|false` (default `true`): exposes `Eco`, `Comfort`, `Boost` (Party), and `Away` (Holiday) presets alongside manual `Heat` and `Off` (Permanent Standby).

### Sensors (`sensor`)
| Type | Scope | Unit | Description |
| :--- | :--- | :--- | :--- |
| `temperature` | Channel | `°C` | Thermostat air temperature |
| `floor_temperature` | Channel | `°C` | Floor sensor temperature (when fitted) |
| `dew_point` | Channel | `°C` | Dew point temperature (when supported) |
| `humidity` | Channel | `%` | Relative air humidity (when supported) |
| `battery` | Channel | `%` | Thermostat battery level (10 % steps) |
| `rssi` | Channel | `dBm` | Signal strength received at control unit (`RSSICU`, 0.5 dBm steps) |
| `rssi_element` | Channel | `dBm` | Signal strength received at thermostat (`RSSIEL`, 0.5 dBm steps) |
| `current` | Channel | `mA` | Actuator current consumption (`0.54 mA` resolution) |
| `power` | Channel | `W` | Actuator power consumption (`24 V * current`) |
| `desired_temperature` | Channel | `°C` | Active desired target temperature from controller |
| `total_current` | Gateway | `mA` | Total current consumption across all actuators |
| `total_power` | Gateway | `W` | Total power consumption across all actuators |
| `inlet_temperature` | Gateway | `°C` | Inlet sensor temperature (when fitted) |
| `dhw_temperature` | Gateway | `°C` | Domestic hot water sensor temperature (when fitted) |

### Binary sensors (`binary_sensor`)
| Type | Scope | Default class | Description |
| :--- | :--- | :--- | :--- |
| `channel_paired` | Channel | Diagnostic | `on` when a thermostat is paired to the channel |
| `online` | Channel | `connectivity` | `on` when the paired thermostat is alive and reachable |
| `lost` | Channel | `problem` | `on` when the paired thermostat is offline or lost |
| `low_battery` | Channel | `battery` | `on` when thermostat low-battery flag is set |
| `heating_demand` | Channel(s) | `heat` | `on` when actuator output is active (`OUTP_ON`) |
| `overcurrent` | Channel | `problem` | `on` when actuator overcurrent alarm is triggered |
| `frost_alarm` | Channel | `cold` | `on` when air temperature drops below low alarm limit |
| `blocked` | Channel | Diagnostic | `on` when output is blocked by magnetic contact |
| `floor_sensor_present` | Channel | Diagnostic | `on` when a floor sensor is detected on the channel |
| `global_standby` | Gateway | Diagnostic | `on` when external global standby input is active |

### Switches (`switch`)
Requires `channel` or `channels`:
- `child_lock` — locks user controls on the room thermostat (`CTRL_LOCK`)
- `service_lock` — locks the thermostat service menu (`INT_LOCK`)
- `adaptive_mode` — toggles adaptive heating mode (`ADAPT_MODE`)
- `floor_sensor_enable` — enables or disables floor temperature sensing (`FLOOR_ENA`)

### Text sensors (`text_sensor`)
Gateway-level diagnostics read from the controller `INFO` registers on startup:
- `device_name` (e.g. `AC-116`)
- `hardware_version` (e.g. `MC110xx`)
- `software_version` (e.g. `MC610xx`)

---

## Repository structure

```text
components/wavin_ahc9000/   ESPHome external component source (Python + C++) and Modbus PDF manual
tests/                      Generic ESPHome test fixtures for local validation and CI
scripts/                    Local validation and SemVer release scripts
.github/workflows/          Automated compile validation and GitHub release publishing
```

## Local validation

```bash
python3 scripts/validate.py            # Fast syntax, hygiene, and ESPHome config check
python3 scripts/validate.py --compile  # Full ESP8266 firmware compilation check
```
