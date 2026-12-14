# Update a desk from ESPHome Device Builder

Starting with v0.3.0, keep one YAML file for the device in Home Assistant. ESPHome downloads the desk package, translations and external components from the same Git revision at build time. The ESP32 itself does not connect to GitHub. Updates are manual and do not require copying directories between releases.

[Download the latest released template](https://github.com/Orishas/esphome-loctekmotion-desk/releases/latest/download/device-builder.yaml) for ESPHome 2026.11.3 or later. Keep your existing device settings when switching from a preview to a release. Versions before v0.3.0 require the migration steps below.

Device Builder needs outbound HTTPS access to GitHub during a build. No GitHub account or GitHub secrets are required. If you tried the private preview, replace both the `packages` and `external_components` blocks with the public template. Revoke any GitHub access you created solely for that preview. Keep the existing device credentials local.

For offline use, see the [local source installation](installation.md).

## Migrate an existing node

1. Save a private backup of the current YAML and confirm the desk is idle. Leave the existing device registered in Home Assistant.
2. In **ESPHome Device Builder**, select **Edit** on that device. Start with the template and keep the existing node name, board, framework, network settings, API encryption and OTA configuration. Preserve any static IP, fallback hotspot, captive portal or custom connection settings. The sample encrypted OTA block is intended for a fresh installation. Changing OTA authentication during the update can prevent the upload.
3. Transfer your physical pin assignments, display unit and verified travel limits. Keep custom preset substitutions if used. Select `direct` for the desk UART alone or `passthrough` for a second UART receiving the keypad. The latter disables serial logging to reserve GPIO3. Keep the keypad pin aligned with the actual wiring.
4. Remove the old desk-specific definitions from the local file. The package supplies the startup wake request, desk UARTs, sensors, target, buttons and switches. Keep unrelated customizations. Avoid duplicate readers, repeated boot actions and old local component paths.
5. Choose the [language](home-assistant.md#language-settings). To keep a custom device label, set `device_name` in your local substitutions. The ESPHome node name under `esphome.name` remains independent.
6. Save, **Validate**, then **Install → Wirelessly** if the existing node is reachable over OTA. Review the logs after reboot. Verify height feedback and stop behavior before normal use. See [commissioning](installation.md#first-use).

## Later upgrades

Read the release notes and change only `desk_version` to an existing compatible tag. For example, the following settings select v0.3.2 and a German keypad installation.

```yaml
substitutions:
  desk_version: v0.3.2
  desk_variant: passthrough
  desk_language: de
```

Edit the existing entries, leaving your other settings intact. Save, validate and install again. Use a release tag or full commit SHA to keep the two Git downloads in sync. A moving branch can change between downloads.

Starting with v0.3.1, the controller requests height updates after each remote preset. If you added a custom `refresh_after_preset` script, remove its button hooks and the script to avoid duplicate requests.

### Optional wake recovery

With both screen options disabled (default), direct mode holds the non-inverted screen pin HIGH after setup. Only UART frames request a fresh height. A remote preset needs a valid reply early enough for the 200 ms delay to finish before the 1.5 s deadline. A height seen only after a legacy preset command does not establish that the controller will answer a neutral request.

Keep `screen_wake_retry: "false"` unless you have verified the screen enable connection, signal levels and pin assignment. This option is only supported with `desk_variant: direct`. To test a controller that intermittently ignores UART requests, set `screen_wake_retry: "true"` under `substitutions` and reinstall. The controller now owns the screen pin. Remove any local overrides for the former `virtual_screen` switch.

Remove `preset_release` if upgrading from an experimental build. Remote presets now leave screen enable high during dispatch. Keep `direction_interval_ms: "108"` for preset tests. This setting only affects target-height commands. See [controller timing](controller.md) for details.

Start with **Wake display** after the desk has gone idle. Look for an incoming height frame in the UART log. The `desk.wake` log reports line release, restoration, and confirmation timeouts. If confirmation fails, verify the connection before trying motion. Controllers that report height only after a movement command cannot use remote presets with this confirmation requirement. See [wake confirmation](controller.md#wake-confirmation).

### Experimental idle release

For a verified direct, non-inverted enable connection, set these substitutions together.

```yaml
substitutions:
  screen_idle_release: "true"
  screen_wake_retry: "false"
```

The 1,250 ms minimum applies only to remote presets in this mode. Keep both substitutions as shown above. No extra Home Assistant delay is needed.

The boot probe runs after 10 seconds. Wait for it to finish and the display to go dark, then press **Wake display** once. Check for `Screen enable restored`, a fresh height frame and `Releasing screen enable` in order. A timeout also releases the pin. A repeated height may appear only in the UART trace. Verify feedback before attempting any movement.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| Repository unavailable or authentication requested | Check outbound HTTPS access to GitHub and confirm both sources match the public template. |
| Cannot find the revision or YAML | Confirm the release exists and contains `packages/direct.yaml` and `packages/passthrough.yaml`. Check the spelling of `desk_variant`. |
| Duplicate component, UART or automation | Remove remaining desk definitions from the old local file. |
| Target resets after waiting for height | Check for a fresh in-range reading within 1.5 s (2.15 s with recovery). A port that only reports height after travel may support presets but cannot reliably control a target. |
| OTA upload fails | Restore the previous connection and OTA settings. Check the original node name and address. |
| Need to roll back | Pin the previous compatible tag and reinstall. For versions before v0.3.0, restore the saved local configuration and matching component files. |
