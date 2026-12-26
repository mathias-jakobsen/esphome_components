# Changelog

All notable changes to this repository are documented in this file.

The format follows Semantic Versioning (`MAJOR.MINOR.PATCH`), with `-betaNN` and `-rcNN` suffixes for pre-releases.

## [v1.0.0] - 2026-12-26

### Added
- **Full Wavin AHC9000 / Jablotron AC-116 platform suite**: Added climate presets (`Eco`, `Comfort`, `Boost`, `Away`) with live HVAC action reporting (`CLIMATE_SUPPORTS_ACTION`), channel sensors (`temperature`, `floor_temperature`, `dew_point`, `humidity`, `battery`, `rssi`, `rssi_element`, `current`, `power`, `desired_temperature`), gateway sensors (`total_current`, `total_power`, `inlet_temperature`, `dhw_temperature`), binary sensors (`channel_paired`, `online`, `lost`, `low_battery`, `heating_demand`, `overcurrent`, `frost_alarm`, `blocked`, `floor_sensor_present`, `global_standby`), configuration switches (`child_lock`, `service_lock`, `adaptive_mode`, `floor_sensor_enable`), and controller info text sensors (`device_name`, `hardware_version`, `software_version`).
- **Hub configuration & CI tooling**: Added optional `address` and `flow_control_pin` hub options, generic ESPHome 2026 test fixtures, local compile validation, GitHub Actions CI, and automated SemVer release publishing.

### Improved
- **Unified non-blocking Modbus RTU engine**: Routed all reads (`0x43`), writes (`0x44`), and masked writes (`0x45`) through one priority-aware state machine with CRC16 verification, automatic write retries, immediate post-write read-back, multi-register polling, and queue-overflow protection.
- **ESP8266 RAM & flash efficiency**: Skipped element and packed-data polling on unpaired channels, deduplicated all entity state publishes, and removed redundant per-entity `Component` overhead.
- **Documentation & example hygiene**: Completed `README.md` reference documentation and replaced personal details and hardcoded credentials in `wavin_example.yaml` with generic placeholders.

### Fixed
- **RSSI, status, and mode reliability**: Implemented `ELEM_RSSI` (`0.5 dBm` signed steps from `-74.0 dBm`) and `ELEM_STATUS` (`ALIVE`, `LOST`, `LOW_BATT`) polling, fixed `PACKED_CONFIGURATION` mode mask (`0xFFF0`) to clear `SCHED_ENA`, fixed `lost` vs `online` binary sensor polarity, honored `receive_timeout`, fixed 5-byte Modbus exception parsing, and added strict `channel`/`channels` schema validation.

## [v1.0.0-beta01] - 2026-12-26

### Added
- **Expanded sensor platform**: Added channel `floor_temperature`, `dew_point`, `humidity`, `rssi_element`, `current`, `power`, and `desired_temperature` sensors, plus gateway `total_current`, `total_power`, `inlet_temperature`, and `dhw_temperature` sensors.
- **Expanded binary sensor platform**: Added explicit `online` (`connectivity`) binary sensor alongside `overcurrent`, `frost_alarm`, `blocked`, `floor_sensor_present`, and gateway `global_standby`.
- **Switch platform**: Added `child_lock`, `service_lock`, `adaptive_mode`, and `floor_sensor_enable` configuration switches per channel or zone.
- **Gateway info text sensors**: Added `device_name`, `hardware_version`, and `software_version` text sensors read from the controller `INFO` registers on startup.
- **Climate presets & action reporting**: Added optional `Eco`, `Comfort`, `Boost`, and `Away` climate presets (`enable_presets`) and enabled `CLIMATE_SUPPORTS_ACTION` so Home Assistant displays live heating/idle/off actions.
- **Hub options & CI tooling**: Added optional `address` and `flow_control_pin` hub configuration, local ESPHome validation/compile scripts, GitHub Actions CI, and automated release workflows.

### Improved
- **Unified non-blocking Modbus RTU engine**: Routed all reads, writes, and masked writes through one priority-aware state machine with response CRC verification, automatic write retries, immediate post-write read-back, and queue-overflow protection.
- **Multi-register polling & RAM efficiency**: Consolidated Modbus reads into multi-register frames (`0x43`), skipped element and packed-data polling on unpaired channels, deduplicated all entity state publishes, and removed redundant per-entity `Component` overhead for ESP8266.
- **Documentation & example hygiene**: Completed `README.md` reference documentation and replaced personal names, static IPs, and hardcoded credentials in `wavin_example.yaml` with generic placeholders.

### Fixed
- **RSSI & low-battery polling**: Implemented actual polling and AC-116 register decoding for `ELEM_RSSI` (`0.5 dBm` signed steps from `-74.0 dBm`) and `ELEM_STATUS` (`ALIVE`, `LOST`, `LOW_BATT`).
- **Standby mode mask**: Updated `PACKED_CONFIGURATION` mode writes to clear `SCHED_ENA` (`0xFFF0` mask) so turning a zone off never enters the unsupported `TEMPORARY STANDBY` state.
- **Binary sensor polarity & validation**: Fixed `lost` polarity (`true` when offline), enforced `receive_timeout`, fixed 5-byte Modbus exception frame parsing, and added strict `channel`/`channels` schema validation.
