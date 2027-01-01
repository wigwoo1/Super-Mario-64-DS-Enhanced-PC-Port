#!/usr/bin/env python3
"""Generate host storage for unresolved ROM data symbols in the boot closure.

File-backed ARM9/overlay bytes are copied from this checkout's extracted ROM;
BSS starts zeroed. The generated C++ and manifest stay in the build tree.
"""

from big_snowman_host import owned_names as snowman_owned_names
import json
import pathlib
import re
import struct
import sys
from penguin_host import owned_names as penguin_owned_names
from racing_penguin_host import owned_names as racer_owned_names
from game_over_host import pointer_table_specs as game_over_pointer_table_specs
from esp_host import POINTER_TABLES as esp_pointer_tables
from mg_sound_host import POINTER_TABLES as mg_sound_pointer_tables


SYMBOL = re.compile(r"^(\S+) kind:(?:data\([^)]*\)|bss) addr:0x([0-9a-fA-F]+)")
ERROR = re.compile(r"unresolved external symbol (.+?)(?: referenced in function|$)")
ARM_BASE = 0x02004000
ARM_BSS = 0x02094640
DTCM_BASE = 0x023C0000
DTCM_SIZE = 0x4000
FILE_BACKED_AFTER_BSS = ((0x020994D4, 0x02099CE4),
                         (0x02099E94, 0x02099E9C),
                         (0x02099EBC, 0x02099EC4),
                         (0x02099EC4, 0x02099ECC))

# These globals already have canonical C-linkage storage in the HAL. The
# production linker map showed C++ references landing in separate generated
# ROM/BSS copies. Bind every recovered spelling to the live HAL object.
HAL_OWNED_DATA = set(snowman_owned_names()) | set(penguin_owned_names()) | set(racer_owned_names()) | {
    "data_ov035_02112c78", "data_ov035_02112c68", "data_ov035_02112c70", "data_ov035_02112c60",
    "g_profile_CT_MECHA06", "g_profile_CT_MECHA07",
    "data_ov065_0211d35c",  # live gear/triangle resource pointers
    "g_profile_CT_MECHA01", "g_profile_CT_MECHA02",
    "data_ov065_0211c0a8",  # live rotating cube/prism submodels
    "data_ov071_02122f80", "data_ov071_02122f88", "data_ov071_02122fa8",
    "data_ov084_02130dfc", "data_ov084_02130e14", "data_ov084_02130e24",
    "data_ov084_02130e0c", "data_ov084_02130df4", "data_ov084_02130e04",
    "data_ov084_02130e1c", "data_ov084_021302f4", "data_ov084_02130e80",
    "data_ov002_0210d9b8",  # shared coin model cache also used by mushroom triggers
    "data_ov002_0210d9c8", "data_ov002_0210d9f8",  # Boo's carried blue/red coins use the live coin handles
    "g_profile_FL_LONDON", "data_ov022_02114580", "data_ov022_02114578",
    "g_profile_KINOPIO", "data_ov085_0212fe88", "data_ov085_02130480", "data_ov085_02130488", "data_ov085_02130490",
    "g_profile_SBIRD", "data_ov009_02113c20", "data_ov009_02113c28", "data_ov009_02113c48", "data_ov009_021138fc",
    "data_020a1040", "data_020a1044", "data_020a1046", "data_020a1048",
    "data_020a104c", "data_020a104e", "data_020a1050", "data_020a1052",
    "data_020a1154", "data_020a1160", "data_020a1162", "data_020a1164",
    "data_020a1166", "data_020a1178", "data_020a117c", "data_020a11a0", "data_020a11c4",
    "data_ov098_0213c8e8", "data_ov098_0213c91c",
    "data_ov098_0213c8fc", "data_ov098_0213c930",
    "data_ov084_02130da4", "data_ov084_02130d9c", "data_ov084_02130dc4",
    "data_ov002_0210e12c", "data_ov002_0210e124",
    "g_profile_WANWAN", "g_profile_PILE", "g_profile_WANWAN_SHUTTER",
    "data_ov014_02114968", "data_ov014_02114978", "data_ov014_02114980", "data_ov014_02114970",
    "data_ov014_021149c0", "data_ov014_021149b8", "data_ov091_02135654", "data_ov091_0213564c",
    "data_ov014_0211476c",
    "data_0209b3ec",  # shared camera/view matrix, also read by native paintings
    "data_02082214",  # sine table already has canonical romdata.c storage
    "data_02099fb4", "data_02099fbc",  # native particle draw/rotation callbacks
    "gTouchHeld", "gTouchEdge", "gTouchX", "gTouchY",
    "data_0209f61c",  # constructed native scene-wipe singleton
    "data_0209e674", "data_0209e67c", "data_0209e694", "data_0209ea74",
    "data_020a0e58", "data_020a0e5a", "data_020a0e5c", "data_020a0e5e",
    "data_0209f3c4",  # complete native minimap graphics callback/state
    "data_ov085_0213074c", "data_ov085_02130744", "data_ov085_0213073c",
    # DEMO handles and callback arrays have canonical storage in ov002_data.cpp.
    "data_ov002_02110b10",
    "data_ov002_02110b18",
    "data_ov002_02110b20",
    "data_ov002_02110b28",
    "data_ov002_02110b30",
    "data_ov002_02110b38",
    "data_ov002_02110b40",
    "data_ov002_02110b48",
    "data_ov002_02110b58",
    "data_ov002_02110b60",
    "data_ov002_02110b68",
    "data_ov002_02110b80",
    "data_ov002_02110b88",
    "data_ov002_02110b90",
    "data_ov002_02110ba0",
    "data_ov002_02110ba8",
    "data_ov002_02110bb0",
    "data_ov002_02110bb8",
    "data_ov002_02110bc0",
    "data_ov002_02110bd0",
    "data_ov002_02110bd8",
    "data_ov002_02110be0",
    "data_ov002_02110be8",
    "data_ov002_02110bf0",
    "data_ov002_02110bf8",
    "data_ov002_02110c00",
    "data_ov002_02110c08",
    "data_ov002_02110c10",
    "data_ov002_02110e4c",
    "data_ov002_02110ebc",
    "data_ov002_02110f34",
    "data_020758c8", "data_0208e378", "data_0209b45c", "data_0209b460",
    "data_0209b468", "data_0209caa0", "data_0209e650", "data_0209ee74",
    "data_0209ee90", "data_0209f20c", "data_0209f21c", "data_0209f220",
    "data_0209f294", "data_0209f2c4", "data_0209f2d8", "data_0209f2f8", "data_0209f318",
    "data_0209f394", "data_0209f40c", "data_0209f43c", "data_0209f5c0",
    "data_0209fc68", "data_020a0e5a", "data_020a0e68", "data_020a0ea0",
    "data_020a4bb8",
    "data_ov084_02130cc8", "data_ov084_02130cf8",
    "data_ov002_0210d9e8", "data_ov002_0210da08", "data_ov002_02110094",
    "data_ov002_0211013c", "data_ov002_02110244", "data_ov002_02110274",
    "data_ov002_0211028c", "data_ov002_02110364", "data_ov002_02110394",
    "data_ov002_02110574", "data_ov002_021105bc",
    "data_ov002_0211007c", "data_ov002_021103f4", "data_ov002_0211040c",
}

# These objects have real C++ definitions and resource constructors. Generated
# Native Chain Chomp descriptors contain host function pointers.
HAL_OWNED_DATA.update(f'data_ov014_{address:08x}' for address in (
    0x021146e0,0x021146b8,0x021146f0,0x021146c0,0x021146a8,0x021146a0,
    0x021146f8,0x021146b0,0x021146d8,0x021146c8,0x021146e8,0x021146d0))

# These objects have real C++ definitions and resource constructors. Generated
# C spellings must reference those objects rather than create empty handles.
NATIVE_CPP_DATA = {
    "data_ov002_02110944": "?data_ov002_02110944@@3UStarAnimationFileHandle@@A",
    "data_ov002_02110aa4": "?data_ov002_02110aa4@@3UOneUpLogoModelFile@@A",
    "data_ov006_02140330": "?data_ov006_02140330@@3UHeyhoAdapterModelFilePtr@@A",
    "data_ov006_02140338": "?data_ov006_02140338@@3UHeyhoAdapterAnimationFileHandle@@A",
}
for address in (0x021305d8,0x021305e0):
    name=f'data_ov085_{address:08x}'
    NATIVE_CPP_DATA[name]=f'?{name}@@3UDaMipModelFile@@A'
for address in (0x021305b8,0x021305d0,0x021305b0,0x021305c8,0x021305c0):
    name=f'data_ov085_{address:08x}'
    NATIVE_CPP_DATA[name]=f'?{name}@@3UDaMipAnimationFilePtr@@A'
for address in range(0x0213066c,0x021306ec,16):
    name=f'data_ov085_{address:08x}'
    NATIVE_CPP_DATA[name]=f'?{name}@@3UMipStatePair@@A'
# daKrb_c's resource declarations have C linkage and own the live handles.
HAL_OWNED_DATA.update(f'data_ov084_{address:08x}' for address in
                      range(0x02130cc0, 0x02130d08, 8))
# Canonical native reward resources/callbacks live in the recovered C++ TUs.
HAL_OWNED_DATA.update(f'data_ov002_{address:08x}' for address in (
    *range(0x02110924, 0x0211096c, 8), 0x021109d8,
    *range(0x0210de00, 0x0210de68, 8),
    *range(0x0210951c, 0x021095ac, 8),
    *range(0x0210df04, 0x0210df94, 16)))
HAL_OWNED_DATA.update(f'data_ov002_{address:08x}' for address in (
    0x0210dfd4, 0x0210dfc4, 0x0210dfcc, 0x0210dfbc, 0x0210e00c))

# Canonical boss handles and native callback records belong to its host TU.
HAL_OWNED_DATA.update(f'data_ov078_{address:08x}' for address in (
    *range(0x02126ee0,0x02126f48,8), *range(0x02126ffc,0x0212711c,16),
    0x0212711c))

# These halfword labels are interior views of one GX bank-state structure.
# MASM supplies real COFF labels at their original offsets in one allocation;
# independent C arrays would insert padding and separate aggregate/field uses.
HAL_OWNED_DATA.update(f'data_{address:08x}' for address in range(0x020a6088, 0x020a60a2, 2))

# Four processed-controller records share the retail stride of 24 bytes.
# Separate minimum-four-byte BSS arrays made mag overlap the pressed-key label.
HAL_OWNED_DATA.update(f'data_{address:08x}' for address in (
    0x0209f498,0x0209f49c,0x0209f49e,0x0209f4a0,0x0209f4a2,0x0209f4a4,
    0x0209f4a6,0x0209f4a8,0x0209f4a9,0x0209f4ab,0x0209f4ac,0x0209f4ae))


def message_text_callbacks(root: pathlib.Path):
    """The three original cdecl/no-argument message formatters."""
    arm = (root / 'extracted/arm9_dec.bin').read_bytes()
    targets = struct.unpack_from('<3I', arm, 0x0208ee80 - ARM_BASE)
    if targets != (0x0201aca4, 0x0201ab6c, 0x0201adac):
        raise ValueError('Message text callback manifest changed')
    return tuple(f'func_{target:08x}' for target in targets)


def module_records(path: pathlib.Path, module: str, segment_start: int, segment_end: int):
    rows = []
    if not path.is_file():
        return rows
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        match = SYMBOL.match(line)
        if match:
            name, address = match.groups()
            rows.append({"module": module, "name": name, "address": int(address, 16),
                         "segment_start": segment_start, "segment_end": segment_end})
    return rows


def records(root: pathlib.Path):
    result = module_records(root / "config/arm9/symbols.txt", "arm9",
                            ARM_BASE, 0x020A0000)
    for directory in sorted((root / "config/arm9/overlays").glob("ov[0-9][0-9][0-9]")):
        module = directory.name
        delinks = directory / "delinks.txt"
        text = delinks.read_text(encoding="utf-8", errors="replace") if delinks.is_file() else ""
        text_bounds = re.search(r"\.text\s+start:0x([0-9a-fA-F]+)", text)
        bss_bounds = re.findall(r"\.bss\s+start:0x([0-9a-fA-F]+)\s+end:0x([0-9a-fA-F]+)", text)
        start = int(text_bounds.group(1), 16) if text_bounds else 0x020AD660
        if module == "ov040" and not text_bounds:
            # This data-only course overlay starts with an empty .ctor section.
            # Its CLPS offsets must use that actual load base, not ARM9's base.
            bounds = re.findall(r"^\s*\.\S+\s+start:0x([0-9a-fA-F]+)", text, re.M)
            if not bounds:
                raise ValueError("HS course overlay has no load sections")
            start = min(int(value, 16) for value in bounds)
        end = int(bss_bounds[-1][1], 16) if bss_bounds else start
        result += module_records(directory / "symbols.txt", module, start, end)
    # The native IRQ handlers still access the DTCM check flags at +0x3ff8.
    # Allocate the entire region, including the interrupt-vector word at
    # +0x3ffc, so those writes cannot corrupt adjacent linked globals.
    result += module_records(root / "config/arm9/dtcm/symbols.txt", "dtcm",
                            DTCM_BASE, DTCM_BASE + DTCM_SIZE)
    for module in {row["module"] for row in result}:
        group = sorted((row for row in result if row["module"] == module),
                       key=lambda row: row["address"])
        for index, row in enumerate(group):
            following = next((item["address"] for item in group[index + 1:]
                              if item["address"] > row["address"]), row["segment_end"])
            row["size"] = max(4, min(following - row["address"], 0x100000))
            if module == "ov006" and row["address"] in (
                    0x021372f4, 0x0213734c, 0x021373a4, 0x021373fc, 0x02137454):
                # Localized Mario Slot label tables contain 22 pointers.
                # Some recovered labels name interior words.
                row["size"] = 22 * 4
            if module == "ov026" and row["address"] == 0x02113a9c:
                # Complete three-word offset; the +4 interior label is not an extent.
                row["size"] = 12
            if module == "ov025" and row["address"] in (0x02112c08,0x02112c88,0x02112ca8,0x02112cc8,0x02112d48):
                row["size"] = 16
            if module == "ov016" and row["address"] == 0x02113bec:
                overlay = (root / "extracted/overlays/overlay_0016.bin").read_bytes()
                magic, stride, count = struct.unpack_from("<4sHH", overlay, row["address"] - row["segment_start"])
                if (magic, stride, count) != (b"CLPS", 8, 1):
                    raise ValueError("unexpected JRB board collision surface")
                row["size"] = 8 + stride * count
            if module == "ov015" and row["address"] in (0x021135b4, 0x02113634):
                overlay = (root / "extracted/overlays/overlay_0015.bin").read_bytes()
                magic, stride, count = struct.unpack_from("<4sHH", overlay, row["address"] - row["segment_start"])
                if (magic, stride, count) != (b"CLPS", 8, 1):
                    raise ValueError("unexpected moving bar collision surface header")
                row["size"] = 8 + stride * count
            if module == "ov015" and row["address"] == 0x02113574:
                overlay = (root / "extracted/overlays/overlay_0015.bin").read_bytes()
                magic, stride, count = struct.unpack_from(
                    "<4sHH", overlay, row["address"] - row["segment_start"])
                if (magic, stride, count) != (b"CLPS", 8, 1):
                    raise ValueError("unexpected knock-down plank collision surface header")
                row["size"] = 8 + stride * count
            if module == "ov025" and row["address"] == 0x02112c28:
                overlay = (root / "extracted/overlays/overlay_0025.bin").read_bytes()
                magic, stride, count = struct.unpack_from(
                    "<4sHH", overlay, row["address"] - row["segment_start"])
                if (magic, stride, count) != (b"CLPS", 8, 1):
                    raise ValueError("unexpected Spindel collision surface header")
                row["size"] = 8 + stride * count
            if module == "ov025" and row["address"] == 0x02112d08:
                row["size"] = 16
            if module == "ov024" and row["address"] == 0x021129f0:
                # Pyramid CLPS: complete header and single entry.
                row["size"] = 16
            if module == "ov026" and row["address"] == 0x02112f74:
                # Shutter CLPS: eight-byte header plus one eight-byte entry.
                # The +8 label names the entry and must not truncate the block.
                row["size"] = 16
            if module == "ov035" and row["address"] == 0x02112198:
                overlay = (root / "extracted/overlays/overlay_0035.bin").read_bytes()
                offset = row["address"] - row["segment_start"]
                magic, stride, count = struct.unpack_from("<4sHH", overlay, offset)
                if (magic, stride, count) != (b"CLPS", 8, 2):
                    raise ValueError("unexpected pendulum collision surface header")
                row["size"] = 8 + stride * count
            if module == "ov035" and row["address"] == 0x021120f8:
                # The gear CLPS header reports one eight-byte entry. An
                # interior label at +12 names the entry's last word; it must
                # not truncate the surface used by the native moving mesh.
                overlay = (root / "extracted/overlays/overlay_0035.bin").read_bytes()
                offset = row["address"] - row["segment_start"]
                magic, stride, count = struct.unpack_from("<4sHH", overlay, offset)
                if (magic, stride, count) != (b"CLPS", 8, 1):
                    raise ValueError("unexpected Tick Tock Clock gear surface header")
                row["size"] = 8 + stride * count
            if module == "ov043" and row["address"] in (
                    0x02111b60, 0x02111b80, 0x02111ba0, 0x02111bc0,
                    0x02111c20, 0x02111c40, 0x02111c60, 0x02111c80):
                # The wheel's surface entries have their own labels immediately
                # after the header. The five drifting stairs surfaces use the
                # same complete-header format. Collision lookup starts at the
                # header, so an interior neighboring label cannot truncate it.
                overlay = (root / "extracted/overlays/overlay_0043.bin").read_bytes()
                offset = row["address"] - row["segment_start"]
                magic, stride, count = struct.unpack_from("<4sHH", overlay, offset)
                if magic != b"CLPS" or stride != 8 or not count:
                    raise ValueError("unexpected Dark World wheel/stairs surface table header")
                span = 8 + stride * count
                if offset + span > len(overlay):
                    raise ValueError("Dark World wheel surface table exceeds overlay")
                row["size"] = max(row["size"], span)
            if module == "ov002" and row["address"] in (0x020ff0d4,0x020ff0d8,0x020ff0dc):
                # Signpost carrying offsets are two XYZ rows (12-byte stride).
                # The three coordinate labels must each retain the second pose.
                row["size"] = 0x020ff0ec - row["address"]
            if module == "ov098" and row["address"] in (0x0213bf60,0x0213bf64,0x0213bf68):
                # Crate carry offsets: four XYZ rows. Coordinate labels are
                # interior views, including the two original Wario poses.
                row["size"] = 0x0213bf90 - row["address"]
            if module == "ov060" and row["address"] == 0x02119294:
                # Three halfwords per Fire Sea tilt phase, including the terminator.
                # The labels at +2/+4 identify columns within the same table.
                row["size"] = 0x021192dc - row["address"]
            if module == "ov027" and row["address"] == 0x02113a1c:
                # The labels in the first patrol step are individual fields.
                row["size"] = 9 * 12
            if module == "ov091" and row["address"] == 0x02134cdc:
                # Three ten-node paths. Interior coordinate labels do not end
                # the array; the native lift also reads node5.y from this span.
                row["size"] = 3 * 10 * 12
            if module == "ov091" and row["address"] in (
                    0x021344e8,0x02134bac,0x02134bd0,0x02134bb8,0x02134ba0):
                row["size"] = 3 * 4
            if module == "ov095" and row["address"] == 0x02136f58:
                row["size"] = 4 * 4
            if module == "ov084" and row["address"] == 0x02130208:
                # Four Goomba-type cylinder heights. Ambiguous interior labels
                # at +3/+10 are not array boundaries; callers index all 4 ints.
                row["size"] = 4 * 4
            if module == "arm9" and row["address"] == 0x02075f14:
                # The embedded SPA archive contains internal symbol labels.
                # Its complete resource span comes from its own header, not
                # the next label. The parser walks definitions and textures.
                arm = (root / "extracted/arm9_dec.bin").read_bytes()
                offset = row["address"] - ARM_BASE
                if arm[offset:offset + 8] != bytes.fromhex("2041505331305f31"):
                    raise ValueError("unexpected embedded particle archive header")
                particles, textures = struct.unpack_from("<II", arm, offset + 0x10)
                row["size"] = 0x20 + particles + textures
                if offset + row["size"] > len(arm):
                    raise ValueError("embedded particle archive exceeds extracted ARM9")
    return result


def parse_external(line: str):
    match = ERROR.search(line)
    if not match:
        return None
    raw = match.group(1).strip()
    decorated = re.search(r"\((\?[^()]*)\)$", raw)
    if decorated:
        linker_name = decorated.group(1)
        display = raw[:decorated.start()].strip().strip('"')
    else:
        linker_name = raw
        display = raw
    # COFF adds one underscore to the decomp's Itanium global-data spelling.
    # Keep the remaining underscore: overlay symbol manifests store `_ZN...`,
    # so lstrip("_") would make every such ROM-backed asset miss its record.
    if linker_name.startswith("__ZN") or linker_name.startswith("__Z"):
        return (linker_name, linker_name[1:])
    # Prefer the actual ROM global embedded in the human-readable type. For
    # MSVC member-pointer globals, words such as `__thiscall` appear earlier
    # in the display string than `data_ovNNN_address`; the generic underscore
    # fallback must not capture that calling-convention token instead.
    name = re.search(r"data_(?:ov\d+_)?[0-9a-fA-F]{8}", display)
    if not name:
        name = re.search(r"_[A-Za-z][A-Za-z0-9_]*", display)
    if not name:
        name = re.search(r"data_(?:ov\d+_)?[0-9a-fA-F]{8}", linker_name)
    if not name:
        name = re.search(r"[A-Za-z][A-Za-z0-9_]*", linker_name)
    return (linker_name, name.group(0).lstrip("_") if name else None)


def source_bytes(root: pathlib.Path, row: dict):
    address, size, module = row["address"], row["size"], row["module"]
    if module == "arm9":
        image = root / "extracted/arm9_dec.bin"
        if (ARM_BASE <= address and address + size <= ARM_BSS and image.is_file()):
            data = image.read_bytes()
            offset = address - ARM_BASE
            if offset + size <= len(data):
                return data[offset:offset + size]
        if any(start <= address and address + size <= end
               for start, end in FILE_BACKED_AFTER_BSS):
            image = root / "extracted/arm9_dec.bin"
            data = image.read_bytes()
            offset = address - ARM_BASE
            if 0 <= offset and offset + size <= len(data):
                return data[offset:offset + size]
    elif module.startswith("ov"):
        index = int(module[2:])
        image = root / f"extracted/overlays/overlay_{index:04d}.bin"
        base = row["segment_start"]
        if image.is_file() and address >= base:
            data = image.read_bytes()
            offset = address - base
            if offset + size <= len(data):
                return data[offset:offset + size]
    return bytes(size)


def main() -> int:
    if len(sys.argv) != 4:
        sys.exit("usage: link_data.py DECOMP_ROOT LINK_LOG OUTPUT_CPP")
    root, log_path, output = map(pathlib.Path, sys.argv[1:])
    root = root.resolve()
    output = output.resolve()
    manifest_path = output.with_suffix(".json")
    available = records(root)
    from dsmt_host import owned_names
    HAL_OWNED_DATA.update(n for n,_ in owned_names(root))
    from minigame_menu_data import owned_names as minigame_names
    HAL_OWNED_DATA.update(n for n,_ in minigame_names(root))
    from camera_host import owned_names
    camera_states, camera_modes = owned_names(root)
    HAL_OWNED_DATA.update(camera_states)
    HAL_OWNED_DATA.update(camera_modes)
    from sound_host import STAGE_SOUND_LABELS
    HAL_OWNED_DATA.update(STAGE_SOUND_LABELS)
    from minigame_host import owned_names as callback_names
    HAL_OWNED_DATA.update(callback_names(root))
    import mg_sound_host
    HAL_OWNED_DATA.update(mg_sound_host.tables(root))
    HAL_OWNED_DATA.add(mg_sound_host.POP_SPRITE_TABLE)
    from minigame_data import owned_names as resource_names
    HAL_OWNED_DATA.update(resource_names(root))
    by_name = {}
    for row in available:
        by_name.setdefault(row["name"], []).append(row)

    # The indirect message workers are seeded explicitly, so include their
    # font/control data even when the historical link log predates them.
    external_names = {'_' + name: name for name in (
        'data_0208ee64', 'data_0208ee6c', 'data_0209d688', 'data_0209d6e4',
        'data_ov014_02114578','data_ov014_02114598','data_ov021_02113a00','data_ov032_02112f98','data_ov032_02112f64','data_ov032_02112fb8','data_ov033_02111bc8','data_ov033_02111bfc','data_ov033_02111c1c')}
    external_names.update({'_'+name:name for name in NATIVE_CPP_DATA})
    # Native cap factories now make these indirect resource tables reachable.
    external_names.update({'_' + name: name for name in (
        'data_ov002_020ff0a0', 'data_ov002_020ff0ac',
        'data_ov002_020ff0b8', 'data_ov002_020ff0c4',
        'data_ov002_020ff090')})
    # Native scenery surfaces shared through ov064.
    external_names['_data_ov064_0211ba0c'] = 'data_ov064_0211ba0c'
    external_names['_data_ov064_0211ba8c'] = 'data_ov064_0211ba8c'
    external_names['_data_ov064_0211bb6c'] = 'data_ov064_0211bb6c'
    external_names['_data_ov064_0211bbec'] = 'data_ov064_0211bbec'
    external_names['_data_ov002_0210d8d4'] = 'data_ov002_0210d8d4'
    external_names['_data_ov027_021130e8'] = 'data_ov027_021130e8'
    external_names['_data_ov027_02113a1c'] = 'data_ov027_02113a1c'
    # Native Docks shutter's complete original collision surface. Keep fresh
    # builds independent of whether a previous link exposed this data name.
    external_names['_data_ov026_02112f74'] = 'data_ov026_02112f74'
    external_names['_data_ov024_021129f0'] = 'data_ov024_021129f0'
    external_names['_data_ov025_02112d08'] = 'data_ov025_02112d08'
    external_names.update({'_'+name:name for name in ('data_ov066_0211ae00','data_ov066_0211ae04','data_ov066_0211ae08','data_ov066_0211ae0c','data_ov066_0211ae10','data_ov066_0211abe0','data_ov066_0211abe4','data_ov066_0211ad18','data_ov025_02112c08','data_ov025_02112c88','data_ov025_02112ca8','data_ov025_02112cc8','data_ov025_02112d48')})
    from chief_chilly_host import ICE_SURFACES
    external_names.update({'_' + name: name for name in ICE_SURFACES})
    external_names['_data_ov073_02123040'] = 'data_ov073_02123040'
    from lava_puzzle_host import data_requests as lava_puzzle_data_requests
    external_names.update({'_' + name: name for name in lava_puzzle_data_requests(root)})
    from lava_volcano_host import (BATTAN_SURFACE, COLLISION_SURFACE, FLAMETHROWER_TABLES,
                                   MOUNTAIN_CAGE_SURFACE, MOUNTAIN_LOG_SURFACE, MOUNTAIN_LOG_TRAVEL,
                                   TRAVEL_LIMIT)
    external_names.update({'_' + name: name for name in (BATTAN_SURFACE, COLLISION_SURFACE,
        TRAVEL_LIMIT, MOUNTAIN_CAGE_SURFACE, MOUNTAIN_LOG_SURFACE, MOUNTAIN_LOG_TRAVEL,
        *FLAMETHROWER_TABLES)})
    if manifest_path.is_file():
        try:
            external_names.update(json.loads(manifest_path.read_text(encoding="utf-8")))
        except (OSError, json.JSONDecodeError):
            pass
    if log_path.is_file():
        for line in log_path.read_text(encoding="utf-8", errors="replace").splitlines():
            parsed = parse_external(line)
            if parsed:
                linker_name, data_name = parsed
                if data_name in by_name and len(by_name[data_name]) == 1:
                    external_names[linker_name] = data_name

        # Some recovered actor TUs retain the original flat-int declaration
        # for the 12-word identity matrix, while typed model code declares the
        # exact same ROM storage as Matrix4x3. Bridge that known layout variant
        # to the ROM bytes rather than emitting a duplicate host object.
        for line in log_path.read_text(encoding="utf-8", errors="replace").splitlines():
            if "?IDENTITY_MATRIX4X3@@3PAHA" in line:
                rows = by_name.get("IDENTITY_MATRIX4X3", [])
                if len(rows) == 1:
                    external_names["?IDENTITY_MATRIX4X3@@3PAHA"] = "IDENTITY_MATRIX4X3"

    # Thwomp's original collision-property block, used by the native resource table.
    external_names['_data_ov091_02135100'] = 'data_ov091_02135100'
    external_names['_data_ov025_02112d28'] = 'data_ov025_02112d28'
    external_names['_data_ov025_02112c28'] = 'data_ov025_02112c28'
    external_names['_data_ov015_02113574'] = 'data_ov015_02113574'
    for name in ('data_ov015_021135b4', 'data_ov015_02113634'):
        external_names['_' + name] = name

    external_names['_data_ov016_02113bec'] = 'data_ov016_02113bec'

    # Original clock cog angle, dwell and collision tables.
    for name in ('data_ov035_02111ef0', 'data_ov035_02111ef4', 'data_ov035_021121d8'):
        external_names['_' + name] = name

    # Pendulum acceleration table and complete collision surface.
    for name in ('data_ov013_021116ac', 'data_ov065_0211c0b0', 'data_ov035_02112198'):
        external_names['_' + name] = name

    selected = {}
    missing = []
    host_aliases = []
    cpp_aliases = []
    for linker_name, name in sorted(external_names.items()):
        if name in NATIVE_CPP_DATA:
            target = NATIVE_CPP_DATA[name]
            if linker_name != target:
                cpp_aliases.append((linker_name, target))
            continue
        if name in HAL_OWNED_DATA:
            if linker_name != "_" + name:
                host_aliases.append((linker_name, name))
            continue
        # The title actor consumes this overlay table as native pointers. Its
        # specialized generated definition rebases all 54 text pointers from
        # the local overlay image; raw copied ROM addresses are not usable in
        # the host process.
        if name in {
            "data_ov003_020b117c",
            "data_ov003_020b1180",
            "data_ov003_020b1181",
            # Per-player active-high key input table is live state, not ROM data.
            "data_020a1162",
            # Player pointers are owned by cxxname_bridge.cpp and filled by
            # the entrance loader. Every language spelling must share that
            # live table; a separate ROM/BSS copy leaves the camera empty.
            "data_0209f394",
        }:
            continue
        candidates = by_name.get(name, [])
        if len(candidates) != 1:
            missing.append({"symbol": name, "linker_name": linker_name})
            continue
        row = candidates[0]
        key = (row["module"], row["address"])
        if key not in selected or row["size"] > selected[key]["row"]["size"]:
            selected[key] = {"row": row, "linker_names": []}
        selected[key]["linker_names"].append(linker_name)

    # Preserve each pointed-to record's ROM bytes, but bind tables to native
    # storage. Minimap player sprites belong to ov001: ov000 reuses their DS
    # addresses for unrelated data, so the owning overlay must be explicit.
    pointer_tables = {}
    for sequence_key, count, target_module in (
            # Power Star camera scripts. func_0200ee8c indexes these six
            # pointers; raw DS addresses fault in ProcessKuppaScript on x86.
            (('arm9', 0x020876e4), 6, 'arm9'),
            (('ov084', 0x02130278), 7, 'ov084'),
            (('ov002', 0x020ff028), 6, 'ov002'),
            (('ov002', 0x020ff0a0), 3, 'ov002'),
            (('ov002', 0x020ff0ac), 3, 'ov002'),  # cap model handles
            (('ov002', 0x020ff0b8), 3, 'ov002'),  # cap animation handles
            (('ov002', 0x020ff0c4), 3, 'ov002'),
            (('ov002', 0x021000a0), 2, 'ov002'),  # Yoshi egg model handles
            (('ov002', 0x020ff060), 3, 'ov002'),
            (('ov002', 0x020ff06c), 3, 'ov002'),
            # Yoshi tongue/retract animation handles: ROM addresses cannot
            # be dereferenced by the native animation controller.
            (('ov002', 0x0210a084), 2, 'ov002'),
            (('ov002', 0x0210a7a0), 18, 'ov002'),
            # Ending sprites and their authored layout records.
            (('ov002', 0x0210b6a8), 2, 'ov002'),
            (('ov002', 0x0210b97c), 3, 'ov002'),
            (('ov002', 0x0210b988), 4, 'ov002'),
            (('ov002', 0x0210bba0), 10, 'ov002'),
            (('ov002', 0x0210be1c), 4, 'ov002'),
            (('ov002', 0x0210b998), 4, 'ov002'),
            (('ov002', 0x0210c3e0), 2, 'ov002'),
            (('arm9', 0x020756f0), 12, 'ov002'),
            (('arm9', 0x0209214c), 3, 'arm9'),
            (('ov002', 0x0210c174), 17, 'ov001'),
            (('ov002', 0x0210c5b8), 8, 'ov002'),
            (('ov002', 0x0210c894), 16, 'ov002'),
            (('ov002', 0x0210c9b4), 16, 'ov002'),
            (('ov002', 0x0210c748), 3, 'ov002'),
            (('ov002', 0x0210cac8), 3, 'ov002'),
            (('ov002', 0x0210cae4), 2, 'ov002'),
            # Mario Slot icons, localized labels, and reel sprites reference
            # records in overlay 6. Resolve the outer table before its rows.
            (('ov006', 0x0213e528), 2, 'ov006'),
            (('ov006', 0x0213e5ec), 5, 'ov006'),
            *((('ov006', address), 22, 'ov006') for address in
              (0x021372f4, 0x0213734c, 0x021373a4, 0x021373fc, 0x02137454)),
            (('ov006', 0x0213e96c), 14, 'ov006'),
            # Slot 3 reel sprite records are pointers in the cartridge image.
            (('ov006', 0x0213e9a4), 15, 'ov006'),
            # The 3D guessing game deals from these native layout and
            # sprite-record tables. Their cartridge words are pointers.
            *esp_pointer_tables,
            *mg_sound_pointer_tables,
            *game_over_pointer_table_specs(root)):
        if sequence_key not in selected:
            continue
        sequence_targets = []
        table = source_bytes(root, selected[sequence_key]['row'])
        if sequence_key == ('ov002', 0x0210c174):
            # The following vtable's two-word ABI prefix precedes its symbol
            # at 0210c1c0. It is outside the 17-entry player-icon table.
            if table[count * 4:] != struct.pack('<II', 0, 0x0210c168):
                raise ValueError('Minimap player-icon table/vtable boundary changed')
            table = table[:count * 4]
        if len(table) != count * 4:
            raise ValueError(f'Native pointer table {sequence_key} extent changed')
        for address in struct.unpack(f'<{count}I', table):
            if address == 0:
                sequence_targets.append(None)
                continue
            matches = [row for row in available
                       if row['module'] == target_module and row['address'] == address]
            if len(matches) != 1:
                raise ValueError(f'Native pointer table target {address:08x} is ambiguous')
            row = matches[0]
            key = (target_module, address)
            selected.setdefault(key, {'row': row, 'linker_names': []})
            # A strong definition may already own initialized live storage.
            # Bind through its public C symbol; provide generated bytes only
            # as the fallback when no translation unit owns that object.
            if row['name'] in NATIVE_CPP_DATA:
                cpp_aliases.append(('_' + row['name'], NATIVE_CPP_DATA[row['name']]))
            else:
                selected[key]['linker_names'].append('_' + row['name'])
            sequence_targets.append(key)
        pointer_tables[sequence_key] = sequence_targets

    # Embedded Goomba BMA files contain absolute pointers, unlike disk BMA
    # files whose loader fixes offsets. Preserve their words and rebase only
    # the six source-proven pointer fields (header values/entries and names).
    material_relocations = {}
    if ('ov084', 0x0213089c) in selected:
        expected = {0x0213088c: {4: 0x02130178, 12: 0x0213018c},
                    0x0213089c: {4: 0x02130174, 12: 0x021301c8},
                    0x0213018c: {4: 0x02130880},
                    0x021301c8: {4: 0x02130880}}
        for address in set(expected) | {p for fields in expected.values() for p in fields.values()}:
            row = next(r for r in available if r['module']=='ov084' and r['address']==address)
            key=('ov084', address)
            selected.setdefault(key, {'row': row, 'linker_names': []})
            selected[key]['linker_names'].append('_'+row['name'])
        for address, fields in expected.items():
            key=('ov084', address)
            data=source_bytes(root, selected[key]['row'])
            for offset, target in fields.items():
                if struct.unpack_from('<I', data, offset)[0]!=target:
                    raise ValueError('Goomba embedded material pointer changed')
            material_relocations[key]=fields

    # The two embedded Flame Chomp BCA headers contain four pre-relocated
    # pointers each; preserve the header words and bind the arrays on PC.
    for address, targets in (
        (0x021234c4, (0x021227d8, 0x02122594, 0x02122968, 0x0212259c)),
        (0x021234dc, (0x021226bc, 0x0212262c, 0x02122598, 0x021225e4)),
    ):
        key = ('ov070', address)
        if key not in selected:
            continue
        header = source_bytes(root, selected[key]['row'])[:24]
        if struct.unpack_from('<4I', header, 8) != targets:
            raise ValueError('Flame Chomp embedded animation pointers changed')
        selected[key]['size'] = 24
        material_relocations[key] = dict(zip(range(8, 24, 4), targets))
        for target in targets:
            row = next(r for r in available if r['module'] == 'ov070' and r['address'] == target)
            entry = selected.setdefault(('ov070', target), {'row': row, 'linker_names': []})
            entry['linker_names'].append('_' + row['name'])

    # The ring's embedded BTA is already relocated in the cartridge image.
    # Rebase its four header pointers and its material-name pointer, as with
    # the embedded BMA/BCA files above. All other animation bytes stay intact.
    if ('ov002',0x0210d6dc) in selected:
        expected={0x0210d6dc:{4:0x02100360,8:0x0210035c,12:0x02100380,20:0x02100364},
                  0x02100364:{4:0x0210d6d0}}
        for address in set(expected)|{p for fields in expected.values() for p in fields.values()}:
            row=next(r for r in available if r['module']=='ov002' and r['address']==address)
            entry=selected.setdefault(('ov002',address),{'row':row,'linker_names':[]})
            entry['linker_names'].append('_'+row['name'])
        for address,fields in expected.items():
            key=('ov002',address)
            data=source_bytes(root,selected[key]['row'])
            for offset,target in fields.items():
                if struct.unpack_from('<I',data,offset)[0]!=target:
                    raise ValueError('Water-ring embedded BTA pointer changed')
            material_relocations[key]=fields

    # The same scene's material animation is an embedded BMA descriptor.
    if ('ov006', 0x0213c7f4) in selected:
        sizes = {0x0213c7f4:24, 0x0212e5c4:44, 0x0212e5f0:60, 0x0213c6bc:8}
        fields = {0x0213c7f4:{4:0x0212e5c4, 12:0x0212e5f0},
                  0x0212e5f0:{4:0x0213c6bc}}
        for address, size in sizes.items():
            row = next(r for r in available if r['module']=='ov006' and r['address']==address)
            key = ('ov006', address)
            item = selected.setdefault(key, {'row':row, 'linker_names':[]})
            item['row'] = dict(row, size=size)
            item['linker_names'].append('_'+row['name'])
        for address, pointers in fields.items():
            key = ('ov006', address)
            data = source_bytes(root, selected[key]['row'])
            for offset, target in pointers.items():
                if struct.unpack_from('<I', data, offset)[0] != target:
                    raise ValueError('3D guessing game BMA pointer changed')
            material_relocations[key] = pointers
    # The 3D guessing game's BTA is an embedded overlay descriptor. Rebind
    # its tables and material name before TextureTransformer prepares it.
    esp_header = ('ov006', 0x0213c844)
    if esp_header in selected:
        sizes = {0x0213c844:24, 0x0212e584:36, 0x0212e580:40,
                 0x0212e62c:480, 0x0212e5a8:28, 0x0213c75c:8}
        fields = {0x0213c844:{4:0x0212e584, 8:0x0212e580,
                              12:0x0212e62c, 20:0x0212e5a8},
                  0x0212e5a8:{4:0x0213c75c}}
        for address, size in sizes.items():
            row = next(r for r in available if r['module']=='ov006' and r['address']==address)
            key = ('ov006', address)
            item = selected.setdefault(key, {'row':row, 'linker_names':[]})
            item['row'] = dict(row, size=size)
            item['linker_names'].append('_'+row['name'])
        for address, pointers in fields.items():
            key = ('ov006', address)
            data = source_bytes(root, selected[key]['row'])
            for offset, target in pointers.items():
                if struct.unpack_from('<I', data, offset)[0] != target:
                    raise ValueError('3D guessing game BTA pointer changed')
            material_relocations[key] = pointers
    # Tiny-Huge water's BTA headers span several symbol boundaries. Rebind
    # their native pointers and the material-name entry instead of passing
    # cartridge addresses to TextureTransformer::Prepare.
    for module, header, targets, entry, name in (
        ('ov033', 0x02111bc8, (0x021116d0, 0x021116c8, 0x0211187c, 0x021116d8),
         0x021116d8, 0x02111b14),
        ('ov032', 0x02112f64, (0x021128fc, 0x021128f0, 0x02112aa4, 0x0211291c),
         0x0211291c, 0x02112edc),
    ):
        key=(module,header)
        if key not in selected:
            continue
        row=next(r for r in available if r['module']==module and r['address']==header)
        selected[key]['row']=dict(row,size=24)
        expected={header:dict(zip((4,8,12,20),targets)),entry:{4:name}}
        for address in set(expected)|{p for fields in expected.values() for p in fields.values()}:
            row=next(r for r in available if r['module']==module and r['address']==address)
            item=selected.setdefault((module,address),{'row':row,'linker_names':[]})
            item['linker_names'].append('_'+row['name'])
        for address,fields in expected.items():
            k=(module,address)
            data=source_bytes(root,selected[k]['row'])
            for offset,target in fields.items():
                if struct.unpack_from('<I',data,offset)[0]!=target:
                    raise ValueError('Tiny-Huge water animation pointer changed')
            material_relocations[k]=fields

    # The tiny-water CLPS symbol names only the magic word. The collision
    # reader also needs the header and its one surface entry.
    clps_key=('ov033',0x02111c1c)
    if clps_key in selected:
        row=selected[clps_key]['row']
        data=source_bytes(root,dict(row,size=16))
        magic,entry_size,count=struct.unpack_from('<4sHH',data)
        if (magic,entry_size,count)!=(b'CLPS',8,1):
            raise ValueError('Tiny water collision surface header changed')
        selected[clps_key]['row']=dict(row,size=8+entry_size*count)

    lines = ["// Generated from local ROM symbols and unresolved linker names.",
             "// Do not edit or commit; source bytes remain in the user's ROM.",
             '#include <stddef.h>', 'extern "C" {']
    aliases = []
    storage_names = {key: f'pc_rom_data_{index}'
                     for index, key in enumerate(sorted(selected))}
    for index, (key, item) in enumerate(sorted(selected.items())):
        row = item["row"]
        data = source_bytes(root, row)[:item.get("size")]
        storage = f"pc_rom_data_{index}"
        if key in material_relocations:
            fields=material_relocations[key]
            for target in set(fields.values()):
                lines.append(f'extern unsigned char data_{key[0]}_{target:08x}[];')
            words=[]
            for offset in range(0,len(data),4):
                if offset in fields: words.append(f'data_{key[0]}_{fields[offset]:08x}')
                else: words.append(f'(void*)0x{struct.unpack_from("<I",data,offset)[0]:08x}u')
            lines.append(f'void *{storage}[{len(words)}] = {{'+', '.join(words)+'};')
            aliases.extend((external,storage) for external in sorted(set(item['linker_names'])))
            continue
        if row['name'] == 'MSG_GEN_TEXT_FUNCS':
            targets = message_text_callbacks(root)
            if len(data) != len(targets) * 4:
                raise ValueError('Message text callback table extent changed')
            lines.extend(f'void {target}(void);' for target in targets)
            lines.append(f'void (*{storage}[{len(targets)}])(void) = {{' +
                         ', '.join(targets) + '};')
            aliases.extend((external, storage) for external in sorted(set(item['linker_names'])))
            continue
        if key in pointer_tables:
            sequence_targets = pointer_tables[key]
            # Targets can follow the table in address order; forward declare
            # the exact generated allocation before using its native address.
            for target in sorted(target for target in set(sequence_targets) if target is not None):
                lines.append(f'extern unsigned char {selected[target]["row"]["name"]}[];')
            lines.append(f'unsigned char *{storage}[{len(sequence_targets)}] = {{')
            lines.extend(f'    {selected[target]["row"]["name"]},' if target is not None else '    nullptr,'
                         for target in sequence_targets)
            lines.append('};')
            aliases.extend((external, storage) for external in sorted(set(item['linker_names'])))
            continue
        lines.append(f"__declspec(align(4)) unsigned char {storage}[{len(data)}] = {{")
        if any(data):
            for start in range(0, len(data), 16):
                lines.append("    " + ", ".join(f"0x{x:02x}" for x in data[start:start + 16]) + ",")
        else:
            lines.append("    0,")
        lines.append("};")
        aliases.extend((external, storage) for external in sorted(set(item["linker_names"])))
    # Goomboss's original animation records reference its arena overlay.
    if ('ov074', 0x02122e4c) in selected:
        import goomboss_host
        lines.extend(goomboss_host.local_resource_cpp(root))
    lines.append("}")
    for external, storage in aliases:
        lines.append(f'#pragma comment(linker, "/alternatename:{external}=_'+storage+'")')
    for external, storage in host_aliases:
        lines.append(f'#pragma comment(linker, "/alternatename:{external}=_{storage}")')
    for external, target in cpp_aliases:
        lines.append(f'#pragma comment(linker, "/alternatename:{external}={target}")')
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text("\n".join(lines) + "\n", encoding="ascii")
    manifest_path.write_text(json.dumps(external_names, indent=2, sort_keys=True) + "\n",
                             encoding="utf-8")
    print(f"link data: {len(selected)} data regions, {len(aliases)} decorated references, {len(missing)} unknown symbols")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())


