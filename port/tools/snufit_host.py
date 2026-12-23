"""Dispatch Snufit's recovered state handlers as native functions."""
import re

STATES = (
    ("650", "02116588", "02116364"),
    ("660", "02116328", "021162c0"),
    ("670", "021168a8", "02116744"),
    ("680", "0211672c", "021165d8"),
)


def transform(text: str) -> str:
    declarations = '''
static int pc_snufit_enter(daYurei_Mucho_c *, daYurei_Mucho_c::State *);
static void pc_snufit_main(daYurei_Mucho_c *, daYurei_Mucho_c::State *);
'''
    anchor = '#include "daYurei_Mucho_c.h"\n'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + declarations, 1)
    init_anchor = 'int daYurei_Mucho_c::InitResources()\n{'
    assert text.count(init_anchor) == 1
    text = text.replace(init_anchor, init_anchor + '\n    if (std::getenv("SM64DS_PC_SNUFIT_TRACE")) { std::fprintf(stderr, "[native Snufit] init actor=%p\\n", (void *)this); std::fflush(stderr); }', 1)
    behavior_anchor = 'int daYurei_Mucho_c::Behavior()\n{'
    assert text.count(behavior_anchor) == 1
    text = text.replace(behavior_anchor, behavior_anchor + '\n    if (std::getenv("SM64DS_PC_SNUFIT_TRACE")) { static void *last; if (last != this) { last = this; std::fprintf(stderr, "[native Snufit] behavior actor=%p state=%p\\n", (void *)this, (void *)mCurrentState); std::fflush(stderr); } }', 1)
    setter = re.compile(r'int daYurei_Mucho_c::func_ov065_0211691c\(State \*s\)\s*\{.*?^\}', re.S | re.M)
    text, count = setter.subn('''int daYurei_Mucho_c::func_ov065_0211691c(State *s)
{
    mCurrentState = s;
    return pc_snufit_enter(this, s);
}''', text, count=1)
    assert count == 1, 'Snufit state setter changed'
    dispatch = re.compile(r'    \{\s*State \*q = mCurrentState;\s*/\* Reads the handler.*?^    \}\n', re.S | re.M)
    text, count = dispatch.subn('    pc_snufit_main(this, mCurrentState);\n', text, count=1)
    assert count == 1, 'Snufit state dispatch changed'
    entries, mains = [], []
    for suffix, enter, main in STATES:
        state = f'data_ov065_0211d{suffix}'
        # Some recovered symbols are declared as scalars and others as arrays.
        # State identity is the symbol address in either case.
        entries.append(f'    if (state == (daYurei_Mucho_c::State *)&{state}) return self->func_ov065_{enter}();')
        mains.append(f'    if (state == (daYurei_Mucho_c::State *)&{state}) {{ (void)self->func_ov065_{main}(); return; }}')
    failure = '    std::fprintf(stderr, "[native Snufit] unknown state=%p\\n", (void *)state);\n    std::fflush(stderr);\n    std::abort();\n}\n'
    text += '\nstatic int pc_snufit_enter(daYurei_Mucho_c *self, daYurei_Mucho_c::State *state)\n{\n'
    text += '    if (std::getenv("SM64DS_PC_SNUFIT_TRACE")) { std::fprintf(stderr, "[native Snufit] enter actor=%p state=%p\\n", (void *)self, (void *)state); std::fflush(stderr); }\n'
    text += '\n'.join(entries) + '\n' + failure
    text += '\nstatic void pc_snufit_main(daYurei_Mucho_c *self, daYurei_Mucho_c::State *state)\n{\n' + '\n'.join(mains) + '\n' + failure
    text += '\nstatic_assert(sizeof(daYurei_Mucho_c) == 0x3e4, "native Snufit size");\n'
    text += 'static_assert(offsetof(daYurei_Mucho_c, mCurrentState) == 0x3bc, "native Snufit state offset");\n'
    render = '    if (b) return 1;\n    mModelAnim.Render(0);'
    assert text.count(render) == 1, 'Snufit model render changed'
    text = text.replace(render, '''    if (b) return 1;
    pc_render_probe::Scope renderProbe(this, 0, &mModelAnim.mat4x3);
    mModelAnim.Render(0);''', 1)
    death = 'int daYurei_Mucho_c::func_ov065_02115f84()\n{'
    assert text.count(death) == 1, 'Snufit death helper changed'
    text = text.replace(death, death + '\n    if (std::getenv("SM64DS_PC_TEST_SNUFIT_STOMP")) { std::fprintf(stderr, "[native Snufit death] uid=%u state=%u\\n", unsigned(uniqueID), unsigned(mDeathState)); std::fflush(stderr); }', 1)
    spawn = '            if (spawned != 0) {'
    assert text.count(spawn) == 1, 'Snufit projectile spawn changed'
    text = text.replace(spawn, spawn + '\n                if (std::getenv("SM64DS_PC_SNUFIT_SHOT_TRACE")) { auto *shot = reinterpret_cast<dActor_c *>(spawned); std::fprintf(stderr, "[native Snufit shot] owner=%u shot=%u\\n", unsigned(uniqueID), unsigned(shot->uniqueID)); std::fflush(stderr); }', 1)
    return '#include <cstddef>\n#include <cstdlib>\n#include <cstdio>\n#include "hal/actor_render_probe.h"\n' + text
