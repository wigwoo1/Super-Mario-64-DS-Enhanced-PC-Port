"""Check both original clock-hand profiles and their native resource bindings."""
import struct


def audit_native(root, args, named, pe_bytes):
    image = (root / 'extracted/overlays/overlay_0013.bin').read_bytes()
    base = 0x021111a0
    for address, label in ((0x021121c0, 'LONG'), (0x021121dc, 'SHORT')):
        original = struct.unpack_from('<IHH5I', image, address - base)
        linked = struct.unpack('<IHH5I', pe_bytes(args.exe, named(f'g_profile_CLOCK_{label}'), 28))
        if linked[0] != named(f'daObjClock_c_classInit_CLOCK_{label}') or linked[1:] != original[1:]:
            raise ValueError(f'clock {label} profile differs')
    for symbol, file_id in (('data_ov013_0211229c', 0x5b1), ('data_ov013_02112294', 0x5b2)):
        words = struct.unpack('<II', pe_bytes(args.exe, named(symbol), 8, allow_zero_tail=True))
        if words not in ((0, 0), (file_id, 0)):
            raise ValueError(f'clock resource {symbol} initialized too early')
    offset = 0x021116ac - base
    if pe_bytes(args.exe, named('data_ov013_021116ac'), 4) != image[offset:offset+4]:
        raise ValueError('clock-hand speed table differs')
    source = (root / 'src/actors/daObjClock_c.cpp').read_text()
    if 'data_0209f2c0 = CLOCK_SETTING_SLOW;' not in source or 'data_0209f2c0 = CLOCK_SETTING_FAST;' not in source:
        raise ValueError('clock selector source changed')
    print('PASS: original clock-hand profiles, resources, speed table and selector source')
