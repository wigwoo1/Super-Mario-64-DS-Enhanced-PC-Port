"""Verify the native Tick Tock Clock pendulum profile and local data."""
import struct


def audit_native(root, args, named, pe_bytes):
    overlay = (root / 'extracted/overlays/overlay_0065.bin').read_bytes()
    original = struct.unpack_from('<IHH5I', overlay, 0x0211d0c8 - 0x02115ee0)
    linked = struct.unpack('<IHH5I', pe_bytes(args.exe, named('pc_mecha03_profile'), 28))
    if original[1:] != linked[1:] or linked[0] != named('daObjCtMecha03_c_classInit'):
        raise ValueError('pendulum profile or factory differs')
    source = (root / 'src/actors/daObjCtMecha03_c.cpp').read_text()
    for symbol, file_id in (('data_ov065_0211d88c', 1468), ('data_ov065_0211d894', 1469)):
        if f'{symbol}({file_id})' not in source:
            raise ValueError('pendulum original resource changed')
        if struct.unpack('<II', pe_bytes(args.exe, named(symbol), 8, allow_zero_tail=True)) not in ((0, 0), (file_id, 0)):
            raise ValueError('pendulum resource must initialize after filesystem startup')
    surfaces = (root / 'extracted/overlays/overlay_0035.bin').read_bytes()
    offset = 0x02112198 - 0x021111a0
    if struct.unpack_from('<4sHH', surfaces, offset) != (b'CLPS', 8, 2):
        raise ValueError('pendulum collision header changed')
    if pe_bytes(args.exe, named('data_ov035_02112198'), 24) != surfaces[offset:offset+24]:
        raise ValueError('pendulum collision surface differs')
    offset = 0x0211c0b0 - 0x02115ee0
    if pe_bytes(args.exe, named('data_ov065_0211c0b0'), 8) != overlay[offset:offset+8]:
        raise ValueError('pendulum acceleration table differs')
    print('PASS: native pendulum profile, resources, collision and acceleration table')

