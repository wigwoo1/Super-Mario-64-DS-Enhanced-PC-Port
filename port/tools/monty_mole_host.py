"""Native startup bindings for the recovered Monty Mole and thrown rock."""
import struct
from battlefield_platform_host import lazy_handles


def transform(root, text):
    image = (root / 'extracted/overlays/overlay_0080.bin').read_bytes()
    base = 0x02123740
    profiles = (
        (0x02127fec, (0x021249e0, 310, 307, 2, 0x50000, 0x50000, 0x1000000, 0)),
        (0x02128008, (0x02124998, 311, 308, 2, 0x1e000, 0x1e000, 0x1000000, 0)),
    )
    for address, expected in profiles:
        if struct.unpack_from('<IHHIiiii', image, address-base) != expected:
            raise ValueError('Monty Mole original profile changed')
    if struct.unpack_from('<4I', image, 0x0212766c-base) != (
            0x021283e8, 0x021283d0, 0x021283d8, 0x021283e0):
        raise ValueError('Monty Mole original animation order changed')

    def replace(old, new):
        nonlocal text
        if text.count(old) != 1:
            raise ValueError('Monty Mole source anchor changed: ' + old)
        text = text.replace(old, new, 1)

    replace('#include "Player.h"', '#include "Player.h"\n#include "hal/monty_mole_trace.h"')

    # File services are not ready during C++ global initialization. Preserve
    # handle storage and IDs, then construct the actual native handles on use.
    text = lazy_handles(text, ('ChoropuModelFile', 'ChoropuAnimationFilePtr'))
    for cls in ('daChoropu_c', 'daChoro_Rock_c'):
        text = text.replace(f's32 {cls}::', f'int {cls}::')
    helper = '''static void pc_monty_resources_ready()
{
    static const bool handlesReady=[] {
        data_ov080_021283c0.Construct(0x2d1);
        data_ov080_021283c8.Construct(0x2d6);
        data_ov080_021283e8.Construct(0x2d2);
        data_ov080_021283d0.Construct(0x2d3);
        data_ov080_021283d8.Construct(0x2d4);
        data_ov080_021283e0.Construct(0x2d5);
        if (*reinterpret_cast<const unsigned *>(&data_ov002_0210d9d8)==0)
            data_ov002_0210d9d8.Construct(0x9c0f);
        return true;
    }();
    (void)handlesReady;
}

'''
    anchor = 'int daChoropu_c::InitResources()\n{'
    replace(anchor, helper + anchor + '\n    pc_monty_resources_ready();\n')
    anchor = 'int daChoro_Rock_c::InitResources()\n{'
    replace(anchor, anchor + '\n    pc_monty_resources_ready();\n')
    # These original height curves remain private generated data. The typed
    # state table already defined by the recovered source is compiled natively.
    for address, count in ((0x0212767c, 18), (0x021276c4, 20)):
        values = struct.unpack_from(f'<{count}i', image, address-base)
        declaration = f'extern int data_ov080_{address:08x}[];'
        definition = f'int data_ov080_{address:08x}[] = {{' + ','.join(map(str, values)) + '};'
        if declaration in text:
            replace(declaration, definition)
        else:
            # decl_common supplies the declaration for the emerge curve.
            text += '\n' + definition + '\n'
    replace('extern SharedFilePtr *data_ov080_0212766c[];',
            'SharedFilePtr *data_ov080_0212766c[] = {'
            '&data_ov080_021283e8,&data_ov080_021283d0,'
            '&data_ov080_021283d8,&data_ov080_021283e0};')
    for cls, model in (('daChoropu_c', 'mModelAnim'), ('daChoro_Rock_c', 'mModel')):
        anchor = f'int {cls}::Render()\n{{'
        replace(anchor, anchor + f'\n    pc_render_probe::Scope probe(this,0,&{model}.mat4x3);')
        anchor = f'int {cls}::Behavior()\n{{'
        replace(anchor, anchor + '\n    pc_monty_trace::Tick trace(this);')
    return '#include "hal/actor_render_probe.h"\n' + text
