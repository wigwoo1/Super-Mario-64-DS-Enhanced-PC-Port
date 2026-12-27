"""Check Spindel's linked profile and lazy handles against the local original."""
import struct


def audit_native(root, args, named, pe_bytes):
    image = (root / 'extracted/overlays/overlay_0025.bin').read_bytes()
    base = 0x021111a0
    original = struct.unpack_from('<IHH5I', image, 0x0211373c - base)
    expected = (163, 73, 0x12000002, 0, 0x320000, 0x2000000, 0x2000000)
    if original[1:] != expected:
        raise ValueError('Spindel original profile changed')
    linked = struct.unpack('<IHH5I', pe_bytes(args.exe, named('pc_spindel_profile'), 28))
    if linked != (named('daDgr_c_classInit'), *expected):
        raise ValueError('Spindel linked profile changed')
    table = struct.unpack_from('<6I', image, 0x02113814 - base)
    if table != (0x02113a88, 0x02113a90, 0x02112d28, 0, 0x1a0000, 0x170000):
        raise ValueError('Spindel original resource table changed')
    for symbol, file_id in (('data_ov025_02113a68', 730), ('data_ov025_02113a60', 731)):
        if struct.unpack('<2I', pe_bytes(args.exe, named(symbol), 8, allow_zero_tail=True)) != (0, 0):
            raise ValueError('Spindel handle must initialize lazily: ' + symbol)
    if struct.unpack_from('<4sHH', image, 0x02112c28 - base) != (b'CLPS', 8, 1):
        raise ValueError('Spindel collision surface changed')
    print('PASS: Spindel profile, factory, resource table, collision header and lazy handles')
