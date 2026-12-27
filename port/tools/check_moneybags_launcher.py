"""Verify a muted Moneybags replay used the currently installed diagnostic launcher.

The replay evidence is checked by the existing gameplay checker. This adds
installation identity and launcher configuration checks.
"""
import argparse
import hashlib
import json
import subprocess
import sys
from pathlib import Path


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def verify_install(launcher, config):
    launcher = launcher.resolve(strict=True)
    if not config.get("launch_script"):
        raise ValueError("Replay did not record a launcher")
    if Path(config["launch_script"]).resolve(strict=True) != launcher:
        raise ValueError("Replay used a different launcher")
    if not config.get("output_muted"):
        raise ValueError("Replay was not muted")
    executable = launcher.parent / "sm64ds_pc.exe"
    if digest(executable).lower() != config["exe_sha256"].lower():
        raise ValueError("Installed executable differs from the tested build")
    text = launcher.read_text(encoding="utf-8-sig").lower().replace("/", "\\")
    for required in (
        "sm64ds_pc_save_directory=%~dp0saves",
        "sm64ds_pc_settings_file=%~dp0settings.ini",
        "sm64ds_pc_audio_muted=1",
        "%~dp0sm64ds_pc.exe",
    ):
        if required not in text:
            raise ValueError("Missing launcher setting: " + required)
    if not Path(config["rom"]).is_file():
        raise ValueError("Recorded local runtime ROM is unavailable")
    return executable


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("launcher", type=Path)
    parser.add_argument("replay", type=Path)
    args = parser.parse_args()
    try:
        config = json.loads((args.replay / "test-config.json").read_text(encoding="utf-8-sig"))
        executable = verify_install(args.launcher, config)
        subprocess.run(
            [sys.executable, str(Path(__file__).with_name("check_moneybags_yoshi_replay.py")),
             str(args.replay)], check=True)
        print("PASS: installed launcher and executable match the muted Moneybags replay.")
        print("SHA256:", digest(executable))
    except (OSError, KeyError, ValueError, subprocess.CalledProcessError) as error:
        print("FAIL:", error, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
