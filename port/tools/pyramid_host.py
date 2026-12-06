"""Native startup and read-only observations for the original pyramid mechanism."""
from battlefield_platform_host import lazy_handles, observe


def transform_lift(text):
    text = lazy_handles(text, ('DpLiftModelFilePtr', 'DpLiftCollisionFilePtr'))
    start = text.index('    daDpLift_c *actor = (daDpLift_c *)')
    end = text.index('\n}', start)
    assert 'return actor;' in text[start:end]
    text = text[:start] + '    return new daDpLift_c();' + text[end:]
    anchor = 's32 daDpLift_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + '''
    static bool ready=false;
    if(!ready){
        data_ov025_02113ae0.Construct(1505);
        data_ov025_02113ad8.Construct(1506);
        data_ov002_0210d9f0.Construct(0x9c0c);
        ready=true;
    }
''', 1)
    anchor = '    if (isPlayer)\n        self->mHadClsn = true;'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + '''
    if(isPlayer && std::getenv("SM64DS_PC_BATTLEFIELD_PLATFORM_TRACE"))
        std::fprintf(stderr,"[native pyramid lift contact] tick=%llu uid=%u other=%u y=%d\\n",
            static_cast<unsigned long long>(ntr::rt_frame()),unsigned(self->uniqueID),unsigned(other->uniqueID),self->mPosY);
''', 1)
    text = observe(text, 'daDpLift_c', 'state,timer,marker,contact',
                   ['int(mState)', 'int(mShakeTimer)', 'int(mNextMarker)', 'int(mHadClsn)'], return_type='s32')
    return text + '''
static_assert(sizeof(daDpLift_c)==0x3fc,"native pyramid lift size");
static_assert(offsetof(daDpLift_c,mModel2)==0x320,"native pyramid marker model");
static_assert(offsetof(daDpLift_c,mMarkerPositions)==0x37c,"native pyramid markers");
'''


def transform(text):
    text = lazy_handles(text, ('DlPyramidModelFilePtr', 'DlPyramidCollisionFilePtr'))
    anchor = 'int daObjDlPyramid_c::InitResources()\n{'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + '''
    static bool ready=false;
    if(!ready){
        data_ov024_02113968.Construct(1501);
        data_ov024_02113960.Construct(1502);
        ready=true;
    }
''', 1)
    anchor = '    mPyramidTopID = top->uniqueID;'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + '''
    if(std::getenv("SM64DS_PC_BATTLEFIELD_PLATFORM_TRACE"))
        std::fprintf(stderr,"[native pyramid trigger] uid=%u top=%u pos=%d,%d,%d\\n",
            unsigned(uniqueID),unsigned(mPyramidTopID),mPosX,mPosY,mPosZ);
''', 1)
    anchor = '    if (mCylinder.otherOwner != 0) {'
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + '''
        if(std::getenv("SM64DS_PC_BATTLEFIELD_PLATFORM_TRACE"))
            std::fprintf(stderr,"[native pyramid contact] tick=%llu uid=%u top=%u other=%u\\n",
                static_cast<unsigned long long>(ntr::rt_frame()),unsigned(uniqueID),
                unsigned(mPyramidTopID),unsigned(mCylinder.otherOwner));
''', 1)
    return observe(text, 'daObjDlPyramid_c', 'state,timer,count',
                   ['int(mState)', 'int(mStateTimer)', 'int(mNumTagsTriggered)'],
                   model='mTopModel')
