"""Host bindings for the original Mega Mushroom creation/link tags."""


def transform(text):
    old = "extern SharedFilePtr data_ov002_0210da30;"
    assert text.count(old) == 1
    text = text.replace(old, 'extern "C" SharedFilePtr data_ov002_0210da30;')
    anchor = "s32 daObjKinokoTag_c::InitResources()\n{"
    assert text.count(anchor) == 1
    text = text.replace(anchor, anchor + '''
    if (!*reinterpret_cast<const unsigned *>(&data_ov002_0210da30))
        data_ov002_0210da30.Construct(0x49f);
''')
    behavior = "s32 daObjKinokoTag_c::Behavior()\n{"
    assert text.count(behavior) == 1
    text = text.replace(behavior, behavior + r'''
    if (actorID == 0x140 && std::getenv("CODEX_KINOKO_QA")) {
        static bool reported=false;
        if (!reported) {
            reported=true;
            auto *pile=FindWithActorID(0x1b, 0);
            for (auto *p=pile;p;p=FindWithActorID(0x1b,p)) {
                int distance=Vec3_Dist((Vector3 *)&mPosX,(Vector3 *)&p->mPosX);
                std::fprintf(stderr,"[kinoko distance] pile=%u distance=%d dx=%d dy=%d dz=%d\n",
                    unsigned(p->uniqueID),distance,int(mPosX-p->mPosX),
                    int(mPosY-p->mPosY),int(mPosZ-p->mPosZ));
            }
            std::fprintf(stderr,"[kinoko behavior] uid=%u searched=%u linked=%u matching=%u first_pile=%u\n",
                unsigned(uniqueID),unsigned(mSearchedForPile),unsigned(mHasLinkedPile),
                unsigned(mHasMatchingTag),pile?unsigned(pile->uniqueID):0);
        }
    }
''')
    # MSVC does not reuse the base class tail padding as the DS did.
    backlink = "*(dActor_c **)((u8 *)other + 0x32c) = this;"
    assert text.count(backlink) == 1
    text = text.replace(backlink, "static_cast<daObjPile_c *>(other)->mLinkedTag = this;")
    old = "            mushroom->mVertSpeed = 0x28000;"
    assert text.count(old) == 1
    text = text.replace(old, """            if (!mushroom) return;
            mushroom->mVertSpeed = 0x28000;""")
    return '#include <stddef.h>\n#include <cstdio>\n#include <cstdlib>\n#include "daObjPile_c.h"\n' + text + """
static_assert(sizeof(daObjKinokoTag_c)==0x110 &&
    offsetof(daObjKinokoTag_c,mMovingCylinderClsn)==0xd4 &&
    offsetof(daObjKinokoTag_c,mLinkedPileGone)==0x10c,
    "native Mega Mushroom tag layout");
"""
