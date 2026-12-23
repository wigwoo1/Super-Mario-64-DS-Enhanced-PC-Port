"""Verify original and linked Tick Tock Clock cog profiles."""
import struct

PROFILES = (
    (0x02112aa4, 'mecha10', 'CT_MECHA10', 119, 242, 2, 0x1000000),
    (0x02112ac0, 'mecha12l', 'CT_MECHA12L', 121, 244, 3, 0x250000),
    (0x02112adc, 'mecha12s', 'CT_MECHA12S', 122, 245, 3, 0x250000),
)
HANDLES = ((0x02112c78,1486),(0x02112c68,1487),(0x02112c70,1490),(0x02112c60,1491))


def audit_native(root,args,named,pe_bytes):
    image=(root/'extracted/overlays/overlay_0035.bin').read_bytes()
    for address,label,factory,actor,priority,flags,radius in PROFILES:
        expected=(actor,priority,flags,0x60000,radius,0x1000000,0)
        original=struct.unpack_from('<IHH5I',image,address-0x021111a0)
        if original[1:]!=expected:
            raise ValueError(f'{label}: original profile changed')
        native=struct.unpack('<IHH5I',pe_bytes(args.exe,named(f'pc_{label}_profile'),28))
        if native!=(named(f'daObjCtMecha10_c_classInit_{factory}'),*expected):
            raise ValueError(f'{label}: native factory or profile differs')
    source=(root/'src/actors/daObjCtMecha10_c.cpp').read_text()
    for address,file_id in HANDLES:
        symbol=f'data_ov035_{address:08x}'
        if f'{symbol}({file_id})' not in source:
            raise ValueError(f'{symbol}: original resource ID changed')
        if pe_bytes(args.exe,named(symbol),8,allow_zero_tail=True)!=bytes(8):
            raise ValueError(f'{symbol}: expected lazy resource handle')
    print('PASS: three clock-cog profiles, factories and original lazy resources')
