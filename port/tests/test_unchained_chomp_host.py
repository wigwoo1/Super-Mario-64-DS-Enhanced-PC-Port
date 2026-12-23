import pathlib
import re
import sys
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'port/tools'))
import hostgen
import unchained_chomp_host


class UnchainedChompHostTest(unittest.TestCase):
    def test_native_bindings(self):
        source = (ROOT / 'src/actors/daWanwan2_c.cpp').read_text(encoding='utf-8')
        source = re.sub(r'\A//cpp[^\n]*\n', '', source)
        transformed = unchained_chomp_host.transform(ROOT, hostgen.transform(source)[0])
        self.assertIn('return new daWanwan2_c();', transformed)
        self.assertIn('q->execute.call(this)', transformed)
        self.assertIn('q->enter.call(reinterpret_cast<daWanwan2_c *>(c))', transformed)
        self.assertIn('g_profile_WANWAN2', transformed)
        self.assertIn('this->HugeLandingDust(true)', transformed)
        self.assertNotIn('pc_sharedfile_handle_construct(this, fileID)', transformed)


if __name__ == '__main__':
    unittest.main()
