"""Bind the castle trap collider to its owning course overlay."""
def transform(text):
    declaration = "extern CLPS_Block data_ov010_021122f8;"
    assert text.count(declaration) == 1
    text = text.replace(declaration, "")
    anchor = "int daObjC1_Trap_c::InitResources()\n{"
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + """
    auto *surface = static_cast<CLPS_Block *>(pc_level_overlay_address(2, 0x021122f8));
    if (!surface) return 0;
""", 1)
    assert text.count("&data_ov010_021122f8") == 1
    text = text.replace("&data_ov010_021122f8", "surface", 1)
    collision = "    if (projectedDistance < 0x10e000)\n        spawner->mTrapActive = 1;"
    assert text.count(collision) == 1
    text = text.replace(collision, """    if (projectedDistance < 0x10e000) {
        if (std::getenv(\"CODEX_CASTLE_NATIVE_TRACE\"))
            std::fprintf(stderr, \"[castle trap triggered] uid=%u player=%u distance=%d\\n\",
                unsigned(uniqueID), unsigned(other.uniqueID), projectedDistance);
        spawner->mTrapActive = 1;
    }""", 1)
    behavior = "int daObjC1_Trap_c::Behavior()\n{"
    assert text.count(behavior) == 1
    text = text.replace(behavior, behavior + r"""
    
    if (std::getenv("CODEX_CASTLE_NATIVE_TRACE") && ntr::rt_frame() % 120 < 2)
        std::fprintf(stderr, "[castle native trap] tick=%llu uid=%u area=%d spawner=%d state=%d active=%d\n",
            static_cast<unsigned long long>(ntr::rt_frame()), unsigned(uniqueID),
            int(mAreaId), int(mIsSpawner), int(mState), int(mTrapActive));
""", 1)
    return '#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n#include "hal/level_overlay.h"\n' + text
