"""Adapt the native rotating firebar's resources and collision layout."""
import struct


def transform(root, text):
    image = (root / 'extracted/overlays/overlay_0064.bin').read_bytes()
    base = 0x02115ee0
    assert struct.unpack_from('<IHHIiiii', image, 0x0211bdec-base) == (0x02118564,81,289,2,0x60000,0x380000,0x2000000,0)
    assert struct.unpack_from('<3I', image, 0x0211adbc-base) == (0x0211c790,0x0211c798,0x0211bdac)
    offset = 0x0211bdac-base
    magic, size, count = struct.unpack_from('<4sHH', image, offset)
    assert magic == b'CLPS' and size == 8 and 0 < count < 32
    surface = image[offset:offset+8+size*count]
    text = '#include "Particle__System.h"\n#include "ntr/rt.h"\n#include "hal/actor_render_probe.h"\n#include <cstdio>\n#include <cstdlib>\n' + text
    start = text.index('struct KomaUModelFilePtr')
    end = text.index('#pragma defer_codegen off', start)
    text = text[:start] + """struct KomaUModelFilePtr : SharedFilePtr { u32 words[2]; };
struct KomaUClsnFileHandle : SharedFilePtr { u32 words[2]; };

""" + text[end:]
    text = text.replace('void AddVec3(const Vector3 *a, const Vector3 *b, Vector3 *dst);', 'void Vec3_Add(Vector3 *dst, const Vector3 *a, const Vector3 *b);')
    text = text.replace('AddVec3(&out, (Vector3 *)&mPosX, &out);', 'Vec3_Add(&out, &out, (Vector3 *)&mPosX);')
    start = text.index('        /* Leftover: raw offsets')
    end = text.index('        if (id != 0)', start)
    text = text[:start] + '        cyl->pos = out;\n        id = cyl->otherOwner;\n' + text[end:]
    text = text.replace('    char *w;\n','').replace('    w = (char *)this;\n','')
    text = text.replace('        w += 0x3c;\n','').replace('        cyl = (dCcPos_c *)((char *)cyl + 0x3c);','        ++cyl;')
    old_burn = '                    ((Player *)actor)->Burn();'
    assert text.count(old_burn) == 1
    text = text.replace(old_burn, r"""                    {
                        const int accepted = ((Player *)actor)->Burn();
                        if (std::getenv("SM64DS_PC_LAVA_FIREBAR_TRACE"))
                            std::fprintf(stderr,"[native firebar hit] tick=%llu uid=%u player=%u accepted=%d\n",
                                static_cast<unsigned long long>(ntr::rt_frame()),uniqueID,actor->uniqueID,accepted);
                    }""")
    start = text.index('        mParticleID[0][i] =')
    end = text.index('        cyl->Clear();', start)
    text = text[:start] + '        if (data_0209ee74 && data_0209ee74->mManager) {\n' + text[start:end] + '        }\n' + text[end:]
    anchor = 's32 daObjFl_KomaU_c::Render()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + '\n    pc_render_probe::Scope probe(this,false,&mModel.mat4x3);')
    anchor = 's32 daObjFl_KomaU_c::Behavior()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + r"""
    if (std::getenv("SM64DS_PC_LAVA_FIREBAR_TRACE") && ntr::rt_frame()%10 < 2)
        std::fprintf(stderr,"[native firebar] tick=%llu uid=%u angle=%d mesh=%u x=%d y=%d z=%d\n",
            static_cast<unsigned long long>(ntr::rt_frame()),uniqueID,int(mAngleY),
            unsigned(mMeshCollider.IsEnabled()),mPosX,mPosY,mPosZ);""")
    anchor = 's32 daObjFl_KomaU_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + """
    static const bool ready = [] {
        data_ov064_0211c790.Construct(1527);
        data_ov064_0211c798.Construct(1528);
        data_ov064_0211adbc = {&data_ov064_0211c790, &data_ov064_0211c798,
            reinterpret_cast<CLPS_Block *>(pc_firebar_surface)};
        return true;
    }();
    (void)ready;
""")
    anchor = '// @symbol _ZN15daObjFl_KomaU_cD1Ev'
    assert text.count(anchor) == 1
    text = text.replace(anchor, """extern "C" KomaUModelFilePtr data_ov064_0211c790;
extern "C" KomaUClsnFileHandle data_ov064_0211c798;
alignas(4) static unsigned char pc_firebar_surface[] = {SURFACE};
""".replace('SURFACE', ','.join(str(v) for v in surface)) + anchor)
    start = text.index('KomaUModelFilePtr data_ov064_0211c790(1527);')
    return text[:start] + """
extern "C" {
KomaUModelFilePtr data_ov064_0211c790 = {};
KomaUClsnFileHandle data_ov064_0211c798 = {};
FileTable data_ov064_0211adbc = {};
}
static_assert(sizeof(daObjFl_KomaU_c) >= sizeof(dBgActor_c) + 16*sizeof(u32) + 8*sizeof(dCcPos_c), "native firebar storage");
"""
