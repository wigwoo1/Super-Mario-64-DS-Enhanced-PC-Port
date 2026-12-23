"""Audit original and linked native crusher profiles and resource handles."""
import struct

CRUSHERS = (
    (25, 0x021111a0, 0x0211382c, 0x02113814, 162, 72, 'daDkk_c', 'grindel',
     (0x02113a88, 0x02113a90, 0x02112d28, 0, 0x1a0000, 0x170000),
     ((0x02113a88, 0x2dc), (0x02113a90, 0x2dd))),
    (91, 0x02130f00, 0x02135150, 0x02135138, 161, 71, 'daDsn_c', 'thwomp',
     (0x02135620, 0x02135618, 0x02135100, 0x02135610, 0x140000, 0xe6000),
     ((0x02135620, 0x2f4), (0x02135618, 0x2f6), (0x02135610, 0x2f5))),
)


def audit_native(root, args, named, pe_bytes):
    for overlay, base, profile, table, actor, flags, cls, label, words, handles in CRUSHERS:
        image = (root / f'extracted/overlays/overlay_{overlay:04d}.bin').read_bytes()
        original = struct.unpack_from('<IHH5I', image, profile-base)
        expected = (actor, flags, 0x12000002, 0x100000, 0x200000, 0x1000000, 0x1000000)
        if original[1:] != expected:
            raise ValueError(f'{label}: original profile differs')
        if struct.unpack_from('<6I', image, table-base) != words:
            raise ValueError(f'{label}: original resource table differs')
        native = struct.unpack('<IHH5I', pe_bytes(args.exe, named(f'pc_{label}_profile'), 28))
        if native != (named(f'{cls}_classInit'), *expected):
            raise ValueError(f'{label}: linked profile or factory differs')
        source = (root / f'src/actors/{cls}.cpp').read_text(encoding='utf-8')
        for address, file_id in handles:
            symbol = f'data_ov{overlay:03d}_{address:08x}'
            if f'{symbol}(0x{file_id:x})' not in source:
                raise ValueError(f'{label}: original resource construction changed')
            actual = struct.unpack('<2I', pe_bytes(args.exe, named(symbol), 8, allow_zero_tail=True))
            if actual != (0, 0):
                raise ValueError(f'{label}: resource handle was unexpectedly initialized')
    print('PASS: Grindel and Thwomp original profiles, resource tables, factories and lazy handles')
