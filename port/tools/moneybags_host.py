"""Use native callbacks and deferred resources for the recovered Moneybags."""
import re


def transform(text):
    def replace(old, new):
        nonlocal text
        assert text.count(old) == 1, old
        text = text.replace(old, new)

    for kind in ('GmchModelFileHandle', 'GmchAnimationFileHandle'):
        pattern = rf'{kind}\((?:u32|unsigned int) fileID\)(?:;| \{{ pc_sharedfile_handle_construct\(this, fileID\); \}})'
        text, count = re.subn(pattern, f'{kind}(u32 fileID) : fileId(fileID), file(nullptr) {{}}', text)
        assert count == 1, kind
        pattern = rf'~{kind}\(\)(?:;| \{{ pc_sharedfile_handle_destroy\(this\); \}})'
        text, count = re.subn(pattern, f'~{kind}() {{}}', text)
        assert count == 1, kind

    callbacks = 'struct StatePair { void (*enter)(daGmch_c *); void (*update)(daGmch_c *); };\n'
    for n in range(9):
        callbacks += f'static void pc_moneybags_enter_{n}(daGmch_c *a) {{ a->EnterState{n}(); }}\n'
        callbacks += f'static void pc_moneybags_update_{n}(daGmch_c *a) {{ a->UpdateState{n}(); }}\n'
    replace('struct StatePair { StatePmf enter, update; };', callbacks)
    replace('typedef void (daGmch_c::*StateFn)();', '''
// Read-only diagnostics, enabled only for an explicitly requested test run.
static void pc_moneybags_trace(daGmch_c *a, const char *event) {
    const char *path = std::getenv("SM64DS_PC_MONEYBAGS_TRACE");
    if (!path || !*path) return;
    if (event[0] == 't' && ntr::rt_frame() % 10) return;
    static FILE *file = nullptr;
    if (!file) {
        file = std::fopen(path, "w");
        if (file) std::fputs("tick,event,uid,state,phase,amount,timer,x,y,z,flags,hit,other,alive\\n", file);
    }
    if (!file) return;
    std::fprintf(file, "%llu,%s,%u,%d,%u,%u,%u,%d,%d,%d,%08x,%08x,%u,%u\\n",
        static_cast<unsigned long long>(ntr::rt_frame()), event, a->uniqueID,
        a->mStateIndex, unsigned(a->mPhase), unsigned(a->mState), unsigned(a->mTimer),
        a->mPosX, a->mPosY, a->mPosZ, a->mFlags, a->mdCcAc_c.hitFlags,
        a->mdCcAc_c.otherOwner, unsigned(a->aliveState));
    std::fflush(file);
}
''')
    replace('    if (JumpedOnByPlayer(mdCcAc_c, *player) != 0) {' + chr(10),
            '    if (JumpedOnByPlayer(mdCcAc_c, *player) != 0) {' + chr(10) +
            '        pc_moneybags_trace(this, "stomp");' + chr(10))
    for signature, event in (('int daGmch_c::Behavior()', 'tick'),
                             ('void daGmch_c::SpawnCoinsAndDie()', 'coins'),
                             ('void daGmch_c::OnTurnIntoEgg(Player &player)', 'egg')):
        replace(signature + '\n{', signature + '\n{\n    pc_moneybags_trace(this, "' + event + '");')
    replace('    mMatrix = IDENTITY_MATRIX4X3;\n    UpdateDrawMatrices();\n    return 1;',
            '    mMatrix = IDENTITY_MATRIX4X3;\n    UpdateDrawMatrices();\n'
            '    pc_moneybags_trace(this, "spawn");\n    return 1;')
    for n in range(9):
        old = f'{{ {"(StatePmf)" if n == 1 else ""}&daGmch_c::EnterState{n}, &daGmch_c::UpdateState{n} }}'
        replace(old, f'{{ pc_moneybags_enter_{n}, pc_moneybags_update_{n} }}')
    replace('    StateFn *p = ((StateFn *)mStatePmfPair) + 1;\n    (this->*(*p))();',
            '    static_cast<StatePair *>(mStatePmfPair)->update(this);')
    replace('    StateFn *p = (StateFn *)mStatePmfPair;\n    (this->*(*p))();',
            '    static_cast<StatePair *>(mStatePmfPair)->enter(this);')
    replace('mStatePmfPair = (void *)((int)&data_ov081_02128f40 + (n << 4));',
            'mStatePmfPair = &data_ov081_02128f40[n];')

    anchor = '    extern Matrix4x3 IDENTITY_MATRIX4X3;'
    init = '\n'
    handles = [('GmchModelFileHandle', 'ed4', 0x2fd),
               ('GmchAnimationFileHandle', 'edc', 0x300),
               ('GmchAnimationFileHandle', 'ee4', 0x301),
               ('GmchAnimationFileHandle', 'ecc', 0x2fe),
               ('GmchAnimationFileHandle', 'ec4', 0x2ff)]
    for kind, suffix, _ in handles[1:]:
        init += f'    extern {kind} data_ov081_02128{suffix};\n'
    init += '    static const bool handlesReady = [] {\n'
    for _, suffix, file_id in handles:
        init += f'        data_ov081_02128{suffix}.Construct({file_id});\n'
    init += '        return true;\n    }();\n    (void)handlesReady;'
    replace(anchor, anchor + init)
    # Preserve the cartridge animation order, referencing live native handles.
    text += '\nvoid *data_ov081_021280d8[4] = { &data_ov081_02128edc, &data_ov081_02128ee4, &data_ov081_02128ecc, &data_ov081_02128ec4 };\n'
    replace('int daGmch_c::Render()\n{', 'int daGmch_c::Render()\n{\n    pc_render_probe::Scope probe(this, 0, &mModelAnim.mat4x3);')
    text += '''
static_assert(sizeof(daGmch_c) == 0x3f4, "Moneybags native actor size");
static_assert(offsetof(daGmch_c, mHolder) == 0xd0, "Moneybags native holder");
static_assert(offsetof(daGmch_c, mStatePmfPair) == 0x3dc, "Moneybags native state storage");
'''
    return '#include <cstddef>\n#include "hal/actor_render_probe.h"\n' + text
