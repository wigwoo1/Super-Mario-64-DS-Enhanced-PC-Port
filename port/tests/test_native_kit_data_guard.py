from pathlib import Path
import sys,unittest
import hashlib,json,tempfile
import copy
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from native_kit_data import (DATA_SOURCES,local_source,validate_generated_inputs,validate_manifest,
                             source_snapshot_digest,source_manifest_digest)

class KitDataGuard(unittest.TestCase):
    def test_source_snapshot_must_match_checkout_and_kit(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)/'checkout'; snapshot=Path(tmp)/'snapshot'
            root.mkdir(); snapshot.mkdir()
            (root/'example.cpp').write_bytes(b'int value;\r\n')
            (snapshot/'example.cpp').write_bytes(b'int value;\n')
            digest=hashlib.sha256(b'int value;\n').hexdigest()
            manifest={'files':[{'path':'example.cpp','sha256':digest}]}
            (snapshot/'SOURCE-MANIFEST.json').write_text(json.dumps(manifest))
            self.assertEqual(source_snapshot_digest(root,snapshot),source_manifest_digest(snapshot))
            with self.assertRaisesRegex(ValueError,'inventory differs'):
                source_snapshot_digest(root,snapshot,{'example.cpp','new.cpp'})
            (root/'example.cpp').write_bytes(b'int changed;\n')
            with self.assertRaisesRegex(ValueError,'differs from checkout'):
                source_snapshot_digest(root,snapshot)
            (snapshot/'example.cpp').write_bytes(b'int tampered;\n')
            with self.assertRaisesRegex(ValueError,'snapshot hash mismatch'):
                source_snapshot_digest(root,snapshot)

    def test_boom_box_callback_tables_are_regenerated_locally(self):
        origin='CMakeFiles/sm64ds_pc.dir/pc-boot-src/minigame/mg_sound_callbacks.cpp.obj'
        self.assertEqual(local_source(origin),
                         'build/port/pc-boot-src/minigame/mg_sound_callbacks.cpp')
        metadata={'format':2,'local_objects':[{'source':source,'object':f'local-{i:04d}.obj',
            'source_sha256':'a'*64} for i,source in enumerate(sorted(DATA_SOURCES))],
            'prebuilt':[{'path':'.native-kit/objects/0001.obj','origin_object':origin}]}
        with self.assertRaisesRegex(ValueError,'cannot be prebuilt'):
            validate_manifest(metadata)

    def test_reviewed_generated_data_stays_local(self):
        for name in ('sound/stage_sound_data.asm','camera/camera_native_data.asm',
                     'camera/camera_native_data.cpp','minigame/minigame_resources.asm',
                     'src/actors/daPopoi_c.cpp','src/actors/daMenbo_c.cpp',
                     'src/game/actors/d_a_holhei.cpp','src/game/actors/d_a_btn.cpp',
                     'src/game/actors/d_a_obj_km3_dorifu.cpp','src/actors/daKpa3Bg_c.cpp',
                     'src/actors/daOnms_c.cpp','src/actors/daObjKanban_c.cpp',
                     'src/game/actors/d_a_obj_emm_log.cpp','src/actors/daChoropu_c.cpp',
                     'src/actors/daSlide_Box_c.cpp','src/game/actors/d_a_wanwan.cpp',
                     'src/actors/daObjPile_c.cpp','src/game/actors/d_a_obj_wanwan_shutter.cpp',
                     'src/actors/daWanwan2_c.cpp','src/game/actors/d_a_s_bird.cpp',
                     'src/game/actors/d_a_kinopio.cpp','src/game/actors/d_a_tree.cpp','src/actors/daTgz_c.cpp'):
            path='CMakeFiles/sm64ds_pc.dir/pc-boot-src/'+name+'.obj'
            for spelling in (path,path.replace('/','\\')):
                self.assertEqual(local_source(spelling),'build/port/pc-boot-src/'+name)
        self.assertIn('build/port/pc-boot-src/src/actors/daTgz_c.cpp', DATA_SOURCES)
        for source in DATA_SOURCES:
            self.assertEqual(local_source('CMakeFiles/sm64ds_pc.dir/pc-boot-src/'+
                source.removeprefix('build/port/pc-boot-src/')+'.obj'), source) if source.startswith(
                    'build/port/pc-boot-src/') else None

    def test_object_overlays_must_be_regenerated_and_cannot_be_prebuilt(self):
        for name in ('ov012_data.cpp','ov015_data.cpp'):
            origin='CMakeFiles/sm64ds_pc.dir/host-src/'+name+'.obj'
            for spelling in (origin,origin.replace('/',chr(92))):
                self.assertEqual(local_source(spelling),'build/port/host-src/'+name)
            metadata={'format':2,'local_objects':[{'source':source,'object':f'local-{i:04d}.obj',
                'source_sha256':'a'*64} for i,source in enumerate(sorted(DATA_SOURCES))],
                'prebuilt':[{'path':'.native-kit/objects/0001.obj','origin_object':origin}]}
            with self.assertRaisesRegex(ValueError,'cannot be prebuilt'):validate_manifest(metadata)

    def test_unreviewed_generated_files_are_rejected(self):
        for name in ('new_data.asm','new_data.cpp','callbacks.cpp'):
            with self.assertRaisesRegex(ValueError,'local reconstruction recipe'):
                validate_generated_inputs(['CMakeFiles/sm64ds_pc.dir/pc-boot-src/new/'+name+'.obj'])

    def test_code_and_existing_separately_classified_inputs_continue(self):
        validate_generated_inputs(['CMakeFiles/sm64ds_pc.dir/pc-boot-src/src/engine/Sound.cpp.obj',
            'CMakeFiles/sm64ds_pc.dir/host-src/dsmt_data.asm.obj'])

    def test_manifest_rejects_precompiled_data_and_incomplete_recipes(self):
        metadata={'format':2,'local_objects':[{'source':source,'object':f'local-{i:04d}.obj',
            'source_sha256':'a'*64} for i,source in enumerate(sorted(DATA_SOURCES))],
            'prebuilt':[{'path':'.native-kit/objects/0001.obj',
                         'origin_object':'CMakeFiles/sm64ds_pc.dir/main.cpp.obj'}]}
        validate_manifest(metadata)
        bad=copy.deepcopy(metadata);bad['local_objects'].pop()
        with self.assertRaisesRegex(ValueError,'roster'):validate_manifest(bad)
        for name in ('camera/camera_native_data.asm', 'src/game/actors/d_a_btn.cpp',
                     'src/game/actors/d_a_obj_km3_dorifu.cpp', 'src/actors/daKpa3Bg_c.cpp',
                     'src/actors/daOnms_c.cpp','src/actors/daObjKanban_c.cpp',
                     'src/game/actors/d_a_obj_emm_log.cpp','src/actors/daChoropu_c.cpp',
                     'src/actors/daSlide_Box_c.cpp','src/game/actors/d_a_wanwan.cpp',
                     'src/actors/daObjPile_c.cpp','src/game/actors/d_a_obj_wanwan_shutter.cpp',
                     'src/actors/daWanwan2_c.cpp','src/game/actors/d_a_s_bird.cpp',
                     'src/game/actors/d_a_kinopio.cpp','src/game/actors/d_a_tree.cpp','src/actors/daTgz_c.cpp'):
            bad=copy.deepcopy(metadata)
            bad['prebuilt'][0]['origin_object']=f'CMakeFiles/sm64ds_pc.dir/pc-boot-src/{name}.obj'
            with self.assertRaisesRegex(ValueError,'cannot be prebuilt'):validate_manifest(bad)
        bad=copy.deepcopy(metadata);bad['local_objects'][0]['object']='../escape.obj'
        with self.assertRaisesRegex(ValueError,'object name'):validate_manifest(bad)
        bad=copy.deepcopy(metadata);bad['format']=1
        with self.assertRaisesRegex(ValueError,'format-2'):validate_manifest(bad)

if __name__=='__main__':unittest.main()
