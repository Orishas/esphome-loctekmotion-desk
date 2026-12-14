"""Exercise the Device Builder example against a local Git fixture."""

import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path


def check_remote(root: Path, source: Path, board: str, settings: dict) -> None:
    """Test both Git checkouts without network access or GitHub credentials."""
    variant = "passthrough" if board.endswith("-passthrough") else "direct"
    version = re.search(
        r'version: "([0-9.]+)"', (source / "packages" / "direct.yaml").read_text()
    )[1]
    with tempfile.TemporaryDirectory(prefix="desk-git-") as tmp:
        repo = Path(tmp) / "repo"
        repo.mkdir()

        def git(*args):
            subprocess.run(
                ["git", "-C", str(repo), *args], check=True, stdout=subprocess.DEVNULL
            )

        git("init", "--initial-branch=main")
        for folder in ("components", "packages"):
            shutil.copytree(
                source / folder,
                repo / folder,
                ignore=shutil.ignore_patterns("secrets.*", ".esphome"),
            )
        git("add", "components", "packages")
        git(
            "-c",
            "user.name=CI",
            "-c",
            "user.email=ci@example.invalid",
            "commit",
            "-m",
            "Fixture",
        )
        git("tag", f"v{version}")
        # A newer default branch must never replace a pinned version.
        (repo / "packages" / "direct.yaml").write_text("invalid_component: {}\n")
        (repo / "components" / "loctekmotion_desk" / "number.py").write_text(
            "raise RuntimeError('Unpinned component')\n"
        )
        git(
            "-c",
            "user.name=CI",
            "-c",
            "user.email=ci@example.invalid",
            "commit",
            "-am",
            "Newer branch",
        )

        device = Path(tmp) / "device.yaml"
        shutil.copyfile(root / "examples" / "device-builder.yaml", device)
        (device.parent / "secrets.yaml").write_text(json.dumps(settings))
        # Only allow the local file transport. Refuse any unexpected URL.
        env = {
            **os.environ,
            "GIT_ALLOW_PROTOCOL": "file",
            "GIT_CONFIG_COUNT": "1",
            "GIT_CONFIG_KEY_0": f"url.{repo.as_uri()}.insteadOf",
            "GIT_CONFIG_VALUE_0": "https://github.com/Orishas/esphome-loctekmotion-desk.git",
        }
        print(f"Checking pinned {variant} package and components", flush=True)
        for language in ("de", "en"):
            result = subprocess.run(
                [
                    sys.executable,
                    "-m",
                    "esphome",
                    "-s",
                    "desk_variant",
                    variant,
                    "-s",
                    "desk_language",
                    language,
                    "-s",
                    "min_height",
                    "71.5",
                    "config",
                    str(device),
                ],
                env=env,
                check=True,
                stdout=subprocess.PIPE,
                text=True,
            )
            output = result.stdout
            assert "min_value: 71.5" in output
            assert ("keypad_uart_id: keypad_uart" in output) == (
                variant == "passthrough"
            )
            assert (
                "name: Target height" if language == "en" else "name: Zielhöhe"
            ) in output
            assert ("baud_rate: 0" in output) == (variant == "passthrough")
            for removed in ("switch_child_lock", "switch_alarm", "button_alarm"):
                assert f"id: {removed}" not in output, removed
            for retained in (
                "button_m",
                "button_wake_screen",
                "button_stand",
                "button_sit",
            ):
                assert f"id: {retained}" in output, retained
