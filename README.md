# Wavin AHC9000 / Jablotron AC-116 ESPHome component

[![Latest release](https://img.shields.io/github/v/release/mathias-jakobsen/esphome_components)](https://github.com/mathias-jakobsen/esphome_components/releases)
[![Validate](https://github.com/mathias-jakobsen/esphome_components/actions/workflows/validate.yaml/badge.svg)](https://github.com/mathias-jakobsen/esphome_components/actions/workflows/validate.yaml)
[![License](https://img.shields.io/github/license/mathias-jakobsen/esphome_components)](LICENSE)

Connect your **Wavin AHC9000** or **Jablotron AC-116** underfloor heating controller directly to Home Assistant using ESPHome over RS485 Modbus RTU (`38400 bps`, `8N1`). Each room thermostat can appear as its own Home Assistant sub-device with full climate control, temperature, battery, signal strength, and actuator diagnostics — lightweight enough for both ESP8266 (`esp01_1m`) and ESP32.

## Features

- **Full room climate control**: Exposes `current_temperature`, `target_temperature`, `mode` (`HEAT` / `OFF`), `action` (`HEATING` / `IDLE` / `OFF`), and optional presets (`none`, `eco`, `comfort`, `boost`, `away`).
- **Native Home Assistant sub-devices**: Works cleanly with ESPHome `esphome.devices` (`relation: via`) and `device_id` so each room thermostat appears as its own device.
- **Reliable non-blocking Modbus RTU engine**: Routes all reads (`0x43`), writes (`0x44`), and masked writes (`0x45`) through a single finite state machine with priority write queuing, CRC16 checks, retry handling, and queue-overflow protection.
- **Fast multi-register polling**: Reads channel, element, and packed-data blocks in single frames and automatically skips unpaired channels.
- **Rich sensors, alarms, and switches**: Supports air/floor/inlet/DHW temperature, humidity, dew point, battery, RSSI, actuator current/power, online/lost/overcurrent/frost alarms, child/service lock switches, and controller hardware/software info.

## Installation

Add this repository as an ESPHome external component pinned to a release tag:

```yaml
external_components:
  - source: github://mathias-jakobsen/esphome_components@v1.0.0
    components: [wavin_ahc9000]
```

## Quick start

Minimal working example for one controller hub and one room thermostat (channel `1`):

```yaml
external_components:
  - source: github://mathias-jakobsen/esphome_components@v1.0.0
    components: [wavin_ahc9000]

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

climate:
  - platform: wavin_ahc9000
    wavin_ahc9000_id: wavin_hub
    name: "Living room thermostat"
    channel: 1
```

See [components/wavin_ahc9000/wavin_example.yaml](components/wavin_ahc9000/wavin_example.yaml) for a full multi-zone configuration with sub-devices, sensors, and switches.

## Configuration

### Hub options

```yaml
wavin_ahc9000:
  id: wavin_hub
  uart_id: uart_wavin
  address: 0x01          # Optional, default 0x01 (1..247)
  update_interval: 10s   # Optional, default 10s
  receive_timeout: 250ms # Optional, default 250ms
  # flow_control_pin: GPIO5  # Optional RS485 DE/RE direction pin
```

### Climate (`climate`)

- Requires either `channel: <1..16>` or `channels: [<1..16>, ...]`.
- Optional `enable_presets: true|false` (default `true`): exposes `Eco`, `Comfort`, `Boost` (Party), and `Away` (Holiday) presets alongside manual `Heat` and `Off` (Permanent Standby).

<details>
<summary>Sensors (`sensor` — 14 types)</summary>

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

</details>

<details>
<summary>Binary sensors (`binary_sensor` — 10 types)</summary>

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

</details>

<details>
<summary>Switches (`switch`) and text sensors (`text_sensor`)</summary>

**Switches (`switch`)** — requires `channel` or `channels`:
- `child_lock` — locks user controls on the room thermostat (`CTRL_LOCK`)
- `service_lock` — locks the thermostat service menu (`INT_LOCK`)
- `adaptive_mode` — toggles adaptive heating mode (`ADAPT_MODE`)
- `floor_sensor_enable` — enables or disables floor temperature sensing (`FLOOR_ENA`)

**Text sensors (`text_sensor`)** — gateway-level diagnostics read from the controller `INFO` registers on startup:
- `device_name` (e.g. `AC-116`)
- `hardware_version` (e.g. `MC110xx`)
- `software_version` (e.g. `MC610xx`)

</details>

## Troubleshooting

- **No response or repeated timeouts on Modbus**: Verify RS485 `A`/`B` wiring polarity, `baud_rate: 38400`, `8N1`, and whether your transceiver needs `flow_control_pin` configured. On ESP8266 using `GPIO1`/`GPIO3`, ensure serial logging is disabled (`logger: baud_rate: 0`).
- **A channel stays unavailable**: Check `channel_paired` and `online` binary sensors — unpaired channels are skipped automatically during polling.
- **Target temperature does not change**: Confirm `child_lock` and `service_lock` are off and check ESPHome logs for Modbus exception codes.

## Development and validation

Repository structure:

```text
components/wavin_ahc9000/   ESPHome external component source (Python + C++) and Modbus PDF manual
tests/                      Generic ESPHome test fixtures for local validation and CI
scripts/                    Local validation and SemVer release scripts
.github/workflows/          Automated compile validation and GitHub release publishing
```

Run validation locally:

```bash
python3 scripts/validate.py            # Fast syntax, documentation, hygiene, and ESPHome config check
python3 scripts/validate.py --compile  # Full ESP8266 firmware compilation check
```

## License

Licensed under the [MIT License](LICENSE).
