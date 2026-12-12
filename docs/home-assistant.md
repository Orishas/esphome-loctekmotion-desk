# Home Assistant

Add the ESPHome device through **Settings → Devices & services → ESPHome**. Use the actual entity IDs shown on the device page. Display names in the supplied YAML are German. Entity IDs vary with the device name, language and registry history.

## Main controls

| Display name | Domain | Behavior |
| --- | --- | --- |
| Zielhöhe | number | Set a target with a step of 0.1 display units. When idle, the slider follows the last valid in-range measurement. |
| Tischhöhe | sensor | Measured height in the unit configured for the desk. |
| Bewegungsstatus | text_sensor in ESPHome, sensor in Home Assistant | Direction estimated from consecutive height readings. |
| Position 1, Position 2 | button | Recall memory slots 1 and 2. |
| Stehen, Sitzen | button | Recall slots 3 and 4 respectively. |
| Stopp | button | Cancel a pending request, stop repeating direction commands and send a release. |

The motion sensor reports **Unbekannt** (unknown), **Warte auf Höhe** (waiting for feedback), **Anfahren** (starting), **Hochfahren** (moving up), **Herunterfahren** (moving down) or **Stillstand** (no recent movement detected). The last state is an estimate. It is not proof that the motor has stopped.

**Display aktivieren** requests a reading when idle. **Speichern** and **Alarm** send the corresponding keypad commands. **Kindersicherung** and **Alarm ausschalten** simulate timed button holds and turn themselves off after five and three seconds. Their switch states do not confirm the physical lock or alarm state.

## Migrating from a cover

Remove old cover cards and review scripts, scenes and automations referencing the previous cover or renamed entities. There is no percentage position. Use a number card for the target, a sensor card for measured height and separate buttons for stop and presets. Clear obsolete registry entries only after checking their references.

The following examples illustrate individual actions. Replace the entity IDs and choose a height within your verified range. Only operate the desk with its travel path in view and clear of obstructions.

### Set a target in centimeters

```yaml
action: number.set_value
target:
  entity_id: number.schreibtisch_zielhohe
data:
  value: 80.0
```

### Stop a target move

```yaml
action: button.press
target:
  entity_id: button.schreibtisch_stopp
```

For preset recall, use the same button action with the selected preset's entity ID. See [controller limits](controller.md) before using autonomous presets.
