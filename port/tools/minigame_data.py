"""Canonical minigame graphics/configuration storage and pointer relocation.

Only resource/state regions and reviewed plain C callbacks are included.
Native C++ scene vtables and member-function records are handled separately.
"""
import re
import struct

RANGES = {
    4: [(0x020b944c,0x020b948c),(0x020b9e00,0x020bbf4c),
        (0x020bbf94,0x020bc038),(0x020bc070,0x020bc0bc),
        (0x020bc150,0x020bc8bc),(0x020bcaa0,0x020beb74),
        (0x020bf3e8,0x020bf428),(0x020bf9e4,0x020bfec0)],
    6: [(0x0212f3ac,0x0212f4c4),(0x0213fff0,0x02140000),(0x0214009c,0x02140114),
        (0x0212b890,0x0212b8ac),(0x0212b8ac,0x0212c9e4),(0x0212e2c0,0x0212e308),(0x0212e308,0x0212e450),(0x0212e450,0x0212e4f4),(0x0212e4f4,0x0212e574),(0x0212e848,0x0212e8e0),(0x0212e8e8,0x0212e954),(0x0212e954,0x0212eb0c),(0x0212ecec,0x0212ed14),
        (0x0212dff8,0x0212e02c),(0x0212e054,0x0212e058),(0x0212e05c,0x0212e060),
        (0x0212e094,0x0212e0b0),(0x0212e130,0x0212e1a8),
        (0x0212f0f0,0x0212f3ac),
        (0x0212eb0c,0x0212ebac),(0x0213d954,0x0213d960),(0x0213d974,0x0213d9c8),
        (0x0212ebac,0x0212ecec),(0x0213daa4,0x0213daac),(0x0213db6c,0x0213dbb4),
        (0x0212e1a8,0x0212e2c0),
        (0x0213e320,0x0213e398),(0x021428cc,0x02142950),(0x02142aa4,0x02142bdc),(0x0213b838,0x0213b910),(0x02141640,0x02141660),
        (0x0212efc4,0x0212f0c8),(0x0213f9d0,0x0213fa08),
        (0x02133600,0x0213ac48),(0x0213ac48,0x0213adb8),(0x0213adb8,0x0213aec0),
        (0x0213af18,0x0213afd0),(0x0213b098,0x0213b0a4),
        (0x0213cccc,0x0213cce0),(0x02140358,0x02140438),
        (0x0213b0d8,0x0213b0ec),(0x0213b0f4,0x0213b19c),(0x0213b1a4,0x0213b22c),(0x0213b22c,0x0213b238),
        (0x0213b2c4,0x0213b2d8),(0x0213b2e0,0x0213b2f4),
        (0x0213b314,0x0213b31c),(0x0213b31c,0x0213b3a4),(0x0213b3a4,0x0213b3bc),
        (0x0213b3c4,0x0213b3d8),(0x0213b3e0,0x0213b3f4),
        (0x021404c4,0x02140538),(0x02140538,0x02140808),(0x021408cc,0x021408d8),
        (0x0214092c,0x02140938),(0x02140944,0x0214095c),
        (0x02140990,0x02141640),
        (0x0213b9ac,0x0213b9ec),(0x0213bb08,0x0213bb38),(0x0213bb4c,0x0213bbac),
        (0x0213bc44,0x0213bc48),(0x0213bcb0,0x0213bcc4),(0x0213bcd8,0x0213bcec),
        (0x0213bd18,0x0213bdac),(0x02141768,0x02141774),
        (0x0213bf0c,0x0213bf18),(0x0213bf34,0x0213bf48),
        (0x0213bfe0,0x0213bfe8),(0x0213bff0,0x0213bff8),(0x0213c018,0x0213c020),
        (0x0213c038,0x0213c040),(0x0213c064,0x0213c150),
        (0x0213c264,0x0213c26c),(0x0213c2ac,0x0213c2b4),(0x0213c2e4,0x0213c300),(0x0213c394,0x0213c3d4),
        (0x0213c3fc,0x0213c404),(0x0213c44c,0x0213c45c),(0x0213c4dc,0x0213c50c),(0x0213c5a0,0x0213c5c8),
        (0x0213c5e8,0x0213c5fc),
        (0x0213cb48,0x0213cb64),(0x0213cb6c,0x0213cb98),
        (0x0213ca9c,0x0213cab0),(0x0213cbb4,0x0213cbe0),(0x02142184,0x02142188),
        (0x0213cdec,0x0213cdf4),(0x0213ce70,0x0213cf08),
        (0x0213cfa0,0x0213cfc0),(0x0213d09c,0x0213d0b4),(0x0213d0c4,0x0213d1b0),
        (0x0213d338,0x0213d350),(0x0213d370,0x0213d4cc),
        (0x0213d564,0x0213d578),(0x0213d5b4,0x0213d5c8),(0x0213d5e0,0x0213d660),
        (0x021424ec,0x0214250c),
        (0x0213d6f4,0x0213d704),(0x0213d744,0x0213d758),(0x0213d770,0x0213d7e4),
        (0x02142558,0x021425a8),
        (0x0213dc94,0x0213dc9c),(0x0213dd34,0x0213dd40),(0x0213dd4c,0x0213dd84),
        (0x0213dd94,0x0213e244),(0x0213fd44,0x0213fd4c),(0x0213fda8,0x0213fec0),
        (0x021427ac,0x021427bc),(0x02142804,0x02142820)],
}

# Smart Ball's sprite pointers, shuffle table, file IDs and writable score
# buffers. Keep the adjacent ARM RTTI/vtables outside the hosted data ranges.
RANGES[6].extend([
    (0x0213ec04, 0x0213ec10),
    (0x0213ecb8, 0x0213eccc),  # localized result-screen descriptor pointers
    (0x0213eed0, 0x0213eef4),
    (0x0213ef8c, 0x0213f4fc),
    (0x02142c1c, 0x02142cc0),
])


def region(ov,address):
    return next(((ov,a,b) for a,b in RANGES.get(ov,[]) if a<=address<b),None)


def inventory(root):
    labels, relocations, functions = {}, {}, {}
    for ov in RANGES:
        text=(root/f'config/arm9/overlays/ov{ov:03}/symbols.txt').read_text()
        functions[ov]={int(a,16):n for n,a in re.findall(
            r'^(\S+) kind:function\([^\n]*?addr:0x([\da-fA-F]+)',text,re.M)}
        for name,address in re.findall(r'^(data_ov\d+_\w+) kind:(?:data\([^)]*\)|bss) addr:0x([0-9a-f]+)',text,re.M):
            address=int(address,16)
            if region(ov,address): labels[name]=(ov,address)
    for ov in RANGES:
        for line in (root/f'config/arm9/overlays/ov{ov:03}/relocs.txt').read_text().splitlines():
            m=re.fullmatch(r'from:0x([0-9a-f]+) kind:load to:0x([0-9a-f]+) module:(.*)',line)
            if not m: continue
            source,target=int(m[1],16),int(m[2],16)
            if not region(ov,source): continue
            candidates=[int(n) for n in re.findall(r'\d+',m[3])]
            data=[r for candidate in candidates if (r:=region(candidate,target))]
            if len(data)==1:
                relocations[ov,source]=('data',data[0],target)
            elif candidates==[ov] and target in functions[ov] and functions[ov][target].startswith('func_'):
                relocations[ov,source]=('function',functions[ov][target],target)
            else: raise ValueError('Unresolved minigame resource relocation: '+line)
    # Cup's shared model helper uses plain C functions with an unadjusted
    # receiver. Treat the second word as required zero, not an ARM PMF tag.
    model_callbacks = [address for (ov,address), item in relocations.items()
                       if ov == 6 and 0x0213adb8 <= address < 0x0213ae00
                       and item[0] == 'function']
    image = (root/'extracted/overlays/overlay_0006.bin').read_bytes()
    if len(model_callbacks) != 7 or any(struct.unpack_from('<I', image, address-0x020bfec0+4)[0]
                                        for address in model_callbacks):
        raise ValueError('Cup model callback layout changed')
    shared_callbacks = [address for (ov,address), item in relocations.items()
                        if ov == 6 and 0x0213ac48 <= address < 0x0213acc0
                        and item[0] == 'function']
    if len(shared_callbacks) != 15 or any(struct.unpack_from('<I', image, address-0x020bfec0+4)[0]
                                          for address in shared_callbacks):
        raise ValueError('Shared 3D model callback layout changed')
    # Trampoline Time's original raw object constructors install these
    # five-slot C callback tables. The following ARM RTTI headers are separate
    # and must not be interpreted as callable entries.
    trampoline_tables = {
        0x0213b2c4: ('func_ov006_020cafac', 'func_ov006_020cafa4',
                     'func_ov006_020caf44', 'func_ov006_020caf4c',
                     'func_ov006_020cd720'),
        0x0213b3c4: (None, None, None, None, 'func_ov006_020cd720'),
        0x0213b2e0: ('func_ov006_020c8e88', 'func_ov006_020c8e80',
                     'func_ov006_020c8dd4', 'func_ov006_020c8ddc',
                     'func_ov006_020cd6d8'),
        0x0213b3e0: (None, None, None, None, 'func_ov006_020cd6d8'),
    }
    for table, slots in trampoline_tables.items():
        for index, expected in enumerate(slots):
            address = table + index * 4
            entry = relocations.get((6, address))
            if expected is None:
                if entry is not None or struct.unpack_from('<I', image, address-0x020bfec0)[0]:
                    raise ValueError(f'Trampoline Time null callback changed: {address:x}')
            elif not entry or entry[:2] != ('function', expected):
                raise ValueError(f'Trampoline Time callback changed: {address:x}')
    # The animation selector dereferences pointers to mutable file handles.
    # Keep their storage shared with the original resource load routine.
    for index, target in enumerate((0x02140590, 0x02140560, 0x02140580)):
        address = 0x0213b22c + index * 4
        entry = relocations.get((6, address))
        if not entry or entry[0] != 'data' or entry[2] != target:
            raise ValueError(f'Trampoline animation handle changed: {address:x}')
    # Object state records are copied as two words by the supplied routines.
    # All reviewed handlers are ordinary C functions with zero adjustment.
    for start, end in ((0x0213b0f4, 0x0213b19c), (0x0213b1a4, 0x0213b22c),
                       (0x0213b31c, 0x0213b3a4)):
        for address in range(start, end, 8):
            entry = relocations.get((6, address))
            if (not entry or entry[0] != 'function'
                    or struct.unpack_from('<I', image, address-0x020bfec0+4)[0]):
                raise ValueError(f'Trampoline object state callback changed: {address:x}')
    # Four contiguous objects share interior labels used by the scene. The
    # generic symbol storage would allocate each label independently.
    initializer = (root/'src/unnamed/ov006/__sinit_ov006_0212fc7c.c').read_text()
    extent = re.search(r'__cxa_vec_ctor\(data_ov006_02140990,\s*(\d+),\s*(0x[0-9a-f]+),',
                       initializer)
    if not extent or int(extent[1]) * int(extent[2], 16) != 0x02141640 - 0x02140990:
        raise ValueError('Trampoline object array layout changed')
    sprite_initializer = (root/'src/unnamed/ov006/__sinit_ov006_0212f660.c').read_text()
    sprite_extent = re.search(r'__cxa_vec_ctor\(&data_ov006_021404d8,\s*(\d+),\s*(0x[0-9a-f]+),',
                              sprite_initializer)
    if not sprite_extent or int(sprite_extent[1]) * int(sprite_extent[2], 16) != 0x02140538 - 0x021404d8:
        raise ValueError('3D minigame sprite pool extent changed')
    # Static texture transform descriptor uses native pointers to its tables,
    # material name and mutable entry, accessed by the supplied engine code.
    texture_fields = {0x0213b3a8: 0x0212e05c, 0x0213b3ac: 0x0212e054,
                      0x0213b3b0: 0x0212e130, 0x0213b3b8: 0x0212e094,
                      0x0212e098: 0x0213b314}
    for address, target in texture_fields.items():
        entry = relocations.get((6, address))
        if not entry or entry[0] != 'data' or entry[2] != target:
            raise ValueError(f'Trampoline texture transform pointer changed: {address:x}')
    if (struct.unpack_from('<H', image, 0x0213b3a4-0x020bfec0)[0] != 30
            or struct.unpack_from('<H', image, 0x0213b3b4-0x020bfec0)[0] != 1):
        raise ValueError('Trampoline texture transform extent changed')
    # The shared 3D base decompresses the selected language's local sprite
    # resource through this table, so all five pointers must be native.
    for address in range(0x0213c5e8, 0x0213c5fc, 4):
        entry = relocations.get((6, address))
        if not entry or entry[0] != 'data' or entry[1][0] != 4:
            raise ValueError(f'3D minigame language sprite pointer changed: {address:x}')
    # Six existing Trampoline Terror spawn definitions contain four
    # native data references apiece. Preserve the contiguous array and
    # the referenced local vectors rather than standalone label buffers.
    for index in range(6):
        for slot in range(1, 5):
            address = 0x0212f2b0 + index * 0x14 + slot * 4
            entry = relocations.get((6, address))
            if not entry or entry[0] != 'data' or entry[1] != (6, 0x0212f0f0, 0x0212f3ac):
                raise ValueError(f'Trampoline Terror spawn reference changed: {address:x}')
    # The Jump2 board's raw callback records are supplied C routines with
    # zero receiver adjustment. Character member callbacks use the separate
    # host callback generator. Keep the mutable animation pointers shared.
    for address in range(0x0213af18, 0x0213afd0, 8):
        entry = relocations.get((6, address))
        if (not entry or entry[0] != 'function'
                or struct.unpack_from('<I', image, address-0x020bfec0+4)[0]):
            raise ValueError(f'Jump board state callback changed: {address:x}')
    for index, target in enumerate((0x02140430, 0x0214040c, 0x02140424)):
        entry = relocations.get((6, 0x0213b098 + index * 4))
        if not entry or entry[0] != 'data' or entry[2] != target:
            raise ValueError('Jump character animation reference changed')
    for address in range(0x0213cccc, 0x0213cce0, 4):
        entry = relocations.get((6, address))
        if not entry or entry[0] != 'data':
            raise ValueError(f'Jump2 sprite reference changed: {address:x}')
    # Jump uses the supplied plain C state functions rather than member
    # callbacks. Keep its profile and RTTI out of the resource ranges.
    jump_states = (0x0213cb4c, 0x0213cb54, 0x0213cb5c, 0x0213cb6c,
                   0x0213cb74, 0x0213cb7c, 0x0213cb84)
    for address in jump_states:
        entry = relocations.get((6, address))
        if (not entry or entry[0] != 'function'
                or struct.unpack_from('<I', image, address-0x020bfec0+4)[0]):
            raise ValueError(f'Jump scene state callback changed: {address:x}')
    for address in range(0x0213cbb4, 0x0213cbc8, 4):
        entry = relocations.get((6, address))
        if not entry or entry[0] != 'data':
            raise ValueError(f'Jump sprite reference changed: {address:x}')
    # Bingo Ball's result labels are selected by language at runtime. Each
    # descriptor's +0x54 points to an OAM entry used by the results renderer.
    for index in range(5):
        address = 0x0213ecb8 + index * 4
        entry = relocations.get((6, address))
        target = struct.unpack_from('<I', image, address - 0x020bfec0)[0]
        label = relocations.get((6, target + 0x54))
        if not entry or entry[0] != 'data' or entry[2] != target or not label or label[0] != 'data':
            raise ValueError(f'Bingo Ball result language descriptor changed: {address:x}')
    return labels,relocations


def owned_names(root):
    return set(inventory(root)[0]) | {'data_ov006_021427d4', 'data_ov006_0214236c', 'data_ov006_02142490', 'data_ov006_02141774', 'data_ov006_0214250c', 'data_ov006_021425a8'} | {'data_ov004_' + a for a in (
        '020bf428','020bf490','020bf4f8','020bf560','020bf5d4','020bf648')}


def function_targets(root):
    return {v[1] for v in inventory(root)[1].values() if v[0]=='function'}


def panel_sprite_references(root):
    source = (root / 'src/unnamed/ov006/__sinit_ov006_02131fa4.c').read_text()
    references = {}
    for row, index, name, source_index in re.findall(
            r'data_ov006_021427d4\.([xy])\[(\d+)\] = (data_ov006_\w+)\[(\d+)\];', source):
        references[(0 if row == 'x' else 3) + int(index)] = (name, int(source_index))
    if set(references) != set(range(6)):
        raise ValueError('Puzzle Panel sprite table roster changed')
    return [references[i] for i in range(6)]


def memory_sprite_references(root, sequel=False):
    source = (root / ('src/actors/dScMgMemory2_c.cpp' if sequel else 'src/minigames/d_s_mg_memory.cpp')).read_text()
    name,count = ('data_ov006_02142490',23) if sequel else ('data_ov006_0214236c',15)
    table = re.search(rf'void \*{name}\[{count}\] = \{{(.*?)\}};', source, re.S)
    if not table:
        raise ValueError('Missing Memory sprite table')
    slots = [int(i) for i in re.findall(r'data_ov006_02133810\[(\d+)\]', table[1])]
    if sorted(slots) != list(range(count)):
        raise ValueError('Memory sprite table roster changed')
    return [('data_ov006_02133810', slot) for slot in slots]


def card_sprite_references(root):
    source = (root / 'src/minigames/d_s_mg_card.cpp').read_text()
    table = re.search(r'void \*data_ov006_02141774\[15\] = \{(.*?)\};', source, re.S)
    if not table:
        raise ValueError('Missing Card sprite table')
    slots = [int(i, 0) for i in re.findall(r'data_ov006_02133810\[(0x[0-9a-f]+|\d+)\]', table[1])]
    if sorted(slots) != list(range(15)):
        raise ValueError('Card sprite table roster changed')
    return [('data_ov006_02133810', slot) for slot in slots]


def mcarlo_sprite_references(root, sequel=False):
    filename = 'd_s_mg_m_carlo2.cpp' if sequel else 'd_s_mg_m_carlo.cpp'
    source = (root / 'src/minigames' / filename).read_text()
    declaration, count = ('Carlo2SpriteWords data_ov006_021425a8', 23) if sequel else ('int data_ov006_0214250c[19]', 19)
    table = re.search(re.escape(declaration) + r' = \{(.*?)\};', source, re.S)
    if not table:
        raise ValueError('Missing Pair-a-Gone sprite table')
    slots = [int(i) for i in re.findall(r'data_ov006_02133810\[(\d+)\]', table[1])]
    if sorted(slots) != list(range(count)):
        raise ValueError('Pair-a-Gone sprite table roster changed')
    return [('data_ov006_02133810', slot) for slot in slots]


def write_sources(root,directory):
    labels,relocations=inventory(root)
    lines=['.386','.model flat','.data']
    lines += [f'EXTERN _{name}:PROC' for name in sorted(function_targets(root))]
    for ov,ranges in RANGES.items():
        raw=(root/f'extracted/overlays/overlay_{ov:04}.bin').read_bytes()
        base=0x020ad660 if ov==4 else 0x020bfec0
        for start,end in ranges:
            block=f'pc_mg_data_{ov}_{start:x}'
            lines+=['ALIGN 4',f'PUBLIC _{block}',f'_{block} LABEL BYTE']
            address=start
            while address<end:
                for name,(module,value) in labels.items():
                    if module==ov and value==address: lines += [f'PUBLIC _{name}',f'_{name} LABEL BYTE']
                item=relocations.get((ov,address))
                if item:
                    if address-base+4<=len(raw) and struct.unpack_from('<I',raw,address-base)[0]!=item[2]:
                        raise ValueError('Resource relocation does not match supplied image')
                    if item[0]=='function': lines.append(f'DD OFFSET _{item[1]}')
                    else:
                        module,low,_=item[1]
                        lines.append(f'DD OFFSET _pc_mg_data_{module}_{low:x} + {item[2]-low}')
                    address+=4
                else:
                    # Stop at interior labels and relocation sites, preserving aliasing.
                    count=min(16,end-address)
                    for n in range(1,count):
                        if (ov,address+n) in relocations or (ov,address+n) in labels.values(): count=n;break
                    values=raw[address-base:address-base+count] if address-base<len(raw) else bytes(count)
                    values=values.ljust(count,b'\0')
                    lines.append('DB '+','.join(f'0{v:02x}h' for v in values))
                    address+=count
    # Its initializer copies six already relocated sprite pointers. Generate
    # the destination storage from those same local relocation records.
    for table,references in (('data_ov006_021427d4',panel_sprite_references(root)),
                             ('data_ov006_0214236c',memory_sprite_references(root)),
                             ('data_ov006_02142490',memory_sprite_references(root,sequel=True)),
                             ('data_ov006_02141774',card_sprite_references(root)),
                             ('data_ov006_0214250c',mcarlo_sprite_references(root)),
                             ('data_ov006_021425a8',mcarlo_sprite_references(root,sequel=True))):
        lines += ['ALIGN 4',f'PUBLIC _{table}',f'_{table} LABEL BYTE']
        for name,index in references:
            ov,address=labels[name]
            kind,target_region,target=relocations[ov,address+index*4]
            if kind != 'data':
                raise ValueError(f'{table} sprite pointer is not a data relocation')
            module,low,_=target_region
            lines.append(f'DD OFFSET _pc_mg_data_{module}_{low:x} + {target-low}')
    lines.append('END')
    directory.mkdir(parents=True,exist_ok=True)
    output=directory/'minigame_resources.asm'
    text='\n'.join(lines)+'\n'
    if not output.exists() or output.read_text()!=text: output.write_text(text)
    return [output.as_posix()]
