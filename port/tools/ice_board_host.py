"""Native resource startup and observation for CCM's original ice sheet.

The recovered actor supplies its original collision and Wario/mega-hit rules.
Only resource-handle startup and optional read-only diagnostics are adapted.
"""
import hashlib
import re
import struct

from battlefield_platform_host import lazy_handles


SOURCE = 'src/game/actors/d_a_obj_ice_board.cpp'
HEADER = 'include/daObjIceBoard_c.h'
SOURCE_SHA256 = '2d386bade393e76ae75daf0556431dbf1b8b57a6c24ed3c7cc54cd7c93c71806'
HEADER_SHA256 = 'cdf2cc348b5669a2ea52b2b734fe6877870a4fb9900bb7e93852cd1c12cb6ba7'
PROFILE_ADDRESS = 0x02113b10
PROFILE = (0x02112a44, 295, 168, 2, 0, 0x200000, 0x1000000, 0)
HANDLES = (('daObjIceBoard_c_ModelFile', 0x472),
           ('daObjIceBoard_c_ClsnFile', 0x473))
CLPS_ADDRESS = 0x0210d754
CLPS_SIZE = 16
CLPS_SHA256 = 'e94b3d84b982cf2fcaa07d64b6c49bc570f4c443c0f8667e333bc641742ef227'


def owned_names():
    # The recovered TU already defines both named file handles. The common
    # collision surface remains owned by the existing ov002 data closure.
    return []


def _overlay(root, number):
    metadata = (root / f'config/arm9/overlays/ov{number:03d}/delinks.txt').read_text()
    base = int(re.search(r'\.text\s+start:0x([\da-f]+)', metadata)[1], 16)
    return base, (root / f'extracted/overlays/overlay_{number:04d}.bin').read_bytes()


def verify_original(root):
    for path, expected in ((SOURCE, SOURCE_SHA256), (HEADER, HEADER_SHA256)):
        actual = hashlib.sha256((root / path).read_bytes()).hexdigest()
        if actual != expected:
            raise ValueError(f'Ice sheet original source changed: {path}: {actual}')
    base, image = _overlay(root, 18)
    actual = struct.unpack_from('<IHHIiiii', image, PROFILE_ADDRESS - base)
    if actual != PROFILE:
        raise ValueError(f'Ice sheet original profile changed: {actual}')
    base, image = _overlay(root, 2)
    actual = image[CLPS_ADDRESS - base:CLPS_ADDRESS - base + CLPS_SIZE]
    if hashlib.sha256(actual).hexdigest() != CLPS_SHA256:
        raise ValueError('Ice sheet shared CLPS changed')
    return PROFILE


def audit_native(root, args, named, pe_bytes):
    verify_original(root)
    actual = struct.unpack('<IHHIiiii', pe_bytes(args.exe, named('pc_ice_board_profile'), 28))
    expected = (named('daObjIceBoard_c_classInit'),) + PROFILE[1:]
    if actual != expected:
        raise ValueError(f'Ice sheet native profile changed: {actual}')
    for name, file_id in HANDLES:
        actual = struct.unpack('<2I', pe_bytes(args.exe, named(name), 8))
        if actual != (file_id, 0):
            raise ValueError(f'Ice sheet native handle changed: {name}: {actual}')
    base, image = _overlay(root, 2)
    original = image[CLPS_ADDRESS - base:CLPS_ADDRESS - base + CLPS_SIZE]
    actual = pe_bytes(args.exe, named('data_ov002_0210d754'), CLPS_SIZE)
    if actual != original:
        raise ValueError('Ice sheet native CLPS differs from the local original')
    print('PASS: original ice-sheet source/header, profile 295, two native resource IDs and shared CLPS')


def transform(root, text):
    verify_original(root)

    def replace(old, new):
        nonlocal text
        if text.count(old) != 1:
            raise ValueError('Ice sheet host anchor changed: ' + old[:120])
        text = text.replace(old, new, 1)

    # hostgen supplies these wrapper bodies. Defer Construct until the native
    # file system is ready, preserving the original two-word handle storage.
    text = lazy_handles(text, ('IceBoardModelFile', 'IceBoardCollisionFilePtr'))
    anchor = 'int daObjIceBoard_c::InitResources()\n{'
    replace(anchor, anchor + '''
    static const bool prepared = [] {
        daObjIceBoard_c_ModelFile.Construct(0x472);
        daObjIceBoard_c_ClsnFile.Construct(0x473);
        return true;
    }();
    (void)prepared;
''')
    replace('        &data_ov002_0210d754);\n    return 1;',
            '        &data_ov002_0210d754);\n    pc_ice_board_trace(this, "ready");\n    return 1;')
    replace('        mMeshCollider.Enable(this);\n    return 1;',
            '        mMeshCollider.Enable(this);\n    if (ntr::rt_frame() % 5 == 0) pc_ice_board_trace(this, "tick");\n    return 1;')
    replace('int daObjIceBoard_c::Render()\n{', '''int daObjIceBoard_c::Render()
{
    pc_render_probe::Scope probe(this, 0, &mModel.mat4x3);
    if (ntr::rt_frame() % 5 == 0) pc_ice_board_trace(this, "render");''')
    replace('    daObjIceBoard_c_ClsnFile.Release();\n    return 1;',
            '    daObjIceBoard_c_ClsnFile.Release();\n    pc_ice_board_trace(this, "cleanup");\n    return 1;')
    replace('void daObjIceBoard_c::OnGroundPounded(dActor_c &other)\n{', '''void daObjIceBoard_c::OnGroundPounded(dActor_c &other)
{
    pc_ice_board_trace(this, "ground-pound", &other);''')
    replace('void daObjIceBoard_c::Kill()\n{', '''void daObjIceBoard_c::Kill()
{
    pc_ice_board_trace(this, "kill");''')
    replace('void daObjIceBoard_c::OnHitByMegaChar(Player &player)\n{', '''void daObjIceBoard_c::OnHitByMegaChar(Player &player)
{
    pc_ice_board_trace(this, "mega-hit", &player);''')
    preamble = r'''#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include "daObjIceBoard_c.h"
#include "ntr/rt.h"
#include "hal/actor_render_probe.h"

static void pc_ice_board_trace(daObjIceBoard_c *actor, const char *event,
                               const dActor_c *other = nullptr)
{
    const char *path = std::getenv("SM64DS_PC_ICE_BOARD_TRACE");
    if (!path || !*path) return;
    static FILE *file = nullptr;
    if (!file) {
        file = std::fopen(path, "w");
        if (file) std::fputs("tick,event,uid,actor,x,y,z,collision,flags,other_uid,other_actor,other_param1\n", file);
    }
    if (!file) return;
    std::fprintf(file, "%llu,%s,%u,%u,%d,%d,%d,%u,%u,%u,%u,%u\n",
        static_cast<unsigned long long>(ntr::rt_frame()), event,
        unsigned(actor->uniqueID), unsigned(actor->actorID),
        int(actor->mPosX), int(actor->mPosY), int(actor->mPosZ),
        unsigned(actor->mMeshCollider.IsEnabled()), unsigned(actor->mFlags),
        other ? unsigned(other->uniqueID) : 0u,
        other ? unsigned(other->actorID) : 0u,
        other ? unsigned(other->param1) : 0u);
    std::fflush(file);
}

'''
    layout = '''
static_assert(sizeof(dBgActor_c) == 0x320 && sizeof(daObjIceBoard_c) == 0x320,
              "ice-sheet sole base and allocation layout");
static_assert(offsetof(daObjIceBoard_c, mModel) == 0xd4 &&
              offsetof(daObjIceBoard_c, mMeshCollider) == 0x124 &&
              offsetof(daObjIceBoard_c, mClsnMat) == 0x2ec,
              "ice-sheet inherited model and collision layout");
static_assert(sizeof(IceBoardModelFile) == 8 && sizeof(IceBoardCollisionFilePtr) == 8 &&
              offsetof(IceBoardModelFile, words) == 0 &&
              offsetof(IceBoardCollisionFilePtr, words) == 0,
              "ice-sheet native resource-handle layout");
'''
    return preamble + text + layout
