"""Adapt the water-spout state table to the host's function pointer ABI."""
def transform(text):
    text = '#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\nextern "C" void pc_water_ring_resources_init();\n' + text
    text = text.replace('namespace Model { void LoadFile(SharedFilePtr& f); }',
                        '#include "Model.h"')
    text = text.replace('extern SharedFilePtr data_ov002_0210da10;',
                        'extern "C" SharedFilePtr data_ov002_0210da10;')
    text = text.replace('extern SharedFilePtr data_ov002_0210d9a8;',
                        'extern "C" SharedFilePtr data_ov002_0210d9a8;')
    start = text.index('struct HakPmfSlot {')
    end = text.index('#include "Model.h"', start)
    text = text[:start] + '''struct HakPmfTable {
    int (*enter)(daWater_Hakidasi_c *);
    int (*update)(daWater_Hakidasi_c *);
};
extern HakPmfTable data_ov064_0211c934;

''' + text[end:]
    old = 'extern "C" int func_ov064_0211982c(C *c, PMF *p) { c->pp = p; PMF *q = c->pp; if (*q == 0) return 1; return (c->**q)(); }'
    if text.count(old) != 1:
        raise ValueError('Water spout initialization changed')
    text = text.replace(old, '''extern "C" int func_ov064_0211982c(C *c, PMF *p) {
    c->pp = p;
    auto *table = reinterpret_cast<HakPmfTable *>(p);
    return table->enter ? table->enter(reinterpret_cast<daWater_Hakidasi_c *>(c)) : 1;
}''')
    old = '''if (*(int*)((char*)h + 8) != 0) {
    (this->*(h->mMain))();
  }'''
    if text.count(old) != 1:
        raise ValueError('Water spout update changed')
    text = text.replace(old, '''auto *table = reinterpret_cast<HakPmfTable *>(h);
  if (table && table->update) table->update(this);''')
    old = 'HakPmfTable data_ov064_0211c934 = {data_ov064_0211c2e4, data_ov064_0211c2dc};'
    if text.count(old) != 1:
        raise ValueError('Water spout state table changed')
    text = text.replace(old, '''static int pc_spout_enter(daWater_Hakidasi_c *p) {
    return p->func_ov064_021197fc();
}
static int pc_spout_update(daWater_Hakidasi_c *p) {
    return p->func_ov064_021193b4();
}
HakPmfTable data_ov064_0211c934 = {pc_spout_enter, pc_spout_update};''')
    anchor = '    Model::LoadFile(data_ov002_0210da10);'
    if text.count(anchor) != 1:
        raise ValueError('Water spout resource loading changed')
    text = text.replace(anchor, '    pc_water_ring_resources_init();\n' + anchor)
    anchor = '    if ((param1 & 0xf) > 1) unk_318 = 0;'
    if text.count(anchor) != 1:
        raise ValueError('Water spout mode changed')
    text = text.replace(anchor, anchor + '''
    if (std::getenv("SM64DS_PC_WATER_SPOUT_TRACE"))
        std::fprintf(stderr,"[native water spout init] uid=%u param=%08x mode=%d area=%d\\n",
            unsigned(uniqueID),unsigned(param1),unk_318,int(mAreaId));''')
    anchor = 's32 daWater_Hakidasi_c::Behavior()\n{'
    if text.count(anchor) != 1:
        raise ValueError('Water spout behavior changed')
    text = text.replace(anchor, anchor + '''
    if (std::getenv("SM64DS_PC_WATER_SPOUT_TRACE") && ntr::rt_frame()%301==0)
        std::fprintf(stderr,"[native water spout tick] uid=%u tick=%llu mode=%d timer=%u rings=%d\\n",
            unsigned(uniqueID),static_cast<unsigned long long>(ntr::rt_frame()),unk_318,
            unsigned(mStateTimer),mRingsPassed);''')
    anchor = '            dist = (0x3e8000 - dist) / 30;'
    if text.count(anchor) != 1:
        raise ValueError('Water spout distance changed')
    text = text.replace(anchor, '            const int pc_spout_distance = dist;\n' + anchor)
    anchor = '            *(int *)(player + 0x64) = vec.z;'
    if text.count(anchor) != 1:
        raise ValueError('Water spout player range changed')
    text = text.replace(anchor, anchor + '''
            static unsigned pc_spout_samples = 0;
            if (std::getenv("SM64DS_PC_WATER_SPOUT_TRACE") && ++pc_spout_samples % 30 == 0)
                std::fprintf(stderr,"[native water spout push] uid=%u distance=%d before=%d,%d,%d after=%d,%d,%d impulse=%d tick=%llu\\n",
                    unsigned(uniqueID),pc_spout_distance,px,py,pz,newX,vec.y,vec.z,dist,
                    static_cast<unsigned long long>(ntr::rt_frame()));
''')
    anchor = '                if (ring != 0) {'
    if text.count(anchor) != 1:
        raise ValueError('Water spout ring spawn changed')
    text = text.replace(anchor, '''                if (std::getenv("SM64DS_PC_WATER_SPOUT_TRACE"))
                    std::fprintf(stderr,"[native water spout] uid=%u ring=%u\\n",
                        unsigned(uniqueID),ring ? unsigned(ring->uniqueID) : 0);
''' + anchor)
    anchor = 'func_02012790(0x25);'
    if text.count(anchor) != 2:
        raise ValueError('Water spout ring scoring changed')
    text = text.replace(anchor, '''if (std::getenv("SM64DS_PC_WATER_SPOUT_TRACE"))
                                std::fprintf(stderr,"[native water spout score] uid=%u ring=%u count=%d\\n",
                                    unsigned(uniqueID),unsigned(mPassedRing->uniqueID),mRingsPassed);
                            ''' + anchor)
    anchor = 'mRingsPassed = 0xa;'
    if text.count(anchor) != 1:
        raise ValueError('Water spout reward changed')
    text = text.replace(anchor, anchor + '''
            if (std::getenv("SM64DS_PC_WATER_SPOUT_TRACE"))
                std::fprintf(stderr,"[native water spout reward] uid=%u count=%d\\n",
                    unsigned(uniqueID),mRingsPassed);''')
    return text
