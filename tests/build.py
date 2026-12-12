"""Build one ESP32 configuration in isolation with disposable CI settings."""

import argparse
import base64
import json
import secrets
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from remote import check_remote


def build(board: str) -> None:
    """Stage only source files and keep generated settings out of artifacts."""
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory(prefix="desk-ci-") as tmp:
        stage = Path(tmp)
        shutil.copytree(
            root / "components",
            stage / "components",
            ignore=shutil.ignore_patterns("__pycache__"),
        )
        config = stage / "packages" / f"office-desk-{board}.yaml"
        config.parent.mkdir()
        shutil.copyfile(root / "packages" / config.name, config)
        for source in ("direct.yaml", "passthrough.yaml"):
            shutil.copyfile(root / "packages" / source, config.parent / source)
        languages = config.parent / "languages"
        shutil.copytree(root / "packages" / "languages", languages)
        settings = {
            "wifi_ssid": f"ci-{secrets.token_hex(8)}",
            "wifi_password": secrets.token_hex(16),
            "ap_fallback_password": secrets.token_hex(16),
            "encryption_key": base64.b64encode(secrets.token_bytes(32)).decode(),
        }
        (config.parent / "secrets.yaml").write_text(json.dumps(settings))
        cli = [sys.executable, "-m", "esphome"]
        for locale in sorted(languages.glob("*.yaml")):
            print(f"Validating {board} in {locale.stem}", flush=True)
            subprocess.run(
                [*cli, "-s", "desk_language", locale.stem, "config", str(config)],
                stdout=subprocess.DEVNULL,
                check=True,
            )
        check_remote(root, stage, board, settings)
        subprocess.run([*cli, "compile", str(config)], check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("board", choices=["esp32", "esp32-passthrough"])
    build(parser.parse_args().board)
