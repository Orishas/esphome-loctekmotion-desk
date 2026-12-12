# Continuous integration

The workflows use read-only repository permissions and do not require any repository secrets. Open **Actions** on GitHub to inspect runs or start one manually. The workflow picker uses the names below.

| Name | Trigger | Checks and output |
| --- | --- | --- |
| Desk controller tests | Pull request, push to main, manual | Compiles and runs the protocol and motion suites with AddressSanitizer and UndefinedBehaviorSanitizer. |
| Code quality | Pull request, push to main, manual | Checks Python with Ruff, C++ with clang-format and YAML with yamllint. |
| ESP32 firmware builds | Pull request, push to main, manual, reusable | Validates and compiles the direct and keypad pass-through configurations independently. |
| Verify release and package sources | Published release or manual | Reuses the two firmware builds and archives the source kit with its SHA-256 checksum for 14 days. |

[Dependabot](../.github/dependabot.yml) checks Python and GitHub Actions dependencies weekly. It proposes changes in pull requests. Review the build results and compatibility before merging.

## Firmware and release behavior

Each build runs on an isolated runner. The [build helper](../tests/build.py) stages the selected YAML, language files and component directory in a temporary workspace. It generates disposable settings, validates each language, compiles the default language and discards the workspace. It does not read local network settings or upload compiled binaries.

The [remote package test](../tests/remote.py) creates a disposable Git repository with a valid version tag and a deliberately incompatible newer default branch. It redirects Git to that local fixture and disables network transports. Validation must load both the YAML and the external component from the tag and preserve language, travel limits, UART selection and serial logging behavior. The fixture accepts only the public repository URL without authentication.

To check a release candidate without publishing, run **Verify release and package sources** manually on the selected branch. The workflow does not create a release or change release assets. Download the source artifact from the completed run, extract it, then run `sha256sum -c desk-esphome.zip.sha256` in the extracted directory. Build the device-specific firmware with your own local configuration as described in the [installation guide](installation.md).

## Publishing a version

Merging a version pull request updates the source on the default branch. A maintainer must separately publish a GitHub Release for the reviewed commit. The release workflow starts after publication.

1. Check that the release commit passed the native tests, lint and both firmware builds. Confirm that the version in `packages/direct.yaml` and the pin in `examples/device-builder.yaml` match the intended tag.
2. Run **Verify release and package sources** for the release candidate. Confirm that the run used the intended commit. Download the artifact and verify the checksum.
3. Create a GitHub Release targeting that exact commit with a tag such as `v0.2.0`. Add English release notes and attach the verified source ZIP and checksum before publishing.
4. Verify the release page, tag, downloads and release workflow. Record the publication date and release link in the changelog through a pull request.

## Local checks

With Python 3.13 in a virtual environment, run the commands below from the repository root. See [controller tests](controller.md#tests) for the C++ test commands.

```sh
python -m pip install -r requirements.txt -r requirements-lint.txt
ruff check --select E4,E7,E9,F,I,UP,B,SIM --target-version py313 components tests
ruff format --check components tests
clang-format --dry-run --Werror components/*/*.h components/*/*.cpp tests/*.cpp
yamllint -s .github packages/*.yaml packages/languages/ examples/
python tests/build.py esp32
python tests/build.py esp32-passthrough
```
