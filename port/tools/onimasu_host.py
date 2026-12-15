"""Native bindings for the intact original ov092 ONIMASU translation unit.

The actor, constructor, movement, launch and collision decisions remain SDK
code. Only ARM data/function pointers and the recovered earthquake tail-call
ABI need host representations. ROM-derived data is read from the local image.
"""
import re
import struct
import hashlib


PROFILE = (0x02132018, 309, 306, 0x02000002, 0xfa000, 0x2ee000,
           0x1fa0000, 0x1fa0000)
# Only addresses, extents and one-way digests belong in authored tooling.
SCRIPT_SPECS = (
    (0x0213246c, 52, '2b3c4745607d00cc90a8e9baa12981da0933bf3fbac1e282dc38bc3d3d4c4288'),
    (0x02132350, 35, '984fc9050162420361191a353ab0664f9f8206099845c33f80be6ac4d210a2f6'),
    (0x021323dc, 36, '2739095843c64f0683f889538e0f3fa26e647f6f12034428f5685d148c0f5246'),
)
STATE_METHODS = ('StateLand', 'func_ov092_02131578', 'StateRollPosZ',
                 'StateRollNegZ', 'StateRollNegX', 'StateRollPosX',
                 'StateKnocked', 'StateBounce', 'StateSink')
TEMPLATES = ((0x02132240,0x02131680), (0x02132248,0x021311b0),
             (0x02132250,0x02131650), (0x02132258,0x021316b0),
             (0x02132260,0x02131620), (0x02132268,0x021315ac),
             (0x02132270,0x02130fcc), (0x02132278,0x02131010),
             (0x02132280,0x02131578))
CLPS_SHA256 = 'a62316b174a54ffd550bc8c5e29f60fef4becf4195a391bf9e3665685c0af283'


def audit_original(root):
    directory = root/'config/arm9/overlays/ov092'
    metadata = (directory/'delinks.txt').read_text(encoding='utf-8')
    base = int(re.search(r'\.text\s+start:0x([\da-f]+)', metadata)[1],16)
    image = (root/'extracted/overlays/overlay_0092.bin').read_bytes()
    def at(address, length):
        return image[address-base:address-base+length]
    if struct.unpack('<IHHIiiii',at(0x021322ac,28)) != PROFILE:
        raise ValueError('Original ONIMASU profile changed')
    if hashlib.sha256(at(0x02132220,16)).hexdigest() != CLPS_SHA256:
        raise ValueError('Original ONIMASU CLPS changed')
    relocations = (directory/'relocs.txt').read_text(encoding='utf-8')
    for i,(address,length,digest) in enumerate(SCRIPT_SPECS):
        source = 0x02132294+4*i
        if struct.unpack('<I',at(source,4))[0] != address or not re.search(
                rf'^from:0x{source:08x} kind:load to:0x{address:08x} module:overlay\(92\)$',
                relocations,re.M):
            raise ValueError('Original ONIMASU script relocation changed')
        if hashlib.sha256(at(address,length*4)).hexdigest() != digest:
            raise ValueError('Original ONIMASU complete script changed')
    for address,method in TEMPLATES:
        if struct.unpack('<II',at(address,8)) != (method,0):
            raise ValueError('Original ONIMASU callback template changed')
    arm9 = (root/'extracted/arm9_dec.bin').read_bytes()
    if struct.unpack_from('<6I',arm9,0x02010168-0x02004000) != (
            0xe59f0008,0xe59fc008,0xe5900000,0xe12fff1c,0x0209f318,0x0200d8c8):
        raise ValueError('Original earthquake tail wrapper changed')
    if struct.unpack_from('<I',arm9,0x0200d8d8-0x02004000)[0] != 0xe1a05002:
        raise ValueError('Original camera earthquake third argument changed')
    return base,image


# This same fragment is compiled by the game and the standalone ABI spy.
# ARM PMFs here are {direct function, zero adjustment}; do not cast an int
# returning member into a void member pointer on a different compiler ABI.
ABI_SOURCE = '''struct daOnms_cState { void (*call)(daOnms_c *); int adjustment; };
struct daOnms_cStateEntry { daOnms_cState state; };
struct dCamera_c;
extern "C" dCamera_c *data_0209f318;
void func_0200d8c8(dCamera_c *,const Vector3 *,int);
static void pc_onms_earthquake(void *,const Vector3 *position,int strength) {
    if(data_0209f318)func_0200d8c8(data_0209f318,position,strength);
}
'''
for _index,_method in enumerate(STATE_METHODS):
    ABI_SOURCE += (f'extern "C" void pc_onms_state_{_index}(daOnms_c *self) '
                   f'{{ (void)self->{_method}(); }}\n')
ABI_SOURCE += ('extern "C" daOnms_cStateEntry data_ov092_02132568[9];\n'
               'daOnms_cStateEntry data_ov092_02132568[9] = {\n' +
               ''.join(f'    {{{{pc_onms_state_{i},0}}}},\n' for i in range(9))+'};\n')


def replace_once(text, old, new):
    if text.count(old) != 1:
        raise ValueError('ONIMASU host anchor changed: '+old)
    return text.replace(old,new,1)


def transform(root, text):
    base,image = audit_original(root)
    scripts = [struct.unpack_from('<'+'i'*length,image,address-base)
               for address,length,_ in SCRIPT_SPECS]
    clps = image[0x02132220-base:0x02132230-base]
    for kind in ('OnmsModelFilePtr','OnmsCollisionFilePtr'):
        text = replace_once(text,
            f'{kind}(unsigned int fileID) {{ pc_sharedfile_handle_construct(this, fileID); }}',
            f'{kind}(unsigned int fileID) {{ words[0]=fileID; words[1]=0; }}')
        text = replace_once(text,f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}',
                            f'~{kind}() {{}}')
    old = 'typedef void (daOnms_c::*daOnms_cState)();\nstruct daOnms_cStateEntry { daOnms_cState state; };'
    text = replace_once(text,old,ABI_SOURCE)
    old = '''daOnms_cStateEntry data_ov092_02132568[9] = {
    &daOnms_c::StateLand,
    &daOnms_c::func_ov092_02131578,
    &daOnms_c::StateRollPosZ,
    &daOnms_c::StateRollNegZ,
    &daOnms_c::StateRollNegX,
    &daOnms_c::StateRollPosX,
    &daOnms_c::StateKnocked,
    reinterpret_cast<daOnms_cState>(&daOnms_c::StateBounce),
    &daOnms_c::StateSink,
};'''
    text = replace_once(text,old,'')
    text = replace_once(text,'    (this->*data_ov092_02132568[oldState].state)();',
                        '    data_ov092_02132568[oldState].state.call(this);')
    text = replace_once(text,'void _ZN8dActor_c10EarthquakeERK7Vector35Fix12IiE(void *v, int f);','')
    call = '((void (*)(void *, const Vector3 *, int))_ZN8dActor_c10EarthquakeERK7Vector35Fix12IiE)'
    if text.count(call) != 4:
        raise ValueError('ONIMASU four earthquake call sites changed')
    text = text.replace(call,'pc_onms_earthquake')
    text = replace_once(text,'void func_020393d4(int *p, int v);','')
    text = replace_once(text,
        '    func_020393d4((int *)&mMeshCollider, (int)&dBgW::UpdatePosWithTransform);',
        '''    mMeshCollider.beforeClsnCallback=[](dBgW *mesh,dActor_c *actor,dBgPi *hit,
            Vector3 *position,Vector3_16 *motion,Vector3_16 *angles) {
        dBgW::UpdatePosWithTransform(*mesh,actor,*hit,*position,motion,angles);
    };''')
    script_definitions = '\n'.join('int pc_onms_script_'+str(i)+'['+str(len(script))+'] = {'+
                        ','.join(map(str,script))+'};' for i,script in enumerate(scripts))
    script_definitions += '\nint *pc_onms_scripts[3] = {pc_onms_script_0,pc_onms_script_1,pc_onms_script_2};'
    text = replace_once(text,'extern char data_ov092_02132294;',script_definitions)
    text = replace_once(text,'((s32 **)&data_ov092_02132294)[mMoveKind]',
                        'pc_onms_scripts[mMoveKind]')
    text = replace_once(text,'extern char data_ov092_02132220;',
        'unsigned char data_ov092_02132220[16] = {'+','.join(map(str,clps))+'};')
    data = '\n'
    for name,address,fmt in (('sLaunchVertSpeed',0x02132074,'3i'),
                             ('sLaunchHorzSpeed',0x02132080,'3i'),
                             ('sBankAxis',0x0213208c,'64b')):
        values = struct.unpack_from('<'+fmt,image,address-base)
        type_name = 's8' if name=='sBankAxis' else 's32'
        data += f'const {type_name} daOnms_c::{name}[{len(values)}] = {{'+','.join(map(str,values))+'};\n'
    text += data
    text = replace_once(text,'int daOnms_c::InitResources()\n{',
        '''int daOnms_c::InitResources()
{
    static const bool ready=[] {
        pc_sharedfile_handle_construct(&data_ov092_02132540,0x3c9);
        pc_sharedfile_handle_construct(&data_ov092_02132548,0x3ca);
        return true;
    }();
    (void)ready;''')
    text = replace_once(text,'    mPlayerActor = 0;\n    return 1;',
                        '    mPlayerActor = 0;\n    pc_onms_trace(this,"init");\n    return 1;')
    text = replace_once(text,'int daOnms_c::Render()\n{',
        'int daOnms_c::Render()\n{\n    pc_render_probe::Scope probe(this,0,&mModel.mat4x3);')
    text = replace_once(text,'    mdCcAcPos_c.Update();\n    return 1;',
        '    mdCcAcPos_c.Update();\n    pc_onms_trace(this,"behavior");\n    return 1;')
    text = replace_once(text,'        mMeshCollider.Disable();\n    return 1;',
        '        mMeshCollider.Disable();\n    pc_onms_trace(this,"cleanup");\n    return 1;')
    # Capture the incoming collision before Behavior clears or replaces it.
    # The existing end-of-frame trace cannot establish attack flags at entry.
    text = replace_once(text, '    CheckPlayerHit();',
        '    if(mdCcAcPos_c.otherOwner) pc_onms_trace(this,"before_hit");\n    CheckPlayerHit();')
    text = replace_once(text, 'void daOnms_c::Launch(dActor_c *player, u32 how)\n{',
        '''void daOnms_c::Launch(dActor_c *player, u32 how)
{
    if(std::getenv("SM64DS_PC_ONIMASU_TRACE")) {
        const unsigned f=mOrientBits;
        const int distance=Vec3_HorzDist(ActorPos(this),ActorPos(player));
        std::fprintf(stderr,"[native Onimasu launch guard] tick=%llu uid=%u how=%u orient=%u player_param=%u distance_q12=%d\\n",
            static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID),unsigned(how),
            f,unsigned(player->param1),distance);
        pc_onms_trace(this,"launch_attempt");
    }''')
    prefix = '''#include "daOnms_c.h"
#include <cstdio>
#include <cstdlib>
#include <cstddef>
#include <cstdint>
#include "ntr/rt.h"
#include "hal/actor_render_probe.h"
static void pc_onms_trace(const daOnms_c *,const char *);
'''
    return prefix+text+TRACE_SOURCE+LAYOUT_SOURCE


TRACE_SOURCE = r'''
// Resolve stale knock references only through live identities. Observation
// must not call ClosestPlayer or other gameplay cache-mutating queries.
static unsigned pc_onms_live_uid(const void *address) {
    if(!address)return 0;
    for(auto *actor=dActor_c::Next(nullptr);actor;actor=dActor_c::Next(actor))
        if(actor==address)return unsigned(actor->uniqueID);
    return 0;
}
static void pc_onms_trace(const daOnms_c *s,const char *event) {
    const char *path=std::getenv("SM64DS_PC_ONIMASU_TRACE");
    if(!path || !*path)return;
    static FILE *file=nullptr;
    if(!file) {
        file=std::fopen(path,"a");
        if(file)std::fputs("event,tick,uid,actor,param,state,state_timer,move_kind,script_index,script_pointer,orient,tumbling,roll_done,x,y,z,rest_x,rest_y,rest_z,angle_x,angle_y,angle_z,model_x,model_y,model_z,collision_x,collision_y,collision_z,mesh_slot,mesh_enabled,model_loaded,collision_loaded,body_x,body_y,body_z,body_radius,body_height,body_flags,hit_flags,other_uid,player_uid,knocker_uid\n",file);
    }
    if(!file)return;
    const auto *player=dActor_c::FindWithActorID(191,nullptr);
    // Match dBgW::IsEnabled exactly, including reporting an invalid slot as enabled.
    std::fprintf(file,"%s,%llu,%u,%u,%u,%d,%u,%u,%d,%p,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u,%u,%d,%d,%d,%d,%d,%u,%u,%u,%u,%u\n",
        event,static_cast<unsigned long long>(ntr::rt_frame()),unsigned(s->uniqueID),unsigned(s->actorID),unsigned(s->param1),
        int(s->mMoveDir),unsigned(s->mStateTimer),unsigned(s->mMoveKind),int(s->mMoveSeqIndex),static_cast<void *>(s->mMoveSeq),
        unsigned(s->mOrientBits),unsigned(s->mTumbling),unsigned(s->mRollDone),
        s->mPosX,s->mPosY,s->mPosZ,s->mRestPos.x,s->mRestPos.y,s->mRestPos.z,
        int(s->mAngleX),int(s->mAngleY),int(s->mAngleZ),
        s->mModel.mat4x3.m[9],s->mModel.mat4x3.m[10],s->mModel.mat4x3.m[11],
        s->mClsnMat.m[9],s->mClsnMat.m[10],s->mClsnMat.m[11],
        unsigned(s->mMeshCollider.slotIdx),unsigned(s->mMeshCollider.slotIdx!=24),
        unsigned(data_ov092_02132540.words[1]!=0),unsigned(data_ov092_02132548.words[1]!=0),
        s->mdCcAcPos_c.pos.x,s->mdCcAcPos_c.pos.y,s->mdCcAcPos_c.pos.z,
        int(s->mdCcAcPos_c.radius),int(s->mdCcAcPos_c.height),unsigned(s->mdCcAcPos_c.flags),
        unsigned(s->mdCcAcPos_c.hitFlags),unsigned(s->mdCcAcPos_c.otherOwner),
        player?unsigned(player->uniqueID):0,pc_onms_live_uid(s->mPlayerActor));
    std::fflush(file);
}
'''

LAYOUT_SOURCE = '''
static_assert(sizeof(daOnms_c)==0x594 && sizeof(dBgActor_c)==0x320,"native ONIMASU allocation/base");
static_assert(sizeof(OnmsModelFilePtr)==8 && sizeof(OnmsCollisionFilePtr)==8,"native ONIMASU resources");
static_assert(sizeof(daOnms_cStateEntry)==8 && sizeof(data_ov092_02132568)==72,"native ONIMASU callbacks");
static_assert(sizeof(Matrix4x3)==48,"native ONIMASU full matrix copies");
static_assert(offsetof(daOnms_c,mPlayerActor)==0x320 && offsetof(daOnms_c,mWithMeshClsn)==0x324,"native ONIMASU collision subobject");
static_assert(offsetof(daOnms_c,mTumbleVelX)==0x4e0 && offsetof(daOnms_c,mdCcAcPos_c)==0x4e8,"native ONIMASU body");
static_assert(offsetof(daOnms_c,mBaseMtx)==0x528 && offsetof(daOnms_c,mRestPos)==0x558,"native ONIMASU transforms");
static_assert(offsetof(daOnms_c,mStateTimer)==0x564 && offsetof(daOnms_c,mMoveDir)==0x568,"native ONIMASU state");
static_assert(offsetof(daOnms_c,mMoveSeq)==0x56c && offsetof(daOnms_c,mMoveSeqIndex)==0x570,"native ONIMASU script");
static_assert(offsetof(daOnms_c,mMoveKind)==0x574 && offsetof(daOnms_c,mPathPtr)==0x58c,"native ONIMASU modes");
'''


def audit_native(root, exe, symbols, named, pe_bytes):
    base,image = audit_original(root)
    table = symbols.get('??_7daOnms_c@@6B@')
    if not table:
        raise ValueError('ONIMASU compiler-owned native vtable missing')
    for slot,method in ((0,'InitResources'),(3,'CleanupResources'),(6,'Behavior'),(9,'Render')):
        address = symbols.get(f'?{method}@daOnms_c@@UAEHXZ')
        if not address or struct.unpack('<I',pe_bytes(exe,table+4*slot,4))[0] != address:
            raise ValueError('ONIMASU native lifecycle mismatch: '+method)
    for index in range(9):
        actual = struct.unpack('<II',pe_bytes(exe,named('data_ov092_02132568')+index*8,8))
        if actual != (named(f'pc_onms_state_{index}'),0):
            raise ValueError('ONIMASU native callback record mismatch')
    for i,(address,length,digest) in enumerate(SCRIPT_SPECS):
        native = named(f'pc_onms_script_{i}')
        if pe_bytes(exe,native,length*4) != image[address-base:address-base+length*4]:
            raise ValueError('ONIMASU native complete script mismatch')
        if struct.unpack('<I',pe_bytes(exe,named('pc_onms_scripts')+4*i,4))[0] != native:
            raise ValueError('ONIMASU native script relocation mismatch')
    if hashlib.sha256(pe_bytes(exe,named('data_ov092_02132220'),16)).hexdigest() != CLPS_SHA256:
        raise ValueError('ONIMASU native CLPS mismatch')
    for name,address,length in (('sLaunchVertSpeed',0x02132074,12),
                                 ('sLaunchHorzSpeed',0x02132080,12),
                                 ('sBankAxis',0x0213208c,64)):
        matches = {value for key,value in symbols.items() if key.startswith(f'?{name}@daOnms_c@@')}
        if len(matches)!=1 or pe_bytes(exe,next(iter(matches)),length)!=image[address-base:address-base+length]:
            raise ValueError('ONIMASU native class data mismatch: '+name)
    named('daOnms_c_classInit')
    named('data_ov092_02132540')
    named('data_ov092_02132548')
    print('PASS: native ONIMASU lifecycle, nine typed callbacks, complete scripts, CLPS and launch/roll data')


if __name__=='__main__':
    import argparse
    from pathlib import Path
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--abi-out',type=Path,required=True)
    args = parser.parse_args()
    audit_original(Path(__file__).resolve().parents[2])
    args.abi_out.parent.mkdir(parents=True,exist_ok=True)
    args.abi_out.write_text(ABI_SOURCE,encoding='utf-8')
