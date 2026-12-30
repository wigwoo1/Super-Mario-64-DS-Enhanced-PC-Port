"""Check linked minigame callbacks, graphics relocations, aliases and profile."""
import pathlib
import re
import struct
from check_player_animation_data import pe_bytes
import minigame_host
import minigame_data

ROOT=pathlib.Path(__file__).resolve().parents[2]


def main():
    exe=ROOT/'build/port/sm64ds_pc.exe'
    symbols={m[1]:int(m[2],16) for line in (ROOT/'build/port/sm64ds_pc.map').read_text().splitlines()
             if (m:=re.match(r'\s+\d{4}:[\da-f]+\s+(\S+)\s+([\da-f]{8})\s',line))}
    def named(name):
        values={a for n,a in symbols.items() if n=='_'+name or n.startswith('?'+name+'@@')}
        if len(values)!=1: raise ValueError(f'{name}: missing/divergent native aliases: {values}')
        return values.pop()
    entries=minigame_host.descriptors(ROOT)
    for name,(cls,method,_) in entries.items():
        expected=(named('pc_mg_'+cls+'_'+method),0)
        actual=struct.unpack('<II',pe_bytes(exe,named(name),8))
        if actual!=expected: raise ValueError('Wrong callback: '+name)
    for name,slots in minigame_host.tables(ROOT).items():
        for slot,constant in slots.items():
            actual=pe_bytes(exe,named(name)+slot*8,8)
            if actual!=pe_bytes(exe,named(constant),8): raise ValueError('Wrong table: '+name)
    labels,relocations=minigame_data.inventory(ROOT)
    size=0
    for ov,ranges in minigame_data.RANGES.items():
        image=(ROOT/f'extracted/overlays/overlay_{ov:04}.bin').read_bytes()
        base=0x020ad660 if ov==4 else 0x020bfec0
        for low,high in ranges:
            block=named(f'pc_mg_data_{ov}_{low:x}')
            expected=bytearray(image[low-base:high-base].ljust(high-low,b'\0'))
            for (module,address),record in relocations.items():
                if module!=ov or not low<=address<high: continue
                if record[0]=='function': target=named(record[1])
                else:
                    mod,start,_=record[1]
                    target=named(f'pc_mg_data_{mod}_{start:x}')+record[2]-start
                struct.pack_into('<I',expected,address-low,target)
            if pe_bytes(exe,block,high-low,allow_zero_tail=True)!=expected:
                raise ValueError(f'Wrong resource bytes: {ov}:{low:x}')
            for label,(module,address) in labels.items():
                if module==ov and low<=address<high and named(label)!=block+address-low:
                    raise ValueError('Broken interior alias: '+label)
            size+=high-low
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_cup_minigame_profile'),8))
    if profile!=(named('dScMgCup_c_classInit'),361,361): raise ValueError('Wrong Cup profile')
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_pachinko_minigame_profile'),8))
    if profile!=(named('dScMgPachinko_c_classInit'),368,368): raise ValueError('Wrong Pachinko profile')
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_pachinko2_minigame_profile'),8))
    if profile!=(named('dScMgPachinko2_c_classInit'),369,369): raise ValueError('Wrong Pachinko2 profile')
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_amida_minigame_profile'),8))
    if profile!=(named('dScMgAmida_c_classInit'),371,371): raise ValueError('Wrong Amida profile')
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_teresa_minigame_profile'),8))
    if profile!=(named('dScMgTeresa_c_classInit'),387,387): raise ValueError('Wrong Teresa profile')
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_memory_minigame_profile'),8))
    if profile!=(named('dScMgMemory_c_classInit'),362,362): raise ValueError('Wrong Memory profile')
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_memory2_minigame_profile'),8))
    if profile!=(named('dScMgMemory2_c_classInit'),363,363): raise ValueError('Wrong Memory2 profile')
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_card_minigame_profile'),8))
    if profile!=(named('dScMgCard_c_classInit'),379,379): raise ValueError('Wrong Card profile')
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_mcarlo_minigame_profile'),8))
    if profile!=(named('dScMgMCarlo_c_classInit'),381,381): raise ValueError('Wrong Pair-a-Gone profile')
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_mcarlo2_minigame_profile'),8))
    if profile!=(named('dScMgMCarlo2_c_classInit'),382,382): raise ValueError('Wrong Pair-a-Gone and On profile')
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_trampoline_minigame_profile'),8))
    if profile!=(named('dScMgTrampoline_c_classInit'),384,384): raise ValueError('Wrong Trampoline Time profile')
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_trampoline2_minigame_profile'),8))
    if profile!=(named('dScMgTrampoline2_c_classInit'),385,385): raise ValueError('Wrong Trampoline Terror profile')
    terror_states = {
        '0213fbd0': '9StateDone', '0213fbd8': '10StateIntro',
        '0213fbe0': '13StateWaitExit', '0213fbe8': '9StatePlay',
        '0213fbf0': '12StateResults',
    }
    for address, method in terror_states.items():
        callback = struct.unpack('<II', pe_bytes(exe, named('data_ov006_'+address), 8))
        if callback != (named('_ZN18dScMgTrampoline2_c'+method+'Ev'), 0):
            raise ValueError('Wrong Trampoline Terror state callback: '+address)
    terror_sprites = {
        '0213fc20': ('02134d40','02134d4c','02134d58','02134d34','02134d28'),
        '0213fc48': ('021373a4','021373fc','0213734c','021372f4','02137454'),
    }
    for address, targets in terror_sprites.items():
        pointers = struct.unpack('<5I', pe_bytes(exe, named('data_ov006_'+address), 20))
        if pointers != tuple(named('data_ov006_'+target) for target in targets):
            raise ValueError('Wrong Trampoline Terror sprite table: '+address)

    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_bsc_minigame_profile'),8))
    if profile!=(named('dScMgBSC_c_classInit'),388,388): raise ValueError('Wrong Lucky Stars profile')
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_wanted_profile'),8))
    if profile!=(named('dScMgLuigi_c_classInit'),366,366): raise ValueError('Wrong Wanted profile')
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_bomroom_minigame_profile'),8))
    if profile!=(named('dScMgBomroom_c_classInit'),370,370): raise ValueError('Wrong Bomroom profile')
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_jump_minigame_profile'),8))
    if profile!=(named('dScMgJump_c_classInit'),372,372): raise ValueError('Wrong Jump profile')
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_jump2_minigame_profile'),8))
    if profile!=(named('dScMgJump2_c_classInit'),373,373): raise ValueError('Wrong Jump2 profile')
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_curling_minigame_profile'),8))
    if profile!=(named('dScMgCurling_c_classInit'),374,374): raise ValueError('Wrong Curling profile')
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_curling2_minigame_profile'),8))
    if profile!=(named('dScMgCurling2_c_classInit'),375,375): raise ValueError('Wrong Curling2 profile')
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_coin_minigame_profile'),8))
    if profile!=(named('dScMgCoin_c_classInit'),378,378): raise ValueError('Wrong Coincentration profile')
    profile=struct.unpack('<IHH',pe_bytes(exe,named('pc_panel_minigame_profile'),8))
    if profile!=(named('dScMgPanel_c_classInit'),380,380): raise ValueError('Wrong Puzzle Panel profile')
    panel_sprites=named('data_ov006_021427d4')
    for index,(source,slot) in enumerate(minigame_data.panel_sprite_references(ROOT)):
        if pe_bytes(exe,panel_sprites+index*4,4)!=pe_bytes(exe,named(source)+slot*4,4):
            raise ValueError('Wrong Puzzle Panel sprite pointer')
    memory_sprites=named('data_ov006_0214236c')
    for index,(source,slot) in enumerate(minigame_data.memory_sprite_references(ROOT)):
        if pe_bytes(exe,memory_sprites+index*4,4)!=pe_bytes(exe,named(source)+slot*4,4):
            raise ValueError('Wrong Memory sprite pointer')
    memory2_sprites=named('data_ov006_02142490')
    for index,(source,slot) in enumerate(minigame_data.memory_sprite_references(ROOT,sequel=True)):
        if pe_bytes(exe,memory2_sprites+index*4,4)!=pe_bytes(exe,named(source)+slot*4,4):
            raise ValueError('Wrong Memory2 sprite pointer')
    card_sprites=named('data_ov006_02141774')
    for index,(source,slot) in enumerate(minigame_data.card_sprite_references(ROOT)):
        if pe_bytes(exe,card_sprites+index*4,4)!=pe_bytes(exe,named(source)+slot*4,4):
            raise ValueError('Wrong Card sprite pointer')
    mcarlo_sprites=named('data_ov006_0214250c')
    for index,(source,slot) in enumerate(minigame_data.mcarlo_sprite_references(ROOT)):
        if pe_bytes(exe,mcarlo_sprites+index*4,4)!=pe_bytes(exe,named(source)+slot*4,4):
            raise ValueError('Wrong Pair-a-Gone sprite pointer')
    mcarlo2_sprites=named('data_ov006_021425a8')
    for index,(source,slot) in enumerate(minigame_data.mcarlo_sprite_references(ROOT,sequel=True)):
        if pe_bytes(exe,mcarlo2_sprites+index*4,4)!=pe_bytes(exe,named(source)+slot*4,4):
            raise ValueError('Wrong Pair-a-Gone and On sprite pointer')
    table_slots=sum(map(len,minigame_host.tables(ROOT).values()))
    print(f'PASS: {len(entries)} callbacks, {table_slots} table slots, {len(labels)} labels, '
          f'{len(relocations)} resource relocations, {size} resource bytes, native profiles361/362/363/366/368/369/370/372/373/374/375/378/379/380/381/382/384/385/387/388')


if __name__=='__main__': main()
