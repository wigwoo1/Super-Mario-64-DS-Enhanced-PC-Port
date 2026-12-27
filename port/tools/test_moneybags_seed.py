import struct
import tempfile
import unittest
import zlib
from pathlib import Path

from check_moneybags_seed import validate_seed


def fixture(directory):
    for name, slot, size in (("slot1.sav", 0, 68), ("minigames.sav", 3, 740)):
        payload = bytearray(size)
        if slot == 0:
            payload[0x41] = 3
        data = bytearray(struct.pack("<8s4I", b"SM64PC01", slot, size, 0, 0)) + payload
        struct.pack_into("<I", data, 16, zlib.crc32(data))
        for suffix in ("", ".bak"):
            (directory / (name + suffix)).write_bytes(data)


class SeedTests(unittest.TestCase):
    def test_valid(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp)
            fixture(path)
            validate_seed(path, 3)

    def test_rejects_corrupt_backup_and_wrong_character(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp)
            fixture(path)
            with self.assertRaisesRegex(ValueError, "wrong selected character"):
                validate_seed(path, 0)
            (path / "minigames.sav.bak").write_bytes(bytes(764))
            with self.assertRaisesRegex(ValueError, "unexpected save format"):
                validate_seed(path, 3)

    def test_rejects_bad_checksum(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp)
            fixture(path)
            file = path / "minigames.sav"
            data = bytearray(file.read_bytes())
            data[-1] ^= 1
            file.write_bytes(data)
            with self.assertRaisesRegex(ValueError, "checksum failed"):
                validate_seed(path, 3)


if __name__ == "__main__":
    unittest.main()
