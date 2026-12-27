import tempfile
import unittest
from pathlib import Path

import fl_block_host
import check_fl_block_replay


class FloatingBlockTests(unittest.TestCase):
    def test_separate_floor_callback(self):
        root = Path(__file__).resolve().parents[2]
        source = (root / 'src/actors/daObjFl_Block_c.cpp').read_text()
        generated = fl_block_host.transform(root, source)
        self.assertIn('reinterpret_cast<int>(&func_ov022_0211193c)', generated)
        self.assertIn('func_020393c4(reinterpret_cast<int *>(&mMeshCollider)', generated)
        self.assertIn('dBgW::UpdatePosWithVelocity(*mesh', generated)
        self.assertNotIn('if(mesh->owner) func_ov022_0211191c', generated)

    def test_sinking_and_recovery_required(self):
        with tempfile.TemporaryDirectory() as temp:
            case = Path(temp)
            (case / 'run.log').write_text('[native audio] submission output_muted=1 nonzero_samples=0\n[native fl block QA] staged')
            def row(t, y):
                return f'{t},37,74,0,{y},0,0,0,1,0,0,0,0,1,0'
            trace = case / 'platforms.csv'
            trace.write_text('\n'.join([row(1, 0), row(2, -8192), row(3, -16384), row(4, 0)]))
            self.assertEqual(check_fl_block_replay.verify(case)['drop_raw'], 16384)
            trace.write_text('\n'.join([row(1, 0), row(2, -8192), row(3, -16384)]))
            with self.assertRaises(ValueError):
                check_fl_block_replay.verify(case)


if __name__ == '__main__':
    unittest.main()
