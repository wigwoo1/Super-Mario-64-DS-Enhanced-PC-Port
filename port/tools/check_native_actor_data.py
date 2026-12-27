#!/usr/bin/env python3
"""Audit native EXIT/DOOR descriptors and callback targets against the local ROM."""
import argparse
import pathlib
import re
import struct
from check_player_animation_data import pe_bytes
from link_data import records, source_bytes, message_text_callbacks
from lakitu_host import callback_bindings
from chuckya_host import HANDLES as CHUCKYA_HANDLES, STATE_TEMPLATES as CHUCKYA_STATES
from camera_host import owned_names, MODE_START, MODE_END

ROOT = pathlib.Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--map', type=pathlib.Path, default=ROOT / 'build/port/sm64ds_pc.map')
    parser.add_argument('--exe', type=pathlib.Path, default=ROOT / 'build/port/sm64ds_pc.exe')
    args = parser.parse_args()
    symbols = {}
    for line in args.map.read_text().splitlines():
        match = re.match(r'\s+\d{4}:[\da-f]+\s+(\S+)\s+([\da-f]{8})\s', line)
        if match:
            symbols[match[1]] = int(match[2], 16)

    # ROM-free kits rename prebuilt objects to stable numbered paths. Resolve
    # those map owners back to their reviewed build inputs for source ownership
    # checks; ordinary source-build maps keep their original object filenames.
    object_origins = {}
    kit_manifest = ROOT / '.native-kit/manifest.json'
    if kit_manifest.is_file():
        import json
        metadata = json.loads(kit_manifest.read_text(encoding='utf-8'))
        object_origins = {
            pathlib.PurePosixPath(item['path']).name:
                pathlib.PurePosixPath(item['origin_object']).name
            for item in metadata.get('prebuilt', [])
            if item.get('path', '').endswith('.obj')
        }
        object_origins.update({item['object']: pathlib.PurePosixPath(item['source']).name + '.obj'
                               for item in metadata['local_objects']})

    def owner_is(line, expected_object):
        owner = line.rsplit(maxsplit=1)[-1]
        owner = object_origins.get(pathlib.PurePath(owner).name,
                                   pathlib.PurePath(owner).name)
        return owner.endswith(expected_object)

    def named(prefix):
        matches = {address for name, address in symbols.items()
                   if name == '_' + prefix or name.startswith('?' + prefix + '@@')}
        if len(matches) != 1:
            raise ValueError(f'{prefix}: missing or divergent native symbols: {matches}')
        return matches.pop()

    def overlay(number):
        text = (ROOT / f'config/arm9/overlays/ov{number:03d}/delinks.txt').read_text()
        base = int(re.search(r'\.text\s+start:0x([\da-f]+)', text)[1], 16)
        return base, (ROOT / f'extracted/overlays/overlay_{number:04d}.bin').read_bytes()

    from clock_cog_audit import audit_native as audit_cog_native
    audit_cog_native(ROOT,args,named,pe_bytes)
    from clock_pendulum_audit import audit_native as audit_pendulum_native
    audit_pendulum_native(ROOT,args,named,pe_bytes)
    from clock_hands_audit import audit_native as audit_hands_native
    audit_hands_native(ROOT,args,named,pe_bytes)
    from crusher_audit import audit_native as audit_crusher_native
    audit_crusher_native(ROOT,args,named,pe_bytes)
    from spindel_audit import audit_native as audit_spindel_native
    audit_spindel_native(ROOT,args,named,pe_bytes)
    from piranha_host import audit_native as audit_piranha_native
    audit_piranha_native(ROOT,args,named,pe_bytes)
    from scuttlebug_host import audit_native as audit_scuttlebug_native
    audit_scuttlebug_native(ROOT,args,named,pe_bytes)
    from big_snowman_host import audit_native as audit_snowman_native
    audit_snowman_native(ROOT,args,named,pe_bytes)
    # The arena profiles are a contiguous native array, registered through
    # an indexed loop. Check every complete descriptor, not just the factory.
    arena_base, arena_rom = overlay(73)
    arena_profiles = named('pc_arena_ice_profiles')
    for index, variant in enumerate('ABC'):
        guest = 0x02123168 + index * 0x1c
        expected = struct.unpack_from('<IHHIiiii', arena_rom, guest - arena_base)
        native = struct.unpack('<IHHIiiii', pe_bytes(args.exe, arena_profiles + index * 28, 28))
        factory = named('daObjEwbIce_c_classInit_EWB_ICE_' + variant)
        if native != (factory, *expected[1:]) or native[1] != 170 + index:
            raise ValueError('Chief Chilly arena ice profile mismatch: ' + variant)
    print('PASS: all three arena ice profiles match the original descriptors and native factories')
    # The endless-stairs controller has no visible model. Its profile and
    # lifecycle must still resolve to the native actor, including the fog
    # accessor used by the stage renderer.
    bgm_base, bgm_rom = overlay(2)
    bgm_expected = struct.unpack_from('<IHHIiiii', bgm_rom, 0x0210b560 - bgm_base)
    bgm_native = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_mugen_bgm_profile'), 28))
    if bgm_native != (named('daMugenBGM_c_classInit'), *bgm_expected[1:]):
        raise ValueError('Endless-stairs controller profile differs from the original')
    bgm_vtable = symbols.get('??_7daMugenBGM_c@@6B@')
    if not bgm_vtable:
        raise ValueError('Endless-stairs controller native vtable missing')
    for slot, method in ((0, 'InitResources'), (3, 'CleanupResources'),
                         (6, 'Behavior'), (9, 'Render')):
        actual = struct.unpack('<I', pe_bytes(args.exe, bgm_vtable + 4 * slot, 4))[0]
        expected = symbols.get(f'?{method}@daMugenBGM_c@@UAEHXZ')
        if not expected or actual != expected:
            raise ValueError('Endless-stairs native lifecycle slot mismatch: ' + method)
    named('func_ov002_020f1c20')
    print('PASS: endless-stairs native profile, lifecycle and fog accessor')
    from ice_board_host import audit_native as audit_ice_board_native
    audit_ice_board_native(ROOT,args,named,pe_bytes)
    from penguin_host import audit_native as audit_penguin_native
    audit_penguin_native(ROOT,args,named,pe_bytes)
    from racing_penguin_host import audit_native as audit_racer_native
    audit_racer_native(ROOT,args,named,pe_bytes)
    from lava_puzzle_host import COLLISION_SURFACE, STATE_METHODS, tables as lava_puzzle_tables
    lava_base, lava_rom = overlay(64)
    model_addresses, script_addresses = lava_puzzle_tables(ROOT)
    for symbol, addresses, span in (
            ('data_ov064_0211adc8', model_addresses, 0),
            ('data_ov064_0211c198', script_addresses, 27)):
        native = struct.unpack('<14I', pe_bytes(args.exe, named(symbol), 56))
        for target, guest in zip(native, addresses):
            if target != named(f'data_ov064_{guest:08x}'):
                raise ValueError(f'{symbol}: lava puzzle pointer rebinding mismatch')
            if span and pe_bytes(args.exe, target, span) != lava_rom[guest-lava_base:guest-lava_base+span]:
                raise ValueError(f'{symbol}: lava puzzle script differs from original')
    states = struct.unpack('<6I', pe_bytes(args.exe, named('data_ov064_0211c904'), 24))
    for address, method in zip(states, STATE_METHODS):
        if not any(pc == address and name.startswith(f'?{method}@daObjFl_Puzzle_c@@')
                   for name, pc in symbols.items()):
            raise ValueError(f'Lava puzzle callback {method} does not reach native code')
    if pe_bytes(args.exe, named(f'data_ov064_{COLLISION_SURFACE:08x}'), 16) != \
            lava_rom[COLLISION_SURFACE-lava_base:COLLISION_SURFACE-lava_base+16]:
        raise ValueError('Lava puzzle collision surface differs from original')
    print('PASS: native lava puzzle handles/callbacks and all fourteen original movement scripts')

    lava_level_base, lava_level_rom = overlay(22)
    for profile, factory, address in (
            ('pc_lava_log_profile', 'daObjFlMaruta_c_classInit', 0x02114380),
            ('pc_volcano_flame_profile', 'daObj_volcanoCannon_c_classInit', 0x02114458)):
        expected = struct.unpack_from('<IHHIiiii', lava_level_rom, address - lava_level_base)
        actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named(profile), 28))
        if actual != (named(factory), *expected[1:]):
            raise ValueError(f'{profile}: native factory or original metadata mismatch')
    mountain_base, mountain_rom = overlay(30)
    mountain_profile = struct.unpack_from('<IHHIiiii', mountain_rom, 0x02115a24 - mountain_base)
    native_profile = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_mountain_log_profile'), 28))
    if native_profile != (named('daObjHmMaruta_c_classInit'), *mountain_profile[1:]):
        raise ValueError('Mountain rolling log factory or original profile mismatch')
    mountain_descriptor = struct.unpack('<3I', pe_bytes(args.exe, named('data_ov030_02115a04'), 12))
    if mountain_descriptor != tuple(named(name) for name in
                                   ('mountainLogModel', 'mountainLogCollision', 'data_ov030_02114f24')):
        raise ValueError('Mountain rolling log resource handles or collision surface mismatch')
    offset = 0x02114f24 - mountain_base
    if (struct.unpack_from('<4sHH', mountain_rom, offset) != (b'CLPS', 8, 1) or
            pe_bytes(args.exe, mountain_descriptor[2], 16) != mountain_rom[offset:offset + 16]):
        raise ValueError('Mountain rolling log collision surface differs from the original')
    if pe_bytes(args.exe, named('data_ov030_021159f4'), 4) != mountain_rom[
            0x021159f4 - mountain_base:0x021159f8 - mountain_base]:
        raise ValueError('Mountain rolling log travel limit differs from the original')
    print('PASS: mountain rolling log native profile, resources, surface and travel limit')
    cage_profile = struct.unpack_from('<IHHIiiii', mountain_rom, 0x02115950 - mountain_base)
    native_cage = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_mountain_cage_profile'), 28))
    if native_cage != (named('daObjHmBskt_c_classInit'), *cage_profile[1:]):
        raise ValueError('Mountain cage factory or original profile mismatch')
    cage_surface = 0x02114ee4 - mountain_base
    if pe_bytes(args.exe, named('data_ov030_02114ee4'), 16) != mountain_rom[cage_surface:cage_surface + 16]:
        raise ValueError('Mountain cage collision surface differs from the original')
    print('PASS: mountain cage native profile and collision surface')
    clock_base, clock_rom = overlay(65)
    clock_profile_addr = 0x0211d290
    original_clock_profile = struct.unpack_from(
        '<IHHIiiii', clock_rom, clock_profile_addr - clock_base)
    native_clock_profile = struct.unpack(
        '<IHHIiiii', pe_bytes(args.exe, named('g_profile_CT_MECHA05'), 28))
    if native_clock_profile != (named('daObjCtMecha05_c_classInit'),
                                *original_clock_profile[1:]):
        raise ValueError('Tick Tock Clock moving bar factory or profile differs from original')
    for address, size in ((0x0211c0c8, 8), (0x0211d26c, 4)):
        symbol = f'data_ov065_{address:08x}'
        if pe_bytes(args.exe, named(symbol), size) != clock_rom[
                address - clock_base:address - clock_base + size]:
            raise ValueError(f'{symbol}: moving bar timing data differs from original')
    clock_collision_base, clock_collision_rom = overlay(35)
    surface_addr = 0x02112258
    if pe_bytes(args.exe, named('data_ov035_02112258'), 16) != clock_collision_rom[
            surface_addr - clock_collision_base:surface_addr - clock_collision_base + 16]:
        raise ValueError('Tick Tock Clock moving bar collision surface differs from original')
    print('PASS: Tick Tock Clock moving bar profile, timing data and collision surface')
    spin_profile_addr = 0x02112ba8
    original_spin_profile = struct.unpack_from(
        '<IHHIiiii', clock_collision_rom, spin_profile_addr - clock_collision_base)
    native_spin_profile = struct.unpack(
        '<IHHIiiii', pe_bytes(args.exe, named('g_profile_CT_MECHA11'), 28))
    if native_spin_profile != (named('daObjCtMecha11_c_classInit'),
                               *original_spin_profile[1:]):
        raise ValueError('Tick Tock Clock spinning platform profile differs from original')
    for address, size in ((0x02112b80, 4), (0x02112238, 16)):
        symbol = f'data_ov035_{address:08x}'
        if pe_bytes(args.exe, named(symbol), size) != clock_collision_rom[
                address - clock_collision_base:address - clock_collision_base + size]:
            raise ValueError(f'{symbol}: spinning platform data differs from original')
    print('PASS: Tick Tock Clock spinning platform profile, speed table and collision surface')
    for profile, factory, address in (
            ('g_profile_CT_MECHA06', 'daObjCtKaitendai_c_classInit_CT_MECHA06', 0x0211d374),
            ('g_profile_CT_MECHA07', 'daObjCtKaitendai_c_classInit_CT_MECHA07', 0x0211d390)):
        original = struct.unpack_from('<IHHIiiii', clock_rom, address - clock_base)
        native = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named(profile), 28))
        if native != (named(factory), *original[1:]):
            raise ValueError(f'{profile}: rotating gear/triangle profile differs from original')
    speed_addr = 0x0211d334
    if pe_bytes(args.exe, named('data_ov065_0211d334'), 4) != clock_rom[
            speed_addr - clock_base:speed_addr - clock_base + 4]:
        raise ValueError('Tick Tock Clock gear/triangle yaw speeds differ from original')
    original_resources = struct.unpack_from('<6I', clock_rom, 0x0211d35c - clock_base)
    if original_resources != (0x0211d944, 0x0211d93c, 0x021120f8,
                              0x0211d934, 0x0211d92c, 0x02112158):
        raise ValueError('Tick Tock Clock original resource table changed')
    native_resources = struct.unpack('<6I', pe_bytes(args.exe, named('data_ov065_0211d35c'), 24))
    expected_resources = tuple(named(symbol) for symbol in (
        'data_ov065_0211d944', 'data_ov065_0211d93c', 'data_ov035_021120f8',
        'data_ov065_0211d934', 'data_ov065_0211d92c', 'data_ov035_02112158'))
    if native_resources != expected_resources:
        raise ValueError('Tick Tock Clock gear/triangle resources do not point at live native handles')
    for address in (0x021120f8, 0x02112158):
        offset = address - clock_collision_base
        magic, stride, count = struct.unpack_from('<4sHH', clock_collision_rom, offset)
        length = 8 + stride * count
        if magic != b'CLPS' or stride != 8 or not count or pe_bytes(
                args.exe, named(f'data_ov035_{address:08x}'), length) != clock_collision_rom[
                offset:offset + length]:
            raise ValueError('Tick Tock Clock gear/triangle collision surface differs from original')
    print('PASS: Tick Tock Clock gear/triangle profiles, native resources, speeds and surfaces')
    for profile, factory, address in (
            ('g_profile_CT_MECHA01', 'daObjCtRotateBlock_c_classInit_CT_MECHA01', 0x0211cfe8),
            ('g_profile_CT_MECHA02', 'daObjCtRotateBlock_c_classInit_CT_MECHA02', 0x0211d004)):
        original = struct.unpack_from('<IHHIiiii', clock_rom, address - clock_base)
        native = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named(profile), 28))
        if native != (named(factory), *original[1:]):
            raise ValueError(f'{profile}: rotating cube/prism profile differs from original')
    for address, size in ((0x0211cfa4, 4), (0x0211cfa8, 4)):
        if pe_bytes(args.exe, named(f'data_ov065_{address:08x}'), size) != clock_rom[
                address - clock_base:address - clock_base + size]:
            raise ValueError(f'rotating cube/prism timing or angle data {address:08x} differs')
    original_parts = struct.unpack_from('<2I', clock_rom, 0x0211c0a8 - clock_base)
    if original_parts != (0x0211d83c, 0x0211d81c):
        raise ValueError('rotating cube/prism submodel pointer table differs')
    native_parts = struct.unpack('<2I', pe_bytes(args.exe, named('data_ov065_0211c0a8'), 8))
    expected_parts = tuple(named(x) for x in ('data_ov065_0211d83c', 'data_ov065_0211d81c'))
    if native_parts != expected_parts:
        raise ValueError('rotating cube/prism submodels do not use live native handles')
    original_rows = struct.unpack_from('<6I', clock_rom, 0x0211cfd0 - clock_base)
    if original_rows != (0x0211d814, 0x0211d834, 0x02112138,
                         0x0211d824, 0x0211d82c, 0x02112178):
        raise ValueError('rotating cube/prism original resource rows differ')
    native_rows = struct.unpack('<6I', pe_bytes(args.exe, named('pc_ct_rotate_resources'), 24))
    expected_rows = tuple(named(x) for x in (
        'data_ov065_0211d814', 'data_ov065_0211d834', 'data_ov035_02112138',
        'data_ov065_0211d824', 'data_ov065_0211d82c', 'data_ov035_02112178'))
    if native_rows != expected_rows:
        raise ValueError('rotating cube/prism rows do not use live native handles')
    for address in (0x02112138, 0x02112178):
        offset = address - clock_collision_base
        magic, stride, count = struct.unpack_from('<4sHH', clock_collision_rom, offset)
        length = 8 + stride * count
        if magic != b'CLPS' or stride != 8 or count != 1 or pe_bytes(
                args.exe, named(f'data_ov035_{address:08x}'), length) != clock_collision_rom[
                offset:offset + length]:
            raise ValueError('rotating cube/prism collision surface differs from original')
    print('PASS: Tick Tock Clock cube/prism profiles, resources, timings and surfaces')
    snow_base, snow_rom = overlay(81)
    for profile, factory, address in (
            ('pc_snowman_profile', 'daSnowman_c_classInit', 0x021289cc),
            ('pc_snowball_profile', 'daSnowball_c_classInit', 0x02128a98),
            ('pc_moneybags_profile', 'daGmch_c_classInit', 0x02128be0)):
        expected = struct.unpack_from('<IHHIiiii', snow_rom, address - snow_base)
        actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named(profile), 28))
        if actual != (named(factory), *expected[1:]):
            raise ValueError(f'{profile}: native factory or original metadata mismatch')
    model_handle = 'data_ov081_02128d90'
    if (symbols.get(f'?{model_handle}@@3USharedFilePtr@@A') != named(model_handle) or
            symbols.get(f'?{model_handle}@@3UdaSnowmanModelFilePtr@@A') != named(model_handle)):
        raise ValueError('Snowman and snowball must share a native model handle')
    print('PASS: original Mr. Blizzard and snowball profiles and the shared model handle')
    moneybags_states = struct.unpack('<18I', pe_bytes(args.exe, named('data_ov081_02128f40'), 72))
    for n in range(9):
        for half, suffix in enumerate(('enter', 'update')):
            if moneybags_states[2*n+half] != named(f'pc_moneybags_{suffix}_{n}'):
                raise ValueError(f'Moneybags state {n} {suffix}: wrong native callback')
    animations = struct.unpack('<4I', pe_bytes(args.exe, named('data_ov081_021280d8'), 16))
    expected = tuple(named('data_ov081_02128' + suffix) for suffix in ('edc', 'ee4', 'ecc', 'ec4'))
    if animations != expected:
        raise ValueError('Moneybags animation table must use the four live native handles in original order')
    print('PASS: original Moneybags profile, nine native state pairs and four canonical animation handles')
    descriptor = struct.unpack('<3I', pe_bytes(args.exe, named('data_ov022_02112c9c'), 12))
    if descriptor != tuple(named(name) for name in ('logModel', 'logCollision', 'data_ov064_0211bbcc')):
        raise ValueError('Rolling log resource handles or collision surface mismatch')
    surface_offset = 0x0211bbcc - lava_base
    magic, stride, count = struct.unpack_from('<4sHH', lava_rom, surface_offset)
    length = 8 + stride * count
    if (magic, stride) != (b'CLPS', 8) or not count or pe_bytes(args.exe, descriptor[2], length) != \
            lava_rom[surface_offset:surface_offset+length]:
        raise ValueError('Rolling log collision surface differs from the original')
    if pe_bytes(args.exe, named('data_ov022_02112c98'), 4) != \
            lava_level_rom[0x02112c98-lava_level_base:0x02112c9c-lava_level_base]:
        raise ValueError('Rolling log travel limit differs from the original')
    for callback, method in zip(struct.unpack('<2I', pe_bytes(args.exe, named('data_ov022_02114690'), 8)),
                                ('InitFlight', 'UpdateFlight')):
        if not any(pc == callback and name.startswith(f'?{method}@daObj_volcanoCannon_c@@')
                   for name, pc in symbols.items()):
            raise ValueError(f'Volcano flame {method} does not reach native code')
    print('PASS: native rolling log profiles, resource bindings, and volcano flight callbacks')

    interior_base, interior_rom = overlay(23)
    expected = struct.unpack_from('<IHHIiiii', interior_rom, 0x02111fc0 - interior_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('g_profile_FM_BATTAN'), 28))
    if actual != (named('daObjFm_Battan_c_classInit'), *expected[1:]):
        raise ValueError('Volcano slamming slab profile differs from the original')
    battan_surface = 0x0211ba4c - lava_base
    if pe_bytes(args.exe, named('data_ov064_0211ba4c'), 16) != lava_rom[battan_surface:battan_surface+16]:
        raise ValueError('Volcano slamming slab collision surface differs from the original')
    for address, resource in ((0x02111af8, 1558), (0x02111b08, 1559)):
        if struct.unpack_from('<I', interior_rom, address - interior_base) != (resource,):
            raise ValueError('Volcano slamming slab retail resource ID mismatch')
    for name in ('data_ov023_02112088', 'data_ov023_02112080'):
        if pe_bytes(args.exe, named(name), 8, allow_zero_tail=True) != bytes(8):
            raise ValueError('Volcano slamming slab handles must start empty for native ID resolution')
    print('PASS: volcano slamming slab profile, authored resource IDs, and collision surface')

    emitter_base, emitter_rom = overlay(2)
    expected = struct.unpack_from('<IHHIiiii', emitter_rom, 0x021093bc - emitter_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('g_profile_LAVA'), 28))
    if actual != (named('daObjLava_c_classInit'), *expected[1:]):
        raise ValueError('Lava effect actor profile differs from the original')
    named('func_02022c3c')
    for method in ('SpawnParticles', 'OnUpdate'):
        if not any(name.startswith(f'?{method}@checkYoganCallback_c@level_c@dPa_c@@') for name in symbols):
            raise ValueError(f'Lava particle surface callback {method} is missing')
    print('PASS: lava effect profile, original emitter wrapper and native lava surface callbacks')

    expected = struct.unpack_from('<IHHIiiii', lava_rom, 0x0211bec8 - lava_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_lava_bubble_profile'), 28))
    if actual != (named('daBbl_c_classInit'), *expected[1:]):
        raise ValueError('Jumping lava bubble profile differs from the original')
    for table, original_callbacks in (
            ('data_ov064_0211c7b8', (0x0211bea0, 0x0211be90)),
            ('data_ov064_0211c7c8', (0x0211bea8, 0x0211be98))):
        native_callbacks = struct.unpack('<2I', pe_bytes(args.exe, named(table), 8))
        for original, native in zip(original_callbacks, native_callbacks):
            target, adjustment = struct.unpack_from('<II', lava_rom, original - lava_base)
            method = f'?func_ov064_{target:08x}@daBbl_c@@'
            if adjustment or not any(pc == native and name.startswith(method) for name, pc in symbols.items()):
                raise ValueError(f'{table}: jumping lava bubble callback does not match {target:#x}')
    print('PASS: jumping lava bubble profile and four original state callback identities')

    flame_base, flame_rom = overlay(95)
    expected = struct.unpack_from('<IHHIiiii', flame_rom, 0x021376cc - flame_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_flamethrower_profile'), 28))
    if actual != (named('daObjFlamethrower_c_classInit'), *expected[1:]):
        raise ValueError('Flamethrower actor profile differs from the original')
    for address, size in ((0x02136f80, 24), (0x02136f98, 24), (0x02136fb0, 48)):
        start = address - flame_base
        if pe_bytes(args.exe, named(f'data_ov095_{address:08x}'), size) != flame_rom[start:start + size]:
            raise ValueError(f'Flamethrower segment data at {address:#x} differs from the original')
    for helper in ('func_02022774', 'func_020226fc', 'func_02022864', 'func_020227ec'):
        named(helper)
    print('PASS: flamethrower profile, three original segment tables, and four particle wrappers')

    expected = struct.unpack_from('<IHHIiiii', lava_rom, 0x0211bc44 - lava_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_lava_mesh_lift_profile'), 28))
    if actual != (named('daObjFl_Amilift_c_classInit'), *expected[1:]):
        raise ValueError('Lava mesh lift profile differs from the original')
    mesh_surface = 0x0211bb6c - lava_base
    if pe_bytes(args.exe, named('data_ov064_0211bb6c'), 24) != lava_rom[mesh_surface:mesh_surface+24]:
        raise ValueError('Lava mesh lift collision surface differs from the original')
    for name, resource in (('data_ov064_0211c730', 1519), ('data_ov064_0211c728', 1520)):
        if struct.unpack('<II', pe_bytes(args.exe, named(name), 8)) != (resource, 0):
            raise ValueError('Lava mesh lift initial resource handle mismatch')
    print('PASS: native lava mesh lift profile, initial handles, and two collision properties')

    ice_base, ice_rom = overlay(56)
    expected = struct.unpack_from('<IHHIiiii', ice_rom, 0x02113344 - ice_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_moving_ice_profile'), 28))
    if actual != (named('daObjEwmIceBlock_c_classInit'), *expected[1:]):
        raise ValueError('Moving ice block profile differs from the original')
    ice_resource_row = ('data_ov056_02113400', 'data_ov056_02113408', 'data_ov064_0211bbec')
    actual = struct.unpack('<3I', pe_bytes(args.exe, named('data_ov056_02113314'), 12))
    if actual != tuple(named(name) for name in ice_resource_row):
        raise ValueError('Moving ice block resources are wired incorrectly')
    for name, resource in zip(ice_resource_row[:2], (1517, 1518)):
        if struct.unpack('<II', pe_bytes(args.exe, named(name), 8)) != (resource, 0):
            raise ValueError('Moving ice block initial resource handle mismatch')
    ice_surface = 0x0211bbec - lava_base
    if pe_bytes(args.exe, named(ice_resource_row[2]), 16) != lava_rom[ice_surface:ice_surface+16]:
        raise ValueError('Moving ice block collision surface differs from the original')
    print('PASS: moving ice block profile, initial handles, and original collision surface')

    freeze_base, freeze_rom = overlay(81)
    expected = struct.unpack_from('<IHHIiiii', freeze_rom, 0x02128ca0 - freeze_base)
    profile = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_ice_block_profile'), 28))
    if profile != (named('daObjIceBlock_c_classInit'), *expected[1:]):
        raise ValueError('Deep Freeze ice block profile differs from the original')
    for name, resource in (('data_ov081_02128fd8', 1114), ('data_ov081_02128fd0', 1115)):
        if struct.unpack('<II', pe_bytes(args.exe, named(name), 8)) != (resource, 0):
            raise ValueError('Deep Freeze ice block initial resource handle mismatch')
    expected = struct.unpack_from('<IHHIiiii', freeze_rom, 0x02128858 - freeze_base)
    profile = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_spindrift_profile'), 28))
    if profile != (named('daHuwa_c_classInit'), *expected[1:]):
        raise ValueError('Spindrift profile differs from the original')
    for name, file_id in (('data_ov081_02128d60', 813), ('data_ov081_02128d68', 814)):
        if struct.unpack('<II', pe_bytes(args.exe, named(name), 8)) != (file_id, 0):
            raise ValueError('Spindrift initial resource handle mismatch')
    print('PASS: Spindrift profile, factory, and initial model and animation handles')

    fish_base, fish_rom = overlay(100)
    original_fish_profile = struct.unpack_from('<IHHIiiii', fish_rom, 0x02148498 - fish_base)
    native_fish_profile = struct.unpack('<IHHIiiii',
                                        pe_bytes(args.exe, named('pc_fish_profile'), 28))
    if native_fish_profile != (named('daFish_c_classInit'), *original_fish_profile[1:]):
        raise ValueError('Fish profile differs from the original')
    pmf_constants = (0x02148450, 0x02148460, 0x02148448, 0x02148468,
                     0x02148458, 0x02148470, 0x02148478)
    original_state_targets = (0x02146828, 0x021467e8, 0x021467d4,
                              0x02146640, 0x021464f4, 0x02146468, 0x021463b0)
    for constant, target in zip(pmf_constants, original_state_targets):
        if struct.unpack_from('<I', fish_rom, constant - fish_base)[0] != target:
            raise ValueError('Fish state order differs from the original overlay')
    native_states = struct.unpack('<7I', pe_bytes(args.exe,
                                                 named('data_ov100_02148a1c'), 28))
    if native_states != tuple(named(f'pc_fish_state_{i}') for i in range(7)):
        raise ValueError('Fish native state callback order mismatch')
    for table, names in (
            ('data_ov100_021473a4', ('a4', 'bc', 'b4')),
            ('data_ov100_021473b0', ('c4', 'ac', 'ac'))):
        addresses = struct.unpack('<3I', pe_bytes(args.exe, named(table), 12))
        if addresses != tuple(named('data_ov100_021489' + suffix)
                              for suffix in names):
            raise ValueError('Fish resource pointer table mismatch: ' + table)
    print('PASS: Fish profile, seven original state callbacks and six resource handles')

    wakame_base, wakame_rom = overlay(2)
    original_wakame = struct.unpack_from('<IHHIiiii', wakame_rom,
                                         0x02109b94 - wakame_base)
    native_wakame = struct.unpack('<IHHIiiii', pe_bytes(args.exe,
                                       named('pc_wakame_profile'), 28))
    if native_wakame != (named('daObjWakame_c_classInit'), *original_wakame[1:]):
        raise ValueError('Wakame profile differs from the original')
    original_file_ids = (struct.unpack_from('<I', wakame_rom,
                         0x021018e4 - wakame_base)[0],
                         struct.unpack_from('<I', wakame_rom,
                         0x021018f4 - wakame_base)[0])
    if original_file_ids != (1173, 1174):
        raise ValueError('Wakame model/animation file IDs differ from the original')
    print('PASS: Wakame profile, factory and original model/animation file IDs')

    original_waterfall = struct.unpack_from('<IHHIiiii', wakame_rom,
                                             0x0210947c - wakame_base)
    native_waterfall = struct.unpack('<IHHIiiii', pe_bytes(args.exe,
                                           named('pc_waterfall_profile'), 28))
    if native_waterfall != (named('daObjWaterfall_c_classInit'),
                            *original_waterfall[1:]):
        raise ValueError('Waterfall mist profile differs from the original')
    print('PASS: Waterfall mist profile and native factory')

    cloud_base, cloud_rom = overlay(39)
    original_cloud = struct.unpack_from('<IHHIiiii', cloud_rom,
                                         0x02111834 - cloud_base)
    native_cloud = struct.unpack('<IHHIiiii', pe_bytes(args.exe,
                                        named('pc_cloud_profile'), 28))
    if native_cloud != (named('daObjKumo_c_classInit'), *original_cloud[1:]):
        raise ValueError('Rainbow Ride cloud profile differs from the original')
    print('PASS: Rainbow Ride cloud profile and native factory')

    billboard_base, billboard_rom = overlay(44)
    original_billboard = struct.unpack_from('<IHHIiiii', billboard_rom,
                                             0x021115e0 - billboard_base)
    native_billboard = struct.unpack('<IHHIiiii', pe_bytes(args.exe,
                                             named('g_profile_KB1_BILLBOARD'), 28))
    if native_billboard != (named('daObjKb1Billboard_c_classInit'),
                            *original_billboard[1:]):
        raise ValueError('Bowser arena billboard profile differs from the original')
    print('PASS: Bowser arena billboard profile and native factory')

    slide_base, slide_rom = overlay(31)
    for variant, address in (('moon', 0x0211190c), ('star', 0x02111928),
                             ('y_star', 0x02111944), ('b_star', 0x02111960)):
        original = struct.unpack_from('<IHHIiiii', slide_rom, address - slide_base)
        factory = named('daObjHsBillboard_c_classInit_HS_' + variant.upper())
        actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_hs_' + variant + '_profile'), 28))
        if actual != (factory, *original[1:]):
            raise ValueError('Slide billboard profile differs from original: ' + variant)
    print('PASS: four slide billboard profiles and native factories')

    shared_base, shared_rom = overlay(2)
    surface = 0x0210d8d4 - shared_base
    if pe_bytes(args.exe, named('data_ov002_0210d8d4'), 16) != shared_rom[surface:surface+16]:
        raise ValueError('Deep Freeze ice block collision surface differs from the original')
    print('PASS: Deep Freeze ice block factory, profile, resources, and collision surface')

    for color, address in (('RED', 0x02108ef8), ('BLUE', 0x02108f14)):
        expected = struct.unpack_from('<IHHIiiii', shared_rom, address - shared_base)
        name = f'OBJ_{color}_FIRE'
        actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named(f'g_profile_{name}'), 28))
        if actual != (named(f'daObjFire_c_classInit_{name}'), *expected[1:]):
            raise ValueError(f'{color} flame profile differs from the original')
    print('PASS: original red and blue flame profiles and native factories')

    bowser_base, bowser_rom = overlay(60)
    tilt = bowser_rom[0x02119294-bowser_base:0x021192dc-bowser_base]
    if len(tilt) != 72 or tilt[-2:] != b'\0\0' or pe_bytes(
            args.exe, named('data_ov060_02119294'), len(tilt)) != tilt:
        raise ValueError('Fire Sea Bowser tilt table differs from the original')
    print('PASS: complete original Fire Sea Bowser tilt table')

    pipe_base, pipe_rom = overlay(102)
    expected = struct.unpack_from('<IHHIiiii', pipe_rom, 0x0214e134 - pipe_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_warp_pipe_profile'), 28))
    if actual[0] != named('daObjSimpleBg_c_classInit_DOKAN') or actual[1:] != expected[1:]:
        raise ValueError('Warp pipe profile/factory differs from the original')
    expected = struct.unpack_from('<IHHIiiii', pipe_rom, 0x0214e118 - pipe_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_fortress_tower_profile'), 28))
    if actual[0] != named('daObjSimpleBg_c_classInit_BK_TOWER') or actual[1:] != expected[1:]:
        raise ValueError('Fortress tower profile/factory differs from the original')
    print('PASS: original fortress tower profile and native factory')
    expected = struct.unpack_from('<IHHIiiii', pipe_rom, 0x0214e0e0 - pipe_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_bay_rock_profile'), 28))
    if actual[0] != named('daObjSimpleBg_c_classInit_KI_IWA') or actual[1:] != expected[1:]:
        raise ValueError('Jolly Roger Bay rock profile/factory differs from the original')
    print('PASS: original Jolly Roger Bay rock profile and native factory')
    bay_base, bay_rom = overlay(16)
    for profile, factory, rom_data, rom_base, address in (
        ('pc_bay_pillar_profile', 'daObjKi_Hasira_c_classInit', bay_rom, bay_base, 0x02114adc),
        ('pc_bay_pillar_base_profile', 'daObjSimpleBg_c_classInit_KI_HASIRA_DAI', pipe_rom, pipe_base, 0x0214e0fc),
    ):
        expected = struct.unpack_from('<IHHIiiii', rom_data, address - rom_base)
        actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named(profile), 28))
        if actual[0] != named(factory) or actual[1:] != expected[1:]:
            raise ValueError(f'{profile}: bay pillar profile/factory differs from the original')
    print('PASS: original Jolly Roger Bay pillar and base profiles and native factories')
    fortress_base, fortress_rom = overlay(15)
    expected = struct.unpack_from('<IHHIiiii', fortress_rom, 0x0211462c - fortress_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_fortress_tower_step_profile'), 28))
    if actual[0] != named('daObjBk_Lift_c_classInit') or actual[1:] != expected[1:]:
        raise ValueError('Fortress tower step profile/factory differs from the original')
    print('PASS: original fortress tower step profile and native factory')
    expected = struct.unpack_from('<IHHIiiii', fortress_rom, 0x021146f0 - fortress_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_fortress_rotating_bar_profile'), 28))
    if actual[0] != named('daObjBk_Rotebar_c_classInit') or actual[1:] != expected[1:]:
        raise ValueError('Fortress rotating bar profile/factory differs from the original')
    print('PASS: original fortress rotating bar profile and native factory')
    surface_base, surface_rom = overlay(2)
    lift_base, lift_rom = overlay(91)
    for profile, factory, address in (
        ('pc_fortress_sliding_profile', 'daObjSimpleLift_c_classInit_BK_TRANSBAR', 0x02135008),
        ('pc_sky_extending_profile', 'daObjSimpleLift_c_classInit_KM3_DERU01', 0x02134f7c),
        ('pc_sky_upper_extending_profile', 'daObjSimpleLift_c_classInit_KM3_DERU02', 0x02134f98),
    ):
        expected = struct.unpack_from('<IHHIiiii', lift_rom, address - lift_base)
        actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named(profile), 28))
        if actual[0] != named(factory) or actual[1:] != expected[1:]:
            raise ValueError(f'{profile}: moving platform profile/factory differs from the original')
    print("PASS: both Bowser in the Sky extending-platform profiles and Whomp's Fortress sliding-platform profile")
    for profile, factory, address in (
        ('g_profile_SECRET_COIN', 'daSCoin_c_classInit', 0x0210b00c),
        ('pc_push_block_profile', 'daObjPushblock_c_classInit', 0x0210968c),
        ('pc_number_profile', 'daObjNumber_c_classInit', 0x0210b0c8),
    ):
        expected = struct.unpack_from('<IHHIiiii', surface_rom, address - surface_base)
        actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named(profile), 28))
        if actual[0] != named(factory) or actual[1:] != expected[1:]:
            raise ValueError(f'{profile}: secret mission profile/factory differs from the original')
    print('PASS: original secret trigger, push block and number popup profiles and native factories')
    for profile, factory, address in (
        ('pc_oneup_block_tag_profile', 'daObjBlockItemTag_c_classInit_BLK_OKINOKO_TAG', 0x02108bf4),
        ('pc_mega_block_tag_profile', 'daObjBlockItemTag_c_classInit_BLK_SKINOKO_TAG', 0x02108ba0),
        ('pc_shell_block_tag_profile', 'daObjBlockItemTag_c_classInit_BLK_GNSHELL_TAG', 0x02108bbc),
        ('pc_silver_star_block_tag_profile', 'daObjBlockItemTag_c_classInit_BLK_SLVSTAR_TAG', 0x02108bd8),
    ):
        original = struct.unpack_from('<IHHIiiii', surface_rom, address - surface_base)
        native = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named(profile), 28))
        if native[0] != named(factory) or native[1:] != original[1:]:
            raise ValueError(f'{profile}: brick tag profile/factory differs from the original')
    print('PASS: original One-Up, Mega Mushroom, shell and Silver Star brick tag profiles')
    offset = 0x0210d814 - surface_base
    if struct.unpack_from('<4sHH', surface_rom, offset) != (b'CLPS', 8, 1):
        raise ValueError('Unexpected original warp pipe surface table')
    if pe_bytes(args.exe, named('data_ov002_0210d814'), 16) != surface_rom[offset:offset+16]:
        raise ValueError('Warp pipe surface table differs from the original')
    print('PASS: native DOKAN warp pipe profile/factory and complete original CLPS')

    docks_base, docks_rom = overlay(26)
    expected = struct.unpack_from('<IHHIiiii', docks_rom, 0x02113c48 - docks_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_docks_submarine_profile'), 28))
    if actual[0] != named('daObjWlSubmarine_c_classInit') or actual[1:] != expected[1:]:
        raise ValueError('Dire Dire Docks submarine profile/factory differs from the original')
    offset = 0x02112fd4 - docks_base
    if struct.unpack_from('<4sHH', docks_rom, offset) != (b'CLPS', 8, 4):
        raise ValueError('Unexpected original submarine surface table')
    if pe_bytes(args.exe, named('data_ov026_02112fd4'), 40) != docks_rom[offset:offset+40]:
        raise ValueError('Submarine surface table differs from the original')
    print('PASS: native Dire Dire Docks submarine profile/factory and all four original CLPS rows')

    # Reviewed Dark World row of the shared native sliding-platform class.
    lift_base,lift_rom=overlay(91)
    expected=struct.unpack_from('<IHHIiiii',lift_rom,0x02134f60-lift_base)
    actual=struct.unpack('<IHHIiiii',pe_bytes(args.exe,named('pc_dark_world_extending_profile'),28))
    if actual[0]!=named('daObjSimpleLift_c_classInit_KM1_DERU') or actual[1:]!=expected[1:]:
        raise ValueError('Dark World extending platform profile/factory differs from original')
    for label in ('02134504','02134514'):
        address=int(label,16)
        if pe_bytes(args.exe,named('data_ov091_'+label),14)!=lift_rom[address-lift_base:address-lift_base+14]:
            raise ValueError('Original simple-platform travel timers/headings changed')
    clps_base,clps_rom=overlay(43)
    offset=0x02111be0-clps_base
    magic,stride,count=struct.unpack_from('<4sHH',clps_rom,offset)
    if magic!=b'CLPS' or stride!=8 or count!=1:
        raise ValueError('Unexpected extending-platform surface table')
    if pe_bytes(args.exe,named('data_ov043_02111be0'),16)!=clps_rom[offset:offset+16]:
        raise ValueError('Incomplete original extending-platform collision properties')
    print('PASS: native extending-platform profile/factory, original travel tables and complete CLPS')

    expected = struct.unpack_from('<IHHIiiii', lift_rom, 0x02134fd0 - lift_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_firesea_sliding_profile'), 28))
    if actual[0] != named('daObjSimpleLift_c_classInit_KM2_RIFUT01') or actual[1:] != expected[1:]:
        raise ValueError('Fire Sea sliding lift profile/factory differs from the original')
    print('PASS: native Fire Sea sliding lift profile and original movement tables')

    for profile, factory, address in (
        ('pc_firesea_path_lift_profile', 'daLinelift2_c_classInit_KM2_SUSUMU', 0x02134e9c),
        ('pc_sky_path_lift_profile', 'daLinelift2_c_classInit_KM3_LIFT', 0x02134e80),
    ):
        expected = struct.unpack_from('<IHHIiiii', lift_rom, address - lift_base)
        actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named(profile), 28))
        if actual[0] != named(factory) or actual[1:] != expected[1:]:
            raise ValueError(f'{profile} or its factory differs from original')
    callbacks = struct.unpack('<3I', pe_bytes(args.exe, named('data_ov091_021354e0'), 12))
    targets = tuple(next(addr for name, addr in symbols.items()
                         if name.startswith(f'?func_ov091_{method}@daLinelift2_c@@'))
                    for method in ('02132000', '02131f9c', '02131ef0'))
    if callbacks != targets:
        raise ValueError('Fire Sea path lift does not dispatch to its three original native states')
    print('PASS: native Fire Sea and Sky path-lift profiles, factories and three shared state callbacks')

    emm_base, emm_rom = overlay(52)
    expected = struct.unpack_from('<IHHIiiii', emm_rom, 0x021125cc - emm_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_emm_yuka_profile'), 28))
    if actual[0] != named('daObjEmmYuka_c_classInit') or actual[1:] != expected[1:]:
        raise ValueError('Goomboss square path lift profile/factory differs from the original')
    resource_addresses = (0x021126a8, 0x021126b0, 0x0211ba0c)
    resource_names = ('data_ov052_021126a8', 'data_ov052_021126b0', 'data_ov064_0211ba0c')
    if struct.unpack_from('<3I', emm_rom, 0x021125a0 - emm_base) != resource_addresses:
        raise ValueError('Original Goomboss square path lift resource references changed')
    descriptor = struct.unpack('<3I', pe_bytes(args.exe, named('data_ov052_021125a0'), 12))
    if descriptor != tuple(named(name) for name in resource_names):
        raise ValueError('Goomboss square path lift native resource references differ')
    surface_base, surface_rom = overlay(64)
    offset = resource_addresses[2] - surface_base
    if struct.unpack_from('<4sHH', surface_rom, offset) != (b'CLPS', 8, 2):
        raise ValueError('Unexpected original Goomboss square path lift surface table')
    if pe_bytes(args.exe, descriptor[2], 24) != surface_rom[offset:offset + 24]:
        raise ValueError('Incomplete Goomboss square path lift surface table')
    print('PASS: native Goomboss square path lift profile, factory, resource references and surface table')

    boss_base, boss_rom = overlay(74)
    for name, factory, address in (
        ('pc_goomboss_profile', 'daKuriKing_c_classInit_KURIKING', 0x02122e78),
        ('pc_goomboss_vanish_profile', 'daKuriKing_c_classInit_KURIKING_VANISH', 0x02122e94),
    ):
        original = struct.unpack_from('<IHHIiiii', boss_rom, address - boss_base)
        native = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named(name), 28))
        if native[0] != named(factory) or native[1:] != original[1:]:
            raise ValueError(f'{name}: Goomboss profile/factory differs from the original')
    for table, module, count in (
        (0x0212292c, 'ov084', 7),
        (0x02122948, 'ov074', 12),
    ):
        original = struct.unpack_from(f'<{count}I', boss_rom, table - boss_base)
        actual = struct.unpack(f'<{count}I', pe_bytes(args.exe, named(f'data_ov074_{table:08x}'), 4*count))
        if actual != tuple(named(f'data_{module}_{address:08x}') for address in original):
            raise ValueError('Goomboss shared animation handles differ from original ordering')
    arena_animations = named('pc_goomboss_stage_animations')
    originals = struct.unpack_from('<7I', boss_rom, 0x02122e5c - boss_base)
    actual = struct.unpack('<7I', pe_bytes(args.exe, named('data_ov074_02122e5c'), 28))
    if actual != tuple(arena_animations + address - 0x021111a0 for address in originals):
        raise ValueError('Goomboss texture animations are bound to the wrong stage data')
    original_clips = boss_rom[0x02122f34 - boss_base:0x02122fd0 - boss_base]
    clip_addresses = pe_bytes(args.exe, named('data_ov074_02122f34'), len(original_clips))
    for (handle, texture, flags), native in zip(struct.iter_unpack('<3I', original_clips),
                                               struct.iter_unpack('<3I', clip_addresses)):
        expected = (named(f'data_ov074_{handle:08x}'), arena_animations + texture - 0x021111a0, flags)
        if native != expected:
            raise ValueError('Goomboss animation clip differs from the original')
    print('PASS: both Goomboss profiles, 19 live shared animation handles and 13 native animation clips')

    gura_base, gura_rom = overlay(45)
    expected = struct.unpack_from('<IHHIiiii', gura_rom, 0x02112ffc - gura_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('g_profile_KM2_GURA'), 28))
    if actual[0] != named('daObjKm2_Gura_c_classInit') or actual[1:] != expected[1:]:
        raise ValueError('Fire Sea tilting-platform profile/factory differs from the original')
    descriptor = struct.unpack('<3I', pe_bytes(args.exe, named('data_ov045_02112fdc'), 12))
    if descriptor != (named('data_ov045_02113220'), named('data_ov045_02113228'), 0):
        raise ValueError('Fire Sea tilting-platform descriptor has incorrect native resource pointers')
    print('PASS: native Fire Sea tilting-platform profile, factory and resource descriptor')

    lava_base, lava_rom = overlay(64)
    expected = struct.unpack_from('<IHHIiiii', lava_rom, 0x0211bd08 - lava_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('g_profile_FL_GURA'), 28))
    if actual[0] != named('daObjFl_Gura_c_classInit') or actual[1:] != expected[1:]:
        raise ValueError('Lava tilting-platform profile/factory differs from the original')
    descriptor = struct.unpack('<3I', pe_bytes(args.exe, named('data_ov064_0211adb0'), 12))
    if descriptor != tuple(named(f'data_ov064_{address:08x}')
                           for address in (0x0211c768, 0x0211c770, 0x0211bb8c)):
        raise ValueError('Lava tilting-platform descriptor has incorrect native resource pointers')
    surface = 0x0211bb8c - lava_base
    if pe_bytes(args.exe, descriptor[2], 24) != lava_rom[surface:surface + 24]:
        raise ValueError('Lava tilting-platform collision properties differ from the original')
    print('PASS: native lava tilting-platform profile, resource descriptor and both collision surfaces')

    ring_base, ring_rom = overlay(22)
    expected = struct.unpack_from('<IHHIiiii', ring_rom, 0x02113cf4 - ring_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_lava_ring_profile'), 28))
    if actual[0] != named('daObjFl_Ring_c_classInit') or actual[1:] != expected[1:]:
        raise ValueError('Lava ring profile/factory differs from the original')
    descriptor = struct.unpack('<3I', pe_bytes(args.exe, named('data_ov022_02113cc8'), 12))
    names = ('data_ov022_02114500', 'data_ov022_02114508', 'data_ov064_0211bbac')
    if descriptor != tuple(named(name) for name in names):
        raise ValueError('Lava ring resource descriptor has incorrect native pointers')
    surface = 0x0211bbac - lava_base
    if pe_bytes(args.exe, descriptor[2], 24) != lava_rom[surface:surface + 24]:
        raise ValueError('Lava ring collision properties differ from the original')
    print('PASS: native lava ring profile, resource descriptor and both collision surfaces')

    for size, suffix, address in (
        ('small', '', 0x021140ec), ('large', '_L', 0x02114108)
    ):
        expected = struct.unpack_from('<IHHIiiii', ring_rom, address - ring_base)
        actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named(f'pc_lava_float_{size}_profile'), 28))
        if actual[0] != named(f'daObjFl_Ukiyuka_c_classInit_FL_UKIYUKA{suffix}') or actual[1:] != expected[1:]:
            raise ValueError(f'Lava {size} floating-platform profile/factory differs from the original')
    floats = struct.unpack('<6I', pe_bytes(args.exe, named('data_ov022_021140d4'), 24))
    for index, original in enumerate((0x021140d4, 0x021140e0)):
        model, collision, clps = struct.unpack_from('<3I', ring_rom, original - ring_base)
        names = (f'data_ov022_{model:08x}', f'data_ov022_{collision:08x}', f'data_ov064_{clps:08x}')
        if floats[index * 3:index * 3 + 3] != tuple(named(name) for name in names):
            raise ValueError('Lava floating-platform resource row has incorrect native pointers')
        offset = clps - lava_base
        count = struct.unpack_from('<H', lava_rom, offset + 6)[0]
        span = 8 + count * 8
        if pe_bytes(args.exe, named(names[2]), span) != lava_rom[offset:offset + span]:
            raise ValueError('Lava floating-platform surfaces differ from the original')
    print('PASS: both native lava floating-platform profiles, resource rows and collision surfaces')

    expected = struct.unpack_from('<IHHIiiii', gura_rom, 0x02112d98 - gura_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('g_profile_KM2_AMI_BOU'), 28))
    if actual[0] != named('daObjKm2_Ami_Bou_c_classInit') or actual[1:] != expected[1:]:
        raise ValueError('Fire Sea net-pole profile/factory differs from the original')
    for handle, file_id in (('data_ov045_021131b0', 1629), ('data_ov045_021131a8', 1630)):
        if struct.unpack('<II', pe_bytes(args.exe, named(handle), 8)) != (file_id, 0):
            raise ValueError(f'{handle}: Fire Sea net-pole resource differs from the original')
    print('PASS: native Fire Sea net-pole profile, factory and original resource handles')

    expected = struct.unpack_from('<IHHIiiii', gura_rom, 0x02112cd0 - gura_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('g_profile_KM2_AGARU'), 28))
    if actual[0] != named('daObjKm2_Agaru_c_classInit') or actual[1:] != expected[1:]:
        raise ValueError('Fire Sea rising-lift profile/factory differs from the original')
    for handle, file_id in (('data_ov045_02113188', 1627), ('data_ov045_02113180', 1628)):
        if struct.unpack('<II', pe_bytes(args.exe, named(handle), 8)) != (file_id, 0):
            raise ValueError(f'{handle}: Fire Sea rising-lift resource differs from the original')
    print('PASS: native Fire Sea rising-lift profile, factory and original resource handles')

    expected = struct.unpack_from('<IHHIiiii', gura_rom, 0x02112e5c - gura_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_firesea_stretch_profile'), 28))
    if actual[0] != named('daObjKm2_Nobiru_c_classInit') or actual[1:] != expected[1:]:
        raise ValueError('Fire Sea stretching platform profile/factory differs from the original')
    print('PASS: native Fire Sea stretching platform profile and factory')

    wdw_base, wdw_rom = overlay(29)
    expected = struct.unpack_from('<IHHIiiii', wdw_rom, 0x02113e50 - wdw_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_wdw_cage_lift_profile'), 28))
    if actual[0] != named('daObjWc_Obj05_c_classInit') or actual[1:] != expected[1:]:
        raise ValueError('Wet-Dry World cage lift profile/factory differs from the original')
    print('PASS: Wet-Dry World cage lift profile and native factory')
    expected = struct.unpack_from('<IHHIiiii', wdw_rom, 0x02113ccc - wdw_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_wdw_arrow_lift_profile'), 28))
    if actual[0] != named('daObjWc_Obj02_c_classInit') or actual[1:] != expected[1:]:
        raise ValueError('Wet-Dry World arrow lift profile/factory differs from the original')
    for handle, literal in (('data_ov029_02114250', 0x02112bf4), ('data_ov029_02114248', 0x02112c04)):
        file_id = struct.unpack_from('<I', wdw_rom, literal - wdw_base)[0]
        if struct.unpack('<II', pe_bytes(args.exe, named(handle), 8)) != (file_id, 0):
            raise ValueError(f'{handle}: Wet-Dry World arrow lift resource differs from the original')
    print('PASS: native Wet-Dry World arrow lift profile, factory and original resource handles')

    expected = struct.unpack_from('<IHHIiiii', wdw_rom, 0x0211417c - wdw_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_wdw_switch_plank_profile'), 28))
    if actual[0] != named('daObjWc_Obj04_c_classInit') or actual[1:] != expected[1:]:
        raise ValueError('Wet-Dry World switch plank profile/factory differs from the original')
    for handle, literal in (('data_ov029_0211432c', 0x02112e4c), ('data_ov029_02114324', 0x02112e5c)):
        file_id = struct.unpack_from('<I', wdw_rom, literal - wdw_base)[0]
        if struct.unpack('<II', pe_bytes(args.exe, named(handle), 8)) != (file_id, 0):
            raise ValueError(f'{handle}: Wet-Dry World switch plank resource differs from the original')
    print('PASS: native Wet-Dry World switch plank profile, factory and original resource handles')

    for profile, factory, address in (
        ('pc_wdw_crystal_profile', 'daObjWc_Obj03_c_classInit', 0x02113d90),
        ('pc_wdw_water_profile', 'daObjWc_Mizu_c_classInit', 0x021140b8),
    ):
        expected = struct.unpack_from('<IHHIiiii', wdw_rom, address - wdw_base)
        actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named(profile), 28))
        if actual[0] != named(factory) or actual[1:] != expected[1:]:
            raise ValueError(f'{profile}: Wet-Dry World profile/factory differs from the original')
    for handle, file_id in (
        ('data_ov029_02114270', 1744),
        ('daObjWc_Obj07_c_ModelFile', 1738),
        ('daObjWc_Obj07_c_ClsnFile', 1739),
    ):
        if struct.unpack('<II', pe_bytes(args.exe, named(handle), 8)) != (file_id, 0):
            raise ValueError(f'{handle}: Wet-Dry World water/crystal resource differs from the original')
    print('PASS: native Wet-Dry World water and crystal profiles, factories and resource handles')

    for profile, factory, address in (
        ('pc_wdw_square_board_profile', 'daObjWcObj01_c_classInit', 0x02113c08),
        ('pc_wdw_long_board_profile', 'daObjWcObj06_c_classInit', 0x02113f20),
    ):
        expected = struct.unpack_from('<IHHIiiii', wdw_rom, address - wdw_base)
        actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named(profile), 28))
        if actual[0] != named(factory) or actual[1:] != expected[1:]:
            raise ValueError(f'{profile}: Wet-Dry World floating board profile differs from the original')
    for handle, file_id in (
        ('data_ov029_02114220', 1740), ('data_ov029_02114228', 1741),
        ('data_ov029_021142ac', 1749), ('data_ov029_021142b4', 1750),
    ):
        if struct.unpack('<II', pe_bytes(args.exe, named(handle), 8)) != (file_id, 0):
            raise ValueError(f'{handle}: Wet-Dry World floating board resource differs from the original')
    print('PASS: native Wet-Dry World floating board profiles, factories and resource handles')

    amp_base, amp_rom = overlay(70)
    expected = struct.unpack_from('<IHHIiiii', amp_rom, 0x02123254 - amp_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('g_profile_BIRIKYU'), 28))
    if actual[0] != named('daBrq_c_classInit') or actual[1:] != expected[1:]:
        raise ValueError('Amp profile/factory differs from the original')
    print('PASS: native Amp profile and factory')

    flame_base, flame_rom = overlay(70)
    for profile, factory, address in (
        ('g_profile_KERONPA', 'daKrpa_c_classInit', 0x0212334c),
        ('g_profile_KERONPA_FIRE', 'daKpFr_c_classInit', 0x02123424),
    ):
        expected = struct.unpack_from('<IHHIiiii', flame_rom, address - flame_base)
        actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named(profile), 28))
        if actual[0] != named(factory) or actual[1:] != expected[1:]:
            raise ValueError(f'{profile}: Flame Chomp profile/factory differs from the original')
    if struct.unpack('<II', pe_bytes(args.exe, named('data_ov070_02123698'), 8)) != (0x351, 0):
        raise ValueError('Flame Chomp model handle differs from the original')
    for address in (0x021234c4, 0x021234dc):
        expected = struct.unpack_from('<6I', flame_rom, address - flame_base)
        pointers = tuple(named(f'data_ov070_{target:08x}') for target in expected[2:])
        actual = struct.unpack('<6I', pe_bytes(args.exe, named(f'data_ov070_{address:08x}'), 24))
        if actual != (*expected[:2], *pointers):
            raise ValueError(f'{address:08x}: Flame Chomp animation header has incorrect native pointers')
    for address, count in ((0x021222e8, 71), (0x02122404, 100)):
        expected = flame_rom[address-flame_base:address-flame_base+4*count]
        actual = pe_bytes(args.exe, named(f'data_ov070_{address:08x}'), 4*count)
        if actual != expected:
            raise ValueError(f'{address:08x}: Flame Chomp scale table differs from the original')
    print('PASS: native Flame Chomp and projectile profiles, model handle, embedded animations and scale tables')

    chuckya_base, chuckya_rom = overlay(62)
    expected = struct.unpack_from('<IHHIiiii', chuckya_rom, 0x0211d9bc - chuckya_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_chuckya_profile'), 28))
    if actual[0] != named('daHolhei_c_classInit') or actual[1:] != expected[1:]:
        raise ValueError('Chuckya profile/factory differs from the original')
    for handle, file_id in CHUCKYA_HANDLES.items():
        actual = struct.unpack('<II', pe_bytes(args.exe, named(f'data_ov062_{handle:08x}'), 8))
        if actual != (file_id, 0):
            raise ValueError(f'{handle:08x}: Chuckya resource differs from the original')
    defined_callbacks = set(symbols.values())
    for state in CHUCKYA_STATES:
        callbacks = struct.unpack('<2I', pe_bytes(args.exe, named(f'data_ov062_{state:08x}'), 8))
        if any(callback not in defined_callbacks or not any(pe_bytes(args.exe, callback, 4))
               for callback in callbacks):
            raise ValueError(f'{state:08x}: Chuckya state has a missing native callback')
    print('PASS: native Chuckya profile, factory, six resource handles and ten linked state records')

    whomp_base, whomp_rom = overlay(79)
    state_templates = (
        0x02127c00, 0x02127bd0, 0x02127c10, 0x02127bd8,
        0x02127bc0, 0x02127bc8, 0x02127c18, 0x02127c20,
        0x02127be8, 0x02127bf8, 0x02127be0, 0x02127c08,
    )
    expected_states = []
    for template in state_templates:
        address, adjustment = struct.unpack_from('<II', whomp_rom, template - whomp_base)
        if adjustment:
            raise ValueError('Unexpected Whomp state member adjustment')
        expected_states.append(symbols[f'?func_ov079_{address:08x}@daBtn_c@@QAEXXZ'])
    native_states = struct.unpack('<12I', pe_bytes(args.exe, named('data_ov079_02128280'), 48))
    if native_states != tuple(expected_states):
        raise ValueError('Whomp state dispatch differs from the original')
    for address, size in ((0x021275dc, 8), (0x021275e4, 8), (0x02127ba0, 16), (0x02127cfc, 384)):
        offset = address - whomp_base
        native_table = pe_bytes(args.exe, named(f'data_ov079_{address:08x}'), size)
        if native_table != whomp_rom[offset:offset + size]:
            raise ValueError(f'Whomp data at {address:08x} differs from the original')
    print('PASS: original Whomp state dispatch, motion tables and collision properties')

    skeeter_base, skeeter_rom = overlay(90)
    expected = struct.unpack_from('<IHHIiiii', skeeter_rom, 0x02134144 - skeeter_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_skeeter_profile'), 28))
    if actual[0] != named('daMenbo_c_classInit') or actual[1:] != expected[1:]:
        raise ValueError('Skeeter profile/factory differs from the original')
    for handle, file_id in (
        ('021344a0', 0x39f), ('02134488', 0x3a0), ('02134480', 0x3a1),
        ('02134490', 0x3a2), ('02134498', 0x3a3),
    ):
        address = named(f'data_ov090_{handle}')
        if struct.unpack('<II', pe_bytes(args.exe, address, 8)) != (file_id, 0):
            raise ValueError(f'{handle}: Skeeter resource differs from the original')
    for state, templates in (
        ('021344e4', (0x021340f0, 0x02134100)),
        ('021344f4', (0x02134110, 0x02134108)),
        ('02134504', (0x02134118, 0x021340f8)),
        ('02134514', (0x021340e8, 0x021340e0)),
    ):
        expected_callbacks = []
        for template in templates:
            address, adjustment = struct.unpack_from('<II', skeeter_rom, template - skeeter_base)
            if adjustment:
                raise ValueError(f'{state}: unexpected original Skeeter member adjustment')
            expected_callbacks.append(symbols[f'?func_ov090_{address:08x}@daMenbo_c@@QAEHXZ'])
        actual_callbacks = struct.unpack('<II', pe_bytes(args.exe, named(f'data_ov090_{state}'), 8))
        if actual_callbacks != tuple(expected_callbacks):
            raise ValueError(f'{state}: Skeeter callbacks differ from the original')
    print('PASS: native Skeeter profile, factory, resource handles and four state records')

    heave_base, heave_rom = overlay(77)
    expected = struct.unpack_from('<IHHIiiii', heave_rom, 0x02127a74 - heave_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_heave_ho_profile'), 28))
    if actual[0] != named('daPopoi_c_classInit') or actual[1:] != expected[1:]:
        raise ValueError('Heave-Ho profile/factory differs from the original')
    for handle, file_id in (
        ('data_ov077_02127c88', 0x40d), ('data_ov077_02127ca0', 0x40e),
        ('data_ov077_02127c90', 0x40f), ('data_ov077_02127c98', 0x410),
    ):
        if struct.unpack('<II', pe_bytes(args.exe, named(handle), 8)) != (file_id, 0):
            raise ValueError(f'{handle}: Heave-Ho resource differs from the original')
    for state, templates in (
        ('02127ce8', (0x02127a20, 0x02127a28)),
        ('02127cf8', (0x02127a38, 0x02127a40)),
        ('02127d08', (0x02127a18, 0x02127a08)),
        ('02127d18', (0x02127a10, 0x02127a48)),
        ('02127cd8', (0x02127a30, 0x02127a00)),
    ):
        expected_callbacks = []
        for template in templates:
            address, adjustment = struct.unpack_from('<II', heave_rom, template - heave_base)
            if adjustment:
                raise ValueError(f'{state}: unexpected original Heave-Ho member adjustment')
            expected_callbacks.append(symbols[f'?func_ov077_{address:08x}@daPopoi_c@@QAEHXZ'])
        actual_callbacks = struct.unpack('<II', pe_bytes(args.exe, named(f'data_ov077_{state}'), 8))
        if actual_callbacks != tuple(expected_callbacks):
            raise ValueError(f'{state}: Heave-Ho callbacks differ from the original')
    print('PASS: native Heave-Ho profile, factory, resource handles and five state records')

    expected = struct.unpack_from('<IHHIiiii', gura_rom, 0x02112f2c - gura_base)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('g_profile_KM2_UKISHIMA'), 28))
    if actual[0] != named('daObjKm2_Ukishima_c_classInit') or actual[1:] != expected[1:]:
        raise ValueError('Fire Sea bobbing-platform profile/factory differs from the original')
    descriptor = struct.unpack('<3I', pe_bytes(args.exe, named('data_ov045_02112f08'), 12))
    if descriptor != (named('data_ov045_02113200'), named('data_ov045_021131f8'), 0):
        raise ValueError('Fire Sea bobbing-platform descriptor has incorrect native resource pointers')
    print('PASS: native Fire Sea bobbing-platform profile, factory and resource descriptor')

    for size, factory, number, profile, config in (
        ('small', 'daDonketu_c_classInit', 64, 0x0211b818, 0x0211b834),
        ('big', 'daBDonketu_c_classInit', 64, 0x0211b920, 0x0211b93c),
        ('chill', 'daIDonketu_c_classInit', 27, 0x021138d8, 0x021138f4),
    ):
        bully_base, bully_rom = overlay(number)
        expected = struct.unpack_from('<IHHIiiii', bully_rom, profile - bully_base)
        actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named(f'pc_{size}_bully_profile'), 28))
        if actual[0] != named(factory) or actual[1:] != expected[1:]:
            raise ValueError(f'{size} Bully profile/factory differs from the original')
        expected = struct.unpack_from('<13I', bully_rom, config - bully_base)
        actual = struct.unpack('<13I', pe_bytes(args.exe, named(f'pc_{size}_bully_config'), 52))
        handles = tuple(named(f'data_ov{number:03d}_{address:08x}') for address in expected[:5])
        if actual != handles + expected[5:]:
            raise ValueError(f'{size} Bully handles or behavior constants differ from the original')
        print(f'PASS: native {size} Bully profile, factory and all five original resource handles')


    # The original common-model BSS cache occupies 0x0209cefc..0x0209d3ac:
    # 100 twelve-byte entries. A legacy 64-entry host buffer placed its count
    # inside that span, so registering more models corrupted adjacent state.
    common_cache=named('data_0209cefc')
    common_count=named('data_0209cef8')
    if common_cache<=common_count<common_cache+(0x0209d3ac-0x0209cefc):
        raise ValueError('Native common-model cache is smaller than the original 100-entry BSS span')
    print('PASS: original 100-entry common-model cache span does not overlap its native counter')

    from sound_host import STAGE_SOUND_START,STAGE_SOUND_END,STAGE_SOUND_LABELS
    sound_base=named(STAGE_SOUND_LABELS[0])
    for i,name in enumerate(STAGE_SOUND_LABELS):
        if named(name)!=sound_base+i:raise ValueError('Stage group/bank/music labels do not share their original byte lanes')
    arm=(ROOT/'extracted/arm9_dec.bin').read_bytes()
    if pe_bytes(args.exe,sound_base,STAGE_SOUND_END-STAGE_SOUND_START)!=arm[STAGE_SOUND_START-0x02004000:STAGE_SOUND_END-0x02004000]:
        raise ValueError('Native level sound table differs from original 52 records')
    print('PASS: all 52 original stage sound records and +1/+2 bank/music labels share their correct native allocation')

    # Dialogue cleanup must reach the original camera restore worker. A legacy
    # actor-smoke no-op previously hid its alternate C symbol in shipping builds.
    restore = named('func_0200d81c')
    owners = [line for line in args.map.read_text().splitlines()
              if re.search(r'\s_func_0200d81c\s', line)]
    if len(owners) != 1 or not owner_is(owners[0], 'dCamera_c.cpp.obj'):
        raise ValueError('Dialogue camera restore is not owned by the original camera TU')
    if pe_bytes(args.exe, restore, 1) == b'\xc3':
        raise ValueError('Dialogue camera restore still links an empty placeholder')

    message_targets = message_text_callbacks(ROOT)
    actual = struct.unpack('<3I', pe_bytes(args.exe, named('MSG_GEN_TEXT_FUNCS'), 12))
    if actual != tuple(named(target) for target in message_targets):
        raise ValueError('Message text formatters do not bind to native callback workers')

    ambient_base,ambient_rom=overlay(2)
    ambient_table=named('data_ov002_0210b498')
    if pe_bytes(args.exe,ambient_table,44)!=ambient_rom[0x0210b498-ambient_base:0x0210b4c4-ambient_base]:
        raise ValueError('Native ambient sound table must contain all eleven original IDs')
    print('PASS: all eleven original ambient sound IDs share their native table')
    if pe_bytes(args.exe,named('data_020821c0'),72)!=arm[0x020821c0-0x02004000:0x02082208-0x02004000]:
        raise ValueError('Native sound distance presets differ from the original nine pairs')
    print('PASS: all nine original sound distance presets retained')

    for name, factory, module, guest in (
            ('pc_exit_profile', 'daChScene_c_classInit', 2, 0x02108690),
            ('g_profile_CH_ROOM', 'daChRoom_c_classInit', 2, 0x021085d4),
            ('pc_bowser_profile', 'daKpa_c_classInit', 60, 0x0211a5f4),
            ('pc_bowser_tail_profile', 'daKpaTail_c_classInit', 60, 0x0211a610),
            ('pc_bowser_fire_profile', 'daKpaFire_c_classInit', 60, 0x0211a7d0),
            ('pc_bowser_mine_profile', 'daKirai_c_classInit', 60, 0x0211aa68),
            ('pc_bowser_key_profile', 'daObjKey_c_classInit_OBJ_KEY', 89, 0x02132b68),
            ('pc_last_star_profile', 'daObjKey_c_classInit_LAST_STAR', 89, 0x02132b84),
            ('pc_picture_gate_profile', 'daPicGate_c_classInit', 80, 0x02128290),
            ('pc_player_profile', 'daPly_c_classInit', 2, 0x0210a704),
            ('pc_warp_profile', 'daWarpkun_c_classInit', 2, 0x0210ac98),
            ('pc_demo_profile', 'daDemo_c_classInit', 2, 0x0210ba60),
            ('pc_lakitu_profile', 'daC_Jugem_c_classInit', 85, 0x02130320),
            ('pc_buddy_profile', 'daRedBombhei_c_classInit', 84, 0x02130a14),
            ('pc_cannon_profile', 'daCnn_c_classInit', 98, 0x0213c67c),
            ('pc_waterbomb_profile', 'daWbm_c_classInit', 98, 0x0213c74c),
            ('g_profile_CANNON_SHUTTER', 'daObjCannonShutter_c_classInit', 2, 0x02109d14),
            ('pc_rabbit_profile', 'daMip_c_classInit', 85, 0x021300d4),
            ('pc_rabbit_key_profile', 'daObj_Mip_Key_c_classInit', 85, 0x021301b4),
            ('g_profile_COIN', 'daCoin_c_classInit_COIN', 2, 0x02108790),
            ('g_profile_RED_COIN', 'daCoin_c_classInit_RED_COIN', 2, 0x021087ac),
            ('g_profile_BLUE_COIN', 'daCoin_c_classInit_BLUE_COIN', 2, 0x021087c8),
            ('pc_blue_coin_switch_profile', 'daObjBC_Switch_c_classInit', 2, 0x0210b248),
            ('g_profile_WANWAN', 'daWanwan_c_classInit', 14, 0x02114750),
            ('g_profile_PILE', 'daObjPile_c_classInit', 91, 0x02135298),
            ('g_profile_FL_LONDON', 'daObjFl_London_c_classInit', 22, 0x02113f4c),
            ('pc_lava_puzzle_piece_profile', 'daObjFl_Puzzle_c_classInit', 64, 0x0211c160),
            ('pc_lava_puzzle_manager_profile', 'daObjFl_Coin_c_classInit', 64, 0x0211c17c),
            ('pc_fl_seesaw_profile', 'daObjFl_Seesaw_c_classInit', 22, 0x02114010),
            ('pc_floor_switch_profile', 'daObjSwitch_c_classInit_HANSWITCH', 2, 0x02109900),
            ('pc_star_switch_profile', 'daObjSwitch_c_classInit_STAR_SWITCH', 2, 0x0210991c),
            ('pc_updown_lift_profile', 'daObjRotateUpdownLift_c_classInit_UPDOWN_LIFT',91,0x02134bf8),
            ('pc_hs_updown_lift_profile', 'daObjRotateUpdownLift_c_classInit_HS_UPDOWN_LIFT',91,0x02134c14),
            ('pc_docks_polelift_profile','daObjWlPolelift_c_classInit',26,0x02113abc),
            ('pc_docks_shutter_profile','daObjWlKoopaShutter_c_classInit',26,0x02113b80),
            ('pc_pyramid_top_profile','daObjDlPyramid_c_classInit',24,0x02113804),
            ('pc_pyramid_trigger_profile','daObjDlPyramidDummy_c_classInit',24,0x02113820),
            ('pc_pyramid_lift_profile','daDpLift_c_classInit',25,0x021139b0),
            ('pc_eyerok_profile','daIwante_c_classInit',66,0x0211ad40),
            ('pc_klepto_profile','daJango_c_classInit',62,0x0211dd38),
            ('pc_tornado_profile','daTor_c_classInit',96,0x02137a6c),
            ('pc_onimasu_profile','daOnms_c_classInit',92,0x021322ac),
            ('pc_kanban_profile','daObjKanban_c_classInit',85,0x021303dc),
            ('pc_emm_log_profile','daObjEmmLog_c_classInit',52,0x021124fc),
            ('pc_monty_mole_profile','daChoropu_c_classInit',80,0x02127fec),
            ('pc_monty_rock_profile','daChoro_Rock_c_classInit',80,0x02128008),
            ('pc_pokey_head_profile','daSanbo_c_classInit_SANBO',96,0x02137998),
            ('pc_pokey_body_profile','daSanbo_c_classInit_SANBO_BODY',96,0x021379b4),
            ('pc_hs_seesaw_profile','daObjSeesaw_c_classInit_SEESAW',95,0x021373dc),
            ('pc_battlefield_seesaw_profile','daObjSeesaw_c_classInit_BOMB_SEESAW',95,0x02137484),
            ('pc_dark_world_seesaw_profile','daObjSeesaw_c_classInit_KM1_SEESAW',95,0x021373f8),
            ('pc_fire_sea_seesaw_profile','daObjSeesaw_c_classInit_KM2_YOKOSEESAW',95,0x02137414),
            ('pc_sky_horizontal_seesaw_profile','daObjSeesaw_c_classInit_KM3_YOKOSEESAW',95,0x0213744c),
            ('pc_sky_vertical_seesaw_profile','daObjSeesaw_c_classInit_KM3_SEESAW',95,0x02137430),
            ('pc_sky_dorifu_profile','daObjKm3_Dorifu_c_classInit',47,0x021124ec),
            ('g_profile_KM1_DORIFU','daObjKm1_Dorifu_c_classInit',43,0x021124fc),
            ('pc_battlefield_gate_profile','daObjBSwdoor_c_classInit',14,0x021145e4),
            ('pc_koopa_race_profile','daRNk_c_classInit',62,0x0211db78),
            ('pc_koopa_flag_profile','daRFlag_c_classInit',62,0x0211dc30),
            ('pc_item_block_profile','daObjHatenaBlock_c_classInit_ITEM_BLOCK',102,0x0214e404),
            ('pc_question_block_profile','daObjHatenaBlock_c_classInit_HATENA_BLOCK',102,0x0214e3e8),
            ('g_profile_POWER_UP_ITEM','daObjPowerUpItem_c_classInit',2,0x021097a0),
            ('pc_feather_profile','daFeather_c_classInit',2,0x02108884),
            ('g_profile_HATENA_SWITCH','daObjHatenaSwitch_c_classInit',2,0x02108e38),
            ('pc_castle_light_profile','daObjC1Hikari_c_classInit',10,0x02112b84),
            ('pc_ambient_sound_profile','daSetSE_c_classInit',2,0x0210b47c),
            ('pc_healing_heart_profile','daObjHeart_c_classInit',2,0x02109c50),
            ('pc_treasure_chest_profile','daObjTbox_c_classInit',64,0x0211c4e8),
            ('pc_clam_profile','daObjShell_c_classInit',64,0x0211c5a4),
            ('pc_manta_profile','daManta_c_classInit',90,0x02134218),
            ('pc_piranha_profile','daPkn_c_classInit',84,0x02130c04),
            ('pc_scuttlebug_profile','daSpd_c_classInit',71,0x02122c08),
            ('pc_big_snowman_profile','daBgSnwmn_c_classInit',72,0x02122954),
            ('pc_big_snowman_head_profile','daBgSnmHed_c_classInit',72,0x02122898),
            ('pc_big_snowman_body_profile','daBgSnmBdy_c_classInit',72,0x0212279c),
            ('pc_ice_board_profile','daObjIceBoard_c_classInit',18,0x02113b10),
            ('pc_baby_penguin_profile','daPgBby_c_classInit',72,0x02122a6c),
            ('pc_mother_penguin_profile','daPgMthr_c_classInit',18,0x02113998),
            ('pc_racing_penguin_profile','daPgRcer_c_classInit',19,0x021132ec),
            ('pc_slide_manager_profile','daSldMng_c_classInit',19,0x021133a8),
            ('pc_water_ring_profile','daWater_Ring_c_classInit',64,0x0211c3fc),
            ('pc_ship_water_profile','daObjKsWater_c_classInit',17,0x02111bd4),
            ('pc_bay_sunken_ship_profile','daObjKi_Fune_c_classInit_KI_FUNE',16,0x021149fc),
            ('pc_bay_raised_ship_profile','daObjKi_Fune_c_classInit_KI_FUNE_UP',16,0x02114a18),
            ('pc_moray_profile','daMoray_c_classInit',16,0x021148e0),
            ('pc_air_bubble_profile','daObjAbuku_c_classInit',2,0x02108940),
            ('pc_arrow_left_profile','daObjYajirusi_c_classInit_YAJIRUSI_L',98,0x0213c398),
            ('pc_arrow_right_profile','daObjYajirusi_c_classInit_YAJIRUSI_R',98,0x0213c3b4),
            ('pc_th_fall_block_profile','daObjTh_Fall_Block_c_classInit',63,0x0211eb34),
            ('pc_fortress_fall_block_profile','daObjBk_Fall_Block_c_classInit',15,0x021148b8),
            ('pc_enemy_switch_profile','daESwitch_c_classInit',2,0x0210b324),
            ('pc_enemy_spawner_profile','daECreate_c_classInit',2,0x0210b340),
            ('pc_lava_fall_block_profile','daObjFl_Fall_Block_c_classInit',22,0x021142a0),
            ('pc_firesea_fall_block_profile','daObjKm2_Fall_Block_c_classInit',45,0x021130d0),
            ('pc_firesea_arena_profile','daKpa2Bg_c_classInit',60,0x0211a88c),
            ('pc_sky_arena_profile','daKpa3Bg_c_classInit',60,0x0211a964),
            ('pc_kaidan_profile','daTrsTrap_c_classInit_KAIDAN',63,0x0211ea10),
            ('pc_boo_profile','daTrs_c_classInit_TERESA',63,0x0211e770),
            ('pc_boo_fireball_profile','daFPknBall_c_classInit',2,0x0210bf70),
            ('pc_luigi_reflection_profile','daLuigi_c_classInit',55,0x02111abc),
            ('pc_big_boo_profile','daTrs_c_classInit_BOSS_TERESA',63,0x0211e78c),
            ('pc_boo_basket_profile','daTBasket_c_classInit',63,0x0211e7a8),
            ('pc_boo_icon_profile','daTrsIcon_c_classInit',63,0x0211e7c4),
            ('pc_merry_go_round_profile','daTrsTrap_c_classInit_MERRYGOROUND',63,0x0211ea48),
            ('pc_teresapit_profile','daTrsTrap_c_classInit_TERESAPIT',63,0x0211ea64),
            ('pc_oneup_profile','da1up_c_classInit_ONEUPKINOKO',2,0x02108388),
            ('pc_mega_mushroom_profile','da1up_c_classInit_SCALEUP_KINOKO',2,0x021083a4),
            ('pc_oneup_logo_profile','daObj1UpLogo_c_classInit',2,0x0210b188),
            ('pc_bookshelf_profile','daTrsTrap_c_classInit_BOOKSHELF',63,0x0211ea2c),
            ('pc_book_switch_profile','daBook_c_classInit_BOOK_SWITCH',20,0x02114898),
            ('pc_shoot_book_profile','daBook_c_classInit_SHOOT_BOOK',20,0x021148b4),
            ('pc_killer_book_profile','daBook_c_classInit_KILLER_BOOK',20,0x02114860),
            ('pc_book_generator_profile','daBookGen_c_classInit',20,0x0211487c),
            ('pc_haunt_lift_profile','daUdlift_c_classInit_UDLIFT_TERESA',95,0x021375cc),
            ('pc_hmc_lift_profile','daUdlift_c_classInit_UDLIFT',95,0x021375e8),
            ('pc_rainbow_lift_profile','daUdlift_c_classInit_RC_RIFT02',95,0x02137604),
            ('pc_path_lift_profile','daObjPathLift_c_classInit',100,0x02148558),
            ('pc_ski_lift_profile','daObjSm_Lift_c_classInit',18,0x021138a8),
            ('g_profile_RC_CARPET','daObjRcCarpet_c_classInit',36,0x02113f78),
            ('pc_wdw_disc_profile','daObjWc_Obj07_c_classInit',29,0x02113ff4),
            ('pc_rainbow_disc_profile','daObjRc_Kaitendai_c_classInit',36,0x02113b50),
            ('pc_dorrie_profile','daDossy_c_classInit',65,0x0211cd84),
            ('pc_hmc_rock_profile','daGrock_c_classInit',21,0x02114824),
            ('pc_dorrie_cap_profile','daDossyCap_c_classInit',65,0x0211cda0),
            ('pc_fortress_floating_island_profile','daObjBk_Ukisima_c_classInit',15,0x021147c4),
            ('pc_whomp_profile','daBtn_c_classInit_BATAN',79,0x02127c5c),
            ('pc_king_whomp_profile','daBtn_c_classInit_BATANKING',79,0x02127c40),
            ('pc_sky_disc_profile','daObjKm3_Kaitendai_c_classInit',47,0x02112358),
            ('g_profile_KM3_KURUMA','daObjKm3_Kuruma_c_classInit',47,0x02112428),
            ('g_profile_KM3_KURUMAJIKU','daObjKm3_Kurumajiku_c_classInit',47,0x0211227c),
            ('pc_rainbow_donut_profile','daObjRc_Tikuwa_c_classInit',36,0x02113cd4),
            ('pc_rainbow_swing_profile','daObjRcBuranko_c_classInit',36,0x02113a74),
            ('pc_rainbow_seesaw_profile','daObjSeesaw_c_classInit_RC_SEESAW',95,0x02137468),
            ('g_profile_BAR','daBar_c_classInit',2,0x0210845c),
            ('pc_ironball_profile','daIbl_c_classInit',100,0x02147f58),
            ('pc_casket_profile','daObjCasket_c_classInit',71,0x02122eb0),
            ('pc_mri_profile','daEykn_c_classInit_EYEKUN',71,0x02122cf0),
            ('pc_big_mri_profile','daEykn_c_classInit_EYEKUN_BOSS',71,0x02122d0c),
            ('pc_mri_beam_profile','daEyBm_c_classInit',71,0x02122dc4),
            ('pc_signpost_profile','daObjTatefuda_c_classInit',2,0x02109ad4),
            ('pc_crate_profile','daObjBlockS_c_classInit',98,0x0213c510),
            ('pc_shell_profile','daShl_c_classInit',102,0x0214e62c),
            ('g_profile_WANWAN_SHUTTER', 'daObjWanwanShutter_c_classInit', 14, 0x0211488c),
            ('g_profile_SBIRD', 'daSBird_c_classInit', 9, 0x02113934),
            ('g_profile_KINOPIO', 'daKinopio_c_classInit', 85, 0x0212fe6c),
            ('g_profile_STAR_GATE', 'daStarGate_c_classInit', 100, 0x021483a8),
            ('pc_door_profile', 'daDoor_c_classInit', 100, 0x02148164)):
        base, rom = overlay(module)
        native = pe_bytes(args.exe, named(name), 28)
        if struct.unpack_from('<I', native)[0] != named(factory):
            raise ValueError(f'{name}: factory does not point at the native constructor')
        if native[4:] != rom[guest - base + 4:guest - base + 28]:
            raise ValueError(f'{name}: priority/flags/ranges differ from the local ROM')
    print('PASS: original KAIDAN65 native factory and full profile descriptor match overlay 63')
    shell_handles = struct.unpack('<II', pe_bytes(args.exe, named('data_ov102_0214d70c'), 8))
    if shell_handles != tuple(named(name) for name in ('data_ov002_0210da18', 'data_ov002_0210da20')):
        raise ValueError('Native SHELL does not use the two original shared model handles')
    shell_states = ('data_ov102_0214ea48', 'data_ov102_0214ea58',
                    'data_ov102_0214ea68', 'data_ov102_0214ea78')
    shell_callbacks = [callback for name in shell_states
                       for callback in struct.unpack('<II', pe_bytes(args.exe, named(name), 8))]
    if len(set(shell_callbacks)) != 8 or any(not address for address in shell_callbacks):
        raise ValueError('Native SHELL does not have eight distinct typed state callbacks')
    print('PASS: SHELL native profile, original shared model handles, and four state pairs')
    switch_base, switch_rom = overlay(2)
    switch_surface = 0x0210d6f4 - switch_base
    if struct.unpack_from('<4sHH', switch_rom, switch_surface) != (b'CLPS', 8, 1):
        raise ValueError('Incomplete original blue-coin switch CLPS header')
    if pe_bytes(args.exe, named('data_ov002_0210d6f4'), 16) != switch_rom[switch_surface:switch_surface + 16]:
        raise ValueError('Native blue-coin switch collision properties differ from the original')
    print('PASS: original blue-coin switch profile, native factory and complete collision properties')
    # Dark World's KM1_SEESAW is variant2 of the recovered shared seesaw.
    # Keep its model/collision handles and complete CLPS surface row tied to
    # the original profile/resource tables, without enabling other variants.
    seesaw_base,seesaw_rom=overlay(95)
    model_handle=named('data_ov095_02137798')
    collision_handle=named('data_ov095_021377e0')
    if struct.unpack('<II',pe_bytes(args.exe,model_handle,8))!=(1623,0):
        raise ValueError('Dark World seesaw model handle does not use original KM1_SHISO BMD')
    if struct.unpack('<II',pe_bytes(args.exe,collision_handle,8))!=(1624,0):
        raise ValueError('Dark World seesaw collision handle does not use original KM1_SHISO KCL')
    clps_base,clps_rom=overlay(43)
    clps_offset=0x02111c20-clps_base
    magic,stride,count=struct.unpack_from('<4sHH',clps_rom,clps_offset)
    if magic!=b'CLPS' or stride!=8 or count!=1:
        raise ValueError('Unexpected original Dark World seesaw collision-property table')
    if pe_bytes(args.exe,named('data_ov043_02111c20'),16)!=clps_rom[clps_offset:clps_offset+16]:
        raise ValueError('Dark World seesaw collision properties differ from original CLPS row')
    print('PASS: native Dark World KM1_SEESAW profile, original model/collision handles and complete CLPS row')
    if struct.unpack_from('<3I', seesaw_rom, 0x021374c4-seesaw_base) != (
            0x021377b0, 0x021377d0, 0x02112570):
        raise ValueError('Unexpected original Fire Sea seesaw resource row')
    for handle, file_id in (('data_ov095_021377b0', 1645), ('data_ov095_021377d0', 1646)):
        if struct.unpack('<II', pe_bytes(args.exe, named(handle), 8)) != (file_id, 0):
            raise ValueError(f'{handle}: Fire Sea seesaw resource ID differs from the original')
    if struct.unpack_from('<4sHH', gura_rom, 0x02112570-gura_base) != (b'CLPS', 8, 2):
        raise ValueError('Unexpected original Fire Sea seesaw collision-property table')
    print('PASS: native Fire Sea KM2_YOKOSEESAW profile, model/collision handles and original CLPS layout')
    # Dark World's five drifting stairs are one native actor with five original
    # model/collision/surface rows. Keep the factory/profile exact and ensure
    # the compiled resource table points at native handles and complete CLPS.
    dorifu_base,dorifu_rom=overlay(43)
    resource_rows=struct.unpack('<15I',pe_bytes(args.exe,named('data_ov043_02112518'),60))
    model_names=('data_ov043_021126a0','data_ov043_02112680','data_ov043_02112668',
                 'data_ov043_02112688','data_ov043_02112690')
    collision_names=('data_ov043_02112678','data_ov043_02112658','data_ov043_02112670',
                     'data_ov043_02112698','data_ov043_02112660')
    clps_names=('data_ov043_02111c40','data_ov043_02111b60','data_ov043_02111ba0',
                'data_ov043_02111c80','data_ov043_02111c60')
    for i,(model,collision,clps) in enumerate(zip(model_names,collision_names,clps_names)):
        if resource_rows[i*3:i*3+3]!=(named(model),named(collision),named(clps)):
            raise ValueError(f'Dark World drifting-stairs resource row {i} is not native/rebased')
        clps_address=int(clps.rsplit('_',1)[1],16)
        clps_offset=clps_address-dorifu_base
        magic,stride,count=struct.unpack_from('<4sHH',dorifu_rom,clps_offset)
        if magic!=b'CLPS' or stride!=8 or count!=2:
            raise ValueError(f'Unexpected Dark World drifting-stairs CLPS row {i}')
        span=8+stride*count
        if pe_bytes(args.exe,named(clps),span)!=dorifu_rom[clps_offset:clps_offset+span]:
            raise ValueError(f'Incomplete original Dark World drifting-stairs CLPS row {i}')
    print('PASS: native Dark World KM1_DORIFU profile, five rebased resource rows and complete CLPS tables')
    sky_base, sky_rom = overlay(47)
    sky_rows = struct.unpack('<15I', pe_bytes(args.exe, named('pc_sky_dorifu_resources'), 60))
    for i in range(5):
        model, collision, surface = struct.unpack_from('<3I', sky_rom, 0x02112508 - sky_base + i*12)
        handles = [named(f'data_ov047_{address:08x}') for address in (model, collision)]
        if sky_rows[i*3:i*3+3] != (*handles, 0):
            raise ValueError(f'Sky timed stair resource row {i} does not contain native handles')
        for address, file_id in zip(handles, (0x66f+i*2, 0x670+i*2)):
            if struct.unpack('<II', pe_bytes(args.exe, address, 8)) != (file_id, 0):
                raise ValueError(f'Sky timed stair resource row {i} has an incorrect file ID')
        if struct.unpack_from('<4sHH', sky_rom, surface - sky_base) != (b'CLPS', 8, 2):
            raise ValueError(f'Sky timed stair resource row {i} has invalid collision properties')
    print('PASS: native Sky KM3_DORIFU profile and five original model/collision handle pairs')
    for suffix in ('edc4','edcc','edd4','eddc','ede4','edec','edf4'):
        label='data_ov063_0211'+suffix
        named(label)
        owners=[line for line in args.map.read_text().splitlines()
                if re.search(r'\s[?_]'+label+r'(?:@@|\s)',line)]
        if not owners or any(not owner_is(line,'daTrs_c.cpp.obj') for line in owners):
            raise ValueError('Boo handle must belong to the native recovered actor: '+label)
    def boo_method(prefix):
        candidates={address for name,address in symbols.items() if name.startswith(prefix)}
        if len(candidates)!=1:raise ValueError('Missing/ambiguous native Boo callback: '+prefix)
        return candidates.pop()
    boo_vtable=struct.unpack('<31I',pe_bytes(args.exe,boo_method('??_7daTrs_c@@'),124))
    # MSVC has one deleting-destructor slot: ROM slots18/29 become17/28.
    for slot,method in ((0,'InitResources'),(3,'CleanupResources'),(6,'Behavior'),
                        (9,'Render'),(17,'OnYoshiTryEat'),(28,'OnAimedAtWithEgg')):
        if boo_vtable[slot]!=boo_method('?'+method+'@daTrs_c@@'):
            raise ValueError('Boo callback does not use its compiler-owned native method: '+method)
    if boo_vtable[16]!=boo_method('??_GdaTrs_c@@'):
        raise ValueError('Boo deleting destructor is not native')
    print('PASS: original Boo/Big Boo/icon/basket profiles, seven canonical resources and seven native callbacks')

    base2,rom2=overlay(2)
    for label in ('data_ov002_0210e104','data_ov002_0210e0fc'):
        named(label)
        owners=[line for line in args.map.read_text().splitlines()
                if re.search(r'\s_'+label+r'\s',line)]
        if len(owners)!=1 or not owner_is(owners[0], 'daObjHeart_c.cpp.obj'):
            raise ValueError('Healing-heart resources must belong to the native actor: '+label)
    print('PASS: original HEART profile/native factory and both canonical native resource handles')
    models=named('pc_arrow_models');collisions=named('pc_arrow_collisions')
    expected_resources=(models,collisions,named('data_ov002_0210d914'),
                        models+8,collisions+8,named('data_ov002_0210d734'))
    if struct.unpack('<6I',pe_bytes(args.exe,named('pc_arrow_resources'),24))!=expected_resources:
        raise ValueError('Arrow resources have wrong eight-byte handle or twelve-byte row strides')
    if max(models,collisions)<min(models,collisions)+16:
        raise ValueError('Arrow model/collision handle arrays overlap')
    arrow_rows=records(ROOT)
    for label in ('data_ov002_0210d914','data_ov002_0210d734'):
        row=next(r for r in arrow_rows if r['name']==label)
        original=source_bytes(ROOT,row)
        if pe_bytes(args.exe,named(label),len(original))!=original:
            raise ValueError('Arrow collision-material bytes differ from original: '+label)
    def arrow_method(prefix):
        candidates={address for name,address in symbols.items() if name.startswith(prefix)}
        if len(candidates)!=1:raise ValueError('Missing/ambiguous native arrow callback: '+prefix)
        return candidates.pop()
    for cls, methods in (
            ('daBook_c', ((0,'InitResources'),(3,'CleanupResources'),(6,'Behavior'),
                          (9,'Render'),(17,'OnYoshiTryEat'),(28,'OnAimedAtWithEgg'))),
            ('daBookGen_c', ((0,'InitResources'),(3,'CleanupResources'),(6,'Behavior')))):
        table=struct.unpack('<29I',pe_bytes(args.exe,arrow_method('??_7'+cls+'@@'),116))
        for slot,method in methods:
            if table[slot]!=arrow_method('?'+method+'@'+cls+'@@'):
                raise ValueError('Incorrect compiler-owned book callback: '+cls+'::'+method)
        if table[16]!=arrow_method('??_G'+cls+'@@'):
            raise ValueError('Book deleting destructor is not native: '+cls)
    print('PASS: all four original haunted-book profiles/factories and compiler-owned book/generator callbacks')
    eye_table=struct.unpack('<6I',pe_bytes(args.exe,named('pc_mri_02123088'),24))
    for i,state in enumerate(('Wait','Attack','Die')):
        expected=tuple(arrow_method('?St_'+state+'_'+method+'@daEykn_c@@') for method in ('Init','Main'))
        if eye_table[i*2:i*2+2]!=expected:
            raise ValueError('Mr. I state callbacks are not native')
    for cls in ('daEykn_c','daEyBm_c'):
        table=struct.unpack('<17I',pe_bytes(args.exe,arrow_method('??_7'+cls+'@@'),68))
        for slot,method in ((0,'InitResources'),(3,'CleanupResources'),(6,'Behavior'),(9,'Render'),(12,'OnPendingDestroy')):
            if table[slot]!=arrow_method('?'+method+'@'+cls+'@@'):
                raise ValueError('Mr. I native virtual mismatch: '+cls+'::'+method)
        if table[16]!=arrow_method('??_G'+cls+'@@'):
            raise ValueError('Mr. I destructor mismatch: '+cls)
    print('PASS: native Mr. I and projectile profiles, state callbacks and virtual methods')
    casket_table=struct.unpack('<6I',pe_bytes(args.exe,named('data_ov071_02122ecc'),24))
    for offset,init,main in ((0,'St_Wait_Init','St_Wait_Main'),(3,'St_StandUp_Init','St_StandUp_Main')):
        if casket_table[offset:offset+2]!=(arrow_method('?'+init+'@daObjCasket_c@@'),arrow_method('?'+main+'@daObjCasket_c@@')):
            raise ValueError('Casket callback table is not native')
    casket_vtable=struct.unpack('<17I',pe_bytes(args.exe,arrow_method('??_7daObjCasket_c@@'),68))
    for slot,method in ((0,'InitResources'),(3,'CleanupResources'),(6,'Behavior'),(9,'Render')):
        if casket_vtable[slot]!=arrow_method('?'+method+'@daObjCasket_c@@'):
            raise ValueError('Casket virtual callback mismatch')
    if casket_vtable[16]!=arrow_method('??_GdaObjCasket_c@@'):
        raise ValueError('Casket destructor mismatch')
    row=next(x for x in records(ROOT) if x['name']=='data_ov063_0211ebd8')
    original=source_bytes(ROOT,row)
    if pe_bytes(args.exe,named('data_ov063_0211ebd8'),len(original))!=original:
        raise ValueError('Casket collision materials differ from ROM')
    print('PASS: original casket profile, native states/virtuals and collision materials')
    lift_models=tuple(named('data_ov095_'+s) for s in ('02137898','021378a8','021378c0'))
    lift_collisions=tuple(named('data_ov095_'+s) for s in ('021378b0','021378b8','021378a0'))
    lift_clps=('data_ov063_0211ec38','data_ov021_02113aa0','data_ov036_02112aa8')
    for label,expected in (('data_ov095_02136f68',lift_models),('data_ov095_02136f74',lift_collisions),
                           ('data_ov095_021375a4',tuple(named(x) for x in lift_clps))):
        if struct.unpack('<3I',pe_bytes(args.exe,named(label),12))!=expected:
            raise ValueError('Vertical lift resource table has guest pointers or incorrect row order: '+label)
    handles=sorted(lift_models+lift_collisions)
    if any(b-a<8 for a,b in zip(handles,handles[1:])):
        raise ValueError('Vertical lift eight-byte resource handles overlap')
    lift_rows=records(ROOT)
    for label in lift_clps:
        row=next(x for x in lift_rows if x['name']==label);original=source_bytes(ROOT,row)
        if pe_bytes(args.exe,named(label),len(original))!=original:
            raise ValueError('Vertical lift collision materials differ from original: '+label)
    lift_states=tuple(arrow_method('?'+name+'@daUdlift_c@@') for name in
                      ('StateWait','StateMoveUp','StateMoveDown','StateStop','StateStopAtBottom'))+(0,)
    if struct.unpack('<6I',pe_bytes(args.exe,named('data_ov095_02137910'),24))!=lift_states:
        raise ValueError('Vertical lift state dispatch is not native with its zero padding slot')
    lift_vtable=struct.unpack('<17I',pe_bytes(args.exe,arrow_method('??_7daUdlift_c@@'),68))
    for slot,method in ((0,'InitResources'),(3,'CleanupResources'),(6,'Behavior'),(9,'Render')):
        if lift_vtable[slot]!=arrow_method('?'+method+'@daUdlift_c@@'):
            raise ValueError('Vertical lift callback mismatch: '+method)
    if lift_vtable[16]!=arrow_method('??_GdaUdlift_c@@'):
        raise ValueError('Vertical lift destructor is not native')
    # The compiler may inline the rider helper into the address-taken veneer.
    for callback in ('func_ov095_02136788',):
        named(callback)
        owners=[line for line in args.map.read_text().splitlines() if re.search(r'\s_'+callback+r'\s',line)]
        if len(owners)!=1 or not owner_is(owners[0],'daUdlift_c.cpp.obj'):
            raise ValueError('Vertical lift rider callback is not compiler-owned by the recovered actor: '+callback)
    init=arrow_method('?InitResources@daUdlift_c@@')
    factory=named('daUdlift_c_classInit_UDLIFT_TERESA')
    body=pe_bytes(args.exe,init,factory-init)
    before=arrow_method('?UpdatePosWithTransform@dBgW@@')
    if struct.pack('<I',before) not in body or struct.pack('<I',named('func_ov095_02136788')) not in body:
        raise ValueError('Vertical lift initialization does not install native motion and rider callbacks')
    print('PASS: original haunted-lift profile/factory, six native handles, three resource/CLPS rows, five native states and rider/virtual callbacks')
    carpet_vtable=struct.unpack('<17I',pe_bytes(args.exe,arrow_method('??_7daObjRcCarpet_c@@'),68))
    for slot,method in ((0,'InitResources'),(3,'CleanupResources'),(6,'Behavior'),(9,'Render')):
        if carpet_vtable[slot]!=arrow_method('?'+method+'@daObjRcCarpet_c@@'):
            raise ValueError('Flying carpet callback is not native: '+method)
    if carpet_vtable[16]!=arrow_method('??_GdaObjRcCarpet_c@@'):
        raise ValueError('Flying carpet destructor is not native')
    print('PASS: original flying-carpet profile/factory and five native lifecycle callbacks')
    disc_vtable=struct.unpack('<17I',pe_bytes(args.exe,arrow_method('??_7daObjRc_Kaitendai_c@@'),68))
    for slot,method,kind in ((0,'InitResources','daObjRc_Kaitendai_c'),(3,'CleanupResources','daObjRc_Kaitendai_c'),(6,'Behavior','daObjKaitendai_c'),(9,'Render','daObjKaitendai_c')):
        if disc_vtable[slot]!=arrow_method('?'+method+'@'+kind+'@@'):
            raise ValueError('Rainbow disc callback is not native: '+method)
    if disc_vtable[16]!=arrow_method('??_GdaObjRc_Kaitendai_c@@'):
        raise ValueError('Rainbow disc destructor is not native')
    if struct.unpack('<3I',pe_bytes(args.exe,named('data_ov036_02113b2c'),12))!=tuple(named(x) for x in ('data_ov036_02114050','data_ov036_02114048','data_ov036_02112bc8')):
        raise ValueError('Rainbow disc resource row does not use canonical native handles')
    base,raw=overlay(36)
    for label,address,size in (('data_ov036_02112bc8',0x02112bc8,16),('data_ov036_02113b18',0x02113b18,2),('data_ov036_02113b1c',0x02113b1c,2)):
        if pe_bytes(args.exe,named(label),size)!=raw[address-base:address-base+size]:
            raise ValueError('Rainbow disc original collision/rotation data differs: '+label)
    print('PASS: original rotating-disc profile, resources, collision data, rotation increments and native virtual callbacks')
    wdw_disc_vtable = struct.unpack('<17I', pe_bytes(args.exe, arrow_method('??_7daObjWc_Obj07_c@@'), 68))
    for slot, method, owner in (
        (0, 'InitResources', 'daObjWc_Obj07_c'), (3, 'CleanupResources', 'daObjWc_Obj07_c'),
        (6, 'Behavior', 'daObjKaitendai_c'), (9, 'Render', 'daObjKaitendai_c'),
    ):
        if wdw_disc_vtable[slot] != arrow_method('?' + method + '@' + owner + '@@'):
            raise ValueError('Wet-Dry World disc callback is not native: ' + method)
    for handle, file_id in (('data_ov029_021142dc', 1751), ('data_ov029_021142d4', 1752)):
        if struct.unpack('<II', pe_bytes(args.exe, named(handle), 8)) != (file_id, 0):
            raise ValueError('Wet-Dry World disc resource differs: ' + handle)
    print('PASS: original Wet-Dry World rotating-disc profile, resources and native callbacks')
    iron_vtable=struct.unpack('<17I',pe_bytes(args.exe,arrow_method('??_7daIbl_c@@'),68))
    for slot,method in ((0,'InitResources'),(3,'CleanupResources'),(6,'Behavior'),(9,'Render')):
        if iron_vtable[slot]!=arrow_method('?'+method+'@daIbl_c@@'):
            raise ValueError('Iron-ball lifecycle callback is not native: '+method)
    if iron_vtable[16]!=arrow_method('??_GdaIbl_c@@'):
        raise ValueError('Iron-ball destructor is not native')
    named('data_ov100_02148668')
    # The native compiler inlines the dispenser into Behavior.
    for method in ('func_ov100_02142918','func_ov100_021424c0','func_ov100_0214272c'):

        arrow_method('?'+method+'@daIbl_c@@')
    print('PASS: original iron-ball profile/factory, native lifecycle/destructor and original rolling handlers')


    arrow_vtable=struct.unpack('<31I',pe_bytes(args.exe,arrow_method('??_7PcNativeArrowSign@@'),124))
    for slot,method in ((0,'InitResources'),(3,'CleanupResources'),(6,'Behavior'),(9,'Render'),
                        (21,'OnAttacked1'),(26,'OnHitByMegaChar'),(30,'Kill')):
        if arrow_vtable[slot]!=arrow_method('?'+method+'@PcNativeArrowSign@@'):
            raise ValueError('Incorrect compiler-owned arrow callback slot: '+method)
    if arrow_vtable[16]!=arrow_method('??_GPcNativeArrowSign@@'):
        raise ValueError('Arrow cleanup does not use its native deleting destructor')
    print('PASS: both original arrow profiles/factories; four eight-byte handles, resource row stride, original CLPS bytes and eight native virtual callbacks')
    fall_model=named('data_ov063_0211ef60');fall_collision=named('data_ov063_0211ef58')
    if abs(fall_model-fall_collision)<8:
        raise ValueError('Falling-block native file handles overlap')
    if struct.unpack('<3I',pe_bytes(args.exe,named('data_ov063_0211eb10'),12))!=(
            fall_model,fall_collision,named('data_ov063_0211ec98')):
        raise ValueError('Falling-block descriptor still contains DS addresses or incorrect native resource identities')
    fall_clps=next(row for row in records(ROOT) if row['name']=='data_ov063_0211ec98')
    original=source_bytes(ROOT,fall_clps)
    if pe_bytes(args.exe,named('data_ov063_0211ec98'),len(original))!=original:
        raise ValueError('Falling-block collision properties differ from original')
    fall_vtable=struct.unpack('<31I',pe_bytes(args.exe,arrow_method('??_7daObjTh_Fall_Block_c@@'),124))
    for slot,method,owner in ((0,'InitResources','daObjTh_Fall_Block_c'),
                              (3,'CleanupResources','daObjTh_Fall_Block_c'),
                              (6,'Behavior','daObjFallBlock_c'),(9,'Render','daObjFallBlock_c'),
                              (26,'OnHitByMegaChar','daObjFallBlock_c'),(30,'Kill','daObjFallBlock_c')):
        if fall_vtable[slot]!=arrow_method('?'+method+'@'+owner+'@@'):
            raise ValueError('Incorrect native falling-block virtual callback: '+method)
    if fall_vtable[16]!=arrow_method('??_GdaObjTh_Fall_Block_c@@'):
        raise ValueError('Falling block lacks its native deleting destructor')
    print('PASS: original falling-block profile/factory, canonical eight-byte handles/native descriptor/CLPS and seven virtual callbacks')
    for label,suffixes in (('data_ov063_0211e27c',('eeb0','eea8','eeb8','ee98')),
                           ('data_ov063_0211e28c',('eea0','eed0','eec0','eec8')),
                           ('data_ov063_0211e9e8',('ec58','ebf8','ec78','ec18'))):
        if struct.unpack('<4I',pe_bytes(args.exe,named(label),16))!=tuple(named('data_ov063_0211'+s) for s in suffixes):
            raise ValueError('Spinning-floor resource row contains incorrect native identities: '+label)
    for suffix in ('ec58','ebf8','ec78','ec18'):
        label='data_ov063_0211'+suffix
        row=next(r for r in records(ROOT) if r['name']==label);original=source_bytes(ROOT,row)
        if pe_bytes(args.exe,named(label),len(original))!=original:raise ValueError('Furniture CLPS differs from original: '+label)
    merry_targets=tuple(arrow_method('?func_ov063_'+address+'@daTrsTrap_c@@') for address in ('0211cc18','0211cb54','0211c89c','0211c7b0'))
    if struct.unpack('<4I',pe_bytes(args.exe,named('data_ov063_0211ef38'),16))!=merry_targets:
        raise ValueError('Spinning-floor dispatch does not use four native member callbacks')
    merry_vtable=struct.unpack('<28I',pe_bytes(args.exe,arrow_method('??_7daTrsTrap_c@@'),112))
    for slot,method in ((0,'InitResources'),(3,'CleanupResources'),(6,'Behavior'),(9,'Render'),(12,'OnPendingDestroy')):
        if merry_vtable[slot]!=arrow_method('?'+method+'@daTrsTrap_c@@'):
            raise ValueError('Spinning-floor native virtual callback mismatch: '+method)
    if merry_vtable[16]!=arrow_method('??_GdaTrsTrap_c@@'):raise ValueError('Spinning floor lacks native deleting destructor')
    print('PASS: original spinning-floor159 and trapdoor160 profiles/factories, three canonical four-row resources/CLPS, four native state dispatches and six virtual callbacks')
    for cls,profile,factory,ov,address in (
            ('daChair_c','pc_haunted_chair_profile','daChair_c_classInit',20,0x021149f0),
            ('daPiano_c','pc_mad_piano_profile','daPiano_c_classInit',63,0x0211ed10)):
        base,image=overlay(ov)
        native=pe_bytes(args.exe,named(profile),28)
        if native[4:]!=image[address-base+4:address-base+28] or struct.unpack_from('<I',native)[0]!=named(factory):
            raise ValueError('Haunted furniture profile/factory mismatch: '+cls)
        vtable=struct.unpack('<17I',pe_bytes(args.exe,arrow_method('??_7'+cls+'@@'),68))
        for slot,method in ((0,'InitResources'),(3,'CleanupResources'),(6,'Behavior'),(9,'Render')):
            if vtable[slot]!=arrow_method('?'+method+'@'+cls+'@@'):
                raise ValueError('Haunted furniture native callback mismatch: '+cls+'::'+method)
        if vtable[16]!=arrow_method('??_G'+cls+'@@'):
            raise ValueError('Haunted furniture deleting destructor mismatch: '+cls)
    piano_targets=tuple(arrow_method('?func_ov063_'+address+'@daPiano_c@@') for address in ('0211dd78','0211dbb8','0211dba4','0211d8cc'))
    if struct.unpack('<4I',pe_bytes(args.exe,named('data_ov063_0211efbc'),16))!=piano_targets:
        raise ValueError('Piano states must contain native member callbacks')
    row=next(r for r in records(ROOT) if r['name']=='data_ov063_0211ecb8')
    original=source_bytes(ROOT,row)
    if pe_bytes(args.exe,named('data_ov063_0211ecb8'),len(original))!=original:
        raise ValueError('Piano collision properties differ from original')
    print('PASS: original haunted chair/piano profiles, native factories/virtuals/state callbacks and original piano collision properties')
    switch_records=records(ROOT)
    for label in ('data_ov002_0210d8b4','data_ov002_0210d774'):
        row=next(item for item in switch_records if item['name']==label)
        original=source_bytes(ROOT,row)
        if pe_bytes(args.exe,named(label),len(original))!=original:
            raise ValueError('Question switch collision properties differ from original data: '+label)
    print('PASS: original question switch profile/native factory and both collision-property blocks')
    sign_targets = tuple(named(f'pc_sign_dispatch_{i}') for i in range(10))
    if struct.unpack('<10I', pe_bytes(args.exe, named('data_ov002_0210e084'), 40)) != sign_targets:
        raise ValueError('Signpost state dispatch does not use the ten typed native handlers')
    for name in ('data_ov002_020ff0d0','data_ov002_020ff0d4','data_ov002_020ff0d8','data_ov002_020ff0dc'):
        address=int(name.rsplit('_',1)[1],16)
        length=4 if address==0x020ff0d0 else 0x020ff0ec-address
        if pe_bytes(args.exe,named(name),length)!=rom2[address-base2:address-base2+length]:
            raise ValueError('Signpost attachment constants differ from original data: '+name)
    print('PASS: original signpost descriptor, typed state handlers and attachment constants')
    from crate_host import STATE_METHODS
    crate_base,crate_rom=overlay(98)
    crate_descriptors=(0x0213c4a8,0x0213c488,0x0213c490,0x0213c468,
                       0x0213c498,0x0213c470,0x0213c4b0,0x0213c480,
                       0x0213c4a0,0x0213c478,0x0213c458,0x0213c460,
                       0x0213c4c0,0x0213c4b8)
    for descriptor,method in zip(crate_descriptors,(m for pair in STATE_METHODS for m in pair)):
        target,adjustment=struct.unpack_from('<II',crate_rom,descriptor-crate_base)
        if adjustment or target!=int(method.rsplit('_',1)[1],16):
            raise ValueError('Original crate state identity/adjustment changed')
    expected=tuple(named(f'pc_crate_dispatch_{i}') for i in range(14))
    if struct.unpack('<14I',pe_bytes(args.exe,named('data_ov098_0213c878'),56))!=expected:
        raise ValueError('Crate dispatch does not use fourteen typed native callbacks')
    files=struct.unpack('<3I',pe_bytes(args.exe,named('pc_crate_files'),12))
    if files!=tuple(named(n) for n in ('data_ov098_0213c850','data_ov098_0213c858','data_ov002_0210d934')):
        raise ValueError('Crate resource table contains noncanonical native pointers')
    for address,length in ((0x0213bf60,48),(0x0213bf64,44),(0x0213bf68,40),
                           (0x0213c4e0,16),(0x0213c4f0,16)):
        if pe_bytes(args.exe,named(f'data_ov098_{address:08x}'),length)!=crate_rom[address-crate_base:address-crate_base+length]:
            raise ValueError('Crate attachment/throw constants differ from original data')
    if pe_bytes(args.exe,named('data_ov002_0210d934'),16)!=rom2[0x0210d934-base2:0x0210d944-base2]:
        raise ValueError('Crate CLPS differs from original data')
    print('PASS: original crate descriptor, fourteen typed callbacks, resources, four carry poses and throw constants')
    mushroom_targets=(0x020aff10,0x020afe4c,0x020afd10,0x020afc44,0x020afbb4,
                      0x020afa98,0x020afa6c,0x020af950,0x020af924,0x020af838,
                      0x020af7cc,0x020afa50,0x020af908,0x020af724)
    # The compiler stores the fourteen PMF constants in a different order
    # from the dispatch array initialized from them. Check their identities;
    # the recovered source initializer specifies the dispatch order below.
    original_mushroom=[struct.unpack_from('<II',rom2,0x02108300+i*8-base2) for i in range(14)]
    if sorted(original_mushroom)!=sorted((target,0) for target in mushroom_targets):
        raise ValueError('Original mushroom behavior identities changed')
    native_mushroom=struct.unpack('<14I',pe_bytes(args.exe,named('data_ov002_0210dc00'),56))
    if native_mushroom!=tuple(named('pc_oneup_dispatch_'+str(i)) for i in range(14)):
        raise ValueError('Mushroom behavior dispatch does not use its fourteen typed native targets')
    for address in (0x020ff040,0x020ff050):
        if pe_bytes(args.exe,named(f'data_ov002_{address:08x}'),14)!=rom2[address-base2:address-base2+14]:
            raise ValueError('Mushroom type flags differ from the original fourteen entries')
    print('PASS: 1-Up and logo profiles, fourteen mushroom behavior identities/native adapters and original type flags')

    # The recovered item block uses ARM member-pointer constants. Its host
    # tables use typed native adapters instead. Check both original identities
    # and actual linked pointer storage; no guest code address may survive.
    from item_block_host import BINDINGS
    base102,rom102=overlay(102)
    config102=(ROOT/'config/arm9/overlays/ov102/symbols.txt').read_text()
    functions102={name:int(address,16) for name,address in re.findall(
        r'^(\S+) kind:function\([^)]*\) addr:0x([0-9a-fA-F]+)',config102,re.M)}
    data102={name:int(address,16) for name,address in re.findall(
        r'^(\S+) kind:data\([^)]*\) addr:0x([0-9a-fA-F]+)',config102,re.M)}
    for constant,method in BINDINGS.items():
        original=functions102['_ZN18daObjHatenaBlock_c19'+method+'Ev']
        target,adjustment=struct.unpack_from('<II',rom102,data102[constant]-base102)
        if (target,adjustment)!=(original,0):
            raise ValueError('Original item-block callback changed: '+constant)
        actual=struct.unpack('<I',pe_bytes(args.exe,named(constant),4))[0]
        if actual!=named('pc_item_'+constant):
            raise ValueError('Item-block callback is not its native typed adapter: '+constant)
    print('PASS: item-block profile and all42 original callback identities bind to native typed adapters')

    flower_table=pe_bytes(args.exe,named('data_ov002_021097bc'),36)
    for row in range(3):
        actual=struct.unpack_from('<2I',flower_table,row*12)
        expected=tuple(named('pc_flower_dispatch_'+str(row*2+i)) for i in range(2))
        if actual!=expected:
            raise ValueError('Power Flower state table does not use its six typed native handlers')
    print('PASS: original question-block/Power Flower profiles and six typed flower handlers')

    base62,rom62=overlay(62)
    koopa_states=((0x0211db48,0x0211a9c4),(0x0211db30,0x0211a740),
                  (0x0211db58,0x0211a1f4),(0x0211db50,0x0211a168),
                  (0x0211db40,0x0211a0f0),(0x0211db38,0x02119be0))
    koopa_targets=[]
    for record,guest_target in koopa_states:
        if struct.unpack_from('<II',rom62,record-base62)!=(guest_target,0):
            raise ValueError('Original Koopa state record changed')
        matches={address for name,address in symbols.items()
                 if name.startswith(f'?func_ov062_{guest_target:08x}@daRNk_c@@')}
        if len(matches)!=1:raise ValueError('Missing/divergent native Koopa state')
        koopa_targets.append(matches.pop())
    if struct.unpack('<6I',pe_bytes(args.exe,named('data_ov062_0211e0a4'),24))!=tuple(koopa_targets):
        raise ValueError('Koopa state table does not bind to the six original handlers')

    switch_methods=('020ba3fc','020ba3a8','020ba4c0','020ba2d0',
                    '020ba2ac','020ba1ac','020ba4c0','020ba0f8','020ba4c0','020ba0bc')
    targets=[]
    for method in switch_methods:
        prefix=f'?func_ov002_{method}@daObjSwitch_c@@'
        matches={address for name,address in symbols.items() if name.startswith(prefix)}
        if len(matches)!=1:raise ValueError('Missing/divergent floor-switch state method '+method)
        targets.append(matches.pop())
    if struct.unpack('<10I',pe_bytes(args.exe,named('data_ov002_0210e00c'),40))!=tuple(targets):
        raise ValueError('Floor switch state pairs do not bind to ten native member pointers')
    base2,rom2=overlay(2)
    for address in (0x0210d854,0x0210d894):
        # Each selected CLPS block ends at the next32-byte symbol boundary.
        if pe_bytes(args.exe,named(f'data_ov002_{address:08x}'),32)!=rom2[address-base2:address-base2+32]:
            raise ValueError('Floor switch collision-material bytes differ from original')

    # Data-only ov040 has no .text; use its actual first load section.
    hs_sections=(ROOT / 'config/arm9/overlays/ov040/delinks.txt').read_text()
    hs_base=min(int(x,16) for x in re.findall(r'^\s*\.\S+\s+start:0x([0-9a-fA-F]+)',hs_sections,re.M))
    hs_bytes=(ROOT / 'extracted/overlays/overlay_0040.bin').read_bytes()
    hs_surface=hs_bytes[0x02111244-hs_base:0x02111254-hs_base]
    if hs_surface[:8]!=struct.pack('<4sHH',b'CLPS',8,1):
        raise ValueError('Unexpected HS lift collision surface header')
    if pe_bytes(args.exe,named('data_ov040_02111244'),16)!=hs_surface:
        raise ValueError('HS lift collision properties differ from original scene')
    base64,rom64=overlay(64)
    # Complete movement paths and collision materials, rather than only their
    # first named coordinate/word. Interior labels must not truncate a table.
    for number,address,size in (
            (91,0x02134cdc,360),(91,0x021344e8,12),
            (91,0x02134bac,12),(91,0x02134bd0,12),
            (91,0x02134bb8,12),(91,0x02134ba0,12),
            (95,0x02136f58,16),(14,0x02114578,32),
            (14,0x02114598,32),(2,0x0210d834,32),(2,0x0210d974,32),(26,0x02113a9c,12),
            (26,0x02112f74,16),(24,0x021129f0,16)):
        base,rom=overlay(number)
        name=f'data_ov{number:03d}_{address:08x}'
        if pe_bytes(args.exe,named(name),size)!=rom[address-base:address-base+size]:
            raise ValueError('Battlefield platform data differs from original: '+name)
    if pe_bytes(args.exe,named('data_ov064_0211bb2c'),32)!=rom64[0x0211bb2c-base64:0x0211bb4c-base64]:
        raise ValueError('Lava bridge collision properties differ from original')
    if pe_bytes(args.exe,named('data_ov064_0211bacc'),32)!=rom64[0x0211bacc-base64:0x0211bacc-base64+32]:
        raise ValueError('Lethal Lava Land seesaw collision properties differ from original')
    base100,rom100=overlay(100)
    if pe_bytes(args.exe,named('data_ov100_02148390'),24)!=rom100[0x02148390-base100:0x02148390-base100+24]:
        raise ValueError('Star Gate thresholds/save flags/message table differs from original')

    # Native Toad's member-function pointers are four bytes on MSVC x86;
    # its two rows are12bytes each, not the original ARM20byte layout.
    toad_states=[]
    for state in ('Idle','Talk'):
        for phase in ('Init','Main'):
            prefix=f'?St_{state}_{phase}@daKinopio_c@@'
            matches={address for name,address in symbols.items() if name.startswith(prefix)}
            if len(matches)!=1:raise ValueError('Missing/divergent native Toad callback '+prefix)
            toad_states.append(matches.pop())
        toad_states.append(0)
    if struct.unpack('<6I',pe_bytes(args.exe,named('data_ov085_0212fe88'),24))!=tuple(toad_states):
        raise ValueError('Toad state table does not bind to native methods')
    base85,rom85=overlay(85)
    requirements=rom85[0x0212f27c-base85:0x0212f27c-base85+3]
    if requirements!=bytes((20,40,60)) or pe_bytes(args.exe,named('data_ov085_0212f27c'),3)!=requirements:
        raise ValueError('Native Toad Star requirements differ from original 20/40/60 thresholds')

    from chomp_host import CALLBACKS
    for descriptor,target in CALLBACKS:
        native=struct.unpack('<II',pe_bytes(args.exe,named(f'data_ov014_{descriptor:08x}'),8))
        if native != (named(f'pc_chomp_{target:08x}'),0):
            raise ValueError('Chain Chomp native callback target/adjustment mismatch')
    from buddy_host import inventory as buddy_inventory
    base98, rom98 = overlay(98)
    if pe_bytes(args.exe, named('data_ov098_0213bf90'), 10) != rom98[0x0213bf90-base98:0x0213bf90-base98+10]:
        raise ValueError('Water-bomb fragment angle table is not five complete original entries')
    from cannon_host import inventory as cannon_inventory
    for table,bomb in (('data_ov098_0213c8fc',False),('data_ov098_0213c930',True)):
        targets=cannon_inventory(ROOT,bomb)
        actual=struct.unpack('<'+str(len(targets)*2)+'I',pe_bytes(args.exe,named(table),len(targets)*8))
        expected=tuple(word for target in targets for word in (named(f'pc_cannon_{target:08x}'),0))
        if actual!=expected:raise ValueError('Cannon callback target/stride mismatch: '+table)
    buddy_targets=buddy_inventory(ROOT)
    buddy_callbacks=struct.unpack('<12I',pe_bytes(args.exe,named('data_ov084_02130dc4'),48))
    expected=tuple(value for target in buddy_targets for value in (named(f'pc_buddy_{target:08x}'),0))
    if buddy_callbacks!=expected:raise ValueError('Buddy callback stride or native target mismatch')
    for handle in ('data_ov084_02130da4','data_ov084_02130d9c','data_ov002_0210e12c','data_ov002_0210e124'):
        named(handle)

    from rabbit_host import inventory
    rabbit_bindings,key_bindings=inventory(ROOT)
    rabbit_source=(ROOT/'src/actors/daMip_c.cpp').read_text()
    for record,entry,execute in re.findall(r'MipStatePair (data_ov085_[\da-f]+) = \{(data_ov085_[\da-f]+), (data_ov085_[\da-f]+)\};',rabbit_source):
        actual=struct.unpack('<4I',pe_bytes(args.exe,named(record),16))
        expected=(named('pc_mip_'+rabbit_bindings[entry]),0,named('pc_mip_'+rabbit_bindings[execute]),0)
        if actual!=expected:raise ValueError('Rabbit state has a non-native callback: '+record)
    for record,entry,execute in (('data_ov085_0213071c','data_ov085_02130184','data_ov085_0213018c'),('data_ov085_0213072c','data_ov085_0213017c','data_ov085_02130174')):
        if struct.unpack('<2I',pe_bytes(args.exe,named(record),8))!=(named(key_bindings[entry]),named(key_bindings[execute])):
            raise ValueError('Rabbit key state has a non-native callback: '+record)
    for address in (0x021305d8,0x021305e0,0x021305b8,0x021305d0,0x021305b0,0x021305c8,0x021305c0):
        named(f'data_ov085_{address:08x}')

    base, map_rom = overlay(2)
    lakitu_bindings, lakitu_pairs = callback_bindings(ROOT)
    for record, init, main in lakitu_pairs:
        actual = struct.unpack('<II', pe_bytes(args.exe, named(record), 8))
        expected = []
        for constant in (init, main):
            method = lakitu_bindings[constant][0]
            native_name = f'?{method}@daC_Jugem_c@@QAEHXZ'
            if native_name not in symbols:
                raise ValueError(f'Lakitu method {method}: missing native symbol')
            expected.append(symbols[native_name])
        if actual != tuple(expected):
            raise ValueError(f'Lakitu state {record}: callback pair does not match the ROM/native methods')
    for address in (0x0213074c, 0x02130744, 0x0213073c):
        named(f'data_ov085_{address:08x}')
    arm9 = (ROOT / 'extracted/arm9_dec.bin').read_bytes()
    touch_base=named('gTouchHeld')
    for name,offset in (('gTouchEdge',1),('gTouchX',2),('gTouchY',3),('pc_touch_state_end',16)):
        if named(name)!=touch_base+offset:
            raise ValueError('Native touch labels do not share the four original byte records: '+name)
    input_base = named('data_020a0e58')
    raw_base=named('data_020a1040')
    for suffix,offset in (('1044',4),('1046',6),('1048',8),('104c',12),('104e',14),('1050',16),('1052',18)):
        if named('data_020a'+suffix)!=raw_base+offset:raise ValueError('raw input interior label diverged: '+suffix)
    if named('pc_raw_input_end')!=raw_base+0x24:raise ValueError('raw input record extent')
    history_base=named('data_020a1154')
    for suffix,offset in (('1160',12),('1162',14),('1164',16),('1166',18),('1178',36),('117c',40),('11a0',76),('11c4',112)):
        if named('data_020a'+suffix)!=history_base+offset:raise ValueError('input history interior label diverged: '+suffix)
    if named('pc_input_history_end')!=history_base+4*0x24:raise ValueError('four input history record extents')
    if named('data_020a0e5a') != input_base + 2 or named('pc_input_state_end') != input_base + 16:
        raise ValueError('Native held/pressed input labels do not share the complete four-player record')
    controller_base = named('data_0209f498')
    for address in (0x0209f49c,0x0209f49e,0x0209f4a0,0x0209f4a2,0x0209f4a4,
                    0x0209f4a6,0x0209f4a8,0x0209f4a9,0x0209f4ab,0x0209f4ac,0x0209f4ae):
        if named(f'data_{address:08x}') != controller_base+address-0x0209f498:
            raise ValueError(f'Processed controller field {address:08x} is not canonical')
    if named('pc_controller_state_end') != controller_base+4*24:
        raise ValueError('Processed controller block does not contain all four records')
    oam_base = named('data_0209e674')
    for name, offset in (('data_0209e67c', 8), ('data_0209e694', 32), ('data_0209ea74', 0x400)):
        if named(name) != oam_base + offset:
            raise ValueError(f'Native OAM interior label {name} is not canonical')
    camera_states, camera_modes = owned_names(ROOT)
    camera_base = named('data_0209b008')
    for record, slots in camera_states.items():
        address = named(record)
        if address - camera_base != int(record[5:], 16) - 0x0209b008:
            raise ValueError(f'Camera state {record}: record stride differs from original')
        actual = struct.unpack('<4I', pe_bytes(args.exe, address, 16))
        expected = []
        for slot in range(2):
            worker = slots[slot]
            # void workers use typed adapters; every other callback is a
            # native cdecl worker with one 32-bit camera address argument.
            target = ('pc_camera_' + worker if worker in
                      {'func_0200987c', 'func_020094c0', 'func_02005000'} else worker)
            expected += [named(target), 0]
            named(worker)
        if actual != tuple(expected):
            raise ValueError(f'Camera state {record}: wrong native callback or adjustment')
    mode_base = named(f'data_{MODE_START:08x}')
    for name, guest in camera_modes.items():
        if named(name) - mode_base != guest - MODE_START:
            raise ValueError(f'Camera mode {name}: interior address lost')
    if pe_bytes(args.exe, mode_base, MODE_END - MODE_START) != arm9[
            MODE_START - 0x02004000:MODE_END - 0x02004000]:
        raise ValueError('Camera mode table differs from the original 34 complete records')
    control_maps = struct.unpack_from('<3I', arm9, 0x0209214c - 0x02004000)
    native_maps = struct.unpack('<3I', pe_bytes(args.exe, named('data_0209214c'), 12))
    for guest, native in zip(control_maps, native_maps):
        if native != named(f'data_{guest:08x}'):
            raise ValueError('Control mode mapping still contains a DS pointer')
        if pe_bytes(args.exe, native, 32) != arm9[guest - 0x02004000:guest - 0x02004000 + 32]:
            raise ValueError('Control mode key map differs from the original 16 halfwords')
    for address in (0x020ff060, 0x020ff06c):
        original = struct.unpack_from('<3I', map_rom, address - base)
        native = struct.unpack('<3I', pe_bytes(args.exe, named(f'data_ov002_{address:08x}'), 12))
        expected = tuple(named(f'data_ov002_{target:08x}') for target in original)
        if native != expected:
            raise ValueError(f'Coin resource table {address:08x}: handles are not canonical native objects')
    tongue_rom = struct.unpack_from('<2I', map_rom, 0x0210a084 - base)
    tongue_native = struct.unpack('<2I', pe_bytes(args.exe, named('data_ov002_0210a084'), 8))
    if tongue_rom != (0x0210e6c0, 0x0210eb98):
        raise ValueError('Yoshi animation handle manifest changed')
    if tongue_native != tuple(named(f'data_ov002_{target:08x}') for target in tongue_rom):
        raise ValueError('Yoshi tongue/retract pointers are not canonical native handles')
    # Player's character-specific jump table is populated by the ov002
    # initializer from four distinct descriptors, not one contiguous range.
    for descriptor, target in ((0x02109f0c, 0x020e200c),
                               (0x0210a47c, 0x020e1e70),
                               (0x0210a10c, 0x020e200c),
                               (0x0210a45c, 0x020e1c20)):
        actual = struct.unpack_from('<II', map_rom, descriptor - base)
        if actual != (target, 0):
            raise ValueError(f'Player jump descriptor {descriptor:08x}: target/adjustment changed')
        named(f'func_ov002_{target:08x}')
    named('pc_player_jump_callback')
    sequence_rom = map_rom[0x0210a7a0 - base:0x0210a7e8 - base]
    sequence_native = pe_bytes(args.exe, named('data_ov002_0210a7a0'), 18 * 4)
    available = records(ROOT)
    for guest, native in zip(struct.unpack('<18I', sequence_rom),
                             struct.unpack('<18I', sequence_native)):
        matches = [row for row in available
                   if row['module'] == 'ov002' and row['address'] == guest]
        if len(matches) != 1 or native == guest:
            raise ValueError(f'Player animation sequence {guest:08x}: missing native target')
        expected = source_bytes(ROOT, matches[0])
        if pe_bytes(args.exe, native, len(expected), allow_zero_tail=True) != expected:
            raise ValueError(f'Player animation sequence {guest:08x}: list bytes differ')
    for table_address, count in ((0x0210be1c, 4), (0x0210b998, 4), (0x0210c3e0, 2),
                                 (0x0210b6a8, 2), (0x0210b97c, 3), (0x0210b988, 4), (0x0210bba0, 10)):
        original = map_rom[table_address - base:table_address - base + count * 4]
        compiled = pe_bytes(args.exe, named(f'data_ov002_{table_address:08x}'), count * 4)
        for guest, native in zip(struct.unpack(f'<{count}I', original), struct.unpack(f'<{count}I', compiled)):
            matches = [row for row in available
                       if row['module'] == 'ov002' and row['address'] == guest]
            if len(matches) != 1 or native == guest:
                raise ValueError(f'DEMO sprite {guest:08x}: missing native target')
            expected = source_bytes(ROOT, matches[0])
            if pe_bytes(args.exe, native, len(expected)) != expected:
                raise ValueError(f'DEMO sprite or layout {guest:08x}: original bytes differ')
    preload_row = next(row for row in available if row['name'] == 'data_020756f0')
    original = source_bytes(ROOT, preload_row)
    compiled = pe_bytes(args.exe, named('data_020756f0'), 12 * 4)
    if len(original) != 12 * 4:
        raise ValueError('Stage preload/release table extent changed')
    for guest, native in zip(struct.unpack('<12I', original), struct.unpack('<12I', compiled)):
        if native != named(f'data_ov002_{guest:08x}'):
            raise ValueError(f'Stage handle {guest:08x}: not bound to the initialized native object')
    stage_row = next(row for row in available if row['name'] == 'g_profile_STAGE')
    original = source_bytes(ROOT, stage_row)
    compiled = pe_bytes(args.exe, named('pc_stage_profile'), 8)
    if len(original) != 8 or compiled[4:] != original[4:]:
        raise ValueError('Stage native profile priorities differ from the original descriptor')
    if struct.unpack_from('<I', compiled)[0] != named('dScStage_c_classInit'):
        raise ValueError('Stage native profile has no native factory')
    star_select_row = next(row for row in available if row['name'] == 'g_profile_STAR_SELECT')
    original_select = source_bytes(ROOT, star_select_row)
    native_select = pe_bytes(args.exe, named('pc_star_select_profile'), 8)
    if native_select[4:] != original_select[4:8]:
        raise ValueError('Star selection priorities differ from the original descriptor')
    if struct.unpack_from('<I', native_select)[0] != named('dScStarSel_c_classInit'):
        raise ValueError('Star selection profile lacks its native factory')
    map_profile = pe_bytes(args.exe, named('pc_map_profile'), 8)
    if struct.unpack_from('<I', map_profile)[0] != named('dMap_c_classInit'):
        raise ValueError('MAP factory does not point at the native constructor')
    if map_profile[4:] != map_rom[0x0210c160 - base + 4:0x0210c160 - base + 8]:
        raise ValueError('MAP priorities differ from the original eight-byte profile')

    base, rom = overlay(100)
    raw_variants = rom[0x02148204 - base:0x02148334 - base]
    if pe_bytes(args.exe, named('data_ov100_02148204'), len(raw_variants)) != raw_variants:
        raise ValueError('DOOR variant table extent or metadata differs from the local ROM')
    for offset in range(0, len(raw_variants), 16):
        for pointer in struct.unpack_from('<II', raw_variants, offset):
            if pointer:
                named(f'data_ov100_{pointer:08x}')

    key_base, key_rom = overlay(89)
    for guest in (0x02132894, 0x021328b4):
        raw = key_rom[guest - key_base:guest - key_base + 32]
        if pe_bytes(args.exe, named(f'data_ov089_{guest:08x}'), 32) != raw:
            raise ValueError('key-resource table differs from the original relocation input')
    for line in (ROOT / 'config/arm9/overlays/ov089/relocs.txt').read_text().splitlines():
        match = re.match(r'from:0x([\da-f]+) kind:load to:0x([\da-f]+) module:overlay\((\d+)\)', line)
        if match and 0x02132894 <= int(match[1], 16) < 0x021328d4:
            named(f'data_ov{int(match[3]):03d}_{int(match[2], 16):08x}')

    # State records are built by overlay initialization. Check each native
    # callback against its original two-word method descriptor independently.
    states = {
        0x021488b4: (0, 0x0214813c), 0x021488c4: (0x021480dc, 0x021480e4),
        0x021488d4: (0x021480f4, 0x021480ec), 0x021488e4: (0x0214810c, 0x021480fc),
        0x021488f4: (0x0214811c, 0x02148104), 0x02148904: (0x02148124, 0x0214812c),
        0x02148914: (0x02148144, 0x021480d4), 0x02148924: (0, 0x02148134),
        0x021488a4: (0, 0x02148114),
    }
    for address, descriptors in states.items():
        actual = struct.unpack('<4I', pe_bytes(args.exe, named(f'data_ov100_{address:08x}'), 16))
        expected = []
        for descriptor in descriptors:
            if not descriptor:
                expected += [0, 0]
                continue
            method, adjustment = struct.unpack_from('<II', rom, descriptor - base)
            if adjustment:
                raise ValueError(f'unsupported DOOR this-adjustment at {descriptor:08x}')
            expected += [named(f'pc_door_{method:08x}'), 0]
        if actual != tuple(expected):
            raise ValueError(f'DOOR state {address:08x}: incorrect callback or stride')

    chest_callbacks = struct.unpack('<6I', pe_bytes(args.exe, named('data_ov064_0211c98c'), 24))
    expected_chest_callbacks = tuple(named(f'pc_treasure_{kind}_{n}')
                                     for n in range(3) for kind in ('enter', 'update'))
    if chest_callbacks != expected_chest_callbacks:
        raise ValueError('treasure chest state pairs do not bind six native callbacks')
    print('PASS: treasure chest and air-bubble native profiles; all six original chest state workers bound')

    # Check the original embedded ring animation with only native pointer
    # relocation substituted. The original names/values remain byte-exact.
    if '_data_ov002_0210d6dc' in symbols:
        ring_meta=(ROOT/'config/arm9/overlays/ov002/delinks.txt').read_text()
        ring_base=int(re.search(r'\.text\s+start:0x([\da-f]+)',ring_meta)[1],16)
        ring_image=(ROOT/'extracted/overlays/overlay_0002.bin').read_bytes()
        for address,size,fields in (
            (0x0210d6dc,24,{4:0x02100360,8:0x0210035c,12:0x02100380,20:0x02100364}),
            (0x02100364,28,{4:0x0210d6d0})):
            expected=bytearray(ring_image[address-ring_base:address-ring_base+size])
            for offset,target in fields.items():
                struct.pack_into('<I',expected,offset,named(f'data_ov002_{target:08x}'))
            if pe_bytes(args.exe,named(f'data_ov002_{address:08x}'),size)!=expected:
                raise ValueError('Native embedded water-ring animation relocation mismatch')
        print('PASS: embedded water-ring BTA header/material entry retain original bytes with native pointers')

    pokey_base,pokey_rom=overlay(96)
    pokey_map=args.map.read_text().splitlines()
    for address in range(0x2137920,0x2137980,8):
        original,adjust=struct.unpack_from('<II',pokey_rom,address-pokey_base)
        call,native_adjust=struct.unpack('<II',pe_bytes(args.exe,named(f'data_ov096_{address:08x}'),8))
        if adjust or native_adjust or not call:
            raise ValueError('Pokey native callback record layout mismatch')
        matches=[line for line in pokey_map if re.search(r'\s'+f'{call:08x}'+r'\s',line)]
        if not any(owner_is(line,'daSanbo_c.cpp.obj') for line in matches):
            raise ValueError('Pokey callback does not belong to original native actor TU')
        if not (0x2135700<=original<0x2137700):
            raise ValueError('Pokey original callback outside reviewed code')
    print('PASS: both native Pokey profiles and all12 zero-adjust original callback wrappers verified')

    from onimasu_host import audit_native as audit_onimasu_native
    audit_onimasu_native(ROOT,args.exe,symbols,named,pe_bytes)

    # Tornado owns a compiler-constructed class and native lifecycle table;
    # its inline BTA lives in the existing relocated SSL course image.
    from tornado_host import audit_original as audit_tornado_original
    audit_tornado_original(ROOT)
    tornado_vtable = symbols.get('??_7daTor_c@@6B@')
    if not tornado_vtable:
        raise ValueError('Tornado compiler-owned native vtable missing')
    for slot, method in ((0,'InitResources'),(3,'CleanupResources'),(6,'Behavior'),(9,'Render')):
        address = symbols.get(f'?{method}@daTor_c@@UAEHXZ')
        actual = struct.unpack('<I',pe_bytes(args.exe,tornado_vtable+4*slot,4))[0]
        if not address or actual != address:
            raise ValueError('Tornado native lifecycle slot mismatch: '+method)
    for method in ('daTor_c_classInit','func_ov002_020de328','func_ov002_020de33c',
                   'func_02016aac','func_0204605c'):
        named(method)
    # On the 32-bit host each course descriptor is five words, a relocation
    # pointer, and a size_t. Require all BTA header/name fixups in level16.
    descriptor = pe_bytes(args.exe,named('pc_level_overlay_specs')+16*28,28)
    overlay_id,base,_,_,_,offsets,count = struct.unpack('<7I',descriptor)
    relocated = set(struct.unpack('<'+'I'*count,pe_bytes(args.exe,offsets,count*4)))
    if overlay_id != 24 or not all(address-base in relocated for address in
            (0x0211296c,0x02112970,0x02112974,0x0211297c,0x021118c0,0x021118dc)):
        raise ValueError('Tornado inline texture animation lacks native course relocations')
    print('PASS: native Tornado profile/lifecycle, original capture helpers and complete inline BTA relocation metadata')

    klepto_base,klepto_rom=overlay(62)
    # These five initializer blocks copy enter/update PMFs from file-backed
    # templates into the original BSS records. Read the real PC-relative
    # loads rather than treating uninitialized BSS bytes as callback data.
    def klepto_literal(at,register):
        instruction=struct.unpack_from('<I',klepto_rom,at-klepto_base)[0]
        if instruction&0xffff0000!=0xe59f0000 or (instruction>>12)&15!=register:
            raise ValueError('Klepto original initializer literal-load shape changed')
        return struct.unpack_from('<I',klepto_rom,at+8+(instruction&0xfff)-klepto_base)[0]

    for block,record,methods in (
            (0x0211d774,0x0211e15c,(0x0211c594,0x0211c2f4)),
            (0x0211d7a0,0x0211e17c,(0x0211c218,0x0211bd10)),
            (0x0211d7cc,0x0211e18c,(0x0211bc54,0x0211ba84)),
            (0x0211d7f8,0x0211e14c,(0x0211b930,0x0211b8d8)),
            (0x0211d824,0x0211e16c,(0x0211b880,0x0211b800))):
        if klepto_literal(block,2)!=record:
            raise ValueError('Klepto original state-record destination mismatch')
        for index,(load,register,method) in enumerate(((block+4,1,methods[0]),(block+8,0,methods[1]))):
            template=klepto_literal(load,register)
            original,adjust=struct.unpack_from('<II',klepto_rom,template-klepto_base)
            call,native_adjust=struct.unpack('<II',pe_bytes(args.exe,named(f'data_ov062_{record:08x}')+index*8,8))
            if original!=method or adjust or native_adjust or not call:
                raise ValueError('Klepto original/native two-word callback layout mismatch')
            matches=[line for line in pokey_map if re.search(r'\s'+f'{call:08x}'+r'\s',line)]
            if not any(owner_is(line,'daJango_c.cpp.obj') for line in matches):
                raise ValueError('Klepto callback does not belong to the original native actor TU')
    free_callback=struct.unpack('<II',pe_bytes(args.exe,named('data_ov062_0211dcd0'),8))
    if free_callback!=(named('func_ov062_0211ba84'),0):
        raise ValueError('Klepto SWOOP free callback is not bound to native code')
    allocation=struct.unpack_from('<I',klepto_rom,0x0211ce84-klepto_base)[0]
    rotate=((allocation>>8)&15)*2
    immediate=allocation&255
    immediate=((immediate>>rotate)|(immediate<<(32-rotate)))&0xffffffff if rotate else immediate
    if allocation&0xfffff000!=0xe3a00000 or immediate!=0x490:
        raise ValueError('Original Klepto factory allocation differs from the guarded native layout')
    print('PASS: original Klepto profile/factory/allocation and all10 zero-adjust native callbacks, including free SWOOP worker')

    scratch = named('data_020a0e68')
    next_object = min(address for address in symbols.values() if address > scratch)
    if next_object - scratch < 48:
        raise ValueError('shared Matrix4x3 allocation overlaps the next native object')
    print('PASS: original Toad 20/40/60 Star thresholds verified; 3 native message formatters verified; all 4 native held/pressed input pairs share original interior labels; '
          'all 4 processed-controller records share the original 24-byte layout and interior labels; '
          'all 4 touch records share their original held/edge/x/y byte lanes; '
          'paired OAM buffers retain +8/+32/+1024 reset labels; '
          'native profiles match ROM metadata/factories; 7 cannon/water-bomb callbacks, 5 fragment angles and shared raw/history input labels verified; '
          '3 Buddy state pairs and 4 shared handles verified; 8 rabbit state pairs and 2 key callback pairs verified; 11 Lakitu state '
          'pairs bind to 22 ROM-identified native methods; shared Lakitu handles '
          'have canonical storage; 19 camera state pairs bind to 38 native targets '
          'with original record strides; 34 camera mode records retain complete '
          'ROM bytes and interior labels; 3 control-mode maps have native pointers '
          'and ROM-matching key entries; 6 coin resource '
          'pointers bind to canonical native handles; 19 DOOR variants and '
          '9 native callback records verified; shared key-resource targets resolve; '
          'Matrix4x3 scratch has 48 bytes; 4 Player jump descriptors and '
          'their 3 native workers verified; 2 Yoshi tongue/retract handles verified; 18 animation-sequence pointers '
          'resolve to complete ROM-matching native lists; 2 camera warning icon '
          'pointers and 29 DEMO sprite and layout '
          'pointers resolve to ROM-matching OAM data; 12 stage preload/release '
          'pointers bind to canonical native handles; native STAR_SELECT profile matches ROM priorities and factory')


if __name__ == '__main__':
    main()



