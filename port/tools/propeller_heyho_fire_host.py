"""Adapt the recovered Fly Guy fireball state dispatch for the 32-bit PC host.

The retail overlay stores ARM member-function pointers in its state table.
Those words are not callable in a native executable, so the PC build keeps the
state identity and calls the recovered timer and collision handler directly.
"""
import re


def transform(text: str) -> str:
    table = re.compile(
        r"^HeyhoStateTable data_ov002_02111190\s*=\s*"
        r"\{\s*data_ov002_0210d600,\s*data_ov002_0210d5f8\s*\};$",
        re.M)
    text, count = table.subn(
        "HeyhoStateTable data_ov002_02111190 = {};", text, count=1)
    assert count == 1, "Fly Guy fireball state table changed"

    dispatch = re.compile(
        r"    State\* h = mCurrentState;\n"
        r".*?"
        r"    \}\n"
        r"(?=    \{\n        /\* Gravity)",
        re.S)
    text, count = dispatch.subn(
        "    if (mCurrentState == (State *)&data_ov002_02111190) {\n"
        "        (void)func_ov002_020fec94((void *)this);\n"
        "    }\n",
        text, count=1)
    assert count == 1, "Fly Guy fireball behavior dispatch changed"

    install = re.compile(
        r"    func_ov002_020fed2c\(\(C \*\)this, "
        r"\(PMF \*\)&data_ov002_02111190\);")
    text, count = install.subn(
        "    mCurrentState = (State *)&data_ov002_02111190;\n"
        "    (void)func_ov002_020fed18((char *)this);",
        text, count=1)
    assert count == 1, "Fly Guy fireball initial state changed"

    old_dust_decl = "extern void _ZN8dActor_c13SmallPoofDustEv(void *self);"
    assert text.count(old_dust_decl) == 1, "Fly Guy fireball dust declaration changed"
    text = text.replace(old_dust_decl, "")
    dust_call = re.compile(r"_ZN8dActor_c13SmallPoofDustEv\((self|c)\);")
    text, count = dust_call.subn(
        r"((dActor_c *)\1)->dActor_c::SmallPoofDust();", text)
    assert count == 2, "Fly Guy fireball dust calls changed"

    damage_call = '    _ZN6Player4HurtERK7Vector3j5Fix12IiEjjj(a, v, 1, 0xc000, 1, 0, 1);'
    assert text.count(damage_call) == 1, "Projectile damage call changed"
    text = text.replace(damage_call, '''    if (std::getenv("SM64DS_PC_PROJECTILE_HIT_TRACE")) {
        const auto *projectile = reinterpret_cast<const dActor_c *>(self);
        const auto *target = reinterpret_cast<const dActor_c *>(a);
        std::fprintf(stderr, "[native projectile hit] tick=%llu actor=%u uid=%u target=%u target_uid=%u\\n",
            static_cast<unsigned long long>(ntr::rt_frame()), unsigned(projectile->actorID),
            projectile->uniqueID, unsigned(target->actorID), target->uniqueID);
    }
''' + damage_call, 1)
    text = '#include <cstddef>\n#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n' + text
    text += '''
static_assert(offsetof(daPropeller_Heyho_Fire_c, mdCcAc_c) == 0x110,
              "native fireball collision field offset");
static_assert(offsetof(daPropeller_Heyho_Fire_c, mWithMeshClsn) == 0x144,
              "native fireball mesh collision field offset");
static_assert(offsetof(daPropeller_Heyho_Fire_c, mModel) == 0x300,
              "native fireball model field offset");
static_assert(offsetof(daPropeller_Heyho_Fire_c, mCurrentState) == 0x350,
              "native fireball state field offset");
static_assert(offsetof(daPropeller_Heyho_Fire_c, unk_358) == 0x358,
              "native fireball flags field offset");
'''
    return text
