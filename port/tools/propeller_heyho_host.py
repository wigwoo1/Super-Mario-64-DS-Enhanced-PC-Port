"""Host-only callback adapter for Fly Guy's recovered state machine.

The ROM's eight-byte member-function records contain ARM overlay addresses.
Never call those addresses from the native executable. Keep each state object
as an identity token and dispatch its recovered handlers through typed host
calls instead. The matched source and header remain unchanged.
"""
import re


STATES = (
    ("data_ov070_0212359c", "func_ov070_0211ffa8", "func_ov070_0211fd98", "free"),
    ("data_ov070_021235ac", "func_ov070_0211fd60", "func_ov070_0211fae4", "free"),
    ("data_ov070_021235cc", "func_ov070_0211fa80", "func_ov070_0211f6e0", "member"),
    ("data_ov070_021235dc", "func_ov070_0211f694", "func_ov070_0211f62c", "member"),
    ("data_ov070_0212358c", "func_ov070_0211f5f0", "func_ov070_0211f48c", "member"),
    ("data_ov070_021235bc", "func_ov070_0211f450", "func_ov070_0211f368", "free"),
)


def transform(text: str) -> str:
    """Replace raw ROM PMF dispatches with native calls in the generated TU."""
    prototype = (
        "static int pc_flyguy_state_init(daPropeller_Heyho_c *, "
        "daPropeller_Heyho_c::State *);\n"
        "static void pc_flyguy_state_main(daPropeller_Heyho_c *, "
        "daPropeller_Heyho_c::State *);\n\n"
    )
    change_state = re.compile(
        r'extern "C" int FlyGuy_ChangeState\(daPropeller_Heyho_c\s*\*c,\s*'
        r'daPropeller_Heyho_c::State\s*\*p\)\s*\{.*?^\}', re.M | re.S)
    replacement = (
        'extern "C" int FlyGuy_ChangeState(daPropeller_Heyho_c *c, '
        'daPropeller_Heyho_c::State *p)\n{\n'
        '    c->mCurrentState = p;\n'
        '    return pc_flyguy_state_init(c, p);\n'
        '}')
    text, count = change_state.subn(replacement, text, count=1)
    assert count == 1, "Fly Guy state-init dispatch changed"
    header_anchor = '#include "daPropeller_Heyho_c.h"\n'
    assert text.count(header_anchor) == 1
    text = text.replace(header_anchor, header_anchor + prototype, 1)

    main_dispatch = re.compile(
        r'        State \*q = mCurrentState;\n'
        r'        /\* Reads the handler.s pointer word directly.*?\n'
        r'        \}\n', re.S)
    text, count = main_dispatch.subn(
        '        State *q = mCurrentState;\n'
        '        pc_flyguy_state_main(this, q);\n', text, count=1)
    assert count == 1, "Fly Guy state-main dispatch changed"

    for state, _init, _main, _kind in STATES:
        record = re.compile(
            rf'^(daPropeller_Heyho_c::State\s+{state}\s*=\s*)'
            r'\{[^;\n]*\};$', re.M)
        text, count = record.subn(r'\1{};', text, count=1)
        assert count == 1, f"Fly Guy state record changed: {state}"

    init_cases = []
    main_cases = []
    for state, init, main, main_kind in STATES:
        init_cases.append(
            f'    if (state == &{state}) return {init}(self);')
        call = (f'self->{main}();' if main_kind == "member"
                else f'{main}(self);')
        main_cases.append(
            f'    if (state == &{state}) {{ (void){call[:-1]}; return; }}')

    suffix = '''

static int pc_flyguy_state_init(daPropeller_Heyho_c *self,
                                daPropeller_Heyho_c::State *state)
{
'''+"\n".join(init_cases)+'''
    std::abort();
}

static void pc_flyguy_state_main(daPropeller_Heyho_c *self,
                                 daPropeller_Heyho_c::State *state)
{
'''+"\n".join(main_cases)+'''
    std::abort();
}

static_assert(sizeof(daPropeller_Heyho_c) == 0x3e8, "native Fly Guy size");
static_assert(offsetof(daPropeller_Heyho_c, mCurrentState) == 0x3bc,
              "native Fly Guy state pointer offset");
'''
    return '#include <cstddef>\n#include <cstdlib>\n' + text + suffix
