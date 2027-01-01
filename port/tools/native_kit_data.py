"""Reviewed local-only native data recipes. No cartridge bytes are stored here."""
import argparse
import hashlib
import json
from pathlib import Path
import re


def normalized_bytes(path):
    return path.read_bytes().replace(b'\r\r\n', b'\n').replace(b'\r\n', b'\n').replace(b'\r', b'\n')


def source_manifest_digest(root):
    return hashlib.sha256(normalized_bytes(root / 'SOURCE-MANIFEST.json')).hexdigest()


def source_snapshot_digest(root, snapshot, expected_paths=None):
    """Verify exported source against this checkout before attaching native objects."""
    manifest = snapshot / 'SOURCE-MANIFEST.json'
    raw = normalized_bytes(manifest)
    records = json.loads(raw)['files']
    seen = set()
    for record in records:
        name = record['path']
        relative = Path(name)
        if relative.is_absolute() or relative.drive or '\\' in name or ':' in name or '..' in relative.parts or name in seen:
            raise ValueError('Invalid source snapshot path: ' + name)
        seen.add(name)
        exported = normalized_bytes(snapshot / relative)
        if hashlib.sha256(exported).hexdigest() != record['sha256']:
            raise ValueError('Source snapshot hash mismatch: ' + name)
        # The exporter sanitizes documentation and appends ignore rules.
        if relative.suffix.lower() == '.md' or name.startswith('port/docs/') or name == '.gitignore':
            continue
        original = root / relative
        if not original.is_file():
            raise ValueError('Source snapshot file missing from checkout: ' + name)
        content = normalized_bytes(original)
        if hashlib.sha256(content).hexdigest() != record['sha256']:
            raise ValueError('Source snapshot differs from checkout: ' + name)
    if not seen:
        raise ValueError('Empty source snapshot')
    if expected_paths is not None and seen != set(expected_paths):
        missing = sorted(set(expected_paths) - seen)
        extra = sorted(seen - set(expected_paths))
        raise ValueError(f'Source snapshot inventory differs: missing={missing[:5]} extra={extra[:5]}')
    return hashlib.sha256(raw).hexdigest()

HOST_DATA = frozenset({
    'minigame_menu_data.asm', 'dsmt_data.asm', 'pc_link_data.cpp', 'romdata.c',
    'ov002_data.cpp', 'ov012_data.cpp', 'ov015_data.cpp', 'ov001_image.cpp', 'ov009_image.cpp',
    'level_overlay_tables.cpp', 'title_overlay_data.cpp', 'level_overlay_data.cpp',
})
BOOT_DATA = frozenset({
    'camera/camera_native_data.cpp', 'camera/camera_native_data.asm',
    'sound/stage_sound_data.asm', 'minigame/minigame_native_callbacks.cpp',
    'minigame/minigame_resources.asm', 'minigame/mg_sound_callbacks.cpp',
})
DATA_SOURCES = frozenset({'build/port/host-src/'+p for p in HOST_DATA} |
                         {'build/port/pc-boot-src/'+p for p in BOOT_DATA})
SOURCE_ADAPTERS = frozenset({'pc_boot_dsmt.cpp', 'pc_title_session.cpp', 'player_render.cpp',
                            'player_behavior.cpp', 'player_cleanup.cpp'})
ROM_ACTOR_SOURCES = (
    ('src/game/actors/d_a_obj_td_futa.cpp', 'tiny_huge_host', 'transform'),
    ('src/actors/daObjTtFuta_c.cpp', 'tiny_huge_host', 'transform'),
    ('src/game/actors/d_a_obj_td_water.cpp', 'tiny_huge_host', 'transform'),
    ('src/actors/daObjTtWater_c.cpp', 'tiny_huge_host', 'transform'),

    ('src/game/actors/d_a_obj_cv_shutter.cpp', 'cv_shutter_host', 'transform'),
    ('src/game/actors/d_a_obj_clock_huriko.cpp', 'clock_pendulum_host', 'transform'),
    ('src/actors/daTgz_c.cpp', 'spiny_host', 'transform'),
    ('src/game/actors/d_a_jgm.cpp', 'jgm_host', 'transform'),
    ('src/actors/daBrq_c.cpp', 'amp_host', 'transform'),
    ('src/actors/daOts_c.cpp', 'bully_host', 'transform_base'),
    ('src/game/actors/d_a_obj_km2_agaru.cpp', 'simple_lift_host', 'transform_firesea_rising_lift'),
    ('src/actors/daPopoi_c.cpp', 'heave_ho_host', 'transform'),
    ('src/actors/daMenbo_c.cpp', 'skeeter_host', 'transform'),
    ('src/game/actors/d_a_holhei.cpp', 'chuckya_host', 'transform'),
    ('src/game/actors/d_a_btn.cpp', 'whomp_host', 'transform'),
    ('src/game/actors/d_a_obj_km3_dorifu.cpp', 'simple_lift_host', 'transform_sky_dorifu'),
    ('src/actors/daKpa3Bg_c.cpp', 'bowser_host', 'transform_sky_arena'),
    ('src/actors/daOnms_c.cpp', 'onimasu_host', 'transform'),
    ('src/actors/daObjKanban_c.cpp', 'kanban_host', 'transform'),
    ('src/game/actors/d_a_obj_emm_log.cpp', 'emm_log_host', 'transform'),
    ('src/actors/daChoropu_c.cpp', 'monty_mole_host', 'transform'),
    ('src/actors/daBasabasa_c.cpp', 'swoop_host', 'transform'),
    ('src/actors/daBtfly_c.cpp', 'butterfly_host', 'transform'),
    ('src/actors/daSlide_Box_c.cpp', 'slide_box_host', 'transform'),
    ('src/game/actors/d_a_wanwan.cpp', 'chomp_host', 'transform'),
    ('src/actors/daObjPile_c.cpp', 'chomp_host', 'transform'),
    ('src/game/actors/d_a_obj_wanwan_shutter.cpp', 'chomp_host', 'transform'),
    ('src/actors/daWanwan2_c.cpp', 'unchained_chomp_host', 'transform'),
    ('src/game/actors/d_a_s_bird.cpp', 'bird_host', 'transform'),
    ('src/game/actors/d_a_kinopio.cpp', 'toad_host', 'transform'),
    ('src/game/actors/d_a_tree.cpp', 'tree_host', 'transform'),
    ('src/actors/daObjDpBrock_c.cpp', 'pyramid_step_host', 'transform'),
    ('src/actors/daObjBkKillerdai_c.cpp', 'bullet_bill_host', 'launcher'),
    ('src/game/actors/d_a_klr.cpp', 'bullet_bill_host', 'bill'),
    ('src/game/actors/d_a_mc_flag.cpp', 'castle_flag_host', 'transform'),
    ('src/game/actors/d_a_obj_rc_hane.cpp', 'rainbow_wing_host', 'transform'),
    ('src/actors/daObjFl_UkiKi_c.cpp', 'simple_lift_host', 'transform_lll_bobbing_platform'),
)
DATA_SOURCES |= frozenset('build/port/pc-boot-src/' + rel
                          for rel, _, _ in ROM_ACTOR_SOURCES)


def local_source(original):
    """Classify an object before it is permitted into a downloadable kit."""
    original = original.replace('\\', '/')
    if not original.endswith('.obj'):
        raise ValueError('Expected a native object: '+original)
    for folder in ('host-src', 'pc-boot-src'):
        marker='/'+folder+'/'
        if marker not in original:
            continue
        relative=original.split(marker,1)[1][:-4]
        path='build/port/'+folder+'/'+relative
        if path in DATA_SOURCES:
            return path
        if relative.startswith('src/') and relative.endswith(('.c','.cpp')):
            return None
        if folder=='host-src' and relative in SOURCE_ADAPTERS:
            return None
        if folder=='pc-boot-src' and relative.startswith('link-seeds/') and relative.endswith('.cpp'):
            return None
        raise ValueError('Review new generated object and local reconstruction recipe: '+original)
    return None


def validate_generated_inputs(inputs):
    for original in inputs:
        local_source(original)


def validate_manifest(metadata):
    if metadata.get('format')!=2:
        raise ValueError('Use a corrected format-2 kit with all reviewed local data recipes')
    if 'source_manifest_sha256' in metadata and not re.fullmatch(r'[0-9a-f]{64}', metadata['source_manifest_sha256']):
        raise ValueError('Invalid source manifest digest')
    local=metadata['local_objects']
    if len(local)!=len(DATA_SOURCES) or {x['source'] for x in local}!=DATA_SOURCES:
        raise ValueError('Local reconstruction data roster differs from the reviewed inputs')
    outputs=set()
    for item in local:
        if not re.fullmatch(r'local-\d{4}\.obj',item['object']) or item['object'] in outputs:
            raise ValueError('Invalid or duplicate local object name')
        if not re.fullmatch(r'[0-9a-f]{64}',item['source_sha256']):
            raise ValueError('Missing local source digest')
        outputs.add(item['object'])
    for item in metadata['prebuilt']:
        origin=item.get('origin_object','')
        path=item['path']
        if path=='.native-kit/ntr.lib' and origin=='ntr.lib':
            continue
        if not re.fullmatch(r'\.native-kit/objects/\d{4}\.obj',path):
            raise ValueError('Unreviewed prebuilt path: '+path)
        if not origin or local_source(origin):
            raise ValueError('Local ROM-derived data object cannot be prebuilt: '+origin)


def actor_transform_args(root, relative, module, function, transformed):
    """Match the argument list used by the native boot-source generator."""
    if module == 'bullet_bill_host':
        return transformed, function == 'launcher'
    if module == 'tiny_huge_host':
        cls = {
            'd_a_obj_td_futa.cpp': 'daObjTdFuta_c',
            'daObjTtFuta_c.cpp': 'daObjTtFuta_c',
            'd_a_obj_td_water.cpp': 'daObjTdWater_c',
            'daObjTtWater_c.cpp': 'daObjTtWater_c',
        }[Path(relative).name]
        return transformed, cls
    if module in {'chomp_host', 'bird_host'}:
        return root, transformed, Path(relative).name
    if module in {'cv_shutter_host', 'clock_pendulum_host', 'swoop_host',
                  'butterfly_host', 'pyramid_step_host', 'castle_flag_host',
                  'rainbow_wing_host', 'jgm_host', 'spiny_host'}:
        return (transformed,)
    return root, transformed


def generate(root):
    from importlib import import_module
    import boot_closure, hostgen
    import camera_host,minigame_host,minigame_data,mg_sound_host,sound_host
    directory=root/'build/port/pc-boot-src'
    paths=camera_host.write_sources(root,directory/'camera')
    paths+=minigame_host.write_sources(root,directory/'minigame')
    paths+=minigame_data.write_sources(root,directory/'minigame')
    paths+=mg_sound_host.write_sources(root,directory/'minigame')
    paths+=sound_host.write_sources(root,directory/'sound')
    # These host adapters embed original tables in their native translation
    # units. Compile the complete units locally and keep their objects private.
    for relative, module, function in ROM_ACTOR_SOURCES:
        text = (root / relative).read_text(encoding='utf-8')
        text = re.sub(r'\A//cpp[^\n]*\n', '', text)
        transformed, _ = hostgen.transform(text)
        transform = getattr(import_module(module), 'transform' if module == 'bullet_bill_host' else function)
        transformed = transform(*actor_transform_args(root, relative, module, function, transformed))
        transformed, _ = boot_closure.add_free_function_aliases(transformed)
        path = directory / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(f'// Generated from {relative}; do not edit.\n'
                        '#include "ntr/mmio.h"\n' + transformed, encoding='utf-8')
        paths.append(path)
    relative={Path(p).relative_to(root).as_posix() for p in paths}
    expected=DATA_SOURCES - {'build/port/host-src/'+p for p in HOST_DATA}
    if relative!=expected:
        raise ValueError('Reviewed native data output roster changed')
    return sorted(relative)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root',type=Path)
    print('\n'.join(generate(parser.parse_args().root.resolve())))
