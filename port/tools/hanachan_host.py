"""Bind Wiggler's native state callbacks and original resource handles."""
import re
import struct

def transform(root, text):
    image=(root/"extracted/overlays/overlay_0034.bin").read_bytes()
    base=0x021111a0
    handles={int(addr,16):int(file_id,16) for addr,file_id in re.findall(
        r'\w+ data_ov034_([0-9a-f]+)\((0x[0-9a-f]+)\)',text)}
    assert len(handles)==35
    addresses=sorted(handles)
    indices={addr:i for i,addr in enumerate(addresses)}
    tables=[0x02113838,0x0211384c,0x02113860,0x02113874,0x02113888,0x0211389c,0x021138b0]
    names=[f'data_ov034_{addr:08x}' for addr in tables]
    rows=[struct.unpack_from('<5I',image,addr-base) for addr in tables]
    assert len({x for row in rows for x in row})==35
    text=text[:text.index("/* The factory's hand-built construction sequence. */")]
    declarations=[]
    for name in names+['data_ov034_02114538','data_ov034_0211433c',
                       'data_ov034_02114488','data_ov034_02113828','data_ov034_021138c4','data_ov034_021138d8']:
        pattern=r'^extern [^\n;]*\b'+name+r'\[\];\s*$'
        text,n=re.subn(pattern,'',text,flags=re.M)
        assert n==1,(name,n)
    text=text.replace('data_ov034_02114538','pc_hana_states')
    for name in names+['data_ov034_0211433c','data_ov034_02114488','data_ov034_02113828',
                       'data_ov034_021138c4','data_ov034_021138d8']:
        text=text.replace(name,'pc_'+name)
    states=['DemoWait','DemoCall','MoveStop','MoveStart','Move','Damage',
            'DamageTalk','Dead','DamageStop','DamageWait','DamageStart']
    declarations.append('static daHanachan_c::State pc_hana_states[11] = {'+
        ','.join('{&daHanachan_c::State'+s+'Init,&daHanachan_c::State'+s+'Main,nullptr}' for s in states)+'};')
    declarations.append('struct PcHanaFile : SharedFilePtr { u32 words[2]; }; static PcHanaFile pc_hana_files[35] = {};')
    for i,row in enumerate(rows):
        vals=[f'&pc_hana_files[{indices[addr]}]' for addr in row]
        if i<2:
            declarations.append(f'static SharedFilePtr *pc_{names[i]}[5] = {{'+','.join(vals)+'};')
        else:
            declarations.append(f'static void **pc_{names[i]}[5] = {{'+
                ','.join('reinterpret_cast<void **>('+v+')' for v in vals)+'};')
    for addr,typ in [(0x0211433c,'unsigned char'),(0x02114488,'int'),(0x02113828,'u32'),
                     (0x021138c4,'s32'),(0x021138d8,'s32')]:
        declarations.append(f'static {typ} *pc_data_ov034_{addr:08x};')
    declarations.append('static bool pc_hana_prepare() { static bool ready=false; if(ready)return true;')
    for addr,idx in indices.items():
        declarations.append(f'pc_hana_files[{idx}].Construct({handles[addr]});')
    for addr,typ in [(0x0211433c,'unsigned char'),(0x02114488,'int'),(0x02113828,'u32'),
                     (0x021138c4,'s32'),(0x021138d8,'s32')]:
        declarations.append(f'pc_data_ov034_{addr:08x}=static_cast<{typ} *>(pc_level_overlay_address(26,0x{addr:08x}));')
    declarations.append('ready=pc_data_ov034_0211433c && pc_data_ov034_02114488 && pc_data_ov034_02113828 && pc_data_ov034_021138c4 && pc_data_ov034_021138d8; return ready; }')
    anchor='// @symbol _ZN12daHanachan_cD1Ev'
    assert text.count(anchor)==1
    text=text.replace(anchor,'\n'.join(declarations)+'\n'+anchor)
    anchor='int daHanachan_c::InitResources()\n{'
    assert text.count(anchor)==1
    text=text.replace(anchor,anchor+'\n    if (!pc_hana_prepare()) return 0;')
    anchor='    s32 pushY = cyl->pushback.y;'
    assert text.count(anchor)==1
    text=text.replace(anchor,'''    if (std::getenv("SM64DS_PC_TEST_HANACHAN") && std::getenv("SM64DS_PC_AUTOMATION_ONLY")) {
        std::fprintf(stderr,"[wiggler stomp contact] tick=%llu segment=%d owner=%u actor=%u pushY=%d vy=%d\\n",
            static_cast<unsigned long long>(ntr::rt_frame()),int(cyl-mdCc_cs1),unsigned(cyl->otherOwner),
            unsigned(actor->actorID),int(cyl->pushback.y),int(actor->mVertSpeed));
    }
''' + anchor)
    # Observe the actual original release call, without changing its behavior.
    release='    UntrackAndSpawnStar((s8 &)mStarTrackID, mStarID, *(const Vector3 *)&mPosX, 4);'
    assert text.count(release)==1
    text=text.replace(release, r'''    if (std::getenv("SM64DS_PC_TEST_HANACHAN") && std::getenv("SM64DS_PC_AUTOMATION_ONLY"))
        std::fprintf(stderr,"[wiggler star release] tick=%llu star_id=%u\n",
            static_cast<unsigned long long>(ntr::rt_frame()),unsigned(mStarID));
''' + release)
    behavior='int daHanachan_c::Behavior()\n{'
    assert text.count(behavior)==1
    text=text.replace(behavior,behavior+"""
    if (std::getenv("SM64DS_PC_TEST_HANACHAN") && std::getenv("SM64DS_PC_AUTOMATION_ONLY")) {
        const auto trace_tick=ntr::rt_frame();
        if ((trace_tick>=2600 && trace_tick<=2720) ||
            (trace_tick>=3100 && trace_tick<=3220)) {
            if (auto *p=ClosestPlayer()) {
                std::fprintf(stderr,"[wiggler player trace] tick=%llu state=%s vy=%d airborne=%d y=%d head_y=%d health=%u boss_state=%d\\n",
                    static_cast<unsigned long long>(trace_tick),pc_player_state_name(p),
                    int(p->mVertSpeed),int(p->mIsAirborne),int(p->mPosY),
                    int(mdCc_cs1[0].pos.y),unsigned(mHealth),int(mState));
            }
        }
        static bool placed=false;
        if (!placed && ntr::rt_frame()>=2250) {
            if (auto *p=ClosestPlayer()) {
                p->mPosX=mPosX; p->mPosY=mPosY+400*4096; p->mPosZ=mPosZ;
                p->mVertSpeed=0; placed=true;
                std::fprintf(stderr,"[wiggler fixture] placed tick=%llu uid=%u\\n",
                    static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID));
            }
        }
        static int last_stomp_health=-1;
        if (mHealth>0 && last_stomp_health!=int(mHealth) && mState==4 && ntr::rt_frame()>=2550) {
            if (auto *p=ClosestPlayer(); p && std::strcmp(pc_player_state_name(p),"St_Wait_Main")==0) {
                p->mPosX=mdCc_cs1[0].pos.x; p->mPosY=mdCc_cs1[0].pos.y+180*4096;
                p->mPosZ=mdCc_cs1[0].pos.z; p->mVertSpeed=-0x30000;
                p->mIsAirborne=1; last_stomp_health=mHealth;
                std::fprintf(stderr,"[wiggler fixture] falling approach tick=%llu\\n",
                    static_cast<unsigned long long>(ntr::rt_frame()));
            }
        }
        static int last_state=-1, last_health=-1;
        if (mState!=last_state || mHealth!=last_health) {
            std::fprintf(stderr,"[wiggler state] tick=%llu state=%d health=%u model=%d segments=%d,%d,%d\\n",
                static_cast<unsigned long long>(ntr::rt_frame()),int(mState),unsigned(mHealth),
                mModelAnims[0].file!=nullptr,int(mSegmentPos[0].x),int(mSegmentPos[0].y),int(mSegmentPos[4].y));
            last_state=mState; last_health=mHealth;
        }
    }""")
    text += '\nextern "C" daHanachan_c *daHanachan_c_classInit() { return new daHanachan_c(); }\n'
    return '#include <cstdio>\n#include <cstdlib>\n#include <cstring>\n#include "Player.h"\nextern "C" const char *pc_player_state_name(const Player *);\n#include "ntr/rt.h"\n#include "hal/level_overlay.h"\n'+text
