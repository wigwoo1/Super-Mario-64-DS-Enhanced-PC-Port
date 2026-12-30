"""Bind the Boom Box scene's cartridge callback records to native methods."""
import re
import struct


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
    text = '#include <new>\n#include "ntr/minigame_callback.h"\n' + text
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
