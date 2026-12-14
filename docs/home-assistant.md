# Home Assistant

Add the ESPHome device through **Settings → Devices & services → ESPHome**. Use the actual entity IDs shown on the device page. Entity IDs vary with the device name, language and registry history.

## Language settings

Set `desk_language` under `substitutions` in the direct or pass-through YAML. German remains the default to preserve the names from v0.1.0. The examples below use English. The language is selected during compilation and shared by every client connected to the device. Changing a Home Assistant user profile does not change it.

| Code | Language | Device | Target | Moving up |
| --- | --- | --- | --- | --- |
| `de` | German | Schreibtisch | Zielhöhe | Hochfahren |
| `en` | English | Desk | Target height | Moving up |
| `es` | Spanish | Escritorio | Altura objetivo | Subiendo |
| `fr` | French | Bureau | Hauteur cible | Montée |
| `nl` | Dutch | Bureau | Doelhoogte | Omhoog |

To build in English without editing the YAML, run this from the repository root after setting up the [local configuration](installation.md).

```sh
esphome -s desk_language en compile packages/office-desk-esp32.yaml
```

Install the rebuilt firmware to apply a language change. ESPHome derives entity identifiers from names. Check the registry, dashboards and automations for renamed or duplicate entities. Update any conditions that compare motion text. Manual name overrides in Home Assistant may still take precedence. Custom `device_name` and `preset_1_name` through `preset_4_name` substitutions remain supported.

For custom YAML that uses the component directly, the raw motion states are `unknown`, `waiting`, `starting`, `up`, `down` and `idle`. Both examples translate them with the ESPHome text sensor map filter. Use matching component and package versions.

To add another language, copy [en.yaml](../packages/languages/en.yaml) into the same folder using a new language code. Translate the values and preserve all keys. Both configurations use the same files.

## Main controls

| Display name | Domain | Behavior |
| --- | --- | --- |
| Target height | number | Set a target with a step of 0.1 display units. When idle, the slider follows the last valid in-range measurement. |
| Desk height | sensor | Measured height in the unit configured for the desk. |
| Motion status | text_sensor in ESPHome, sensor in Home Assistant | Direction estimated from consecutive height readings. |
| Position 1, Position 2 | button | Recall memory slots 1 and 2. |
| Stand, Sit | button | Recall slots 3 and 4 respectively. |
| Stop | button | Cancel a pending request, stop repeating direction commands and send a release. |

The motion sensor reports **Unknown**, **Waiting for height**, **Starting**, **Moving up**, **Moving down** or **Idle**. Idle means no recent movement was detected. It is not proof that the motor has stopped.

**Wake display** requests a reading when idle. **Save** sends a single M press.

## Upgrading to 0.3.3

The firmware no longer exposes **Child lock**, **Alarm** or **Disable alarm**. Check any dashboards, scripts and automations that referenced these controls. The physical handset remains unchanged. The ESP does not track the handset lock or block remote movements when the handset displays `LOC`.

## Migrating from a cover

Remove old cover cards and review scripts, scenes and automations referencing the previous cover or renamed entities. There is no percentage position. Use a number card for the target, a sensor card for measured height and separate buttons for stop and presets. Clear obsolete registry entries only after checking their references.

The following examples illustrate individual actions. Replace the entity IDs and choose a height within your verified range. Only operate the desk with its travel path in view and clear of obstructions.

### Set a target in centimeters

```yaml
action: number.set_value
target:
  entity_id: number.desk_target_height
data:
  value: 80.0
```

### Stop a target move

```yaml
action: button.press
target:
  entity_id: button.desk_stop
```

For preset recall, use the same button action with the selected preset's entity ID. See [controller limits](controller.md) before using autonomous presets.
