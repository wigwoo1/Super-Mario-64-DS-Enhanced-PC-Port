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
    movement='''    func_ov002_020cd218(this, mPrevVertSpeed, &mHorzSpeed, &mVertSpeed);
    {
        int* pa8 = (int*)((unsigned int)(&mVertSpeed));
        *pa8 = *pa8 + func_ov002_020ceaf4(this);
    }'''
    assert body.count(movement)==1
    body=body.replace(movement, movement+'''
    // Read-only diagnostic for the submerged Docks spout approach.
    if(std::getenv("CODEX_DOCKS_SWIM_TRACE") && ntr::rt_frame()%5==0 &&
       std::abs(double(mPosX)/4096.0-7150)<600 &&
       std::abs(double(mPosZ)/4096.0+250)<600)
        std::fprintf(stderr,"[docks swim] tick=%llu pos=%d,%d,%d pitch=%d previous_vertical=%d vertical=%d horizontal=%d step=%u\\n",
            static_cast<unsigned long long>(ntr::rt_frame()),mPosX,mPosY,mPosZ,
            int(mAngleX),mPrevVertSpeed,mVertSpeed,mHorzSpeed,unsigned(mStateStep));''',1)
    # Observe the native surface/exit handler separately from the later
    # background collision pass. This does not alter movement or input.
    call='    if (func_ov002_020ce5f8(this) != 0) return 1;'
    assert body.count(call)==1
    body=body.replace(call, '''    const int qa_y_before_surface=mPosY;
    const int qa_surface_result=func_ov002_020ce5f8(this);
    if(std::getenv("CODEX_DOCKS_SWIM_TRACE") && ntr::rt_frame()%5==0 &&
       std::abs(double(mPosX)/4096.0-7150)<600 &&
       std::abs(double(mPosZ)/4096.0+250)<600) {
        std::fprintf(stderr,"[docks surface] tick=%llu before=%d after=%d vertical=%d flags=%u result=%d\\n",
            static_cast<unsigned long long>(ntr::rt_frame()),qa_y_before_surface,
            mPosY,mVertSpeed,unsigned(mClsnFlags),qa_surface_result);
    }
    if (qa_surface_result != 0) return 1;''',1)
    # Sample the shared position integration around the native player move.
    # These observations are opt-in and do not modify collision or velocity.
    prefix=text[:start]
    move='    _ZN8dActor_c9UpdatePosEP5dCc_c(self, arg);'
    assert prefix.count(move)==1
    prefix=prefix.replace(move, '''    const int qa_before_move=*(int*)(self+0x60);
    const int qa_speed=*(int*)(self+0xa8);
    const int qa_accel=*(int*)(self+0x9c);
    const int qa_limit=*(int*)(self+0xa0);
    _ZN8dActor_c9UpdatePosEP5dCc_c(self, arg);
    if(std::getenv("CODEX_DOCKS_SWIM_TRACE") && ntr::rt_frame()%5==0 &&
       std::abs(double(*(int*)(self+0x5c))/4096.0-7150)<600 &&
       std::abs(double(*(int*)(self+0x64))/4096.0+250)<600)
        std::fprintf(stderr,"[docks integrate] tick=%llu before=%d after=%d speed=%d accel=%d limit=%d\\n",
            static_cast<unsigned long long>(ntr::rt_frame()),qa_before_move,
            *(int*)(self+0x60),qa_speed,qa_accel,qa_limit);''',1)
    return ('#include <cstdio>\n#include <cstdlib>\n#include <cmath>\n#include "ntr/rt.h"\n'+
            prefix+body+text[end:])
