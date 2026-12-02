"""Native resources and read-only observation for Jolly Roger Bay pillars."""
import re
import struct
from battlefield_platform_host import lazy_handles, observe


def transform(root, text):
    meta = (root / 'config/arm9/overlays/ov016/delinks.txt').read_text()
    base = int(re.search(r'\.text\s+start:0x([\da-f]+)', meta)[1], 16)
    rom = (root / 'extracted/overlays/overlay_0016.bin').read_bytes()
    profile = struct.unpack_from('<IHHIiiii', rom, 0x02114adc - base)
    assert profile == (0x02112ec4, 58, 182, 0x02000002, 0x100000, 0x500000, 0x2000000, 0)
    magic, stride, count = struct.unpack_from('<4sHH', rom, 0x02113cac - base)
    assert magic == b'CLPS' and stride == 8 and count > 0
    text = lazy_handles(text, ('HasiraModelFile', 'HasiraCollisionFile'))
    anchor = 's32 daObjKi_Hasira_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + """
    auto *surface = pc_level_overlay_address(8, 0x02113cac);
    if (!surface) return 0;
    static const bool ready = [] {
        RockPillar_ModelFile.Construct(1597);
        RockPillar_ClsnFile.Construct(1598);
        return true;
    }();
    (void)ready;
""", 1)
    old = '&mMeshCollider, k, &mClsnMat, 0x199, mAngleY, data_ov016_02113cac);'
    assert text.count(old) == 1
    text = text.replace(old, '&mMeshCollider, k, &mClsnMat, 0x199, mAngleY, surface);')
    return '#include "hal/level_overlay.h"\n' + observe(text, 'daObjKi_Hasira_c',
        'state,turn_timer,fall_speed,fall_accel',
        ['int(mState)', 'int(mTurnTimer)', 'int(mFallSpeed)', 'int(mFallAccel)'], return_type='s32')
