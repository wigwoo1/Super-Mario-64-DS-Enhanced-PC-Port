"""Host startup and read-only diagnostics for the native Dire Docks whirlpool."""
def transform(text):
    for old, new in (
        ('void ApproachLinear2(s16 &value, s16 target, s16 step);',
         'int ApproachLinear2(s16 &value, s16 target, s16 step);'),
        ('void ApproachLinear(int &value, int target, int step);',
         'int ApproachLinear(int &value, int target, int step);'),
    ):
        assert text.count(old) == 1, old
        text = text.replace(old, new)
    for kind in ('TatumakiModelFilePtr', 'TatumakiAnimFileHandle'):
        old = f'{kind}(unsigned int fileID) {{ pc_sharedfile_handle_construct(this, fileID); }}'
        assert text.count(old) == 1, kind
        text = text.replace(old, f'{kind}(unsigned int fileID) {{ words[0]=fileID; words[1]=0; }}')
        old = f'~{kind}() {{ pc_sharedfile_handle_destroy(this); }}'
        assert text.count(old) == 1, kind
        text = text.replace(old, f'~{kind}() {{}}')
    old = '#define WHIRLPOOL_BTA data_ov026_02112f40'
    assert text.count(old) == 1
    text = text.replace(old, '#define WHIRLPOOL_BTA (*animation)')
    anchor = 'int daWater_Tatumaki_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + '''
    auto *animation=static_cast<BTA_File *>(pc_level_overlay_address(18,0x02112f40));
    if (!animation) return 0;
    static const bool ready=[] {
        data_ov026_02113f0c.Construct(0x4a9);
        data_ov026_02113f04.Construct(0x4a8);
        return true;
    }();
    (void)ready;
''')
    old = 'int daWater_Tatumaki_c::Render()\n{'
    assert text.count(old) == 1
    text = text.replace(old, old + '\n    pc_render_probe::Scope probe(this,0,&mModelAnim.mat4x3);')
    old = '                player->EnterWhirlpool();'
    assert text.count(old) == 1
    text = text.replace(old, '''                if (std::getenv("SM64DS_PC_WHIRLPOOL_TRACE"))
                    std::fprintf(stderr,"[native whirlpool capture] uid=%u player=%u pos=%d,%d,%d\\n",
                        unsigned(uniqueID),unsigned(player->uniqueID),pos.x,pos.y,pos.z);
''' + old)
    old = '                player->mPosZ = pull.z;'
    assert text.count(old) == 1
    text = text.replace(old, old + '''
                static unsigned samples=0;
                if (std::getenv("SM64DS_PC_WHIRLPOOL_TRACE") && ++samples%30==0)
                    std::fprintf(stderr,"[native whirlpool pull] uid=%u player=%u pos=%d,%d,%d\\n",
                        unsigned(uniqueID),unsigned(player->uniqueID),pull.x,pull.y,pull.z);
''')
    old = '        player->mPosZ = this->mPullPos.z;'
    assert text.count(old) == 1
    text = text.replace(old, old + '''
        static unsigned drag_samples=0;
        if (std::getenv("SM64DS_PC_WHIRLPOOL_TRACE") && ++drag_samples%15==0)
            std::fprintf(stderr,"[native whirlpool drag] uid=%u player=%u pos=%d,%d,%d\\n",
                unsigned(uniqueID),unsigned(player->uniqueID),player->mPosX,player->mPosY,player->mPosZ);
''')
    old = '                    KillPlayer();'
    assert text.count(old) == 1
    text = text.replace(old, '''                    if (std::getenv("SM64DS_PC_WHIRLPOOL_TRACE"))
                        std::fprintf(stderr,"[native whirlpool kill] uid=%u player=%u\\n",
                            unsigned(uniqueID),unsigned(player->uniqueID));
''' + old)
    old = '    mTextureTransformer.Update(mModelAnim.data);\n    mModelAnim.Render(0);'
    assert text.count(old) == 1
    text = text.replace(old, '''    size_t first=0;
    ntr::gx_polygons(first);
''' + old + '''
    // A 300-frame interval aliases the original 30-frame BTA exactly.
    if (std::getenv("SM64DS_PC_WHIRLPOOL_TRACE") && ntr::rt_frame()%301==0) {
        size_t end=0;
        const auto *tri=ntr::gx_polygons(end);
        if(end>first) {
            unsigned textured=0, translucent=0;
            for(size_t i=first;i<end;++i) {
                textured += tri[i].tex!=nullptr;
                translucent += ((tri[i].attributes>>16)&31)!=31;
            }
            const auto &t=tri[first];
            unsigned amin=255,amax=0; unsigned long long red=0,green=0,blue=0,uvsum=0;
            if(t.tex && t.tw>0 && t.th>0) for(int p=0;p<t.tw*t.th;++p) {
                const auto c=t.tex[p]; const unsigned a=c>>24;
                if(a<amin)amin=a; if(a>amax)amax=a;
                red+=((c>>16)&255)*a; green+=((c>>8)&255)*a; blue+=(c&255)*a;
            }
            for(size_t i=first;i<end;++i) for(const auto &v:tri[i].v)
                uvsum+=static_cast<unsigned long long>(static_cast<int>(v.u*16)+65536) * 31 +
                       static_cast<unsigned long long>(static_cast<int>(v.v*16)+65536);
            const auto *mat=reinterpret_cast<const unsigned char *>(mModelAnim.data.materials);
            int shiftS=0,shiftT=0;
            if(mat) { std::memcpy(&shiftS,mat+0x14,4); std::memcpy(&shiftT,mat+0x18,4); }
            std::fprintf(stderr,"[whirlpool animation] tick=%llu frame=%u shift=%d,%d\\n",
                static_cast<unsigned long long>(ntr::rt_frame()),
                unsigned(static_cast<unsigned>(mTextureTransformer.currFrame)>>12),shiftS,shiftT);
            std::fprintf(stderr,"[whirlpool material] frame=%llu triangles=%zu textured=%u translucent=%u attr=%08x size=%dx%d uv=%.2f,%.2f uvsum=%llu texalpha=%u:%u rgb_weighted=%llu,%llu,%llu\\n",
                static_cast<unsigned long long>(ntr::rt_frame()),end-first,textured,translucent,
                unsigned(t.attributes),t.tw,t.th,t.v[0].u,t.v[0].v,uvsum,amin,amax,red,green,blue);
        }
    }''')
    return '#include <cstdio>\n#include <cstdlib>\n#include <cstring>\n#include "hal/level_overlay.h"\n#include "hal/actor_render_probe.h"\n' + text
