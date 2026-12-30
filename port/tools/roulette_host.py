"""Adapt the supplied Mushroom Roulette scene to the native host ABI."""
def transform(text):
    def replace(old,new):
        nonlocal text
        if text.count(old)!=1:
            raise ValueError('Mushroom Roulette source changed: '+old)
        text=text.replace(old,new)
    text='#include <new>\n#include "Model.h"\n#include "ntr/minigame_callback.h"\n'+text
    replace('typedef void (C::*PMF)();','using PMF = PcMinigameCallback<>;')
    replace('struct Pair   { int w[2]; };','struct Pair   { int w[2]; };')
    replace('*(Pair2W *)(slider + 0x0) = data_ov006_0213e2e8;',
            '*reinterpret_cast<PMF *>(slider) = {+[](void *p) { func_ov006_021082fc(static_cast<char *>(p)); }, 0};')
    replace('*(struct Pair *)slider = data_ov006_0213e2f8;',
            '*reinterpret_cast<PMF *>(slider) = {+[](void *p) { func_ov006_02107ea8(static_cast<char *>(p)); }, 0};')
    replace('(c->*(c->pmf))();','c->pmf(c);')
    replace('c->obj.v3();','reinterpret_cast<Model *>(raw + 0x10)->UpdateVerts();')
    replace('((Sub*)(slider + 0x10))->m(0);','reinterpret_cast<Model *>(slider + 0x10)->Render(nullptr);')
    replace('((Sub*)(slider + 0x60))->m(0);','reinterpret_cast<Model *>(slider + 0x60)->Render(nullptr);')
    # The recovered call omits the value passed in r0 on the DS. The native
    # result animation needs the actual payout, or its completion gate never
    # advances. The shared helper accepts that value in a pointer-shaped slot.
    replace('void func_ov004_020b56c8(void);',
            'void func_ov004_020b56c8(char *);')
    replace('func_ov004_020b56c8();',
            'func_ov004_020b56c8(reinterpret_cast<char *>(static_cast<uintptr_t>(mScore + SCENE_BONUS)));')
    text='#include <cstdint>\n'+text
    return text


def factory(text):
    start='extern "C" void* dScMgRoulette_c_classInit(void){'
    if text.count(start)!=1: raise ValueError('Roulette factory changed')
    begin=text.index(start)
    end=text.index('\n}',begin)+2
    body="""extern "C" void *dScMgRoulette_c_classInit(void) {
    void *storage = fBase_c::operator new(sizeof(dScMgRoulette_c));
    if (!storage) return nullptr;
    auto *scene = ::new (storage) dScMgRoulette_c;
    INITIALIZE_ROULETTE_TILES
    func_ov006_020c1d80(reinterpret_cast<char *>(scene->mTable));
    ::new (scene->mModel1) Model;
    ::new (scene->mModel2) Model;
    return scene;
}"""
    import re
    from pathlib import Path
    init=(Path(__file__).resolve().parents[2]/'src/unnamed/ov006/__sinit_ov006_021322bc.c').read_text()
    pairs=[(0x02142ab4,0x70000,0x24000)]
    pairs += [(int(a,16),int(x,16),int(y,16)) for a,x,y in re.findall(
        r'&data_ov006_([0-9a-f]+); p->a = (0x[0-9a-f]+); p->b = (0x[0-9a-f]+);',init)]
    if len(pairs)<35 or len({a for a,_,_ in pairs})!=len(pairs):
        raise ValueError('Roulette tile initializer changed')
    writes='\n    '.join(f'{{ auto *p=reinterpret_cast<int *>(data_ov006_02142ab4+0x{a-0x02142ab4:x}); p[0]=0x{x:x}; p[1]=0x{y:x}; }}' for a,x,y in pairs)
    body=body.replace('INITIALIZE_ROULETTE_TILES',writes)
    return '#include <new>\n#include "Model.h"\nextern "C" char data_ov006_02142ab4[];\n'+text[:begin]+body+text[end:]


def frame_helpers(text):
    old='((dExtFrameCtrl_c *)(c + 0x6c))->Finished()'
    if text.count(old)!=1: raise ValueError('Roulette frame-finished helper changed')
    text=text.replace(old,'_ZN15dExtFrameCtrl_c8FinishedEv(c + 0x6c)')
    old='((dExtFrameCtrl_c *)(c + 0x6c))->WillHitFrame(0x14)'
    if text.count(old)!=1: raise ValueError('Roulette frame-hit helper changed')
    return text.replace(old,'_ZNK15dExtFrameCtrl_c12WillHitFrameEi(c + 0x6c, 0x14)')
