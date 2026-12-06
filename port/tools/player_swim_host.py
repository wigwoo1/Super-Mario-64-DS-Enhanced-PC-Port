"""Preserve the ARM implicit player receiver at the native swim health call."""


def transform(text):
    start=text.index('int Player::St_Swim_Main()')
    end=text.index('// @symbol',start+1)
    body=text[start:end]
    declaration='extern int _ZN6Player9GetHealthEv(void);'
    call='_ZN6Player9GetHealthEv()'
    assert body.count(declaration)==1 and body.count(call)==1
    body=body.replace(declaration,'extern int _ZN6Player9GetHealthEv(void*);',1)
    body=body.replace(call,'_ZN6Player9GetHealthEv(this)',1)
    # Existing opt-in scenery traces get read-only health observations too.
    # The original health store, water handling and death behavior are intact.
    anchor='int Player::St_Swim_Main()\n{'
    assert body.count(anchor)==1
    body=body.replace(anchor,anchor+'''
    if(std::getenv("SM64DS_PC_BATTLEFIELD_PLATFORM_TRACE") && ntr::rt_frame()%100==0)
        std::fprintf(stderr,"[native swim health] tick=%llu uid=%u slot=%u health=%d y=%d underwater=%u\\n",
            static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID),
            unsigned(mPlayerNo),GetHealth(),mPosY,unsigned(mIsUnderwater));
''',1)
    return ('#include <cstdio>\n#include <cstdlib>\n#include "ntr/rt.h"\n'+
            text[:start]+body+text[end:])
