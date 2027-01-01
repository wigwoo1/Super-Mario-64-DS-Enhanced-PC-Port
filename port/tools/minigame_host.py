"""Host-only minigame callback records, recovered from the supplied ROM."""
import re
import struct

STATE_START, STATE_END = 0x020bc8bc, 0x020bca44


def coin_tables(root):
    source = (root / 'src/unnamed/ov006/__sinit_ov006_0213014c.c').read_text()
    result = {}
    for name, slot, constant in re.findall(r'(data_ov006_\w+)\[(\d+)\] = (data_ov006_\w+);', source):
        result.setdefault(name, {})[int(slot)] = constant
    if {name: len(slots) for name, slots in result.items()} != {
        'data_ov006_021417b0': 3, 'data_ov006_021417c8': 4,
        'data_ov006_021417e8': 5, 'data_ov006_02141810': 6,
        'data_ov006_02141840': 6,
    }:
        raise ValueError('Coincentration callback table roster changed')
    return result


def coin_callbacks(root):
    """Resolve the supplied scene's table copies to typed native callbacks."""
    symbols = (root / 'config/arm9/overlays/ov006/symbols.txt').read_text()
    methods = {int(address, 16): name for name, address in re.findall(
        r'^(\S+) kind:function\([^\n]*?addr:0x([\da-fA-F]+)', symbols, re.M)}
    raw = (root / 'extracted/overlays/overlay_0006.bin').read_bytes()
    entries, method_slots = {}, {}
    for table, slots in coin_tables(root).items():
        # The behavior table calls no-argument handlers. The other tables
        # supply a slot; some of their original methods ignore it.
        table_slot = table != 'data_ov006_02141810'
        for constant in slots.values():
            address = int(constant.rsplit('_', 1)[1], 16)
            target, adjustment = struct.unpack_from('<II', raw, address - 0x020bfec0)
            match = re.fullmatch(r'_ZN11dScMgCoin_c\d+(\w+)E([vi])', methods.get(target, ''))
            if adjustment or not match or (not table_slot and match[2] != 'v'):
                raise ValueError(f'Unsupported Coincentration callback {address:x}')
            method = match[1]
            entries[constant] = ('dScMgCoin_c', method, table_slot)
            method_slots[method] = match[2] == 'i'
    return entries, method_slots


def panel_tables(root):
    source = (root / 'src/unnamed/ov006/__sinit_ov006_02131fa4.c').read_text()
    result = {}
    for name, slot, constant in re.findall(r'(data_ov006_\w+)\.p(\d+) = (data_ov006_\w+);', source):
        result.setdefault(name, {})[int(slot)] = constant
    if {name: len(slots) for name, slots in result.items()} != {
        'data_ov006_021427bc': 3, 'data_ov006_021427ec': 3,
        'data_ov006_02142820': 4, 'data_ov006_02142840': 4,
        'data_ov006_02142860': 5, 'data_ov006_02142888': 8,
    }:
        raise ValueError('Puzzle Panel callback table roster changed')
    return result


def panel_callbacks(root):
    symbols = (root / 'config/arm9/overlays/ov006/symbols.txt').read_text()
    methods = {int(address, 16): name for name, address in re.findall(
        r'^(\S+) kind:function\([^\n]*?addr:0x([\da-fA-F]+)', symbols, re.M)}
    raw = (root / 'extracted/overlays/overlay_0006.bin').read_bytes()
    entries, method_slots = {}, {}
    # The recovered shake and per-panel handlers take an index. The other
    # tables have no caller arguments; three entries are existing free helpers.
    indexed = {'data_ov006_021427bc', 'data_ov006_02142840'}
    free_helpers = {'func_ov006_02104ac0', 'func_ov006_02104bac', 'func_ov006_02104ec8'}
    for table, slots in panel_tables(root).items():
        table_slot = table in indexed
        for constant in slots.values():
            address = int(constant.rsplit('_', 1)[1], 16)
            target, adjustment = struct.unpack_from('<II', raw, address - 0x020bfec0)
            symbol = methods.get(target, '')
            match = re.fullmatch(r'_ZN12dScMgPanel_c\d+(\w+)E([vi])', symbol)
            if adjustment or (not match and symbol not in free_helpers) or (match and (match[2] == 'i') != table_slot):
                raise ValueError(f'Unsupported Puzzle Panel callback {address:x}: {symbol}')
            method = match[1] if match else symbol
            entries[constant] = ('dScMgPanel_c', method, table_slot)
            method_slots[method] = (match[2] == 'i') if match else None
    return entries, method_slots


def single_state_table(root, path, handler, name, count):
    source = (root / path).read_text()
    match = re.search(rf'{handler} {name}\[{count}\] = \{{(.*?)\}};', source, re.S)
    if not match:
        raise ValueError(f'Callback table changed: {name}')
    constants = re.findall(r'data_ov006_[0-9a-f]+', match[1])
    if len(constants) != count:
        raise ValueError(f'Callback table roster changed: {name}')
    return {name: dict(enumerate(constants))}


def cup_tables(root):
    return single_state_table(root, 'src/actors/dScMgCup_c.cpp', 'PMF', 'data_ov006_02141870', 8)


def bsc_tables(root):
    return single_state_table(root, 'src/minigames/d_s_mg_bsc.cpp', 'StateHandler', 'data_ov006_02142f94', 14)


def single_state_callbacks(root, scene, table):
    symbols = (root / 'config/arm9/overlays/ov006/symbols.txt').read_text()
    methods = {int(address, 16): name for name, address in re.findall(
        r'^(\S+) kind:function\([^\n]*?addr:0x([\da-fA-F]+)', symbols, re.M)}
    raw = (root / 'extracted/overlays/overlay_0006.bin').read_bytes()
    result = {}
    for constant in next(iter(table.values())).values():
        address = int(constant.rsplit('_', 1)[1], 16)
        target, adjustment = struct.unpack_from('<II', raw, address - 0x020bfec0)
        match = re.fullmatch(rf'_ZN{len(scene)}{scene}\d+(State\w+)Ev', methods.get(target, ''))
        if adjustment or not match:
            raise ValueError(f'Unsupported {scene} callback {address:x}')
        result[constant] = (scene, match[1], False)
    return result


def cup_callbacks(root):
    return single_state_callbacks(root, 'dScMgCup_c', cup_tables(root))


def pachinko_tables(root):
    source = (root / 'src/actors/dScMgPachinko_c.cpp').read_text()
    result = {}
    for name, count, body in re.findall(
        r'^(?:Entry|PMF2|Ent7d0) (data_ov006_\w+)\[(\d+)\] = \{(.*?)\};', source, re.M | re.S
    ):
        constants = re.findall(r'data_ov006_\w+', body)
        if len(constants) != int(count):
            raise ValueError('Pachinko callback table length changed')
        result[name] = dict(enumerate(constants))
    if {name: len(slots) for name, slots in result.items()} != {
        'data_ov006_02142604': 4, 'data_ov006_02142624': 4,
        'data_ov006_02142644': 5, 'data_ov006_0214266c': 5,
        'data_ov006_02142694': 7,
    }:
        raise ValueError('Pachinko callback table roster changed')
    return result


def pachinko_callbacks(root):
    source = (root / 'src/actors/dScMgPachinko_c.cpp').read_text()
    symbols = (root / 'config/arm9/overlays/ov006/symbols.txt').read_text()
    methods = {int(address, 16): name for name, address in re.findall(
        r'^(\S+) kind:function\([^\n]*?addr:0x([\da-fA-F]+)', symbols, re.M)}
    signatures = {name: (result, receiver) for result, name, receiver in re.findall(
        r'^extern (void|int)\s+(func_ov006_\w+)\((char|Obj|dScMgPachinko_c)\s*\*\s*\w+, int \w+\);', source, re.M)}
    raw = (root / 'extracted/overlays/overlay_0006.bin').read_bytes()
    entries = {}
    for slots in pachinko_tables(root).values():
        for constant in slots.values():
            address = int(constant.rsplit('_', 1)[1], 16)
            target, adjustment = struct.unpack_from('<II', raw, address - 0x020bfec0)
            method = methods.get(target)
            if adjustment or method not in signatures:
                raise ValueError(f'Unsupported Pachinko callback {address:x}')
            entries[constant] = ('dScMgPachinko_c', method, True)
    return entries, {method: signatures[method] for _, method, _ in entries.values()}


def pachinko2_tables(root):
    source = (root / 'src/actors/dScMgPachinko2_c.cpp').read_text()
    result = {}
    for name, count, body in re.findall(
        r'^(?:Entry|PMF) (data_ov006_\w+)\[(\d+)\] = \{(.*?)\};', source, re.M | re.S
    ):
        constants = re.findall(r'data_ov006_\w+', body)
        if len(constants) != int(count):
            raise ValueError('Pachinko2 callback table length changed')
        result[name] = dict(enumerate(constants))
    if {name: len(slots) for name, slots in result.items()} != {
        'data_ov006_021426cc': 5, 'data_ov006_021426f4': 8, 'data_ov006_02142734': 15,
    }:
        raise ValueError('Pachinko2 callback table roster changed')
    return result


def pachinko2_callbacks(root):
    symbols = (root / 'config/arm9/overlays/ov006/symbols.txt').read_text()
    methods = {int(address, 16): name for name, address in re.findall(
        r'^(\S+) kind:function\([^\n]*?addr:0x([\da-fA-F]+)', symbols, re.M)}
    raw = (root / 'extracted/overlays/overlay_0006.bin').read_bytes()
    entries = {}
    for slots in pachinko2_tables(root).values():
        for constant in slots.values():
            address = int(constant.rsplit('_', 1)[1], 16)
            target, adjustment = struct.unpack_from('<II', raw, address - 0x020bfec0)
            match = re.fullmatch(r'_ZN16dScMgPachinko2_c\d+(\w+)Ei', methods.get(target, ''))
            if adjustment or not match:
                raise ValueError(f'Unsupported Pachinko2 callback {address:x}')
            entries[constant] = ('dScMgPachinko2_c', match[1], True)
    return entries


def teresa_tables(root):
    source = (root / 'src/actors/dScMgTeresa_c.cpp').read_text()
    result = {}
    for name, count, body in re.findall(
        r'^(?:PmfEntry|Pmf) (data_ov006_\w+)\[(\d+)\] = \{(.*?)\};', source, re.M | re.S
    ):
        constants = re.findall(r'data_ov006_\w+', body)
        if len(constants) != int(count):
            raise ValueError('Teresa callback table length changed')
        result[name] = dict(enumerate(constants))
    if {name: len(slots) for name, slots in result.items()} != {
        'data_ov006_02142eb0': 5, 'data_ov006_02142ed8': 8,
        'data_ov006_02142e88': 5, 'data_ov006_02142f18': 9,
    }:
        raise ValueError('Teresa callback table roster changed')
    return result


def teresa_callbacks(root):
    symbols = (root / 'config/arm9/overlays/ov006/symbols.txt').read_text()
    methods = {int(address, 16): name for name, address in re.findall(
        r'^(\S+) kind:function\([^\n]*?addr:0x([\da-fA-F]+)', symbols, re.M)}
    raw = (root / 'extracted/overlays/overlay_0006.bin').read_bytes()
    entries, method_slots = {}, {}
    for table, slots in teresa_tables(root).items():
        indexed = table != 'data_ov006_02142eb0'
        for constant in slots.values():
            address = int(constant.rsplit('_', 1)[1], 16)
            target, adjustment = struct.unpack_from('<II', raw, address - 0x020bfec0)
            match = re.fullmatch(r'_ZN13dScMgTeresa_c\d+(\w+)E([iv])', methods.get(target, ''))
            if adjustment or not match or (not indexed and match[2] != 'v'):
                raise ValueError(f'Unsupported Teresa callback {address:x}')
            entries[constant] = ('dScMgTeresa_c', match[1], indexed)
            method_slots[match[1]] = match[2] == 'i'
    return entries, method_slots


def bomroom_tables(root):
    source = (root / 'src/unnamed/ov006/__sinit_ov006_0212fd48.c').read_text()
    result = {}
    for name, slot, constant in re.findall(r'(data_ov006_\w+)\.p(\d+) = (data_ov006_\w+);', source):
        result.setdefault(name, {})[int(slot)] = constant
    if {name: len(slots) for name, slots in result.items()} != {
        'data_ov006_02141660': 4, 'data_ov006_02141680': 4,
        'data_ov006_021416a0': 4, 'data_ov006_021416c0': 4,
        'data_ov006_021416e0': 5, 'data_ov006_02141708': 5,
        'data_ov006_02141730': 7,
    }:
        raise ValueError('Bomroom callback table roster changed')
    return result


def bomroom_callbacks(root):
    symbols = (root / 'config/arm9/overlays/ov006/symbols.txt').read_text()
    methods = {int(address, 16): name for name, address in re.findall(
        r'^(\S+) kind:function\([^\n]*?addr:0x([\da-fA-F]+)', symbols, re.M)}
    raw = (root / 'extracted/overlays/overlay_0006.bin').read_bytes()
    entries, method_slots = {}, {}
    for table, slots in bomroom_tables(root).items():
        # The two round controllers supply no arguments. A few indexed
        # bomb/slot handlers ignore the index on the original ABI.
        table_slot = table not in ('data_ov006_021416a0', 'data_ov006_021416e0')
        for constant in slots.values():
            address = int(constant.rsplit('_', 1)[1], 16)
            target, adjustment = struct.unpack_from('<II', raw, address - 0x020bfec0)
            match = re.fullmatch(r'_ZN14dScMgBomroom_c\d+(\w+)E([vi])', methods.get(target, ''))
            if adjustment or not match or (match[2] == 'i' and not table_slot):
                raise ValueError(f'Unsupported Bomroom callback {address:x}')
            entries[constant] = ('dScMgBomroom_c', match[1], table_slot)
            method_slots[match[1]] = match[2] == 'i'
    return entries, method_slots


def curling_tables(root, sequel=False):
    scene = 'dScMgCurling2_c' if sequel else 'dScMgCurling_c'
    source = (root / f'src/actors/{scene}.cpp').read_text()
    result = {}
    for _, name, count, body in re.findall(r'^(PMF[01]?|Entry) (data_ov006_\w+)\[(\d+)\] = \{(.*?)\};', source, re.M | re.S):
        constants = re.findall(r'data_ov006_\w+', body)
        if len(constants) != int(count):
            raise ValueError(f'{scene} callback table length changed')
        result[name] = dict(enumerate(constants))
    expected = {
        'data_ov006_02141978': 2, 'data_ov006_02141988': 3,
        'data_ov006_021419a0': 3, 'data_ov006_021419b8': 4,
        'data_ov006_021419d8': 4, 'data_ov006_021419f8': 4,
        'data_ov006_02141a18': 5,
    } if sequel else {
        'data_ov006_021418b0': 2, 'data_ov006_021418c0': 3,
        'data_ov006_021418d8': 3, 'data_ov006_021418f0': 4,
        'data_ov006_02141910': 4, 'data_ov006_02141930': 4,
        'data_ov006_02141950': 5,
    }
    if {name: len(slots) for name, slots in result.items()} != expected:
        raise ValueError(f'{scene} callback table roster changed')
    return result


def curling_callbacks(root, sequel=False):
    scene = 'dScMgCurling2_c' if sequel else 'dScMgCurling_c'
    symbols = (root / 'config/arm9/overlays/ov006/symbols.txt').read_text()
    methods = {int(address, 16): name for name, address in re.findall(
        r'^(\S+) kind:function\([^\n]*?addr:0x([\da-fA-F]+)', symbols, re.M)}
    raw = (root / 'extracted/overlays/overlay_0006.bin').read_bytes()
    no_argument = ('data_ov006_02141978', 'data_ov006_02141a18') if sequel else (
        'data_ov006_021418b0', 'data_ov006_02141950')
    result = {}
    for table, slots in curling_tables(root, sequel).items():
        indexed = table not in no_argument
        for constant in slots.values():
            address = int(constant.rsplit('_', 1)[1], 16)
            target, adjustment = struct.unpack_from('<II', raw, address - 0x020bfec0)
            match = re.fullmatch(rf'_ZN{len(scene)}{scene}\d+(\w+)E([vi])', methods.get(target, ''))
            if adjustment or not match or (match[2] == 'i') != indexed:
                raise ValueError(f'Unsupported {scene} callback {address:x}')
            result[constant] = (scene, match[1], indexed)
    return result


def memory_tables(root, sequel=False):
    scene = 'dScMgMemory2_c' if sequel else 'dScMgMemory_c'
    source = (root / ('src/actors/dScMgMemory2_c.cpp' if sequel else 'src/minigames/d_s_mg_memory.cpp')).read_text()
    result = {}
    for name, count, body in re.findall(
        rf'^{scene}(?:Card)?State (data_ov006_\w+)\[(\d+)\] = \{{(.*?)\}};', source, re.M | re.S
    ):
        constants = re.findall(r'data_ov006_\w+', body)
        if len(constants) != int(count):
            raise ValueError('Memory callback table length changed')
        result[name] = dict(enumerate(constants))
    expected = {
        'data_ov006_021423a8': 3, 'data_ov006_021423c0': 4,
        'data_ov006_021423e0': 5, 'data_ov006_02142440': 10,
        'data_ov006_02142408': 7,
    } if sequel else {
        'data_ov006_021422a4': 3, 'data_ov006_021422bc': 4,
        'data_ov006_021422dc': 5, 'data_ov006_02142304': 6,
        'data_ov006_02142334': 7,
    }
    if {name: len(slots) for name, slots in result.items()} != expected:
        raise ValueError('Memory callback table roster changed')
    return result


def memory_callbacks(root, sequel=False):
    scene = 'dScMgMemory2_c' if sequel else 'dScMgMemory_c'
    symbols = (root / 'config/arm9/overlays/ov006/symbols.txt').read_text()
    methods = {int(address, 16): name for name, address in re.findall(
        r'^(\S+) kind:function\([^\n]*?addr:0x([\da-fA-F]+)', symbols, re.M)}
    raw = (root / 'extracted/overlays/overlay_0006.bin').read_bytes()
    result = {}
    indexed_tables = ('data_ov006_021423a8', 'data_ov006_02142408') if sequel else (
        'data_ov006_021422a4', 'data_ov006_02142334')
    for table, slots in memory_tables(root, sequel).items():
        indexed = table in indexed_tables
        for constant in slots.values():
            address = int(constant.rsplit('_', 1)[1], 16)
            target, adjustment = struct.unpack_from('<II', raw, address - 0x020bfec0)
            match = re.fullmatch(rf'_ZN{len(scene)}{scene}\d+(\w+)E([vi])', methods.get(target, ''))
            if adjustment or not match or (match[2] == 'i') != indexed:
                raise ValueError(f'Unsupported Memory callback {address:x}')
            result[constant] = (scene, match[1], indexed)
    return result


def jump_callbacks(root):
    # These records point at existing supplied scene and character methods.
    symbols = (root / 'config/arm9/overlays/ov006/symbols.txt').read_text()
    methods = {int(address, 16): name for name, address in re.findall(
        r'^(\S+) kind:function\([^\n]*?addr:0x([\da-fA-F]+)', symbols, re.M)}
    raw = (root / 'extracted/overlays/overlay_0006.bin').read_bytes()
    result = {}
    groups = (
        ('dMgJump3DMario_c', range(0x0213b020, 0x0213b098, 8)),
        ('dScMgJump2_c', (0x0213cc74, 0x0213cc84, 0x0213cc8c, 0x0213cc94, 0x0213cc9c)),
    )
    for cls, addresses in groups:
        for address in addresses:
            target, adjustment = struct.unpack_from('<II', raw, address - 0x020bfec0)
            match = re.fullmatch(rf'_ZN{len(cls)}{cls}\d+(\w+)Ev', methods.get(target, ''))
            if adjustment or not match:
                raise ValueError(f'Unsupported Jump callback {address:x}')
            result[f'data_ov006_{address:08x}'] = (cls, match[1], False)
    return result


def descriptors(root):
    result = {}
    for ov, base, addresses in (
        (4, 0x020ad660, range(STATE_START, STATE_END, 8)),
        (6, 0x020bfec0, list(range(0x0213cd8c, 0x0213cdec, 8)) +
         list(range(0x0213cdf4, 0x0213ce0c, 8)) + list(range(0x0213ce14, 0x0213ce54, 8))),
    ):
        symbols = (root / f'config/arm9/overlays/ov{ov:03}/symbols.txt').read_text()
        methods = {int(a, 16): name for name, a in re.findall(
            r'^(\S+) kind:function\([^\n]*?addr:0x([\da-fA-F]+)', symbols, re.M)}
        raw = (root / f'extracted/overlays/overlay_{ov:04}.bin').read_bytes()
        for address in addresses:
            target, adjustment = struct.unpack_from('<II', raw, address - base)
            method = methods.get(target, '')
            cls = 'dMgState_c' if ov == 4 else 'dScMgLuigi_c'
            prefix = f'_ZN{len(cls)}{cls}'
            match = re.fullmatch(re.escape(prefix) + r'\d+(\w+)E([vi])', method)
            if adjustment or not match:
                raise ValueError(f'Unsupported minigame callback {address:x}: {method}, {adjustment}')
            result[f'data_ov{ov:03}_{address:08x}'] = (cls, match[1], match[2] == 'i')
    result.update(coin_callbacks(root)[0])
    result.update(panel_callbacks(root)[0])
    result.update(cup_callbacks(root))
    result.update(pachinko_callbacks(root)[0])
    result.update(pachinko2_callbacks(root))
    result.update(teresa_callbacks(root)[0])
    result.update(single_state_callbacks(root, 'dScMgBSC_c', bsc_tables(root)))
    result.update(bomroom_callbacks(root)[0])
    result.update(curling_callbacks(root))
    result.update(curling_callbacks(root, sequel=True))
    result.update(memory_callbacks(root))
    result.update(memory_callbacks(root, sequel=True))
    result.update(jump_callbacks(root))
    return result


def tables(root):
    source = (root / 'src/unnamed/ov006/__sinit_ov006_02130f64.c').read_text()
    result = {}
    for name, slot, constant in re.findall(r'(data_ov006_\w+)\.p(\d+) = (data_ov006_\w+);', source):
        result.setdefault(name, {})[int(slot)] = constant
    if sorted(map(len, result.values())) != [3, 3, 3, 4, 10]:
        raise ValueError('Wanted callback table roster changed')
    result.update(coin_tables(root))
    result.update(panel_tables(root))
    result.update(cup_tables(root))
    result.update(pachinko_tables(root))
    result.update(pachinko2_tables(root))
    result.update(teresa_tables(root))
    result.update(bsc_tables(root))
    result.update(bomroom_tables(root))
    result.update(curling_tables(root))
    result.update(curling_tables(root, sequel=True))
    result.update(memory_tables(root))
    result.update(memory_tables(root, sequel=True))
    return result


def owned_names(root):
    return set(descriptors(root)) | set(tables(root))


def pause_extents(root):
    """Recover POD width/height initialization without ARM destructor-list nodes."""
    source=(root/'src/unnamed/ov004/__sinit_ov004_020b9b24.c').read_text()
    body=source.split('void __sinit_ov004_020b9b24(void)',1)[1]
    result={}
    for block in re.split(r'func_020731dc\([^;]+;',body)[:-1]:
        address=re.search(r'data_ov004_(020bfe[0-9a-f]{2})',block)
        width=re.search(r'(?:p\[0\]|\)\)\[0\])\s*=\s*(0x[0-9a-f]+)',block)
        height=re.search(r'(?:p\[1\]|\)\)\[1\])\s*=\s*(0x[0-9a-f]+)',block)
        if not width: width=re.search(r'int sz = (0x[0-9a-f]+)',block)
        if not height: height=re.search(r'int h = (0x[0-9a-f]+)',block)
        if not (address and width and height): raise ValueError('Pause extents initializer changed')
        result[int(address[1],16)]=(int(width[1],16),int(height[1],16))
    if sorted(result)!=list(range(0x020bfe74,0x020bfeb8,4)):
        raise ValueError('Pause extent roster changed')
    return result


def write_sources(root, directory):
    entries = descriptors(root)
    coin_method_slots = coin_callbacks(root)[1]
    panel_method_slots = panel_callbacks(root)[1]
    bomroom_method_slots = bomroom_callbacks(root)[1]
    pachinko_signatures = pachinko_callbacks(root)[1]
    teresa_method_slots = teresa_callbacks(root)[1]
    cpp = ['#include <cstddef>', '#include "dScMgHanachan_c.h"', '#include "dScMgLuigi_c.h"', '#include "dScMgCoin_c.h"', '#include "dScMgPanel_c.h"', '#include "dScMgCup_c.h"', '#include "dScMgBomroom_c.h"', '#include "dScMgCurling_c.h"', '#include "dScMgCurling2_c.h"',
           '#include "dScMgMemory_c.h"', '#include "dScMgMemory2_c.h"', '#include "dScMgCard_c.h"', '#include "dScMgBSC_c.h"', '#include "dScMgMCarlo_c.h"', '#include "dScMgMCarlo2_c.h"', '#include "dScMgJump_c.h"', '#include "dScMgJump2_c.h"', '#include "ntr/minigame_callback.h"',
           '#include "dScMgAmida_c.h"', 'static_assert(sizeof(dScMgAmida_c) == 0x53fc, "Amida layout");', 'static_assert(offsetof(dScMgAmida_c, mPieces) == 0x4768, "Amida pieces");', '#include "dScMgTeresa_c.h"', '#include "dScMgPachinko_c.h"', '#include "dScMgPachinko2_c.h"',
           'static_assert(sizeof(dScMgTeresa_c) == 0x4c28, "Teresa scene layout");',
           'static_assert(offsetof(dScMgTeresa_c, unk_4be8) == 0x4be8, "Teresa state offset");',
           'static_assert(sizeof(dScMgPachinko_c) == 0x5c38, "Pachinko scene layout");',
           'static_assert(offsetof(dScMgPachinko_c, mBall) == 0x4660, "Pachinko ball array");',
           'static_assert(offsetof(dScMgPachinko_c, mPopup) == 0x4cf0, "Pachinko popup array");',
           'static_assert(offsetof(dScMgPachinko_c, mRow) == 0x4e58, "Pachinko row array");',
           'static_assert(offsetof(dScMgPachinko_c, mPipe) == 0x4ea0, "Pachinko pipe array");',
           'static_assert(offsetof(dScMgPachinko_c, mShot) == 0x4ed8, "Pachinko shot array");',
           'static_assert(offsetof(dScMgPachinko_c, unk_5c10) == 0x5c10, "Pachinko state offset");',
           'static_assert(sizeof(dScMgPachinko2_c) == 0x567c, "Pachinko2 scene layout");',
           'static_assert(sizeof(dScMgPachinko2_Ball) == 0x40, "Pachinko2 ball stride");',
           'static_assert(sizeof(dScMgPachinko2_Paddle) == 0x40, "Pachinko2 paddle stride");',
           'static_assert(offsetof(dScMgPachinko2_c, mBalls) == 0x4660, "Pachinko2 ball array");',
           'static_assert(offsetof(dScMgPachinko2_c, mPaddles) == 0x5260, "Pachinko2 paddle array");',
           'static_assert(offsetof(dScMgPachinko2_c, mHitFx) == 0x5320, "Pachinko2 effects array");',
           'static_assert(offsetof(dScMgPachinko2_c, mScorePops) == 0x54a0, "Pachinko2 score array");',
           'static_assert(offsetof(dScMgPachinko2_c, mCups) == 0x5620, "Pachinko2 cup array");',
           'static_assert(offsetof(dScMgPachinko2_c, unk_5660) == 0x5660, "Pachinko2 state offset");',
           'static_assert(sizeof(dMgState_c) == 0x28, "state controller layout");',
           'static_assert(offsetof(dMgState_c, mState) == 0x18, "state id offset");',
           'static_assert(sizeof(dScMgBase_c) == 0x4660, "minigame base layout");',
           'static_assert(offsetof(dScMgBase_c, mTouchOptions) == 0xf4, "touch options offset");',
           'static_assert(offsetof(dScMgBase_c, mSceneKind) == 0x465e, "scene kind offset");',
           'static_assert(sizeof(dScMgLuigi_c) == 0x545c, "Wanted layout");',
           'static_assert(offsetof(dScMgLuigi_c, mState) == 0x4f78, "Wanted state offset");',
           'static_assert(sizeof(dScMgCoin_c) == 0x51e0, "Coincentration layout");',
           'static_assert(offsetof(dScMgCoin_c, unk_51c8) == 0x51c8, "Coincentration state offset");',
           'static_assert(sizeof(dScMgPanel_c) == 0x4fec, "Puzzle Panel layout");',
           'static_assert(offsetof(dScMgPanel_c, mState) == 0x4ca8, "Puzzle Panel state offset");',
           'static_assert(sizeof(dScMgCup_c) == 0x5470, "Cup scene layout");',
           'static_assert(offsetof(dScMgCup_c, mModel) == 0x4f38, "Cup model offset");',
           'static_assert(offsetof(dScMgCup_c, mState) == 0x5418, "Cup state offset");',
           'static_assert(sizeof(dScMgBomroom_c) == 0x6300, "Bomroom scene layout");',
           'static_assert(sizeof(dScMgBomroom_Bomb) == 0x40, "Bomroom bomb stride");',
           'static_assert(offsetof(dScMgBomroom_c, mBombs) == 0x4660, "Bomroom bomb offset");',
           'static_assert(offsetof(dScMgBomroom_c, mSceneState) == 0x62d0, "Bomroom state offset");',
           'static_assert(sizeof(dScMgCurling_c) == 0x4eec, "Curling scene layout");',
           'static_assert(sizeof(dScMgCurling_stone) == 0x2c, "Curling stone stride");',
           'static_assert(offsetof(dScMgCurling_c, mStone) == 0x4660, "Curling stone offset");',
           'static_assert(offsetof(dScMgCurling_c, mState) == 0x4eac, "Curling scene state offset");',
           'static_assert(sizeof(dScMgCurling2_c) == 0x55c4, "Curling2 scene layout");',
           'static_assert(sizeof(dScMgCurling2_stone) == 0x30, "Curling2 stone stride");',
           'static_assert(offsetof(dScMgCurling2_c, mStone) == 0x4660, "Curling2 stone offset");',
           'static_assert(offsetof(dScMgCurling2_c, mState) == 0x5580, "Curling2 scene state offset");',
           'static_assert(sizeof(dScMgMemory_c) == 0x5340, "Memory scene layout");',
           'static_assert(sizeof(dMgMemoryCard_c) == 0x18, "Memory card stride");',
           'static_assert(offsetof(dScMgMemory_c, mShared) == 0x4f38, "Memory shared offset");',
           'static_assert(offsetof(dScMgMemory_c, mState) == 0x5314, "Memory state offset");',
           'static_assert(sizeof(dScMgMemory2_c) == 0x5410, "Memory2 scene layout");',
           'static_assert(sizeof(dMgMemory2Card_c) == 0x18, "Memory2 card stride");',
           'static_assert(offsetof(dScMgMemory2_c, mShared) == 0x4f38, "Memory2 shared offset");',
           'static_assert(offsetof(dScMgMemory2_c, mState) == 0x53d4, "Memory2 state offset");',
           'static_assert(sizeof(dScMgCard_c) == 0x539c, "Card scene layout");',
           'static_assert(sizeof(dMgCardObj_c) == 0x30, "Card player stride");',
           'static_assert(sizeof(dMgDilarCardObj_c) == 0x30, "Card dealer stride");',
           'static_assert(offsetof(dScMgCard_c, mShared) == 0x4f38, "Card shared offset");',
           'static_assert(offsetof(dScMgCard_c, mArray1) == 0x51a8, "Card player hand offset");',
           'static_assert(offsetof(dScMgCard_c, mArray2) == 0x5298, "Card dealer hand offset");',
           'static_assert(offsetof(dScMgCard_c, mState) == 0x5388, "Card state offset");',
           'static_assert(sizeof(dScMgBSC_c) == 0x51d0, "Lucky Stars scene layout");',
           'static_assert(sizeof(dScMgBSC_c::CardPos) == 8, "Lucky Stars card position stride");',
           'static_assert(offsetof(dScMgBSC_c, mShared) == 0x4f38, "Lucky Stars shared offset");',
           'static_assert(offsetof(dScMgBSC_c, mCardPos) == 0x51a8, "Lucky Stars card position offset");',
           'static_assert(offsetof(dScMgBSC_c, mState) == 0x51b8, "Lucky Stars state offset");',
           'static_assert(sizeof(dScMgMCarlo_c) == 0x60b0, "Pair-a-Gone scene layout");',
           'static_assert(sizeof(dMgMCarloCardObj_c) == 0x30, "Pair-a-Gone card stride");',
           'static_assert(offsetof(dScMgMCarlo_c, mShared) == 0x4f38, "Pair-a-Gone shared offset");',
           'static_assert(offsetof(dScMgMCarlo_c, mArray) == 0x51a8, "Pair-a-Gone array offset");',
           'static_assert(offsetof(dScMgMCarlo_c, unk_60a8) == 0x60a8, "Pair-a-Gone state offset");',
           'static_assert(sizeof(dScMgMCarlo2_c) == 0x5930, "Pair-a-Gone and On scene layout");',
           'static_assert(sizeof(dMgMCarlo2CardObj_c) == 0x30, "Pair-a-Gone and On card stride");',
           'static_assert(offsetof(dScMgMCarlo2_c, mShared) == 0x4f38, "Pair-a-Gone and On shared offset");',
           'static_assert(offsetof(dScMgMCarlo2_c, mArray) == 0x51a8, "Pair-a-Gone and On array offset");',
           'static_assert(offsetof(dScMgMCarlo2_c, unk_5928) == 0x5928, "Pair-a-Gone and On state offset");',
           'static_assert(sizeof(dMg3DHeyhoObjAdapter_c) == 0x4c, "Jump character base layout");',
           'static_assert(sizeof(dMgJump3DMario_c) == 0xb8, "Jump character stride");',
           'static_assert(offsetof(dMgJump3DMario_c, mState) == 0x3c, "Jump character state");',
           'static_assert(sizeof(dScMgJump_c) == 0x5834, "Jump scene layout");',
           'static_assert(offsetof(dScMgJump_c, unk_5004) == 0x5004, "Jump scene state");',
           'static_assert(offsetof(dScMgJump_c, mModel) == 0x501c, "Jump model offset");',
           'static_assert(offsetof(dScMgJump_c, mPlayers) == 0x506c, "Jump character array");',
           'static_assert(offsetof(dScMgJump_c, mArray2) == 0x5294, "Jump board array");',
           'static_assert(sizeof(dScMgJump2_c) == 0x5a78, "Jump2 scene layout");',
           'static_assert(offsetof(dScMgJump2_c, pad_5004) == 0x5004, "Jump2 scene state");',
           'static_assert(offsetof(dScMgJump2_c, mPlayers) == 0x500c, "Jump2 character array");',
           'static_assert(offsetof(dScMgJump2_c, mArray2) == 0x5234, "Jump2 board array");',
           'static_assert(offsetof(dScMgJump2_c, mArray3) == 0x57d4, "Jump2 effects array");',
           'static_assert(offsetof(dScMgJump2_c, mModel) == 0x5a14, "Jump2 model offset");',
           'struct Obj;', 'extern "C" {',
           'int pc_minigame_canvas_mode(void *scene) { return static_cast<dScMgBase_c *>(scene)->OnHitByCannonBlastedChar(); }',
           'void pc_minigame_ground_pounded(void *scene) { static_cast<dScMgBase_c *>(scene)->OnGroundPounded(); }']
    extents=pause_extents(root)
    cpp += [f'extern short data_ov004_{address:08x}[];' for address in extents]
    cpp.insert(0, '#include "dScMgSmartball_c.h"')
    cpp.extend([
        'static_assert(sizeof(dScMgSmartball_c) == 0x629c, "Smart Ball scene layout");',
        'static_assert(offsetof(dScMgSmartball_c, mArray1) == 0x47c8, "Smart Ball array 1");',
        'static_assert(offsetof(dScMgSmartball_c, mArray2) == 0x4854, "Smart Ball array 2");',
        'static_assert(offsetof(dScMgSmartball_c, mArray3) == 0x48d4, "Smart Ball array 3");',
        'static_assert(offsetof(dScMgSmartball_c, mArray4) == 0x599c, "Smart Ball array 4");',
    ])
    cpp.append('void pc_minigame_init_pause_extents() {')
    for address,(width,height) in extents.items():
        cpp.append(f'    data_ov004_{address:08x}[0]={width}; data_ov004_{address:08x}[1]={height};')
    cpp.append('}')
    cpp.extend(f'void {method}(void);' for method, slot in sorted(panel_method_slots.items()) if slot is None)
    cpp.extend(f'{result} {method}({receiver} *, int);'
               for method, (result, receiver) in sorted(pachinko_signatures.items()))
    for cls, method, slot in sorted(set(entries.values())):
        arg, call = (', int slot', 'slot') if slot else ('', '')
        if cls == 'dScMgCoin_c' and not coin_method_slots[method]:
            call = ''
        if cls == 'dScMgBomroom_c' and not bomroom_method_slots[method]:
            call = ''
        if cls == 'dScMgTeresa_c' and not teresa_method_slots[method]:
            call = ''
        if cls == 'dScMgPanel_c' and panel_method_slots[method] is None:
            cpp.append(f'void pc_mg_{cls}_{method}(void *self{arg}) {{ {method}(); }}')
        elif cls == 'dScMgPachinko_c':
            _, receiver = pachinko_signatures[method]
            cpp.append(f'void pc_mg_{cls}_{method}(void *self{arg}) {{ {method}(static_cast<{receiver} *>(self), slot); }}')
        else:
            cpp.append(f'void pc_mg_{cls}_{method}(void *self{arg}) {{ static_cast<{cls} *>(self)->{method}({call}); }}')
    for name, (cls, method, slot) in entries.items():
        typ = 'int' if slot else ''
        cpp.append(f'PcMinigameCallback<{typ}> {name}{{pc_mg_{cls}_{method}, 0}};')
    for name, items in tables(root).items():
        values = [entries[items[i]] for i in range(len(items))]
        slot = values[0][2]
        if any(v[2] != slot for v in values): raise ValueError('Mixed callback signatures')
        typ = 'int' if slot else ''
        cpp.append(f'PcMinigameCallback<{typ}> {name}[] = {{')
        cpp += [f'    {{pc_mg_{cls}_{method}, 0}},' for cls, method, _ in values]
        cpp.append('};')
    # Which Wiggler stores cartridge callback pairs in both the scene and
    # individual wiggler records. Resolve only targets evidenced by its source.
    han = (root / 'src/actors/dScMgHanachan_c.cpp').read_text()
    symbols = (root / 'config/arm9/overlays/ov006/symbols.txt').read_text()
    addresses = {name: int(addr,16) for name,addr in re.findall(
        r'^(\S+) kind:function\([^\n]*?addr:0x([\da-fA-F]+)', symbols, re.M)}
    methods = re.findall(r'^void dScMgHanachan_c::(func_ov006_\w+)\(\)', han, re.M)
    free = re.findall(r'^(?:extern "C" )?(?:void|int|s32) (func_ov006_020e\w+)\(([^\n)]*)\)\s*\{', han, re.M)
    targets = {}
    for method in methods:
        symbol = f'_ZN15dScMgHanachan_c{len(method)}{method}Ev'
        targets[addresses[symbol]] = f'static_cast<dScMgHanachan_c *>(self)->{method}();'
    for name, params in free:
        if name not in addresses: continue
        if params == 'void':
            cpp.append(f'extern "C" void {name}();')
            targets[addresses[name]] = f'{name}();'
        elif ',' not in params and '*' in params:
            cpp.append(f'extern "C" void {name}(void *);')
            targets[addresses[name]] = f'{name}(self);'
    cpp.append('extern "C" void pc_hanachan_dispatch(void *self, const void *record) {')
    cpp.append('    const unsigned *words = static_cast<const unsigned *>(record);')
    cpp.append('    void *adjusted = static_cast<char *>(self) + static_cast<int>(words[1]);')
    cpp.append('    switch (words[0]) {')
    for address, call in sorted(targets.items()):
        call = call.replace('self)', 'adjusted)').replace('static_cast<dScMgHanachan_c *>(self)', 'static_cast<dScMgHanachan_c *>(adjusted)')
        cpp.append(f'    case 0x{address:08x}: {call} return;')
    cpp.append('    default: reinterpret_cast<void (__cdecl *)(void *)>(words[0])(adjusted); return;')
    cpp.append('    }')
    cpp.append('}')
    cpp.append('}')
    directory.mkdir(parents=True, exist_ok=True)
    output = directory / 'minigame_native_callbacks.cpp'
    text = '\n'.join(cpp) + '\n'
    if not output.exists() or output.read_text() != text: output.write_text(text)
    return [output.as_posix()]


def transform(text):
    # Already adapted sources must bypass all preprocessing, including trace
    # injection into the base class.
    marker = '// Native minigame ABI adapted.\n'
    if marker in text: return text
    if 'void dScMiniGm_c::func_ov005_020c0378()' in text:
        anchor = '    if (sel < 0) return;'
        if text.count(anchor) != 1:
            raise ValueError('Minigame selection trace site changed')
        text = '#include <cstdio>\n#include <cstdlib>\n' + text.replace(anchor, '''    if (std::getenv("CODEX_MINIGAME_SELECT_TRACE") && sel >= 0)
        std::fprintf(stderr, "[minigame selection] entry=%d actor=%u group=%d unlock=%d\\n",
                     sel, (unsigned)data_ov005_020c24d8[sel].id,
                     (int)data_0208a170, func_ov005_020c00b4(this, sel));
''' + anchor)
    if 'int dScMgBase_c::OnAimedAtWithEgg()' in text:
        anchor = 'int dScMgBase_c::OnAimedAtWithEgg()\n{'
        if anchor not in text:
            raise ValueError('Minigame aim callback definition changed')
        text = text.replace(anchor, anchor + '''
    if (getenv("SM64DS_PC_FLOWER_RENDER_TRACE")) {
        static unsigned count = 0;
        if (++count <= 16) fprintf(stderr, "[native minigame aim] caller_rva=%p count=%u\\n",
            (void *)((uintptr_t)_ReturnAddress() - (uintptr_t)GetModuleHandleW(nullptr)), count);
    }
''')
        text = '#include <cstdio>\n#include <cstdlib>\n#include <cstdint>\n#include <windows.h>\n#include <intrin.h>\n' + text
    original = text
    if 'int cMgSmartball_ball_c::HitWing(int *src)' in text:
        # The recovered local is two consecutive fixed-point integers.
        # Give it an explicit native layout without relying on an undeclared type.
        old = '  struct V2 v;\n  v.x = src[0];\n  v.y = src[1];'
        if text.count(old) != 1:
            raise ValueError('Smart Ball HitWing vector layout changed')
        text = text.replace(old, '  int v[2] = {src[0], src[1]};')
    if 'int dScMgSmartball_c::Virtual7C()' in text:
        # This scene setup slot's caller discards the original ARM return
        # register. Supply a defined result for the native int signature.
        old = '    LoadCompressedFileAt(0x5b, _ZN3G2S12GetBG1ScrPtrEv());\n}'
        if text.count(old) != 1:
            raise ValueError('Smart Ball display setup changed')
        text = text.replace(old, old[:-1] + '    return 0;\n}')
    if 'extern "C" void *dScMgSmartball_c_classInit(void) {' in text:
        # Let the host compiler construct the base and install its own scene
        # vtable. Keep the recovered array initialization and allocation size
        # checks in the factory.
        old = '''    dScMgSmartball_c *scene = (dScMgSmartball_c *)_ZN7fBase_cnwEj(0x629c);
    if (scene != 0) {
        _ZN11dScMgBase_cC2Ev(scene);
        *(int *)scene = (int)&_ZTV16dScMgSmartball_c[2];'''
        if text.count(old) != 1:
            raise ValueError('Smart Ball scene factory changed')
        text = '#include <new>\n#include <cstdio>\n#include <cstdlib>\n#include "hal/smartball_touch.h"\n' + text.replace(old, '''    static_assert(sizeof(dScMgSmartball_c) == 0x629c, "Smart Ball scene layout");
    void *storage = _ZN7fBase_cnwEj(sizeof(dScMgSmartball_c));
    dScMgSmartball_c *scene = storage ? ::new (storage) dScMgSmartball_c : nullptr;
    if (scene != nullptr) {''')
        # The recovered child constructors write ARM vtable addresses. Start
        # each native object's lifetime before initializing its scalar fields.
        child = re.compile(
            r'(?m)^(?P<call>[ \t]*func_ov006_0211474c\((?P<ptr>c|self),[^\n]+\);)\n'
            r'[ \t]*\*[^\n]* = \(.*?\)&_ZTV\d+(?P<cls>cMgSmartball_\w+_c)\[2\];$')
        def construct(match):
            return (f'::new (static_cast<void *>({match["ptr"]})) {match["cls"]};\n'
                    + match['call'])
        text, count = child.subn(construct, text)
        if count != 11:
            raise ValueError(f'Smart Ball child constructors changed: {count}')
        base_store = '*(int*)(c) = (int)&_ZTV21cMgSmartball_object_c[2];'
        if text.count(base_store) != 1:
            raise ValueError('Smart Ball base constructor changed')
        text = text.replace(base_store, '/* Native constructor installed the vtable. */')
        # Cleanup frees these non-virtual-destructor objects directly. The
        # original stores only changed the ARM vtable before that free.
        start = text.index('void dScMgSmartball_c::SpawnObjects(')
        end = text.index('extern "C" void *dScMgSmartball_c_classInit(void) {', start)
        cleanup, count = re.subn(r'(?m)^[ \t]*\*[^\n]* = \(int\)&_ZTV\d+cMgSmartball_\w+_c\[2\];[ \t]*$',
                                  '', text[start:end])
        if count != 42:
            raise ValueError(f'Smart Ball cleanup vtable stores changed: {count}')
        text = text[:start] + cleanup + text[end:]
        # The third ARM slot is RestoreInitial. Native C++ vtables use
        # thiscall and a different slot layout.
        dispatch = '((void (**)(void *))(*(int *)p))[2](p);'
        if text.count(dispatch) != 11:
            raise ValueError('Smart Ball initial-state dispatch changed')
        text = text.replace(dispatch,
                            'static_cast<cMgSmartball_object_c *>(static_cast<void *>(p))->RestoreInitial();')
        # ARM slot zero takes the receiver in a register. Use native virtual
        # dispatch so MSVC supplies the this pointer in ECX on x86.
        snapshot = '(**(VFunc**)o)(o);'
        if text.count(snapshot) != 11:
            raise ValueError('Smart Ball snapshot dispatch changed')
        text = text.replace(snapshot,
                            'static_cast<cMgSmartball_object_c *>(static_cast<void *>(o))->SaveSnapshot();')
        # Trace only touch edges, so a replay can verify the spring was pulled
        # and released without logging every physics frame.
        start = text.index('void cMgSmartball_spring_c::SaveSnapshot()')
        end = text.index('\n}', start) + 2
        spring = text[start:end]
        for anchor, event in (('    if (flag != 0) {', 'touch'),
                              ('        if (m != 0) {', 'release')):
            if spring.count(anchor) != 1:
                raise ValueError('Smart Ball spring input changed: ' + event)
            spring = spring.replace(anchor, anchor + f'''
            if (std::getenv("CODEX_SMARTBALL_TRACE"))
                std::fprintf(stderr, "[native Smart Ball spring] {event} position=%d\\n", mCurrent1);''')
        text = text[:start] + spring + text[end:]
        for method in ('InitResources', 'Behavior', 'Render'):
            anchor = f's32 dScMgSmartball_c::{method}()\n{{'
            if text.count(anchor) != 1:
                raise ValueError('Smart Ball trace entry changed: ' + method)
            text = text.replace(anchor, anchor + f'''
    if (std::getenv("CODEX_SMARTBALL_TRACE")) {{
        static unsigned calls = 0;
        if (++calls <= 3) std::fprintf(stderr, "[native Smart Ball {method}] call=%u\\n", calls);
    }}''')
        anchor = 's32 dScMgSmartball_c::Behavior()\n{'
        if text.count(anchor) != 1:
            raise ValueError('Smart Ball behavior input trace changed')
        text = text.replace(anchor, anchor + '''
    SmartBallTouchFrame touch_frame;
    if (std::getenv("CODEX_SMARTBALL_TRACE") && gTouchHeld[gActivePlayerSlot * 4]) {
        static unsigned touches = 0;
        if (++touches <= 12) std::fprintf(stderr,
            "[native Smart Ball input] held=%u edge=%u x=%u y=%u state=%d spring=%p\\n",
            unsigned(gTouchHeld[gActivePlayerSlot * 4]), unsigned(gTouchEdge[gActivePlayerSlot * 4]),
            unsigned(gTouchX[gActivePlayerSlot * 4]), unsigned(gTouchY[gActivePlayerSlot * 4]),
            *(int *)((char *)this + 0x4660), *(void **)((char *)this + 0x4684));
    }''')
        render = 's32 dScMgSmartball_c::Render()\n{'
        if text.count(render) != 1:
            raise ValueError('Smart Ball render input trace changed')
        text = text.replace(render, render + '''
    if (std::getenv("CODEX_SMARTBALL_TRACE")) {
        static unsigned frames=0, touch_samples=0;
        static int previous_state=-1;
        const auto input=ntr::input_state();
        const int state=*(int *)((char *)this + 0x4660);
        const bool changed=state!=previous_state;
        previous_state=state;
        if (++frames % 300 == 0 || changed || (input.touch && ++touch_samples <= 3))
            std::fprintf(stderr, "[native Smart Ball frame] n=%u touch=%u x=%u y=%u menu=%d latch=%d state=%d\\n",
                frames, unsigned(input.touch), unsigned(input.touch_x), unsigned(input.touch_y),
                mMenuOpen, unk_462c, state);
    }''')
        score = 'extern "C" void dScMgSmartball_c::EmitScore(int* src, int v2, int v3, int v5)\n{'
        if text.count(score) != 1:
            raise ValueError('Smart Ball score trace site changed')
        text = text.replace(score, score + '''
    if (std::getenv("CODEX_SMARTBALL_TRACE"))
        std::fprintf(stderr, "[native Smart Ball score] value=%d kind=%d effect=%d\\n", v2, v3, v5);''')
        serve = 'void dScMgSmartball_c::ServeNextBall(){'
        if text.count(serve) != 1:
            raise ValueError('Smart Ball serve trace site changed')
        text = text.replace(serve, serve + '''
    if (std::getenv("CODEX_SMARTBALL_TRACE"))
        std::fprintf(stderr, "[native Smart Ball serve]\\n");''')
    # The original ARM wrappers leave the color in r1 across their tail call.
    # The native C ABI requires the second argument to be forwarded explicitly.
    for wrapper, helper in (('func_02016a04', 'func_02045ef8'),
                            ('func_02016a14', 'func_02045f80')):
        if f'void {wrapper}(char* self)' in text:
            text = text.replace(f'void {helper}(char* p);',
                                f'void {helper}(void *p, void *value);')
            text = text.replace(f'void {wrapper}(char* self)',
                                f'void {wrapper}(void *self, int value)')
            text = text.replace(f'{helper}(self + 8);',
                                f'{helper}((char *)self + 8, (void *)(unsigned int)value);')
    # The recovered high-score helper calls the ARM routine without its
    # scene argument. On ARM a register happened to carry it, while on x86
    # the missing stack argument is null/garbage. Pass the active scene.
    bad_score_call = 'func_02013580(func_ov004_020adc3c(),0)'
    if bad_score_call in text:
        assert text.count(bad_score_call) == 1
        text = text.replace('extern int func_ov004_020adc3c(void);',
                            'extern int func_ov004_020adc3c(void *);')
        text = text.replace(bad_score_call,
                            'func_02013580(func_ov004_020adc3c((void*)data_ov004_020beb68),0)')
    # Adapt only the actual C dispatcher definitions, not unrelated callers.
    dispatchers = {
        'void func_02019404(void)': ('  ((void(*)(void*))vt[1])(o);',
            '  int result;\n  if(!pc_minigame_graph_dispatch(o,1,&result)) ((void(*)(void*))vt[1])(o);'),
        'void func_02019390(void)': ('if (o->vt[0](o) == 0)',
            'int result;\n        if ((pc_minigame_graph_dispatch(o,0,&result) ? result : o->vt[0](o)) == 0)'),
        'void func_02019144(void)': ('graph_result = p->vt->func8(p);',
            'if(!pc_minigame_graph_dispatch(p,2,&graph_result)) graph_result = p->vt->func8(p);'),
        'void func_02019100(void)': ('if (o) o->vt[3](o);',
            'if (o) { int result; if(!pc_minigame_graph_dispatch(o,3,&result)) o->vt[3](o); }'),
    }
    for signature,(old,new) in dispatchers.items():
        if re.search(re.escape(signature)+r'\s*\{',text):
            if text.count(old)!=1: raise ValueError('Graph dispatcher changed: '+signature)
            text='extern int pc_minigame_graph_dispatch(void *, int, int *);\n'+text.replace(old,new)
    if 'void *func_020182bc(const char *path)\n{' in text:
        text = ('extern void *pc_fs_load_path(const char *);\n' + re.sub(
            r'void \*func_020182bc\(const char \*path\)\s*\{[^}]+\}',
            'void *func_020182bc(const char *path) { return pc_fs_load_path(path); }', text, count=1))
    if 'void dMgState_c::SetState(s32 state)' in text:
        text = text.replace('extern Base* data_ov004_020beb68;', '')
        text = re.sub(r'\bdata_ov004_020beb68\b', 'static_cast<Base *>(data_ov004_020beb68)', text)
        text = '#include "dScMgBase_c.h"\n' + text
        text = re.sub(r'struct Obj \{.*?\n\};', 'using Obj = dFader_c;', text, count=1, flags=re.S)
        # Declarations use several POD spellings for the same two-word data.
        text = re.sub(r'(?m)^extern ((?:W2|Pair|dMgState_c::Callback) data_ov004_\w+;)', r'extern "C" \1', text)
        for field in ('mEnter', 'mBehavior', 'mRender'):
            text = text.replace(f'(this->*{field})();', f'{field}(this);')
        text = text.replace(': mState(-1)', ': mEnter(), mBehavior(), mRender(), mState(-1)')
        text = text.replace('mRender = 0;', 'mRender = {};')
        # A native dFader owns these virtuals. DS slot numbers cannot be used.
        text = text.replace('extern Obj* data_0209f5bc;', 'extern "C" dFader_c *data_0209f5bc;')
        for old, new in [('m_18()', 'IsAtEnd()'), ('m_1c()', 'IsBetweenStartAndEnd()')]:
            text = text.replace('->' + old, '->' + new)
        text = re.sub(r'(\w+)->m_(c|10)\(([^,]+), 0\)',
                      lambda m: m[1] + '->' + ('SetBackwardTime' if m[2] == 'c' else 'SetForwardTime') + '(' + m[3] + ')', text)
        text = re.sub(r'(\w+)->m_4c\(\(void \*\)mState\)',
                      lambda m: 'reinterpret_cast<dScMgBase_c *>(' + m[1] + ')->OnTurnIntoEgg(mState)', text)
        text = re.sub(r'(\w+)->m_50\(\)', lambda m: 'reinterpret_cast<dScMgBase_c *>(' + m[1] + ')->Virtual50()', text)
    if 'typedef void (dScMgLuigi_c::*LuigiSlotHandler)(int);' in text:
        text = '#include "ntr/minigame_callback.h"\n' + text
        text = text.replace('typedef void (dScMgLuigi_c::*LuigiSlotHandler)(int);', 'using LuigiSlotHandler = PcMinigameCallback<int>;')
        text = text.replace('typedef void (dScMgLuigi_c::*LuigiStateHandler)();', 'using LuigiStateHandler = PcMinigameCallback<>;')
        declarations = sorted(set(re.findall(r'extern (Luigi(?:Slot|State)Handler data_ov006_\w+\[\];)', text)))
        text = re.sub(r'extern Luigi(?:Slot|State)Handler data_ov006_\w+\[\];', '', text)
        text = text.replace('using LuigiStateHandler = PcMinigameCallback<>;',
            'using LuigiStateHandler = PcMinigameCallback<>;\n' + '\n'.join('extern "C" ' + d for d in declarations))
        text, count = re.subn(r'\(this->\*\(?(data_ov006_\w+\[[^;]+?\])\)?\)\(([^;]*)\);',
                             lambda m: m[1] + '(this' + (', ' + m[2] if m[2] else '') + ');', text)
        if count != 6: raise ValueError(f'Wanted callback call roster changed: {count}')
    if 'typedef void (dScMgCoin_c::*CoinPmf)(int);' in text:
        text = '#include "ntr/minigame_callback.h"\n' + text
        text = text.replace('typedef void (dScMgCoin_c::*CoinPmf)(int);',
                            'using CoinPmf = PcMinigameCallback<int>;')
        text = text.replace('typedef void (dScMgCoin_c::*PMF_Behavior)();',
                            'using PMF_Behavior = PcMinigameCallback<>;')
        text = text.replace('extern Entry_Behavior data_ov006_02141810[];',
                            'extern "C" Entry_Behavior data_ov006_02141810[];')
        text, count = re.subn(r'\(this->\*(data_ov006_\w+\[[^;]+?\]\.pmf)\)\(([^;]*)\);',
                             lambda m: m[1] + '(this' + (', ' + m[2] if m[2] else '') + ');', text)
        if count != 7:
            raise ValueError(f'Coincentration callback call roster changed: {count}')
    if 'void* dScMgCoin_c_classInit(void)' in text:
        text, count = re.subn(r'void\* dScMgCoin_c_classInit\(void\)\{[\s\S]*?\n\}', '''void* dScMgCoin_c_classInit(void) {
    void *storage = _ZN7fBase_cnwEj(sizeof(dScMgCoin_c));
    if (!storage) return nullptr;
    auto *scene = ::new (storage) dScMgCoin_c;
    func_0203b9b4(reinterpret_cast<int *>(static_cast<char *>(storage) + 0x51c4), 1);
    return scene;
}''', text)
        if count != 1:
            raise ValueError('Coincentration scene factory changed')
        text = '#include <new>\n#include "dScMgCoin_c.h"\n' + text
    if 's32 dScMgBomroom_c::Behavior()' in text:
        text = '#include "ntr/minigame_callback.h"\n' + text
        text = text.replace('extern int data_ov006_021416a0[];',
                            'extern PcMinigameCallback<> data_ov006_021416a0[];')
        text = text.replace('typedef void (dScMgBomroom_c::*PMF)(int);',
                            'using PMF = PcMinigameCallback<int>;')
        text = text.replace('typedef void (dScMgBomroom_c::*PMFv)();',
                            'using PMFv = PcMinigameCallback<>;')
        text = text.replace('extern PMF data_ov006_02141730[];',
                            'extern "C" PMF data_ov006_02141730[];')
        text, count = re.subn(r'\(this->\*\(?(data_ov006_\w+\[[^;]+?\](?:\.pmf)?)\)?\)\(([^;]*)\);',
                             lambda m: m[1]+'(this'+(', '+m[2] if m[2] else '')+');', text)
        if count != 6:
            raise ValueError(f'Bomroom callback call roster changed: {count}')
        text, count = re.subn(r'    int \*e = &data_ov006_021416a0\[idx \* 2\];[\s\S]*?    f\(obj\);',
                             '    data_ov006_021416a0[idx](this);', text)
        if count != 1:
            raise ValueError('Bomroom round callback site changed')
    if 's32 dScMgCurling_c::Behavior()' in text:
        text = '#include "ntr/minigame_callback.h"\n' + text
        text = text.replace('typedef void (C::*PMF)(int);', 'using PMF = PcMinigameCallback<int>;')
        text = text.replace('typedef void (C::*PMF0)();', 'using PMF0 = PcMinigameCallback<>;')
        replacements = {
            '(self->*data_ov006_02141930[state])(index);': 'data_ov006_02141930[state](this, index);',
            '(self->*data_ov006_021418d8[state2])(index);': 'data_ov006_021418d8[state2](this, index);',
            '(((C*)this)->*data_ov006_021418f0[state].pmf)(idx);': 'data_ov006_021418f0[state].pmf(this, idx);',
            '(((C *)this)->*data_ov006_021418c0[kind])(i);': 'data_ov006_021418c0[kind](this, i);',
            '(((C *)c)->*data_ov006_021418b0[mStylusHeld])();': 'data_ov006_021418b0[mStylusHeld](this);',
            '(((C *)c)->*data_ov006_02141910[*(u8 *)(p + 0x4688)])(i);': 'data_ov006_02141910[*(u8 *)(p + 0x4688)](this, i);',
            '(c->*data_ov006_02141950[j])();': 'data_ov006_02141950[j](this);',
        }
        for old, new in replacements.items():
            if text.count(old) != 1:
                raise ValueError(f'Curling callback site changed: {old}')
            text = text.replace(old, new)
        text, count = re.subn(r'^(?:PMF0?|Entry) data_ov006_\w+\[\d+\] = \{[\s\S]*?\};', '', text, flags=re.M)
        if count != 7:
            raise ValueError('Curling callback table definition roster changed')
        text, count = re.subn(r'^extern PMF0? data_ov006_0213c\w+;\n', '', text, flags=re.M)
        if count != 25:
            raise ValueError('Curling callback constant roster changed')
    if 'dScMgCurling2_c::Behavior()' in text or 'dScMgCurling2_c::~dScMgCurling2_c()' in text:
        text = '#include "ntr/minigame_callback.h"\n' + text
        text = text.replace('typedef void (C::*PMF)(int);', 'using PMF = PcMinigameCallback<int>;')
        text = text.replace('typedef void (C::*PMF0)();', 'using PMF0 = PcMinigameCallback<>;')
        text = text.replace('typedef void (C::*PMF1)(int);', 'using PMF1 = PcMinigameCallback<int>;')
        if 'dScMgCurling2_c::Behavior()' in text:
            replacements = {
                '(((C*)c)->*data_ov006_02141978[unk_55b8])();': 'data_ov006_02141978[unk_55b8](this);',
                '(((C*)c)->*data_ov006_021419d8[*(u8*)(p + 0x4688)])(i);': 'data_ov006_021419d8[*(u8*)(p + 0x4688)](this, i);',
                '(c->*data_ov006_02141a18[mState])();': 'data_ov006_02141a18[mState](this);',
            }
        else:
            replacements = {
                '(self->*data_ov006_021419f8[k0])(entry);': 'data_ov006_021419f8[k0](this, entry);',
                '(self->*data_ov006_021419a0[k1])(entry);': 'data_ov006_021419a0[k1](this, entry);',
                '(((C *)this)->*data_ov006_021419b8[idx])(entry);': 'data_ov006_021419b8[idx](this, entry);',
                '(((C *)this)->*data_ov006_02141988[idx])(i);': 'data_ov006_02141988[idx](this, i);',
            }
            text, count = re.subn(r'^PMF[01]? data_ov006_\w+\[\d+\] = \{[\s\S]*?\};', '', text, flags=re.M)
            if count != 7:
                raise ValueError('Curling2 callback table definition roster changed')
            text, count = re.subn(r'^extern PMF[01]? data_ov006_0213c\w+;\n', '', text, flags=re.M)
            if count != 25:
                raise ValueError('Curling2 callback constant roster changed')
        for old, new in replacements.items():
            if text.count(old) != 1:
                raise ValueError(f'Curling2 callback site changed: {old}')
            text = text.replace(old, new)
    if 's32 dScMgMemory_c::Behavior()' in text or 's32 dScMgMemory2_c::Behavior()' in text:
        sequel = 's32 dScMgMemory2_c::Behavior()' in text
        scene = 'dScMgMemory2_c' if sequel else 'dScMgMemory_c'
        result_table, state_table, round_table, card_table, player_table = (
            ('data_ov006_021423c0', 'data_ov006_021423e0', 'data_ov006_02142440',
             'data_ov006_02142408', 'data_ov006_021423a8') if sequel else
            ('data_ov006_021422bc', 'data_ov006_021422dc', 'data_ov006_02142304',
             'data_ov006_02142334', 'data_ov006_021422a4'))
        text = '#include <new>\n' + text
        text = text.replace(f'typedef void ({scene}::*{scene}State)();',
                            f'using {scene}State = PcMinigameCallback<>;')
        text = text.replace(f'typedef void ({scene}::*{scene}CardState)(int);',
                            f'using {scene}CardState = PcMinigameCallback<int>;')
        text, count = re.subn(rf'^extern (?:"C" )?{scene}(?:Card)?State data_ov006_\w+\[\];\n', '', text, flags=re.M)
        if count != (4 if sequel else 5):
            raise ValueError('Memory callback declaration roster changed')
        text = '#include "ntr/minigame_callback.h"\n' + ''.join(
            f'extern "C" PcMinigameCallback<{kind}> {name}[];\n'
            for name, kind in ((result_table, ''), (state_table, ''), (round_table, ''),
                               (card_table, 'int'), (player_table, 'int'))
        ) + text
        round_index = 'j' if sequel else 'mSubstate'
        for old, new in (
            (f'(this->*{card_table}[mCards[i].state])(i);', f'{card_table}[mCards[i].state](this, i);'),
            (f'(this->*{result_table}[mSubstate])();', f'{result_table}[mSubstate](this);'),
            (f'(this->*{round_table}[{round_index}])();', f'{round_table}[{round_index}](this);'),
            (f'(this->*{state_table}[mState])();', f'{state_table}[mState](this);'),
        ):
            if text.count(old) != 1:
                raise ValueError(f'Memory callback site changed: {old}')
            text = text.replace(old, new)
        text, count = re.subn(rf'^{scene}(?:Card)?State data_ov006_\w+\[\d+\] = \{{[\s\S]*?\}};', '', text, flags=re.M)
        if count != 5:
            raise ValueError('Memory callback table definition roster changed')
        text, count = re.subn(rf'^extern "C" {scene}(?:Card)?State data_ov006_\w+;\n', '', text, flags=re.M)
        if count != (29 if sequel else 25):
            raise ValueError('Memory callback constant roster changed')
        sprite_table, sprite_count = ('data_ov006_02142490', 23) if sequel else ('data_ov006_0214236c', 15)
        text, count = re.subn(rf'^void \*{sprite_table}\[{sprite_count}\] = \{{[\s\S]*?\}};', '', text, flags=re.M)
        if count != 1:
            raise ValueError('Memory sprite table definition changed')
        if not sequel:
            text, count = re.subn(r'extern "C" void \*dScMgMemory_c_classInit\(\)\n\{[\s\S]*?\n\}',
            '''extern "C" void *dScMgMemory_c_classInit() {
    void *storage = fBase_c::operator new(sizeof(dScMgMemory_c));
    if (!storage) return nullptr;
    auto *scene = ::new (storage) dScMgMemory_c;
    func_ov006_020c1d80(&scene->mShared);
    return scene;
}''', text)
            if count != 1:
                raise ValueError('Memory scene factory changed')
            text = text.replace('((void (*)(void *))func_ov004_020b66d4)(meter);', 'func_ov004_020b66d4();')
    if 's32 dScMgCup_c::Behavior()' in text:
        text = '#include <new>\n#include "ntr/minigame_callback.h"\n' + text
        # Trace actual draw dispatch separately from the scene's behavior.
        # State advancement alone does not establish that the cups were drawn.
        render = 's32 dScMgCup_c::Render()\n{'
        if text.count(render) != 1:
            raise ValueError('Cup render entry changed')
        text = ('#include <cstdio>\n#include <cstdlib>\n' +
                text.replace(render, render + '''
    if (std::getenv("CODEX_CUP_DRAW_TRACE")) {
        static unsigned calls = 0;
        if ((++calls % 120) == 1)
            std::fprintf(stderr, "[native Cup draw] calls=%u state=%d\\n", calls, mState);
    }'''))
        text = text.replace('typedef void (dScMgCup_c::*PMF)();', 'using PMF = PcMinigameCallback<>;')
        text = text.replace('(this->*data_ov006_02141870[mState])();', 'data_ov006_02141870[mState](this);')
        text, count = re.subn(r'PMF data_ov006_02141870\[8\] = \{[\s\S]*?\};', '', text)
        if count != 1:
            raise ValueError('Cup callback table definition changed')
        text, count = re.subn(r'extern PMF data_ov006_0213\w+;\n', '', text)
        if count != 8:
            raise ValueError('Cup callback declaration roster changed')
        text, count = re.subn(r'extern "C" void \*dScMgCup_c_classInit\(\)\n\{[\s\S]*?\n\}',
            '''extern "C" void *dScMgCup_c_classInit() {
    void *storage = _ZN7fBase_cnwEj(sizeof(dScMgCup_c));
    if (!storage) return nullptr;
    auto *scene = ::new (storage) dScMgCup_c;
    func_ov006_020c33dc(&scene->mModel);
    __cxa_vec_ctor(scene->mFx, 0x20, 0x18,
                  (void *)func_ov006_020e0634, (void *)func_ov006_020deac4);
    __cxa_vec_ctor(scene->mCup, 3, 8,
                  (void *)func_0203d738, (void *)NullDestructor_0203d47c);
    return scene;
}''', text)
        if count != 1:
            raise ValueError('Cup scene factory changed')
    if 's32 dScMgPachinko_c::Behavior()' in text:
        text = '#include "ntr/minigame_callback.h"\n' + text
        replacements = {
            'typedef void (C::*PMF)(int);': 'using PMF = PcMinigameCallback<int>;',
            'typedef void (C2::*PMF2)(int);': 'using PMF2 = PcMinigameCallback<int>;',
            'struct Ent7d0 { int a; int b; };': 'using Ent7d0 = PcMinigameCallback<int>;',
            '(c->*(data_ov006_02142604[c->idx].pmf))(0);': 'data_ov006_02142604[c->idx].pmf(c, 0);',
            '(c->*data_ov006_0214266c[c->idx])(0);': 'data_ov006_0214266c[c->idx](c, 0);',
        }
        for old, new in replacements.items():
            if text.count(old) != 1:
                raise ValueError('Pachinko callback declaration or dispatch changed')
            text = text.replace(old, new)
        # All supplied records have zero receiver adjustment. The generator
        # verifies that contract and binds each existing C handler to a thunk.
        for record, receiver in (('rec', 'raw'), ('e', 'c')):
            old = (f'int adj={record}->b;\n      char* obj={receiver}+(adj>>1);\n'
                   '      int fn;\n      if(adj&1){\n'
                   f'        fn=*(int*)(*(int*)obj + {record}->a);\n'
                   '      } else {\n'
                   f'        fn={record}->a;\n      }}\n'
                   '      ((void(*)(void*,int))fn)(obj,i);')
            if text.count(old) != (1 if record == 'rec' else 2):
                raise ValueError('Pachinko indexed callback dispatch changed')
            text = text.replace(old, f'(*{record})({receiver}, i);')
        text, count = re.subn(r'^(?:Ent7d0|PMF2|Entry) data_ov006_021426\w+\[\d+\] = \{[\s\S]*?\};', '', text, flags=re.M)
        if count != 5:
            raise ValueError('Pachinko callback table definition changed')
    if 's32 dScMgPachinko2_c::Behavior()' in text:
        text = '#include <new>\n#include "ntr/minigame_callback.h"\n' + text
        replacements = {
            'typedef void (dScMgPachinko2_c::*PMF)(int);': 'using PMF = PcMinigameCallback<int>;',
            'extern void func_ov004_020b19f0(void);': 'extern int func_ov004_020b19f0(int score);',
            '    func_ov004_020adc1c();\n    func_ov004_020b19f0();':
                '    func_ov004_020b19f0(func_ov004_020adc1c());',
            '(this->*data_ov006_021426cc[*(unsigned char *)(b + 0x5635)].pmf)(i);':
                'data_ov006_021426cc[*(unsigned char *)(b + 0x5635)].pmf(this, i);',
            '(this->*data_ov006_02142734[rows[i].d[0x5296]])(i);':
                'data_ov006_02142734[rows[i].d[0x5296]](this, i);',
            '(this->*data_ov006_021426f4[k].pmf)(i);':
                'data_ov006_021426f4[k].pmf(this, i);',
        }
        for old, new in replacements.items():
            if text.count(old) != 1:
                raise ValueError('Pachinko2 callback declaration or dispatch changed')
            text = text.replace(old, new)
        text, count = re.subn(r'^(?:Entry|PMF) data_ov006_02142(?:6cc|6f4|734)\[\d+\] = \{[\s\S]*?\};', '', text, flags=re.M)
        if count != 3:
            raise ValueError('Pachinko2 callback table definition changed')
        text, count = re.subn(r'extern "C" int \*dScMgPachinko2_c_classInit\(void\)\n\{[\s\S]*?\n\}',
            '''extern "C" int *dScMgPachinko2_c_classInit(void)
{
    void *storage = _ZN7fBase_cnwEj(sizeof(dScMgPachinko2_c));
    if (!storage) return nullptr;
    return reinterpret_cast<int *>(::new (storage) dScMgPachinko2_c);
}''', text)
        if count != 1:
            raise ValueError('Pachinko2 scene factory changed')
    if 'extern "C" void *dScMgHanachan_c_classInit(void)' in text:
        text = '#include <new>\n' + text
        text, count = re.subn(r'extern "C" void \*dScMgHanachan_c_classInit\(void\) \{[\s\S]*?\n\}', 
            '''extern "C" void *dScMgHanachan_c_classInit(void) {
    void *storage = fBase_c::operator new(sizeof(dScMgHanachan_c));
    if (!storage) return nullptr;
    auto *scene = ::new (storage) dScMgHanachan_c;
    __cxa_vec_ctor(scene->mWiggler, 15, 0x98, (void *)func_ov006_020ede80, (void *)func_ov006_020ea324);
    return scene;
}''', text)
        if count != 1:
            raise ValueError('Which Wiggler scene factory changed')
    if 's32 dScMgHanachan_c::InitResources()' in text:
        # The DS shim counts two destructor entries. MSVC emits one, so
        # calling v18 through the shim misses the round-reset override.
        if text.count('obj->v18(-1);') != 1:
            raise ValueError('Which Wiggler reset call changed')
        text = text.replace('obj->v18(-1);', 'OnYoshiTryEat(-1);')
    if 'void func_ov006_020eac38(void* arg)' in text:
        # The cartridge compiler evaluates the comma expression before the
        # final argument. MSVC may read t.urot before that assignment.
        old = 'data_ov006_02142018[(a2i = func_ov006_020ebc08(raw, i), (t.urot = (unsigned short)rot), a2i)]'
        if text.count(old) != 1:
            raise ValueError('Which Wiggler sprite arguments changed')
        text = text.replace('        _ZN3OAM6RenderEbP7OamAttriiii5Fix12IiEi(\n            1,', 
                            '        a2i = func_ov006_020ebc08(raw, i);\n        t.urot = (unsigned short)rot;\n        _ZN3OAM6RenderEbP7OamAttriiii5Fix12IiEi(\n            1,', 1)
        text = text.replace(old, 'data_ov006_02142018[a2i]')
    if 's32 dScMgHanachan_c::Behavior()' in text:
        text = 'extern "C" void pc_hanachan_dispatch(void *, const void *);\n' + text
        raw_dispatch = '''        if (off & 1)
            fn = *(void (**)(char *))(*(char **)base + w->state.x);
        else
            fn = *(void (**)(char *))c;
        fn(base);'''
        if raw_dispatch not in text:
            raise ValueError('Which Wiggler state dispatch changed')
        text = text.replace(raw_dispatch, '''        if (off & 1) {
            fn = *(void (**)(char *))(*(char **)base + w->state.x);
            fn(base);
        } else {
            pc_hanachan_dispatch(c, &w->state);
        }''')
        replacements = {
            '(o->*(o->pmf))();': 'pc_hanachan_dispatch(o, &o->pmf);',
            '(((Self *)self)->*(((Self *)self)->cb))();': 'pc_hanachan_dispatch(self, &((Self *)self)->cb);',
            '(((CB *)this)->*(*(PMF *)&mPhaseFn))();': 'pc_hanachan_dispatch(this, &mPhaseFn);',
        }
        for old, new in replacements.items():
            if old not in text:
                raise ValueError('Which Wiggler callback site changed: ' + old)
            text = text.replace(old, new)
    if 's32 dScMgAmida_c::Behavior()' in text:
        text = '#include <new>\n' + text
        text, count = re.subn(r'extern "C" void \*dScMgAmida_c_classInit\(void\) \{[\s\S]*?\n\}',
            '''extern "C" void *dScMgAmida_c_classInit(void) {
    void *storage = _ZN7fBase_cnwEj(sizeof(dScMgAmida_c));
    if (!storage) return nullptr;
    return ::new (storage) dScMgAmida_c;
}''', text)
        if count != 1:
            raise ValueError('Amida scene factory changed')
    if 's32 dScMgTeresa_c::Behavior()' in text:
        text = '#include "ntr/minigame_callback.h"\n' + text
        replacements = {
            'typedef void (dScMgTeresa_c::*Pmf)(int);': 'using Pmf = PcMinigameCallback<int>;',
            'typedef void (dScMgTeresa_c::*Pmf0)();': 'using Pmf0 = PcMinigameCallback<>;',
            '(this->*data_ov006_02142f18[BOO(raw)->state])(0);': 'data_ov006_02142f18[BOO(raw)->state](this, 0);',
            '(this->*data_ov006_02142e88[s->arr[0].state])(0);': 'data_ov006_02142e88[s->arr[0].state](this, 0);',
            '(this->*data_ov006_02142ed8[*(unsigned char*)(e + 0x4678)])(i);':
                'data_ov006_02142ed8[*(unsigned char*)(e + 0x4678)](this, i);',
            '(this->*data_ov006_02142eb0[unk_4be8].pmf)();': 'data_ov006_02142eb0[unk_4be8].pmf(this);',
        }
        for old, new in replacements.items():
            if text.count(old) != 1:
                raise ValueError('Teresa callback declaration or dispatch changed')
            text = text.replace(old, new)
        text, count = re.subn(r'^(?:PmfEntry|Pmf) data_ov006_02142(?:eb0|ed8|e88|f18)\[\d+\] = \{[\s\S]*?\};', '', text, flags=re.M)
        if count != 4:
            raise ValueError('Teresa callback table definition changed')
    if 's32 dScMgBSC_c::Behavior()' in text:
        text = ('#include <new>\n#include "ntr/minigame_callback.h"\n'
                'extern "C" PcMinigameCallback<> data_ov006_02142f94[];\n') + text
        declaration = 'typedef void (dScMgBSC_c::*StateHandler)();'
        if text.count(declaration) != 1:
            raise ValueError('Lucky Stars callback declaration changed')
        text = text.replace(declaration, 'using StateHandler = PcMinigameCallback<>;')
        text, count = re.subn(r'^extern StateHandler data_ov006_\w+(?:\[\])?;\n', '', text, flags=re.M)
        if count != 15:
            raise ValueError('Lucky Stars callback roster changed')
        old = '(this->*data_ov006_02142f94[mState])();'
        if text.count(old) != 1:
            raise ValueError('Lucky Stars dispatch changed')
        text = text.replace(old, 'data_ov006_02142f94[mState](this);')
        text, count = re.subn(r'^StateHandler data_ov006_02142f94\[14\] = \{[\s\S]*?\};', '', text, flags=re.M)
        if count != 1:
            raise ValueError('Lucky Stars callback table definition changed')
        text, count = re.subn(r'extern "C" void\* dScMgBSC_c_classInit\(\)\n\{[\s\S]*?\n\}',
            '''extern "C" void* dScMgBSC_c_classInit()
{
    void *storage = fBase_c::operator new(sizeof(dScMgBSC_c));
    if (!storage) return nullptr;
    auto *scene = ::new (storage) dScMgBSC_c;
    func_ov006_020c1d80(reinterpret_cast<char *>(&scene->mShared));
    __cxa_vec_ctor(scene->mCardPos, 2, 8,
                  (void *)func_0203d738, (void *)NullDestructor_0203d47c);
    return scene;
}''', text)
        if count != 1:
            raise ValueError('Lucky Stars scene factory changed')
    if 's32 dScMgMCarlo_c::Behavior()' in text:
        # Use the typed existing scene and card array with the host vtables.
        text = '#include <new>\n' + text
        text, count = re.subn(r'extern "C" void\* dScMgMCarlo_c_classInit\(\)\n\{[\s\S]*?\n\}',
            '''extern "C" void* dScMgMCarlo_c_classInit()
{
    void *storage = fBase_c::operator new(sizeof(dScMgMCarlo_c));
    if (!storage) return nullptr;
    auto *scene = ::new (storage) dScMgMCarlo_c;
    func_ov006_020c1d80(reinterpret_cast<char *>(&scene->mShared));
    return scene;
}''', text)
        if count != 1:
            raise ValueError('Pair-a-Gone scene factory changed')
        text = text.replace('void func_ov004_020b66d4(char* p);', 'void func_ov004_020b66d4();')
        text = text.replace('func_ov004_020b66d4((char *)&mArray[76].mTargetY);', 'func_ov004_020b66d4();')
        text, count = re.subn(r'^int data_ov006_0214250c\[19\] = \{[\s\S]*?\};', '', text, flags=re.M)
        if count != 1:
            raise ValueError('Pair-a-Gone sprite table definition changed')
    if 's32 dScMgMCarlo2_c::Behavior()' in text:
        # Construct the sequel's typed scene and cards with native vtables.
        text = '#include <new>\n' + text
        text, count = re.subn(r'extern "C" void\* dScMgMCarlo2_c_classInit\(\)\n\{[\s\S]*?\n\}',
            '''extern "C" void* dScMgMCarlo2_c_classInit()
{
    void *storage = fBase_c::operator new(sizeof(dScMgMCarlo2_c));
    if (!storage) return nullptr;
    auto *scene = ::new (storage) dScMgMCarlo2_c;
    func_ov006_020c1d80(reinterpret_cast<char *>(&scene->mShared));
    return scene;
}''', text)
        if count != 1:
            raise ValueError('Pair-a-Gone and On scene factory changed')
        text = text.replace('void func_ov004_020ad90c(void* t);', 'void func_ov004_020ad90c();')
        text = text.replace('func_ov004_020ad90c(this);', 'func_ov004_020ad90c();')
        text, count = re.subn(r'^Carlo2SpriteWords data_ov006_021425a8 = \{[\s\S]*?\};', '', text, flags=re.M)
        if count != 1:
            raise ValueError('Pair-a-Gone and On sprite table definition changed')
    if 'void func_ov006_020c4cd8(struct Foo *c)' in text:
        # Raw board state records install a native C function and adjustment.
        declaration = 'void (Foo::*pmf)();'
        call = '(c->*(c->pmf))();'
        if text.count(declaration) != 1 or text.count(call) != 1:
            raise ValueError('Jump board dispatcher changed')
        text = ('#include "ntr/minigame_callback.h"\n' + text
                .replace(declaration, 'PcMinigameCallback<> pmf;')
                .replace(call, 'c->pmf(c);'))
    if 'void *dScMgJump_c_classInit(void)' in text:
        text = '#include <new>\n#include "dScMgJump_c.h"\n' + text
        text, count = re.subn(r'void \*dScMgJump_c_classInit\(void\)\n\{[\s\S]*?\n\}',
            '''void *dScMgJump_c_classInit(void)
{
    void *storage = fBase_c::operator new(sizeof(dScMgJump_c));
    if (!storage) return nullptr;
    auto *scene = ::new (storage) dScMgJump_c;
    scene->unk_4664 = 0;
    __cxa_vec_ctor(scene->mArray2, 6, 0xf0,
                  (void (*)(void *))func_ov006_020c6f70, (void (*)(void *))func_ov006_020c6f3c);
    return scene;
}''', text)
        if count != 1:
            raise ValueError('Jump scene factory changed')
    if 's32 dScMgJump_c::Behavior()' in text:
        replacements = {
            'typedef void (C::*PMF)();': 'typedef PcMinigameCallback<> PMF;',
            '(c->*c->m)();': 'c->m(c);',
            '((Base *)this)->m48(-1);': 'OnYoshiTryEat(-1);',
            'short ApproachLinear2(short &value, short target, short step);':
                'int ApproachLinear2(short &value, short target, short step);',
        }
        text = '#include "ntr/minigame_callback.h"\n' + text
        for old, new in replacements.items():
            if text.count(old) != 1:
                raise ValueError('Jump host adapter changed: ' + old)
            text = text.replace(old, new)
    if 's32 dScMgJump2_c::Behavior()' in text:
        text = ('#include <new>\n#include "ntr/minigame_callback.h"\n') + text
        text, count = re.subn(r'void \*dScMgJump2_c_classInit\(\)\n\{[\s\S]*?\n\}',
            '''void *dScMgJump2_c_classInit()
{
    void *storage = fBase_c::operator new(sizeof(dScMgJump2_c));
    if (!storage) return nullptr;
    auto *scene = ::new (storage) dScMgJump2_c;
    scene->unk_4664 = 0;
    __cxa_vec_ctor(scene->mArray2, 6, 0xf0,
                  (void (*)(void *))func_ov006_020c6f70, (void (*)(void *))func_ov006_020c6f3c);
    __cxa_vec_ctor(scene->mArray3, 0x10, 0x24, func_ov006_020efc08, func_ov006_020eed64);
    _ZN5ModelC1Ev(scene->mModel);
    return scene;
}''', text)
        if count != 1:
            raise ValueError('Jump2 scene factory changed')
        replacements = {
            'dScMgJump2_cState *pp = (dScMgJump2_cState *)pad_5004;\n        (this->**pp)();':
                'reinterpret_cast<PcMinigameCallback<> *>(pad_5004)->operator()(this);',
            '((Base *)this)->m48(-1);': 'OnYoshiTryEat(-1);',
            'extern void* func_ov006_020c7300(void*);': 'extern int func_ov006_020c7300();',
            'extern void* func_ov006_020c4060(void*);': 'extern int func_ov006_020c4060();',
            'void *obj = func_ov006_020c7300(this);': 'int obj = func_ov006_020c7300();',
            'obj = func_ov006_020c4060(obj);': 'obj = func_ov006_020c4060();',
        }
        for old, new in replacements.items():
            if text.count(old) != 1:
                raise ValueError('Jump2 host adapter changed: ' + old)
            text = text.replace(old, new)
    if 'void dMgJump3DMario_c::func_ov006_020c7734()' in text:
        call = '(this->*mState)();'
        if text.count(call) != 1:
            raise ValueError('Jump character state dispatcher changed')
        text = text.replace(call, 'mState(this);')
    if 's32 dScMgTrampoline2_c::Behavior()' in text:
        # Adopt the supplied sequel's existing class and raw component
        # constructors on the same native base used by Trampoline Time.
        text = ('#include <cstddef>\n#include "dFader_c.h"\n'
                '#include "ntr/minigame_callback.h"\n') + text
        layout = {
            'mState': 0x5004, 'mArray1': 0x500c, 'mArray2': 0x5458,
            'mArray3': 0x5ddc, 'mArray4': 0x6ffc, 'mArray5': 0x7164,
            'mParticleID': 0x7ac4, 'mArray6': 0x7ad0, 'mTimer': 0x7b84,
            'mTouchReleased': 0x7bab,
        }
        header = '#include "dScMgTrampoline2_c.h"'
        assert text.count(header) == 1
        checks = [
            'static_assert(sizeof(dScMgD3DBase_c) == 0x5004, "3D minigame base layout");',
            'static_assert(sizeof(dScMgTrampoline2_c) == 0x7bac, "Trampoline Terror scene layout");',
        ]
        checks.extend(f'static_assert(offsetof(dScMgTrampoline2_c, {field}) == 0x{offset:x}, "Trampoline Terror {field}");'
                      for field, offset in layout.items())
        text = text.replace(header, header + '\n' + '\n'.join(checks))
        text, count = re.subn(r'extern "C" void \*dScMgTrampoline2_c_classInit\(void\)\n\{[\s\S]*?\n\}',
            '''extern "C" void *dScMgTrampoline2_c_classInit(void)
{
    void *storage = fBase_c::operator new(sizeof(dScMgTrampoline2_c));
    if (!storage) return nullptr;
    auto *scene = ::new (storage) dScMgTrampoline2_c;
    scene->unk_4664 = 0;
    __cxa_vec_ctor(scene->mArray1, 5, 0xdc,
                  (void *)_ZN6Player29TryExitCharacterDoorWithIntroEv, (void *)func_ov006_020ca604);
    __cxa_vec_ctor(scene->mArray2, 3, 0x32c,
                  (void *)func_ov006_020d100c, (void *)func_ov006_020d1008);
    __cxa_vec_ctor(scene->mArray3, 10, 0x1d0,
                  (void *)func_ov006_021248a8, (void *)func_ov006_021227c8);
    __cxa_vec_ctor(scene->mArray4, 10, 0x24,
                  (void *)func_ov006_020efc08, (void *)func_ov006_020eed64);
    __cxa_vec_ctor(scene->mArray5, 20, 0x78,
                  (void *)func_ov006_02122c90, (void *)func_ov006_02122c68);
    __cxa_vec_ctor(scene->mArray6, 5, 0x24,
                  (void *)func_ov006_021225a8, (void *)func_ov006_02120938);
    return scene;
}''', text)
        if count != 1:
            raise ValueError('Trampoline Terror scene factory changed')
        anchor = 's32 dScMgTrampoline2_c::InitResources()\n{'
        if text.count(anchor) != 1:
            raise ValueError('Trampoline Terror resource initialization changed')
        text = text.replace(anchor, 'extern "C" void pc_init_trampoline_resources();\n'
                            + anchor + '\n    pc_init_trampoline_resources();')
        replacements = {
            'State *pp = (State *)mState;\n        (this->**pp)();':
                'PcMinigameCallback<>(reinterpret_cast<PcMinigameCallback<>::Function>(mState[0]),\n'
                '                             static_cast<int>(mState[1]))(this);',
            'extern char* data_0209f5bc;': 'extern dFader_c *data_0209f5bc;',
            'char* obj = data_0209f5bc;\n        int (*vf)(char*) = *(int (**)(char*))(*(char**)obj + 0x14);\n        if (vf(obj))':
                'if (data_0209f5bc->IsAtStart())',
            'char* obj2 = data_0209f5bc;\n            int (*vf2)(char*) = *(int (**)(char*))(*(char**)obj2 + 0x1c);\n            if (vf2(obj2))':
                'if (data_0209f5bc->IsBetweenStartAndEnd())',
        }
        for old, new in replacements.items():
            if text.count(old) != 1:
                raise ValueError('Trampoline Terror host adapter changed: ' + old)
            text = text.replace(old, new)
    if 's32 dScMgTrampoline_c::Behavior()' in text:
        # Keep the supplied scene and raw element constructors. Install the
        # host's C++ vtables and call its already-linked C state thunks.
        text = ('#include <cstddef>\n#include <new>\n#include "dFader_c.h"\n'
                '#include "ntr/minigame_callback.h"\n') + text
        text = text.replace('#include "dScMgTrampoline_c.h"',
            '#include "dScMgTrampoline_c.h"\n'
            'static_assert(sizeof(dScMgD3DBase_c) == 0x5004, "3D minigame base layout");\n'
            'static_assert(sizeof(dScMgTrampoline_c) == 0x5dc8, "Trampoline Time scene layout");\n'
            'static_assert(offsetof(dScMgTrampoline_c, mState) == 0x5004, "Trampoline state offset");\n'
            'static_assert(offsetof(dScMgTrampoline_c, mArray1) == 0x500c, "Trampoline player array");\n'
            'static_assert(offsetof(dScMgTrampoline_c, mArray2) == 0x534c, "Trampoline line array");\n'
            'static_assert(offsetof(dScMgTrampoline_c, mArray3) == 0x5cd0, "Trampoline score array");\n'
            'static_assert(offsetof(dScMgTrampoline_c, mDoorMark) == 0x5d84, "Trampoline door mark");')
        text, count = re.subn(r'extern "C" void \*dScMgTrampoline_c_classInit\(void\)\n\{[\s\S]*?\n\}',
            '''extern "C" void *dScMgTrampoline_c_classInit(void)
{
    void *storage = fBase_c::operator new(sizeof(dScMgTrampoline_c));
    if (!storage) return nullptr;
    auto *scene = ::new (storage) dScMgTrampoline_c;
    scene->unk_4664 = 0;
    __cxa_vec_ctor(scene->mArray1, 4, 0xd0,
                  (void *)func_ov006_020cd12c, (void *)func_ov006_020ccfc8);
    __cxa_vec_ctor(scene->mArray2, 3, 0x32c,
                  (void *)func_ov006_020d100c, (void *)func_ov006_020d1008);
    __cxa_vec_ctor(scene->mArray3, 5, 0x24,
                  (void *)func_ov006_021225a8, (void *)func_ov006_02120938);
    scene->mDoorMark.Init();
    return scene;
}''', text)
        if count != 1:
            raise ValueError('Trampoline Time scene factory changed')
        # The DS overlay loader ran these supplied initializers before scene
        # entry. On the native host retain their storage and register their
        # destructor nodes only once, after the file system is available.
        anchor = 's32 dScMgTrampoline_c::InitResources()\n{'
        if text.count(anchor) != 1:
            raise ValueError('Trampoline Time resource initialization changed')
        text = text.replace(anchor,
            'extern "C" void __sinit_ov006_0212f660();\n'
            'extern "C" void __sinit_ov006_0212f6b4();\n'
            'extern "C" void __sinit_ov006_0212fc7c();\n'
            'extern "C" void pc_init_trampoline_resources() {\n'
            '    static bool initialized = false;\n'
            '    if (!initialized) {\n'
            '        __sinit_ov006_0212f660();\n'
            '        __sinit_ov006_0212f6b4();\n'
            '        __sinit_ov006_0212fc7c();\n'
            '        initialized = true;\n'
            '    }\n'
            '}\n'
            + anchor + '\n    pc_init_trampoline_resources();')
        replacements = {
            '(this->*(*(State *)mState))();':
                'PcMinigameCallback<>(reinterpret_cast<PcMinigameCallback<>::Function>(mState[0]),\n'
                '                         static_cast<int>(mState[1]))(this);',
            'extern UnkObj* data_0209f5bc;': 'extern dFader_c *data_0209f5bc;',
            'data_0209f5bc->vt[5](data_0209f5bc)': 'data_0209f5bc->IsAtStart()',
            'data_0209f5bc->vt[7](data_0209f5bc)': 'data_0209f5bc->IsBetweenStartAndEnd()',
            'extern "C" void func_ov004_020ad90c(void *scene);': 'extern "C" void func_ov004_020ad90c();',
            'func_ov004_020ad90c(this);': 'func_ov004_020ad90c();',
        }
        for old, new in replacements.items():
            if text.count(old) != 1:
                raise ValueError('Trampoline Time host adapter changed: ' + old)
            text = text.replace(old, new)
    if 's32 dScMgCard_c::Behavior()' in text:
        # The original factory installs ARM vtables by hand. Construct the
        # existing typed scene and both card arrays with the host compiler.
        text = '#include <new>\n#include "G2x.h"\n' + text
        declaration = 'namespace G2x { void SetBlendAlpha(volatile u16 *reg, u16 a, u16 b, u16 c, u32 d); }'
        if text.count(declaration) != 1:
            raise ValueError('Card blend declaration changed')
        text = text.replace(declaration, '')
        text, count = re.subn(r'extern "C" void\* dScMgCard_c_classInit\(\)\n\{[\s\S]*?\n\}',
            '''extern "C" void* dScMgCard_c_classInit()
{
    void *storage = fBase_c::operator new(sizeof(dScMgCard_c));
    if (!storage) return nullptr;
    auto *scene = ::new (storage) dScMgCard_c;
    func_ov006_020c1d80(reinterpret_cast<char *>(&scene->mShared));
    return scene;
}''', text)
        if count != 1:
            raise ValueError('Card scene factory changed')
        for cls in ('dMgCardObj_c', 'dMgDilarCardObj_c'):
            for suffix, operation in (('C1Ev', f'::new (elem) {cls};'),
                                      ('D1Ev', f'static_cast<{cls} *>(elem)->~{cls}();')):
                symbol = f'_ZN{len(cls)}{cls}{suffix}'
                text, count = re.subn(rf'extern "C" void {symbol}\(void\s*\*\s*elem\)\n\{{[\s\S]*?\n\}}',
                    f'extern "C" void {symbol}(void *elem)\n{{\n    {operation}\n}}', text)
                if count != 1:
                    raise ValueError(f'Card element ABI definition changed: {symbol}')
        text, count = re.subn(r'^void \*data_ov006_02141774\[15\] = \{[\s\S]*?\};', '', text, flags=re.M)
        if count != 1:
            raise ValueError('Card sprite table definition changed')
    if 'void func_ov006_020c2b8c(C* c)' in text:
        # The supplied model helper stores a plain function address and a
        # zero receiver adjustment; the local resource generator relocates it.
        old = 'typedef void (C::*PMF)();\nstruct C { PMF pmf; };'
        if text.count(old) != 1:
            raise ValueError('Cup model callback layout changed')
        text = text.replace(old, 'typedef void (*PMF)(void*);\nstruct C { PMF pmf; };')
        text = text.replace('if (c->pmf) (c->*(c->pmf))();', 'if (c->pmf) c->pmf(c);')
        text = '#include "dFader_c.h"\n' + text
        text = text.replace('if(vt[6](obj)==0) return;', 'if(static_cast<dFader_c *>(obj)->IsAtEnd()==0) return;')
        text = text.replace('((VObj*)data_0209f5bc)->v6()', 'static_cast<dFader_c *>(data_0209f5bc)->IsAtEnd()')
    if 'void func_ov006_020c19d0(char* thiz)' in text:
        # Shared 3D character helpers use two-word, unadjusted C callbacks.
        text = text.replace('typedef void (C::*PMF)();', 'typedef void (*PMF)(void*);')
        text = text.replace('(o->*(o->pmf))();', 'o->pmf(o);')
        text = text.replace('(c->*(c->pmf))();', 'c->pmf(c);')
        # Preserve the original model callback slots using typed native calls.
        text = text.replace('o->v21();', 'pc_minigame_ground_pounded(o);')
        text = 'extern "C" void pc_minigame_ground_pounded(void *);\n' + text
    if 's32 dScMgPanel_c::Behavior()' in text:
        text = '#include "ntr/minigame_callback.h"\n' + ''.join(
            f'extern "C" PcMinigameCallback<{kind}> {name}[];\n'
            for name, kind in (
                ('data_ov006_021427bc', 'int'), ('data_ov006_021427ec', ''),
                ('data_ov006_02142820', ''), ('data_ov006_02142840', 'int'),
                ('data_ov006_02142860', ''), ('data_ov006_02142888', ''),
            )
        ) + text
        # The original helpers use several shadow receiver types to match
        # the ARM compiler. Every receiver is the same native scene object.
        text, count = re.subn(r'    extern (?:PanelEntry_\w+|PanelPmf_\w+|struct PanelPmfRec_bc0|Ent_358) data_ov006_\w+\[\];\n', '', text)
        if count != 11:
            raise ValueError(f'Puzzle Panel callback declaration roster changed: {count}')
        replacements = {
            '(c->*data_ov006_021427bc[j].pmf[0])(0);': 'data_ov006_021427bc[j](this, 0);',
            '(cc->*data_ov006_021427ec[*(u8 *)(scene + 0x4000 + 0x686)])();': 'data_ov006_021427ec[*(u8 *)(scene + 0x4000 + 0x686)](this);',
            '(c->*(data_ov006_02142860[c->idx].pmf))();': 'data_ov006_02142860[c->idx](this);',
            '(c->*data_ov006_02142820[c->idx])();': 'data_ov006_02142820[c->idx](this);',
            '(((PanelC_ca4 *)scene)->*data_ov006_02142840[*p])(i);': 'data_ov006_02142840[*p](this, i);',
            '(((PanelC_eb8 *)scene)->*data_ov006_02142840[index])(i);': 'data_ov006_02142840[index](this, i);',
            '(((PanelC_f44 *)scene)->*data_ov006_02142840[index])(i);': 'data_ov006_02142840[index](this, i);',
            '(scene->*data_ov006_02142840[index])(i);': 'data_ov006_02142840[index](this, i);',
            'c->m()': 'Virtual8C()',
            'scene->m8c()': 'Virtual8C()',
            '((PanelO_3a0 *)scene)->m8c()': 'Virtual8C()',
        }
        for old, new in replacements.items():
            expected = 2 if old == '(scene->*data_ov006_02142840[index])(i);' else 1
            if text.count(old) != expected:
                raise ValueError(f'Puzzle Panel native callback site changed: {old}')
            text = text.replace(old, new)
        text, count = re.subn(r'        struct PanelPmfRec_bc0 \*e = &data_ov006_02142840\[index\];[\s\S]*?        fn\(thisp, i\);',
                             '        data_ov006_02142840[index](this, i);', text)
        if count != 1:
            raise ValueError('Puzzle Panel per-panel dispatcher changed')
        text, count = re.subn(r'    char \*c = \(char \*\)this;\n    int idx = mState;\n    Ent_358 \*e = &data_ov006_02142888\[idx\];[\s\S]*?    \(\(void \(\*\)\(void \*\)\)fn\)\(obj\);',
                             '    data_ov006_02142888[mState](this);', text)
        if count != 1:
            raise ValueError('Puzzle Panel scene dispatcher changed')
    if 'dMgPsOpt_c::dMgPsOpt_c()\n{' in text:
        text='extern "C" void pc_minigame_init_pause_extents();\n'+text.replace(
            'dMgPsOpt_c::dMgPsOpt_c()\n{',
            'dMgPsOpt_c::dMgPsOpt_c()\n{\n    pc_minigame_init_pause_extents();')
    if 'int dScMgBase_c::BeforeBehavior()\n{' in text:
        score_load = '    func_ov004_020adc00(func_02013580(func_ov004_020adc3c(this), 0));'
        if text.count(score_load) != 1:
            raise ValueError('Minigame score-load site changed')
        text = text.replace(score_load, '''    if (std::getenv("CODEX_MINIGAME_SAVE_TRACE")) {
        const int index = func_ov004_020adc3c(this);
        std::fprintf(stderr, "[native minigame score load] actor=%d index=%d score=%u secondary=%u\\n",
            int(actorID), index, unsigned(func_02013580(index, 0)), unsigned(func_02013580(index, 1)));
    }
''' + score_load)
        text = '#include <cstdio>\n#include <cstdlib>\n' + text
        hooks = {
            '    if (data_0209f5bc->IsActive()) {':
                '    if (mMenuOpen && pc_wanted_settings_update(this)) return 0;\n\n    if (data_0209f5bc->IsActive()) {',
            '    if (func_ov004_020b8f18((void *)(self + 0xf4)) != 0)':
                '    if (pc_wanted_settings_render()) return;\n    if (func_ov004_020b8f18((void *)(self + 0xf4)) != 0)',
            '        func_ov004_020b9220(c + 0xf4);':
                '        if (!pc_wanted_settings_open(c)) func_ov004_020b9220(c + 0xf4);',
            'dScMgBase_c::~dScMgBase_c()\n{':
                'dScMgBase_c::~dScMgBase_c()\n{\n    pc_wanted_settings_reset();',
        }
        for old,new in hooks.items():
            if text.count(old)!=1: raise ValueError('Wanted settings hook changed: '+old)
            text=text.replace(old,new)
        text='#include "hal/touch_menu_navigation.h"\n'+text
        anchor='    if (mMenuOpen && pc_wanted_settings_update(this)) return 0;'
        text=text.replace(anchor,'    if (mMenuOpen && pc_wanted_settings_update(this)) return 0;\n    pc_touch_menu::Frame pc_controller_frame(this);')
        anchor='flags = data_020a0e5a[mode * 2];'
        if text.count(anchor)!=1: raise ValueError('Shared menu button gate changed')
        text=text.replace(anchor,'flags = data_020a0e5a[mode * 2] & ~pc_controller_frame.consumed_keys();')
        text=text.replace('    pc_wanted_settings_reset();','    pc_wanted_settings_reset();\n    pc_touch_menu::reset();')
        text='#include "hal/wanted_pause_settings.h"\n'+text
        # Verified ARM LDR ip/BX ip veneer to LoadFile: preserve its ID and
        # returned allocation explicitly under the x86 stack calling convention.
        text = text.replace('extern void LoadFile(void);\nvoid func_ov004_020adc68(void) { LoadFile(); }',
            'extern void *LoadFile(int);\nvoid *func_ov004_020adc68(int id) { return LoadFile(id); }')
        text = text.replace('extern SceneVCall6 *data_0209f5bc;', 'extern dFader_c *data_0209f5bc;')
        text = text.replace('data_0209f5bc->IsActive()', 'data_0209f5bc->IsAtStart()')
        for offset, method in [('64', 'OnPushed'), ('58', 'OnAttacked1'), ('5c', 'OnAttacked2')]:
            pattern = r'void \(\*fn\)\(dScMgBase_c \*\) = [^;]+\+ 0x' + offset + r'[^;]*;\s*fn\(p\);'
            text, count = re.subn(pattern, 'p->' + method + '();', text)
            if count != 1: raise ValueError('Minigame graph callback changed: ' + offset)
        old = 'return (*(int (**)(dScMgBase_c *))((char *)*(void **)p + 0x60))(p);'
        if text.count(old) != 1: raise ValueError('Minigame graph callback2 changed')
        text = text.replace(old, 'return p->OnKicked();')
        text = text.replace('extern int func_ov004_020b8f78(char* p);',
                            'extern unsigned char func_ov004_020b8f78(char* p);')
        text = text.replace('((Obj*)c)->v28();', 'self->OnHitFromUnderneath();')
        text = text.replace('self->method78();', 'OnAimedAtWithEggReturnVec();')
        text = text.replace('self->method74();', 'OnAimedAtWithEgg();')
        text = text.replace('((Obj*)c)->v28();', 'static_cast<dScMgBase_c *>(static_cast<void *>(c))->OnHitFromUnderneath();')
        text = text.replace('c->v18(arg);', 'reinterpret_cast<dScMgBase_c *>(c)->OnYoshiTryEat((int)arg);')
        call = 'reinterpret_cast<dScMgBase_c *>(g)->OnHitByCannonBlastedChar()'
        text = text.replace('int (*vf)(char*) = *(int(**)(char*))(*(char**)g + 0x68);', 'const int pcMode = ' + call + ';')
        text = text.replace('vf(g)', 'pcMode')
        text = text.replace('void** vt = *(void***)g;\n    GetFn f = (GetFn)vt[0x1a];', 'const int pcMode = ' + call + ';')
        text = text.replace('f(g)', 'pcMode')
        text = text.replace('(*(int(**)(char*))(*(char**)g + 0x68))(g)', call)
        text = text.replace('int (**vt)(void*) = *(int(***)(void*))data_ov004_020beb68;', '')
        text = text.replace('vt[0x68/4]((void*)data_ov004_020beb68)',
            'reinterpret_cast<dScMgBase_c *>(data_ov004_020beb68)->OnHitByCannonBlastedChar()')
        for old, obj in [('data_ov004_020beb68->f26()', 'data_ov004_020beb68'),
                         ('g->m()', 'g'), ('sl->f68()', 'sl')]:
            text = text.replace(old, 'reinterpret_cast<dScMgBase_c *>(' + obj + ')->OnHitByCannonBlastedChar()')
    if 's32 dScMiniGm_c::Behavior()\n{' in text:
        text=('#include "hal/touch_menu_navigation.h"\n'
              'extern "C" bool pc_rec_room_can_launch(unsigned scene_id);\n'+text)
        text=text.replace('s32 dScMiniGm_c::Behavior()\n{','s32 dScMiniGm_c::Behavior()\n{\n    pc_touch_menu::Frame pc_controller_frame(this);')
        text=text.replace('s32 dScMiniGm_c::CleanupResources()\n{','s32 dScMiniGm_c::CleanupResources()\n{\n    pc_touch_menu::reset();')
        anchor='if ((data_020a0e5a[gActivePlayerSlot << 1] & 0xfff) != 0)'
        if text.count(anchor)!=1: raise ValueError('Rec Room unhandled-button sound gate changed')
        text=text.replace(anchor,'if ((data_020a0e5a[gActivePlayerSlot << 1] & (0xfff & ~0x3f3)) != 0)')
        anchor='        data_0208a174[0] = sel;'
        if text.count(anchor)!=1: raise ValueError('Rec Room launch selection changed')
        text=text.replace(anchor,
            '        if (!pc_rec_room_can_launch(src->id)) {\n'
            '            func_02012790(0xe);\n'
            '            return;\n'
            '        }\n'+anchor)
    if 'void func_ov006_020cb838(char *c)' in text:
        # Slot four of these raw character C tables resets the existing
        # object. Pass its receiver explicitly on every supplied caller.
        resets = {'((VtObj *)c)->m4();': 11, 'o->slot4();': 1, '((Obj*)c)->v4();': 1}
        helper = """static void pc_trampoline_reset_character(void *object)
{
    using Reset = void (__cdecl *)(short *);
    const auto table = *reinterpret_cast<Reset const * const *>(object);
    table[4](static_cast<short *>(object));
}
"""
        text = helper + text
        for old, count in resets.items():
            if text.count(old) != count:
                raise ValueError('Trampoline character reset callback changed: ' + old)
            text = text.replace(old, 'pc_trampoline_reset_character(c);')
        # This TU's shadow declaration used the ARM int-return convention.
        # Use the native bool-returning member so MSVC passes the receiver in
        # ECX, through its actual thiscall implementation.
        declaration = 'struct dExtFrameCtrl_c { void Advance(); int WillHitFrame(int) const; };'
        if text.count(declaration) != 1:
            raise ValueError('Trampoline animation frame declaration changed')
        text = text.replace(declaration,
            'struct dExtFrameCtrl_c { void Advance(); bool WillHitFrame(int) const; };')
    if 'void func_ov006_020ce108(char *a, Obj *o)' in text:
        # Character position accessors are entries in the existing relocated
        # C callback table, not C++ thiscall virtual methods on the PC.
        helper = """static Vector3 *pc_trampoline_object_vector(void *object, unsigned slot)
{
    using Accessor = int (__cdecl *)(int);
    const auto table = *reinterpret_cast<Accessor const * const *>(object);
    return reinterpret_cast<Vector3 *>(table[slot](reinterpret_cast<int>(object)));
}
"""
        # Vector3 is defined by the original TU's types.h.
        include = '#include "types.h"'
        if text.count(include) != 1:
            raise ValueError('Trampoline character types include changed')
        text = text.replace(include, include + '\n' + helper)
        accessors = {'o->m00()': 0, 'o->m08()': 2, 'o->GetA()': 0, 'o->GetB()': 1}
        for old, slot in accessors.items():
            if text.count(old) != 1:
                raise ValueError('Trampoline character vector accessor changed: ' + old)
            text = text.replace(old, f'pc_trampoline_object_vector(o, {slot})')
    if 'void func_ov006_020ce988(char* c)' in text:
        # The existing shape renderer selects one of its three native Model
        # objects. The ARM vtable offset and free-function calling convention
        # cannot dispatch the host C++ virtual with a proper receiver.
        call = 'VtO* vt = *(VtO**)o;\n        vt->f(o, c+0x68);'
        if text.count(call) != 1:
            raise ValueError('Trampoline shape model render dispatcher changed')
        # This TU intentionally has a reduced Model declaration. Use the
        # existing bridge to the actual Model::Render native member.
        text = ('extern "C" void _ZN5Model6RenderEPK7Vector3(void *, const void *);\n'
                + text.replace(call, '_ZN5Model6RenderEPK7Vector3(o, c+0x68);'))
    if 'void func_ov006_020cf758(C *c)' in text:
        declaration = 'typedef void (C::*PMF)();'
        invocations = {'(c->*(c->pmf))();': 'c->pmf(c);',
                       '(((C *)c)->**pp)();': '(*pp)(c);'}
        if text.count(declaration) != 2 or any(text.count(old) != 1 for old in invocations):
            raise ValueError('Trampoline object state dispatcher changed')
        text = '#include "ntr/minigame_callback.h"\n' + text
        text = text.replace(declaration, 'using PMF = PcMinigameCallback<>;')
        for old, new in invocations.items():
            text = text.replace(old, new)
    if 'typedef void (C31b4::*PMF31b4)();' in text or 'void func_ov004_020b52fc(C *c)' in text:
        text = '#include "ntr/minigame_callback.h"\n' + text
        text = re.sub(r'typedef void \((?:C31b4|C321c|Base|C)::\*(PMF\w*)\)\(\);',
                      r'using \1 = PcMinigameCallback<>;', text)
        text = text.replace('(c->*(c->pmf))();', 'c->pmf(c);')
        text = text.replace('(((Base *)self)->*((PMF *)data_ov004_020bf490)[st])();',
                            '((PMF *)data_ov004_020bf490)[st](self);')
        text = re.sub(r'static EntryTable data_ov004_020bc6e8 = [^;]+;',
                      'extern "C" EntryTable data_ov004_020bc6e8;', text)
        if 'data_ov004_020beb68->m26()' in text:
            # Keep the TU's scalar shadow view, call through a typed helper.
            text = 'extern "C" int pc_minigame_canvas_mode(void *);\n' + text.replace(
                'data_ov004_020beb68->m26()', 'pc_minigame_canvas_mode(data_ov004_020beb68)')
    return marker + text if text != original else text
