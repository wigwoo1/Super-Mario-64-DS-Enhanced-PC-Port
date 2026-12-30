"""Adapt Snowball's original object construction and indexed callbacks for PC."""
import re


def transform(text):
    if 's32 dScMgSnowball_c::Behavior()' not in text:
        raise ValueError('Snowball scene source changed')
    text = '''#include <new>
#include <cstdio>
#include <cstdlib>
#include "ntr/minigame_callback.h"
extern "C" void *func_ov004_020adc74(void *);
extern "C" void *pc_fs_load_path_decoded(const char *);
static void *pc_snowball_load_path(const char *path) {
    void *result = func_ov004_020adc74(const_cast<char *>(path));
    if (std::getenv("CODEX_SNOWBALL_TRACE"))
        std::fprintf(stderr, "[native Snowball file] path=%s result=%p\\n", path, result);
    return result;
}
''' + text
    old = '((InitObject *)c)->query()'
    if text.count(old) != 1:
        raise ValueError('Snowball variant query changed')
    # The recovered DS view calls slot 35. Use the host class virtual directly
    # because the Windows C++ vtable has a different layout.
    text = text.replace(old, 'this->Virtual8C()')
    old = '''            void *self = (void*)(c + 0xaba4);
            void (*fn)(void*, int*) = *(void(**)(void*, int*))((char*)(*(void**)self) + 0x14);
            fn(self, vecArr);'''
    if text.count(old) != 1:
        raise ValueError('Snowball model render dispatch changed')
    # DS calls the model's virtual with this in r0. The host uses thiscall.
    text = text.replace(old, '            self->mModel.Render((const Vector3 *)vecArr);')
    for name in ('0214009c', '021400bc', '021400dc', '021400fc'):
        old = f'func_ov004_020adc74(&data_ov006_{name})'
        if text.count(old) != 1:
            raise ValueError('Snowball resource call changed: ' + name)
        loader = 'pc_fs_load_path_decoded' if name == '021400fc' else 'pc_snowball_load_path'
        text = text.replace(old, f'{loader}((const char *)&data_ov006_{name})')
    old = '    Model::UpdateFileOffsets(**(BMD_File **)(r4 + 0xabf4));'
    if text.count(old) != 1:
        raise ValueError('Snowball model initialization changed')
    text = text.replace(old, '    if (!*(void **)(r4 + 0xabf4)) return 0;\n' + old)
    old = 'struct C_02129d94; typedef void (dScMgSnowball_c::*PMF_02129d94)(int);'
    if text.count(old) != 1:
        raise ValueError('Snowball entry callback type changed')
    text = text.replace(old, 'struct C_02129d94; using PMF_02129d94 = PcMinigameCallback<int>;')
    for name in ('PMF_0212a224', 'PMF_0212a2e0'):
        old = f'typedef void (dScMgSnowball_c::*{name})(int);'
        if text.count(old) != 1:
            raise ValueError('Snowball callback type changed: ' + name)
        text = text.replace(old, f'using {name} = PcMinigameCallback<int>;')
    for table in ('data_ov006_02143070', 'data_ov006_02143020'):
        old = f'(this->*{table}[idx{0 if table.endswith("70") else 1}].pmf)(i);'
        if text.count(old) != 1:
            raise ValueError('Snowball entry dispatch changed')
        text = text.replace(old, f'{table}[idx{0 if table.endswith("70") else 1}].pmf(this, i);')
    for table, index in (('data_ov006_02143050', 'state'), ('data_ov006_02143038', 'fidx')):
        old = f'(this->*{table}[{index}])(i' + ('dx);' if index == 'state' else ');')
        # The state dispatcher forwards idx, while the object loop forwards i.
        if index == 'state':
            old = f'(this->*{table}[state])(idx);'
            replacement = f'{table}[state](this, idx);'
        else:
            replacement = f'{table}[fidx](this, i);'
        if text.count(old) != 1:
            raise ValueError('Snowball indexed dispatch changed: ' + old)
        text = text.replace(old, replacement)
    tables = (
        ('PMF_0212a2e0', 'data_ov006_02143038', 3),
        ('PMF_0212a224', 'data_ov006_02143050', 4),
        ('Entry_02129d94', 'data_ov006_02143070', 6),
        ('Entry_02129d94', 'data_ov006_02143020', 3),
    )
    for kind, name, count in tables:
        pattern = rf'(?:extern "C" )?{kind} {name}\[{count}\] = \{{([\s\S]*?)\}};'
        match = re.search(pattern, text)
        if not match:
            raise ValueError('Snowball table changed: ' + name)
        methods = re.findall(r'&dScMgSnowball_c::(func_ov006_\w+)', match[1])
        if len(methods) > count or not methods:
            raise ValueError('Snowball table entries changed: ' + name)
        entries = []
        for method in methods:
            entry = '{+[](void *p, int i) { static_cast<dScMgSnowball_c *>(p)->' + method + '(i); }, 0}'
            entries.append('{ ' + entry + ' }' if kind.startswith('Entry') else entry)
        entries.extend(['{}'] * (count - len(entries)))
        replacement = f'{kind} {name}[{count}] = {{\n' + ',\n'.join(entries) + '\n};'
        text = text[:match.start()] + replacement + text[match.end():]
    pattern = r'extern "C" void \*func_ov006_021295ac\(char \*t\)\n\{[\s\S]*?\n\}'
    replacement = '''extern "C" void *func_ov006_021295ac(char *t)
{
    static_assert(sizeof(dScMgSnowball_c) == 0xc59c, "Snowball layout");
    auto *scene = ::new (t) dScMgSnowball_c;
    scene->unk_abf4 = 0;
    __cxa_vec_ctor(t + 0xacd8, 0x80, 8, (void *)func_0203d738, (void *)NullDestructor_0203d47c);
    __cxa_vec_ctor(t + 0xb5d8, 0x80, 8, (void *)func_0203d738, (void *)NullDestructor_0203d47c);
    __cxa_vec_ctor(t + 0xba14, 0x20, 0x24, (void *)func_ov006_0212968c, (void *)func_ov006_02125800);
    return scene;
}'''
    text, count = re.subn(pattern, lambda _: replacement, text)
    if count != 1:
        raise ValueError('Snowball constructor changed')
    # Record the game's actual probe results before collision resolution.
    # This opt-in diagnostic leaves the original collision calculations intact.
    old = '        acc[0] = zOrigin;\n        acc[1] = zOrigin;'
    if text.count(old) != 1:
        raise ValueError('Snowball collision probe changed')
    # Count the two collision paths separately on each resolution iteration.
    # mHitBreakable is sticky across iterations and cannot provide that count.
    for old_probe, new_probe in (
        ('        anyHit = zNoHit;\n        angle = zNoHit;',
         '        unsigned pcSolidProbes = 0, pcBreakableProbes = 0;\n        anyHit = zNoHit;\n        angle = zNoHit;'),
        ('            if (func_ov006_02125cdc(cdcCopy) != 0) {',
         '            if (func_ov006_02125cdc(cdcCopy) != 0) {\n                ++pcSolidProbes;'),
        ('                if (func_ov006_02125bbc(bbcCopy) != 0) {',
         '                if (func_ov006_02125bbc(bbcCopy) != 0) {\n                    ++pcBreakableProbes;'),
    ):
        if text.count(old_probe) != 1:
            raise ValueError('Snowball collision probe path changed')
        text = text.replace(old_probe, new_probe)
    diagnostic = '''        if (anyHit && std::getenv("CODEX_SNOWBALL_COLLISION")) {
            unsigned mask = 0;
            for (unsigned probe = 0; probe < 32; ++probe)
                if (self->mProbeHit[probe]) mask |= 1u << probe;
            std::fprintf(stderr, "[snowball collision] pos=%d,%d velocity=%d,%d size=%d probes=%08x breakable=%u iteration=%d solid_probes=%u breakable_probes=%u\\n",
                self->mPosX, self->mPosY, self->mVelX, self->mVelY,
                self->mBallSize, mask, unsigned(self->mHitBreakable), iter,
                pcSolidProbes, pcBreakableProbes);
        }
'''
    text = text.replace(old, diagnostic + old)
    return text
