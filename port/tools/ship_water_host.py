"""Bind the ship's original draining water resources to the native host."""
import re
import struct
from battlefield_platform_host import lazy_handles, observe


def transform(root, text):
    meta=(root/'config/arm9/overlays/ov017/delinks.txt').read_text()
    base=int(re.search(r'\.text\s+start:0x([\da-f]+)',meta)[1],16)
    image=(root/'extracted/overlays/overlay_0017.bin').read_bytes()
    assert struct.unpack_from('<IHHIiiii',image,0x02111bd4-base)==(
        0x02111480,62,186,0,0,0xa000,0,0)
    assert struct.unpack_from('<4sHH',image,0x02111a94-base)==(b'CLPS',8,1)
    relocs=(root/'config/arm9/overlays/ov017/relocs.txt').read_text()
    for source,target in ((0x02111a64,0x021114bc),(0x02111a68,0x021114b8),
                          (0x02111a6c,0x021114dc),(0x02111a74,0x021114c0)):
        assert struct.unpack_from('<I',image,source-base)[0]==target
        assert f'from:0x{source:08x} kind:load to:0x{target:08x} module:overlay(17)' in relocs
    text=lazy_handles(text,('KsWaterModelFilePtr','KsWaterClsnFileHandle'))
    for declaration in ('extern BTA_File      data_ov017_02111a60;',
                        'extern CLPS_Block    data_ov017_02111a94;'):
        assert text.count(declaration)==1
        text=text.replace(declaration,'')
    text=text.replace('data_ov017_02111a60','*animation')
    text=text.replace('&data_ov017_02111a94','surface')
    anchor='int daObjKsWater_c::InitResources()\n{'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+'''
    // Use the owning course's relocated inline animation and water surface.
    auto *animation=static_cast<BTA_File *>(pc_level_overlay_address(9,0x02111a60));
    auto *surface=static_cast<CLPS_Block *>(pc_level_overlay_address(9,0x02111a94));
    if(!animation || !surface)return 0;
    static const bool ready=[] {
        data_ov017_02111c88.Construct(0x689);
        data_ov017_02111c80.Construct(0x68a);
        return true;
    }();
    (void)ready;
''',1)
    text+='''
static_assert(sizeof(daObjKsWater_c)==0x340,"ship water allocation");
static_assert(offsetof(daObjKsWater_c,mTextureTransformer)==0x320 &&
              offsetof(daObjKsWater_c,mOriginalPosY)==0x334 &&
              offsetof(daObjKsWater_c,mChestsOpen)==0x338,"ship water fields");
'''
    return '#include <cstddef>\n#include "hal/level_overlay.h"\n'+observe(
        text,'daObjKsWater_c','original_y,chests_open,sound,animation_frame',
        ['mOriginalPosY','int(mChestsOpen)','mSoundID','int(mTextureTransformer.currFrame)'])
