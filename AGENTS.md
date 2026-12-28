# ESPHome Components Guidelines (Master Rulebook)

All AI interactions, Python codegen modules, C++ headers/sources, YAML examples/tests, workflows, and documentation in this repository MUST strictly adhere to this Master Rulebook.

---

## 1. Core mandates (Mandatory across all files)

### 1.1 Casing: Sentence case everywhere
- All documentation, README text, YAML comments, example entity names, changelog entries, and log messages MUST use **Sentence case**.
- **Exceptions**: Proper nouns, brand names, protocol names, and technical acronyms (`ESPHome`, `Home Assistant`, `Wavin`, `AHC9000`, `Jablotron`, `AC-116`, `Modbus`, `RTU`, `RS485`, `UART`, `ESP8266`, `ESP32`, `RSSI`, `CRC16`, `OTA`, `GitHub`).

### 1.2 Strict prohibition of emojis (NO EMOJIS)
- Do NOT use emojis anywhere in Python, C++, YAML, JSON, Markdown, commit messages, release notes, or code comments. Use Material Design Icons (`mdi:`) in YAML where applicable.

### 1.3 100% generic & shareable (Zero personal data or secrets)
- NEVER commit personal room names (e.g. family member names), private static LAN IP addresses, Wi-Fi SSIDs/passwords, API encryption keys, OTA passwords, or installation-specific identifiers anywhere in this repository (including `examples/`, `tests/`, and `README.md`).
- Use generic placeholders (`Zone 1`, `Living room`, `!secret wifi_ssid`, `!secret ota_password`, etc.) in all examples and test configurations.

### 1.4 Mandatory approval before mutating audits or architectural shifts
- During reviews, audits, or design discussions, present findings and proposed changes first and execute edits only after explicit user approval.

### 1.5 Architectural soundness & anti-patch mandate
- **Zero symptom treatment**: Never apply ad-hoc fallback patches to paper over protocol timing bugs, ESPHome API deprecations, or state-machine flaws. Diagnose and fix the root cause cleanly.
- **Semantic purity**: Every variable, register constant, state field, and helper must have one clear, unambiguous responsibility.

---

## 2. ESPHome architecture & code quality standards

### 2.1 Modern ESPHome API compatibility
- Target current stable ESPHome releases (Python codegen + C++ APIs), avoiding deprecated helper APIs and legacy patterns.
- Preserve full compatibility with ESPHome native sub-devices (`esphome.devices` / `device_id`) and Home Assistant entity conventions across `climate`, `sensor`, and `binary_sensor` platforms.
- Prefer proper `sensor.sensor_schema(...)`, `binary_sensor.binary_sensor_schema(...)`, and `climate.climate_schema(...)` definitions in Python so standard ESPHome options (`device_id`, `entity_category`, `device_class`, `icon`, `disabled_by_default`, etc.) work consistently without custom workarounds.

### 2.2 Embedded C++ & Modbus RTU discipline
- Maintain compatibility with both resource-constrained **ESP8266** (`esp01_1m`) and **ESP32** targets:
  - Keep RAM and flash usage lean; avoid unnecessary dynamic heap churn in `loop()`.
  - Keep UART and Modbus RTU polling strictly non-blocking in `loop()` via a deterministic finite state machine.
  - Honor configured timeouts (e.g. `receive_timeout_ms_`) rather than hardcoded magic constants.
  - Validate bounds, CRC16 checksums, sentinel values (such as `0x7FFF`), and channel/element ranges defensively.
- Separate declarations (`.h`) and implementations (`.cpp`) cleanly when components grow beyond trivial headers, or keep header-only structure well-organized and warning-free under `-Wall`.

### 2.3 Python module standards
- Start every Python file in `components/` and `scripts/` with `from __future__ import annotations`.
- Use full, clear English variable names (`snake_case` in Python, YAML, and C++ members/variables). Avoid cryptic abbreviations in new or refactored code (established protocol acronyms like `crc`, `uart`, `rssi`, `rx`, `tx`, `fsm` are acceptable).

---

## 3. Validation, SemVer & release workflow

### 3.1 Local ESPHome environment
- Local validation uses the repository virtual environment at `.venv/` (managed with `uv`, excluded from git).
- If `.venv/` is missing, recreate it with:
  ```bash
  uv venv .venv && uv pip install --python .venv/bin/python esphome
  ```

### 3.2 Mandatory local validation before every commit
- Fast schema, syntax, documentation, and hygiene check (verifies `README.md` header/badges/sections/Sentence case and root `LICENSE` per the workspace `.agents/rules/github-documentation.md` standard):
  ```bash
  python3 scripts/validate.py
  ```
- Full C++ compilation check across test fixtures (required before releases and after C++/Python codegen changes):
  ```bash
  python3 scripts/validate.py --compile
  ```

### 3.3 GitHub Actions
- `.github/workflows/validate.yaml` runs `python3 scripts/validate.py --compile` on pushes to `main`, pull requests, and manual dispatch.
- `.github/workflows/release.yaml` extracts the matching version section from `CHANGELOG.md` via `scripts/extract_release_notes.py` and publishes a GitHub Release on every `v*` tag (marking `*-*` tags such as `-beta01` or `-rc01` as pre-releases).

### 3.4 Semantic versioning & releases
- Track releases in `VERSION`, `CHANGELOG.md`, and annotated git tags `vX.Y.Z` (or `vX.Y.Z-betaNN` / `vX.Y.Z-rcNN`).
- **SemVer policy**:
  - **`PATCH` (`X.Y.Z`)**: Bug fixes, Modbus reliability fixes, ESPHome compatibility updates, or documentation polish with no breaking YAML schema changes.
  - **`MINOR` (`X.Y.0`)**: Backwards-compatible new sensors, options, platforms, or features.
  - **`MAJOR` (`X.0.0`)**: Breaking YAML schema, entity type, or minimum ESPHome version changes. Always obtain explicit user approval before starting or tagging a `MAJOR` bump.
- **Release commands**:
  - Preview: `python3 scripts/release.py patch --beta --dry-run`
  - Beta cycle: `python3 scripts/release.py patch --beta` / `minor --beta`, then `python3 scripts/release.py beta`
  - Graduate to stable (on explicit user request): `python3 scripts/release.py stable`
- **Changelog standard**:
  - Maintain `CHANGELOG.md` in clear, user-facing **English**, using **Sentence case** and **zero emojis**.
  - Include only applicable subsections (`### Added`, `### Improved`, `### Fixed`, `### Breaking changes`) with bold feature prefixes on every bullet.

### 3.5 Cross-repository coordination
- When opened alongside `mj-ha-config` in `mj-ha-ecosystem.code-workspace`, cross-check `mj-ha-config/config/esphome/` before changing YAML configuration keys, entity types, or sub-device behavior.
- In production device configs (such as `mj-ha-config/config/esphome/wavin-1.yaml`), prefer pinning a version tag (e.g. `github://mathias-jakobsen/esphome_components@v1.0.0`) instead of an unlabeled branch or raw commit hash.
