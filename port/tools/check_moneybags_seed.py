"""Validate an isolated Moneybags QA save before starting a long replay."""
import argparse
from pathlib import Path
import struct
import zlib


def validate_seed(directory, character):
    for name, slot, size in (("slot1.sav", 0, 68), ("minigames.sav", 3, 740)):
        for suffix in ("", ".bak"):
            path = directory / (name + suffix)
            if not path.is_file():
                raise ValueError(f"{path.name}: missing test save")
            data = bytearray(path.read_bytes())
            if len(data) < 24:
                raise ValueError(f"{path.name}: incomplete header")
            magic, actual_slot, actual_size, checksum, reserved = struct.unpack_from("<8s4I", data)
            if (magic, actual_slot, actual_size, reserved) != (b"SM64PC01", slot, size, 0) or len(data) != size + 24:
                raise ValueError(f"{path.name}: unexpected save format")
            struct.pack_into("<I", data, 16, 0)
            if zlib.crc32(data) != checksum:
                raise ValueError(f"{path.name}: checksum failed")
            if slot == 0 and data[24 + 0x41] != character:
                raise ValueError(f"{path.name}: wrong selected character")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--character", type=int, choices=range(4), required=True)
    args = parser.parse_args()
    try:
        validate_seed(args.directory, args.character)
    except (OSError, ValueError) as exc:
        parser.exit(1, f"Invalid test save: {exc}\n")
    print("Moneybags test save verified.")
