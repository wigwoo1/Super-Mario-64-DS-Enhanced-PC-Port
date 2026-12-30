"""Native allocation for the original Mario Slot scene and touch icon."""

def factory(text):
    start = 'void *dScMgSlot1_c_classInit(void)\n{'
    if text.count(start) != 1:
        raise ValueError('Mario Slot factory changed')
    begin = text.index(start)
    end = text.index('\n}', begin) + 2
    body = """void *dScMgSlot1_c_classInit(void)
{
    static_assert(sizeof(dScMgSlot1_c) == 0x4710, "Mario Slot layout");
    void *storage = fBase_c::operator new(sizeof(dScMgSlot1_c));
    if (!storage) return nullptr;
    auto *scene = ::new (storage) dScMgSlot1_c;
    func_ov006_0210c2b0(reinterpret_cast<char *>(scene->pad_4684));
    func_ov006_0210c2b0(reinterpret_cast<char *>(scene->pad_4690));
    func_ov006_0210c208(reinterpret_cast<char *>(scene->pad_469c));
    return scene;
}"""
    text = text[:begin] + body + text[end:]
    # The recovered initializer calls slot 18 through a cartridge-shaped
    # vtable. MSVC's destructor slots differ, so call the known override.
    call = '((struct Obj *)c)->m48(3);'
    if text.count(call) != 1:
        raise ValueError('Mario Slot initialization callback changed')
    text = text.replace(call, 'OnYoshiTryEat(3);')
    return '#include <new>\n' + text


def shared(text):
    """Use native callable records and C++ object lifetime for the second slot scene."""
    import re
    changes = [
        ('typedef void (dScMgSlot3_c::*SlotState)();', 'using SlotState = PcMinigameCallback<>;'),
        ('(self->*data_ov006_02142bdc[self->mState])();',
         'data_ov006_02142bdc[self->mState](self);'),
    ]
    for old, new in changes:
        if text.count(old) != 1:
            raise ValueError('Mario Slot 3 dispatch changed: ' + old)
        text = text.replace(old, new)
    body = """int *dScMgSlot3_c_classInit(void)
{
    static_assert(sizeof(dScMgSlot3_c) == 0x5044, "Slot 3 layout");
    void *storage = fBase_c::operator new(sizeof(dScMgSlot3_c));
    if (!storage) return nullptr;
    auto *scene = ::new (storage) dScMgSlot3_c;
    func_ov006_020c221c(reinterpret_cast<char *>(scene) + 0x4f38);
    return reinterpret_cast<int *>(scene);
}"""
    text, n = re.subn(r'int \*dScMgSlot3_c_classInit\(void\)\n\{[\s\S]*?\n\}', lambda _: body, text)
    if n != 1:
        raise ValueError('Mario Slot 3 factory changed')
    callbacks = ['0210b1fc', '0210af64', '0210adac', '0210ac3c',
                 '0210ac3c', '0210ac38', '0210ab94', '0210ab90']
    no_args = {'0210ac38', '0210ab90'}
    entries = []
    for name in callbacks:
        call = f'func_ov006_{name}()' if name in no_args else f'func_ov006_{name}(static_cast<char *>(p))'
        entries.append('{+[](void *p) { ' + call + '; }, 0}')
    table = 'SlotState data_ov006_02142bdc[8] = {\n' + ',\n'.join(entries) + '\n};'
    text, n = re.subn(r'SlotState data_ov006_02142bdc\[8\] = \{[\s\S]*?\n\};', lambda _: table, text)
    if n != 1:
        raise ValueError('Mario Slot 3 state table changed')
    return '#include <new>\n#include "ntr/minigame_callback.h"\n' + text
