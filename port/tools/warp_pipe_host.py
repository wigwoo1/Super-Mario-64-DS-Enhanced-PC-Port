"""Bind native warp pipe, fortress tower, bay rock and pillar-base resources."""

import re
import struct

from battlefield_platform_host import lazy_handles, observe


def transform(root, text):
    overlay = root / "config/arm9/overlays/ov102/delinks.txt"
    base = int(re.search(r"\.text\s+start:0x([\da-f]+)", overlay.read_text())[1], 16)
    rom = (root / "extracted/overlays/overlay_0102.bin").read_bytes()
    profile = struct.unpack_from("<IHHIiiii", rom, 0x0214E134 - base)
    assert profile == (0x02148EFC, 298, 187, 2, 0, 0x200000, 0x1000000, 0)
    resources = struct.unpack_from("<III", rom, 0x0214E188 + 3 * 12 - base)
    assert resources == (0x0214E718, 0x0214E6F8, 0x0210D814)
    tower_profile = struct.unpack_from("<IHHIiiii", rom, 0x0214E118 - base)
    assert tower_profile == (0x02148F2C, 49, 202, 0, 0x300000, 0x800000, 0x1000000, 0)
    tower_resources = struct.unpack_from("<III", rom, 0x0214E188 + 2 * 12 - base)
    assert tower_resources == (0x0214E700, 0x0214E6E0, 0x021136F4)
    fortress = (root / "extracted/overlays/overlay_0015.bin").read_bytes()
    assert struct.unpack_from("<4sHH", fortress, 0x021136F4 - 0x021111A0) == (b"CLPS", 8, 1)

    rock_profile = struct.unpack_from("<IHHIiiii", rom, 0x0214E0E0 - base)
    assert rock_profile == (0x02148F8C, 61, 185, 2, 0, 0x500000, 0x2000000, 0)
    assert struct.unpack_from("<III", rom, 0x0214E188 - base) == (0x0214E710, 0x0214E738, 0x02113CCC)
    bay = (root / "extracted/overlays/overlay_0016.bin").read_bytes()
    bay_meta = (root / "config/arm9/overlays/ov016/delinks.txt").read_text()
    bay_base = int(re.search(r"\.text\s+start:0x([\da-f]+)", bay_meta)[1], 16)
    magic, stride, count = struct.unpack_from("<4sHH", bay, 0x02113CCC - bay_base)
    assert magic == b"CLPS" and stride == 8 and count > 0

    assert struct.unpack_from("<IHHIiiii", rom, 0x0214E0FC - base) == (0x02148F5C, 59, 183, 2, 0, 0x200000, 0x2000000, 0)
    assert struct.unpack_from("<IHHIiiii", rom, 0x0214E150 - base) == (0x02148ECC, 340, 340, 0, 0x60000, 0x300000, 0x1000000, 0)
    assert struct.unpack_from("<IHHIiiii", rom, 0x0214E16C - base) == (0x02148E9C, 341, 341, 0, 0x60000, 0x300000, 0x1000000, 0)
    assert struct.unpack_from("<III", rom, 0x0214E188 + 4 * 12 - base) == (0x0214E730, 0x0214E708, 0x02112C18)
    assert struct.unpack_from("<III", rom, 0x0214E188 + 5 * 12 - base) == (0x0214E720, 0x0214E728, 0x02112C58)
    assert struct.unpack_from("<III", rom, 0x0214E188 + 12 - base) == (0x0214E6E8, 0x0214E6F0, 0x02113CEC)
    assert struct.unpack_from("<4sHH", bay, 0x02113CEC - bay_base)[:2] == (b"CLPS", 8)
    text = lazy_handles(text, ("SimpleBgModelFilePtr", "SimpleBgClsnFilePtr"))
    old = "extern FileRow data_ov102_0214e188[];\nextern FileRow data_ov102_0214e18c[];"
    assert text.count(old) == 1
    text = text.replace(old, "extern unsigned char data_ov002_0210d814[];")
    # The canonical handles live below the methods in retail order.
    anchor = "int daObjSimpleBg_c::CleanupResources()"
    text = text.replace(anchor, "extern SimpleBgModelFilePtr data_ov102_0214e718;\n"
                        "extern SimpleBgClsnFilePtr data_ov102_0214e6f8;\n"
                        "extern SimpleBgModelFilePtr data_ov102_0214e700;\n"
                        "extern SimpleBgClsnFilePtr data_ov102_0214e6e0;\n"
                        "extern SimpleBgModelFilePtr data_ov102_0214e710;\n"
                        "extern SimpleBgClsnFilePtr data_ov102_0214e738;\n"
                        "extern SimpleBgModelFilePtr data_ov102_0214e6e8;\n"
                        "extern SimpleBgClsnFilePtr data_ov102_0214e6f0;\n"
                        "extern SimpleBgModelFilePtr data_ov102_0214e730, data_ov102_0214e720;\n"
                        "extern SimpleBgClsnFilePtr data_ov102_0214e708, data_ov102_0214e728;\n\n" + anchor, 1)
    for column, pipe, tower, rock, pillar_base, count in (("188", "718", "700", "710", "6e8", 2), ("18c", "6f8", "6e0", "738", "6f0", 3)):
        field = rf"data_ov102_0214e{column}\[(?:idx|mVariant)\]\.file"
        extra = ("730", "720") if column == "188" else ("708", "728")
        handle = f"(mVariant == 0 ? &data_ov102_0214e{rock} : mVariant == 1 ? &data_ov102_0214e{pillar_base} : mVariant == 2 ? &data_ov102_0214e{tower} : mVariant == 4 ? &data_ov102_0214e{extra[0]} : mVariant == 5 ? &data_ov102_0214e{extra[1]} : &data_ov102_0214e{pipe})"
        text, replacements = re.subn(field, handle, text)
        assert replacements == count
    old = "((ClpsRow *)data_ov102_0214e190)[idx].block"
    assert text.count(old) == 2
    text = text.replace(old, "surface")
    anchor = "int daObjSimpleBg_c::InitResources()\n{"
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + """
    assert(actorID == 49 || actorID == 59 || actorID == 61 || actorID == 298 || actorID == 340 || actorID == 341);
    auto *surface = reinterpret_cast<CLPS_Block *>(data_ov002_0210d814);
    if (actorID == 61) {
        surface = static_cast<CLPS_Block *>(pc_level_overlay_address(8, 0x02113ccc));
        if (!surface) return 0;
        static const bool ready = [] {
            data_ov102_0214e710.Construct(0x643);
            data_ov102_0214e738.Construct(0x644);
            return true;
        }();
        (void)ready;
    } else if (actorID == 59) {
        surface = static_cast<CLPS_Block *>(pc_level_overlay_address(8, 0x02113cec));
        if (!surface) return 0;
        static const bool ready = [] {
            data_ov102_0214e6e8.Construct(0x63f);
            data_ov102_0214e6f0.Construct(0x640);
            return true;
        }();
        (void)ready;
    } else if (actorID == 340 || actorID == 341) {
        surface = static_cast<CLPS_Block *>(pc_level_overlay_address(1, actorID == 340 ? 0x02112c18 : 0x02112c58));
        if (!surface) return 0;
        static const bool ready = [] {
            data_ov102_0214e730.Construct(0x68b);
            data_ov102_0214e708.Construct(0x68c);
            data_ov102_0214e720.Construct(0x68f);
            data_ov102_0214e728.Construct(0x690);
            return true;
        }();
        (void)ready;
    } else if (actorID == 49) {
        surface = static_cast<CLPS_Block *>(pc_level_overlay_address(7, 0x021136f4));
        if (!surface) return 0;
        static const bool ready = [] {
            data_ov102_0214e700.Construct(0x59d);
            data_ov102_0214e6e0.Construct(0x59e);
            return true;
        }();
        (void)ready;
    } else {
        static const bool ready = [] {
            data_ov102_0214e718.Construct(0x461);
            data_ov102_0214e6f8.Construct(0x462);
            return true;
        }();
        (void)ready;
    }
""", 1)
    return '#include "hal/level_overlay.h"\n' + observe(
        text, "daObjSimpleBg_c", "variant", ["int(mVariant)"])
