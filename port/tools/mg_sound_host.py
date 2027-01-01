"""Bind the Boom Box scene's cartridge callback records to native methods."""
import re
import struct

POINTER_TABLES = (
    (('ov006', 0x0213f6fc), 3, 'ov006'),
    (('ov006', 0x0213f730), 7, 'ov006'),
    (('ov006', 0x02137ae8), 4, 'ov006'),
    (('ov006', 0x02138d28), 3, 'ov006'),
)

# These three OAM records are embedded between other overlay symbols.
# They cannot be resolved as standalone cartridge symbols.
POP_SPRITE_TABLE = 'data_ov006_0213f6f0'
POP_SPRITES = (0x0213f54c, 0x0213f544, 0x0213f65c)


def tables(root):
    source = (root / 'src/unnamed/ov006/__sinit_ov006_02132970.c').read_text()
    sizes = {name: int(size) for name, size in re.findall(
        r'extern Pmf(?:Entry)? (data_ov006_\w+)\[(\d+)\];', source)}
    result = {name: {} for name in sizes}
    for name, slot, target in re.findall(
            r'(data_ov006_\w+)\[(\d+)\](?:\.pmf)? = (data_ov006_\w+);', source):
        result[name][int(slot)] = target
    if len(sizes) != 15 or sum(sizes.values()) != 57 or any(
            sorted(result[n]) != list(range(size)) for n, size in sizes.items()):
        raise ValueError('Boom Box callback table layout changed')
    return result


def callbacks(root):
    symbols = (root / 'config/arm9/overlays/ov006/symbols.txt').read_text()
    names = {int(a, 16): n for n, a in re.findall(
        r'^(\S+) kind:function\([^\n]*?addr:0x([\da-fA-F]+)', symbols, re.M)}
    raw = (root / 'extracted/overlays/overlay_0006.bin').read_bytes()
    result = {}
    for name, slots in tables(root).items():
        methods = []
        for index in range(len(slots)):
            address = int(slots[index].rsplit('_', 1)[1], 16)
            target, adjustment = struct.unpack_from('<II', raw, address - 0x020bfec0)
            match = re.fullmatch(r'_ZN12dScMgSound_c\d+(func_ov006_\w+)E([iv])',
                                 names.get(target, ''))
            if adjustment or not match:
                raise ValueError(f'Unsupported Boom Box callback {address:x}')
            methods.append((match[1], match[2] == 'i'))
        result[name] = methods
    return result


def transform(text):
    text = '#include <new>\n#include <cstdio>\n#include <cstdlib>\n#include "ntr/minigame_callback.h"\nextern "C" unsigned int func_02018a24(unsigned int);\nextern "C" int func_ov004_020adc1c(void);\n' + text
    declaration = 'extern void* data_ov006_0213f6f0[];'
    if text.count(declaration) != 1:
        raise ValueError('Boom Box pop sprite table changed')
    text = text.replace(declaration, 'extern "C" void* data_ov006_0213f6f0[];')
    decode_marker = '    DecompressLZ16(objChars, (void *)0x6600000);'
    if text.count(decode_marker) != 1:
        raise ValueError('Boom Box graphics decoder changed')
    text = text.replace(decode_marker, decode_marker + r"""
    if (std::getenv("SM64DS_PC_BOOM_BOX_TRACE")) {
        unsigned hash = 2166136261u;
        auto *vram = reinterpret_cast<const unsigned char *>(0x6600000);
        for (unsigned i = 0; i < 0x3420; ++i) hash = (hash ^ vram[i]) * 16777619u;
        std::fprintf(stderr, "[native Boom Box VRAM init] hash=%08x\n", hash);
    }""")
    marker = 's32 dScMgSound_c::Behavior()\n{'
    if text.count(marker) != 1:
        raise ValueError('Boom Box behavior changed')
    text = text.replace(marker, marker + r'''
    if (std::getenv("SM64DS_PC_BOOM_BOX_TRACE")) {
        static int previous = -1, previousTries = -1, frames = 0;
        if (frames == 0 || frames == 120) {
            unsigned hash = 2166136261u;
            auto *vram = reinterpret_cast<const unsigned char *>(0x6600000);
            for (unsigned i = 0; i < 0x3420; ++i) hash = (hash ^ vram[i]) * 16777619u;
            std::fprintf(stderr, "[native Boom Box VRAM] frame=%d hash=%08x\n", frames, hash);
        }
        if (frames == 0) {
            std::fprintf(stderr, "[native Boom Box best] loaded=%d\n", func_ov004_020adc1c());
            for (int i = 0; i < 10; ++i)
                if (mNotes[i].alive)
                    std::fprintf(stderr, "[native Boom Box note] slot=%d x=%d y=%d pitch=%u\n",
                                 i, mNotes[i].x >> 12, mNotes[i].y >> 12, unsigned(mNotes[i].note));
        }
        if (mState != previous || mTries != previousTries || frames % 120 == 0) {
            std::fprintf(stderr, "[native Boom Box] frame=%d state=%d intro=%u score=%d pattern=%u touches=%u note0=%d,%d alive=%u state=%u tries=%u\n",
                         frames, mState, unsigned(mIntroTimer), unk_0bc, unsigned(mPattern),
                         unsigned(mTouchCount), mNotes[0].x >> 12, mNotes[0].y >> 12,
                         unsigned(mNotes[0].alive), unsigned(mNotes[0].state), unsigned(mTries));
            previous = mState;
            previousTries = mTries;
        }
        ++frames;
    }''')
    text, count = re.subn(
        r'typedef void \(dScMgSound_c::\*Pmf\)\(int\);\nstruct PmfEntry \{ Pmf pmf; \};',
        'using Pmf = PcMinigameCallback<int>;\nstruct PmfEntry { Pmf pmf; };', text)
    if count != 1:
        raise ValueError('Boom Box callback types changed')
    text = re.sub(r'^extern (Pmf(?:Entry)? data_ov006_\w+\[\];)', r'extern "C" \1', text, flags=re.M)
    # The generated native arrays contain one callback per original two-word
    # record. Entry and bare PMF arrays have the same storage layout.
    text, count = re.subn(r'\(this->\*(?:\((data_ov006_\w+\[\w+\]\.pmf)\)|(data_ov006_\w+\[\w+\](?:\.pmf)?))\)\((\w+)\);',
                         lambda m: f'{m[1] or m[2]}(this, {m[3]});', text)
    if count != 15:
        raise ValueError(f'Boom Box dispatch sites changed: {count}')
    text, count = re.subn(
        r'extern "C" void \*dScMgSound_c_classInit\(void\)\s*\{[\s\S]*?\n\}',
        '''extern "C" void *dScMgSound_c_classInit(void)
{
    static_assert(sizeof(dScMgSound_c) == 0x562c, "Boom Box scene layout");
    void *storage = fBase_c::operator new(sizeof(dScMgSound_c));
    if (!storage) return nullptr;
    auto *scene = ::new (storage) dScMgSound_c;
    func_ov006_020c33dc(reinterpret_cast<char *>(scene) + 0x4f38);
    return scene;
}''', text)
    if count != 1:
        raise ValueError('Boom Box factory changed')
    return text


def write_sources(root, directory):
    records = callbacks(root)
    lines = ['#include "dScMgSound_c.h"', '#include "ntr/minigame_callback.h"']
    raw = (root / 'extracted/overlays/overlay_0006.bin').read_bytes()
    start = 0x020bfec0
    actual = struct.unpack_from('<3I', raw, 0x0213f6f0 - start)
    if actual != POP_SPRITES:
        raise ValueError('Boom Box pop sprite targets changed')
    for index, address in enumerate(actual):
        # OamAttr consists of three halfwords plus alignment padding.
        data = raw[address - start:address - start + 8]
        lines.append(f'alignas(4) static unsigned char pop_sprite_{index}[8] = {{' +
                     ','.join(str(b) for b in data) + '};')
    lines.append('extern "C" { void *' + POP_SPRITE_TABLE +
                 '[] = {pop_sprite_0, pop_sprite_1, pop_sprite_2}; }')
    for name, methods in records.items():
        entry = name not in ('data_ov006_02142d38', 'data_ov006_02142d98',
                             'data_ov006_02142cc0')
        typ = 'PcSoundEntry' if entry else 'PcMinigameCallback<int>'
        lines.append(f'{typ} {name}[] = {{')
        for method, indexed in methods:
            call = f'static_cast<dScMgSound_c *>(p)->{method}({"i" if indexed else ""});'
            callback = '+[](void *p, int i) { ' + call + ' }'
            lines.append('    {{' + callback + ', 0}},' if entry else
                         '    {' + callback + ', 0},')
        lines.append('};')
    lines.insert(2, 'struct PcSoundEntry { PcMinigameCallback<int> pmf; };\nextern "C" {')
    directory.mkdir(parents=True, exist_ok=True)
    output = directory / 'mg_sound_callbacks.cpp'
    content = '\n'.join(lines) + '\n}\n'
    if not output.exists() or output.read_text() != content:
        output.write_text(content)
    return [output.as_posix()]
