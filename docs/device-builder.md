# Update a desk from ESPHome Device Builder

Starting with v0.3.0, keep one YAML file for the device in Home Assistant. ESPHome downloads the desk package, translations and external components from the same Git revision at build time. The ESP32 itself does not connect to GitHub. Updates are manual and do not require copying directories between releases.

Use the [Device Builder template](../examples/device-builder.yaml) with ESPHome 2026.11.3 or later. The version in the template must exist on GitHub. Before v0.3.0 is published, use the full commit SHA from the reviewed pull request for preview builds. The layout in v0.2.0 and earlier is incompatible.

## One-time access for a private repository

1. In GitHub, create a [fine-grained personal access token](https://github.com/settings/personal-access-tokens/new) limited to **Orishas/esphome-loctekmotion-desk**. Under **Repository permissions**, grant only **Contents → Read-only** in addition to the required metadata access. Set an expiration date.
2. In ESPHome Device Builder, open **Secrets**. Add the GitHub login as `desk_github_user` and the read-only access value as `desk_github_read`. Only enter values in your own local secret store. The template references these settings for both downloads.
3. Restrict access to the build host, its backups and its `.esphome` cache. [ESPHome's Git authentication documentation](https://esphome.io/components/external_components/#authentication) warns that credentials can be stored in clear text in that cache. Avoid sharing build logs or cached repositories. If this is unsuitable, use the [local source installation](installation.md) instead.

## Migrate an existing node

1. Save a private backup of the current YAML and confirm the desk is idle. Leave the existing device registered in Home Assistant.
2. In **ESPHome Device Builder**, select **Edit** on that device. Start with the template and keep the existing node name, board, framework, network settings, API encryption and OTA configuration. Preserve any static IP, fallback hotspot, captive portal or custom connection settings. The sample encrypted OTA block is intended for a fresh installation. Changing OTA authentication during the update can prevent the upload.
3. Transfer your physical pin assignments, display unit and verified travel limits. Keep custom preset substitutions if used. Select `direct` for the desk UART alone or `passthrough` for a second UART receiving the keypad. The latter disables serial logging to reserve GPIO3. Keep the keypad pin aligned with the actual wiring.
4. Remove the old desk-specific definitions from the local file. The package supplies the startup wake request, desk UARTs, sensors, target, buttons and switches. Keep unrelated customizations. Avoid duplicate readers, repeated boot actions and old local component paths.
5. Choose the [language](home-assistant.md#language-settings). To keep a custom device label, set `device_name` in your local substitutions. The ESPHome node name under `esphome.name` remains independent.
6. Save, **Validate**, then **Install → Wirelessly** if the existing node is reachable over OTA. Review the logs after reboot. Verify height feedback and stop behavior before normal use. See [commissioning](installation.md#first-use).

## Later upgrades

Read the release notes and change only `desk_version` to an existing compatible tag. For example, the following settings select the first version with remote package support and a German keypad installation.

```yaml
substitutions:
  desk_version: v0.3.0
  desk_variant: passthrough
  desk_language: de
```

Edit the existing entries, leaving your other settings intact. Save, validate and install again. Use a release tag or full commit SHA to keep the two Git downloads in sync. A moving branch can change between downloads.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| Repository unavailable or authentication failed | Check access to the private repository, the two local secret names, expiration and outbound HTTPS access from Device Builder. |
| Cannot find the revision or YAML | Confirm the release exists and contains `packages/direct.yaml` and `packages/passthrough.yaml`. Check the spelling of `desk_variant`. |
| Duplicate component, UART or automation | Remove remaining desk definitions from the old local file. |
| OTA upload fails | Restore the previous connection and OTA settings. Check the original node name and address. |
| Need to roll back | Pin the previous compatible tag and reinstall. For versions before v0.3.0, restore the saved local configuration and matching component files. |
