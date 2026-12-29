from pathlib import Path
import tempfile
import unittest

import link_data


class DtcmDataTest(unittest.TestCase):
    def test_full_zeroed_region_contains_irq_words(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            symbols = root / 'config/arm9/dtcm/symbols.txt'
            symbols.parent.mkdir(parents=True)
            symbols.write_text('data_023c0000 kind:data(any) addr:0x023c0000\n')
            records = link_data.records(root)
            self.assertEqual(len(records), 1)
            row = records[0]
            self.assertEqual(row['address'], 0x023c0000)
            self.assertEqual(row['size'], 0x4000)
            data = bytearray(link_data.source_bytes(root, row))
            self.assertEqual(data, bytearray(0x4000))
            data[0x3ff8:0x3ffc] = (1).to_bytes(4, 'little')
            data[0x3ffc:0x4000] = (2).to_bytes(4, 'little')
            self.assertEqual(len(data), 0x4000)
            self.assertEqual(data[-8:], b'\x01\x00\x00\x00\x02\x00\x00\x00')


if __name__ == '__main__':
    unittest.main()
