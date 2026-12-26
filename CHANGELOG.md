# Changelog

All notable changes to this repository are documented in this file.

The format follows Semantic Versioning (`MAJOR.MINOR.PATCH`), with `-betaNN` and `-rcNN` suffixes for pre-releases.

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
