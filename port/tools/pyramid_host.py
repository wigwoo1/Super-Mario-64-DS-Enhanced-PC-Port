"""Native startup and read-only observations for the original pyramid mechanism."""
from battlefield_platform_host import lazy_handles, observe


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
