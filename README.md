# LoctekMotion Desk for ESPHome

Set the height of a compatible LoctekMotion or FlexiSpot desk directly in Home Assistant. The ESP runs the movement logic locally. Home Assistant exposes a height slider, measured height, motion status, four memory buttons and a stop button. There is no cover entity or percentage conversion.

> **Hardware validation.** One [CB38M2J direct installation](docs/installation.md#cb38m2j-field-test) completed both native preset moves. Other control boxes, pass-through operation and target-height accuracy still need hardware verification. Keep the original controls accessible and supervise initial tests.

## Home Assistant updates

[Download the latest Device Builder YAML](https://github.com/Orishas/esphome-loctekmotion-desk/releases/latest/download/device-builder.yaml) and follow the [migration guide](docs/device-builder.md). Keep your network settings local and select the desk connection with `desk_variant`. To upgrade, change `desk_version` to a published tag, validate and install. Device Builder downloads the public package and components without a GitHub account.

## Choose a configuration

| Connection | Configuration | When to use it |
| --- | --- | --- |
| Direct | [office-desk-esp32.yaml](packages/office-desk-esp32.yaml) | The desk connection supplies continuous height feedback during motion. |
| Keypad pass-through | [office-desk-esp32-passthrough.yaml](packages/office-desk-esp32-passthrough.yaml) | The ESP also receives and forwards commands from the original keypad. Held direction keys must send repeated frames. |

Some spare controller ports report height only on wake. They can provide a reading while failing to supply enough feedback for a target move. Check the [installation guide](docs/installation.md) before choosing a connection.

## Language

Choose German (`de`, default), English (`en`), Spanish (`es`), French (`fr`) or Dutch (`nl`) in either desk configuration. Change the existing line under `substitutions` and rebuild.

```yaml
  desk_language: en
```

This selects the device name, entity labels, presets and motion messages for the whole device. For local installations, keep the [language files](packages/languages/) beside the YAML files in their `languages/` subdirectory. See [language settings and migration](docs/home-assistant.md#language-settings) before switching an existing device.

## Local installation without GitHub access on the build host

1. Download the [main branch](https://github.com/Orishas/esphome-loctekmotion-desk/archive/refs/heads/main.zip) or clone the repository. Keep `packages/` and `components/` side by side.
2. Follow the [installation and commissioning guide](docs/installation.md) to choose GPIOs, configure local settings and match the travel range to your desk.
3. Validate and compile your chosen configuration. Verify height readings before attempting a short, supervised movement.
4. Add the device through ESPHome in Home Assistant. See the [entity reference](docs/home-assistant.md) for controls, migration and example actions.

## What the controller can stop

A target move starts only after a fresh height reading. Missing feedback, reversed travel, stalled movement and a total runtime limit end the repeated direction command. **Stop** cancels a queued request and sends a release frame. The desk controller executes stored presets independently once dispatched. A release frame may not interrupt those moves. The software cannot replace physical safety controls.

See [controller behavior and tests](docs/controller.md) for timings, supported frames, failure modes and local test commands.

See [continuous integration](docs/ci.md) for automated tests, both firmware builds and release artifacts.

See the [changelog](CHANGELOG.md) for version history and migration notes.

## Credits and license

Derived from [iMicknl/LoctekMotion_IoT at 51494ae](https://github.com/iMicknl/LoctekMotion_IoT/tree/51494ae8f7632e01de75cf82daad2b075ca38e61). The project retains the upstream [MIT license](LICENSE) and copyright notice. This independent implementation adds a shared frame decoder, direct height controller, motion monitoring and native regression tests.
