# Installation and commissioning

## Check the connection

Start with the model number of the control box and handset. Compare the connector and signal assignments against the [upstream pinout and hardware research](https://github.com/iMicknl/LoctekMotion_IoT/blob/51494ae8f7632e01de75cf82daad2b075ca38e61/README.md#pin-out). An RJ45-shaped connector does not establish Ethernet compatibility or a universal pinout. Disconnect power before changing wiring. Verify the signal levels and power supply for the exact board before connecting it.

The following values describe the supplied ESP32 examples. They identify ESP pins, not numbered contacts on the desk connector.

| Setting | Default | Function |
| --- | --- | --- |
| Board | `esp32dev` | ESP32 with ESP-IDF |
| `tx_pin` | GPIO17 | Commands to control box |
| `rx_pin` | GPIO16 | Height frames from control box |
| `screen_pin` | GPIO23 | Screen enable, normally held high |
| `screen_idle_release` | `"false"` | Direct only. Release enable between requests, mutually exclusive with wake retry |
| `screen_wake_retry` | `"false"` | Optional screen enable recovery for direct connections |
| `direction_interval_ms` | `"108"` | Target direction frame spacing in ms (80–150, direct package) |
| `rx_pin_keypad` | GPIO3 | Receive keypad frames in pass-through mode only |

Both serial links use 9600 baud, 8 data bits, no parity and one stop bit. The pass-through example disables serial logging because GPIO3 is shared with UART0. Check for conflicts with the USB serial adapter on your board.

## CB38M2J field test

On one CB38M2J with an ESP32 on an HS port, the following Device Builder substitutions enabled native preset recall. The original handset stayed connected. Verify the wiring and stored positions on your own desk before use.

```yaml
substitutions:
  desk_variant: direct
  tx_pin: GPIO17
  rx_pin: GPIO16
  screen_pin: GPIO23
  screen_idle_release: "true"
  screen_wake_retry: "false"
  direction_interval_ms: "108"
```

With the display off, a single **Stand** command moved the desk from 74 to 114 cm. A single **Sit** command returned it to 73.5 cm. The ESP sent each preset about 1.29 s after asserting enable. Both moves sounded normal to the operator. These heights were stored in the desk. Do not copy them as travel limits. The 108 ms direction interval only affects target moves.

An earlier target-height test on this setup produced unusual motor noise. The cause remains unresolved. The successful tests covered native presets only.

## Prepare ESPHome

For updates directly from GitHub, follow the [Device Builder guide](device-builder.md). The remaining steps describe the local source option.

Keep the directory structure intact, including `direct.yaml`, `passthrough.yaml` and the `languages/` directory next to the selected YAML file. Each local example resolves `../components` relative to its own directory. In ESPHome Device Builder, ensure that path resolves within the mounted configuration directory. If you place the YAML at the configuration root with a sibling `components` folder, change `desk_components` to `./components`.

Use your local ESPHome secret store for the four `!secret` references in the YAML. For the CLI layout, use an untracked `packages/secrets.yaml`. Keep all values out of Git and build logs. Configure your network, fallback access point and encrypted native API locally. Review OTA access before deployment. The examples enable ESPHome OTA without a separate OTA password.

Adjust the substitutions at the top of the selected file.

- Choose [the display language](home-assistant.md#language-settings) with `desk_language`. The control names in this guide use English (`en`).
- Give each device a unique `name`. The two examples represent alternative configurations of one desk.
- Set `min_height` and `max_height` to the verified operating limits. The sample values of 73.5 and 123 are examples only.
- Select `cm` or `in` to match the physical display. Changing the unit label does not convert measurements. Enter both limits in the same unit.
- Match the four preset names to the positions already saved on your controller. Position 3 defaults to standing and position 4 to sitting.

## Validate and compile

Run these commands from the repository root with Python 3.13 and an active virtual environment. Select the pass-through filename instead if needed.

```sh
python -m pip install esphome==2026.11.3
config=packages/office-desk-esp32.yaml
esphome config "$config" >/dev/null
esphome compile "$config"
```

On Intel Macs, ESPHome 2026.11.3 has a dependency conflict. The UART reader includes a fallback for 2026.10.0. That fallback has not been hardware-tested.

## First use

1. Keep the travel path clear and the original controls available. Flash only the configuration that matches your wiring using your usual ESPHome installation method.
2. Wait for the wake request about ten seconds after startup. Compare **Desk height** with the displayed value. Resolve missing or implausible readings before any movement.
3. Test a small target change away from both limits. Check direction, height updates and **Stop**. The desk can coast beyond the last reported height.
4. For pass-through, verify that a short press, sustained press and release behave as expected. Check operation with Home Assistant disconnected.
5. Confirm the saved positions before using presets. Do not rely on the ESP stop button to interrupt an autonomous move.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| No height | Screen enable, shared ground, UART wiring and display units. Try **Wake display**. |
| Target returns to the previous height | The controller may have timed out waiting for a fresh in-range sample. Check limits and feedback during movement. |
| Desk stops after a short movement | Some spare jacks do not stream height. Check the panel connection and frame cadence. |
| Held keypad button stops early | Check for repeated button frames within 500 ms and serial conflicts on GPIO3. |
| Component cannot be found | Confirm the relative path and the presence of both component directories. |
