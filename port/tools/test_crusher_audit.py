"""Regression tests for the crusher resource audit."""
from pathlib import Path
import struct
import tempfile
import unittest
from types import SimpleNamespace
from crusher_audit import CRUSHERS, audit_native


class CrusherAuditTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.symbols = {}
        self.data = {}
        for ov, base, profile, table, actor, flags, cls, label, words, handles in CRUSHERS:
            image = bytearray(max(profile, table) - base + 28)
            struct.pack_into('<IHH5I', image, profile-base, 0x1234, actor, flags,
                             0x12000002, 0x100000, 0x200000, 0x1000000, 0x1000000)
            struct.pack_into('<6I', image, table-base, *words)
            path = self.root / f'extracted/overlays/overlay_{ov:04d}.bin'
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(image)
            source = self.root / f'src/actors/{cls}.cpp'
            source.parent.mkdir(parents=True, exist_ok=True)
            source.write_text('\n'.join(f'data_ov{ov:03d}_{a:08x}(0x{v:x})' for a,v in handles))
            factory = len(self.symbols) + 100
            self.symbols[f'{cls}_classInit'] = factory
            address = factory + 1000
            self.symbols[f'pc_{label}_profile'] = address
            self.data[address] = struct.pack('<IHH5I', factory, actor, flags,
                             0x12000002, 0x100000, 0x200000, 0x1000000, 0x1000000)
            for a, _ in handles:
                address += 1
                self.symbols[f'data_ov{ov:03d}_{a:08x}'] = address
                self.data[address] = bytes(8)

    def run_audit(self):
        audit_native(self.root, SimpleNamespace(exe=None), self.symbols.__getitem__,
                     lambda exe, address, length, **kwargs: self.data[address][:length])

    def test_valid(self):
        self.run_audit()

    def test_wrong_factory(self):
        address = self.symbols['pc_grindel_profile']
        self.data[address] = bytes(4) + self.data[address][4:]
        with self.assertRaisesRegex(ValueError, 'linked profile'):
            self.run_audit()

    def test_initialized_handle(self):
        address = self.symbols['data_ov025_02113a88']
        self.data[address] = struct.pack('<2I', 0x2dc, 0)
        with self.assertRaisesRegex(ValueError, 'unexpectedly initialized'):
            self.run_audit()

    def test_wrong_original_table(self):
        path = self.root / 'extracted/overlays/overlay_0025.bin'
        data = bytearray(path.read_bytes())
        data[0x02113814 - 0x021111a0] ^= 1
        path.write_bytes(data)
        with self.assertRaisesRegex(ValueError, 'resource table'):
            self.run_audit()


if __name__ == '__main__':
    unittest.main()
