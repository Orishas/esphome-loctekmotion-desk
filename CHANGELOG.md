# Changelog

## [0.3.3](https://github.com/Orishas/esphome-loctekmotion-desk/releases/tag/v0.3.3) (2026-12-14)

- Remove the Child lock and Disable alarm switches and the Alarm button from both ESPHome packages. The physical keypad is unchanged.

## [0.3.2](https://github.com/Orishas/esphome-loctekmotion-desk/releases/tag/v0.3.2) (2026-12-14)

- Keep motion status stable between preset height reports and document [CB38M2J field results](docs/installation.md#cb38m2j-field-test).
- Add optional direct-mode idle release to assert screen enable only during communication. In this mode, remote presets require at least 1,250 ms of enable time and fresh height feedback.
- Wait 200 ms after the first valid height, suppress further wake retries and keep screen enable high when sending a preset.
- Add configurable target frame spacing (default 108 ms).
- Require a new valid height before dispatching a remote preset. A silent controller now times out without a movement command.
- Add optional screen enable recovery for direct connections. See the [upgrade and test instructions](docs/device-builder.md#optional-wake-recovery).
- Move screen pin management into the desk component. Preserve physical keypad timing and travel watchdogs.

## 0.3.1 (unreleased)

- Retry neutral wake requests while waiting for a fresh height. Keep the existing movement deadlines and reject stale readings.
- Allow 1.25 seconds for wake-up before sending a Home Assistant preset once. Keep the physical keypad delay at 200 ms.
- Request height updates once per second for up to 25 seconds after a remote preset. Remove custom preset polling when upgrading.

## [0.3.0](https://github.com/Orishas/esphome-loctekmotion-desk/releases/tag/v0.3.0) (2026-12-12)

- Add a [single-file setup for ESPHome Device Builder](docs/device-builder.md). One version pin selects both remote packages and C++ components.
- Share the desk logic between direct and keypad connections. Keep network, API and OTA settings local.
- Retain the local installation examples. When upgrading an offline installation, update the complete `packages/` and `components/` directories while preserving personal settings.
- Verify remote package resolution against a pinned Git fixture in CI.

## [0.2.0](https://github.com/Orishas/esphome-loctekmotion-desk/releases/tag/v0.2.0) (2026-12-12)

- Select German, English, Spanish, French or Dutch with `desk_language` in either ESP32 configuration. The selection applies to device and entity names, preset buttons and motion messages.
- Report the project name `orishas.loctekmotion-desk` and version `0.2.0` through ESPHome.
- Validate both configurations in every supported language during CI. Include the translations and changelog in the release source archive.

### Upgrading from 0.1.0

Keep the [languages directory](packages/languages/) next to the configuration file and update the component and YAML together. German remains the default. After changing languages, check entity IDs and any automations that compare motion text. Custom configurations that read the raw component states directly now receive [language-independent keys](docs/home-assistant.md#language-settings).

## 0.1.0 (2026-12-12)

- Introduced direct height targets, height feedback, motion status, four memory buttons and a stop button.
- Added direct and keypad pass-through ESP32 configurations, UART frame validation and local movement timeouts.
- Added native tests and automated firmware builds.
