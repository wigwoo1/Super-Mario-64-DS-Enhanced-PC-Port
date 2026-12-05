"""Native silver-star/cap ABI adaptations; preserve cartridge sources."""
import re


CAP_METHODS = (
    'InitFall', 'InitTimedWait', 'Wait', 'InitWait', 'Dormant', 'TouchWait',
    'Taken', 'Anim', 'InitTimedWait2', 'TimedWait2', 'InitSlide', 'Slide',
    'InitTaken', 'InitDormant', 'TimedWait', 'InitAnim', 'InitTouchWait', 'Fall',
)

# St_NoControl_Init's 20-entry initializer, copied by the original ov002
# constructor. Repeated descriptors intentionally share the same worker.
NO_CONTROL_DESCRIPTORS = (
    0x02109dfc,0x0210a264,0x0210a244,0x0210a23c,0x0210a274,
    0x0210a22c,0x0210a29c,0x0210a1fc,0x0210a1ec,0x02109e2c,
    0x0210a1cc,0x0210a1b4,0x02109f54,0x0210a30c,0x0210a174,
    0x02109f44,0x0210a154,0x0210a144,0x0210a134,0x0210a12c)
NO_CONTROL_TARGETS = (
    0x020c9de4,0x020c9de4,0x020c9de4,0x020c9de4,0x020c9d68,
    0x020c9d1c,0x020c9cc0,0x020c9c4c,0x020c9c00,0x020c9b7c,
    0x020c9b5c,0x020c9ac0,0x020c9b10,0x020c9a04,0x020c9998,
    0x020c990c,0x020c98a4,0x020c9840,0x020c97f8,0x020c97e0)
NO_CONTROL_FREE = {0x020c9de4,0x020c9b7c,0x020c9998,0x020c990c}


def transform(text):
    if 'int daObjBlockItemTag_c::InitResources()' in text:
        old = 'extern s32 data_ov002_020ff090[];'
        if old not in text:
            return text
        # Import the original spawn-height table through the native data linker.
        text = text.replace(old, 'extern "C" s32 data_ov002_020ff090[4];')
        old = 'extern SharedFilePtr data_ov002_0210da18;'
        assert text.count(old) == 1
        text = text.replace(old, 'extern "C" SharedFilePtr data_ov002_0210da18;')
        # These three variants share the same handles as the native 1-Up,
        # Mega Mushroom and shell actors. Construct only when uninitialized:
        # Construct resets a live handle's reference count and file pointer.
        anchor = 'int daObjBlockItemTag_c::InitResources()\n{'
        assert text.count(anchor) == 1
        text = text.replace(anchor, anchor + '''
    if (actorID == 0x141 && *reinterpret_cast<const unsigned *>(&data_ov002_0210d9d8) == 0)
        data_ov002_0210d9d8.Construct(0x9c0f);
    if (actorID == 0x142 && *reinterpret_cast<const unsigned *>(&data_ov002_0210da30) == 0)
        data_ov002_0210da30.Construct(0x49f);
    if (actorID == 0x143 && *reinterpret_cast<const unsigned *>(&data_ov002_0210da18) == 0)
        data_ov002_0210da18.Construct(0x3c7);
''', 1)
        return ('#include <stddef.h>\n' + text +
                '\nstatic_assert(sizeof(daObjBlockItemTag_c)==0xdc && '
                'offsetof(daObjBlockItemTag_c,mActionPending)==0xd6);\n')
    if 's32 daSCoin_c::InitResources()' in text:
        return ('#include <stddef.h>\n' + text +
                '\nstatic_assert(sizeof(daSCoin_c)==0x114 && offsetof(daSCoin_c,mCollectedCount)==0x110);\n')
    if 's32 daObjNumber_c::InitResources()' in text:
        # Initialize these shared overlay handles at registry startup, before
        # a red coin or another number-model user can acquire a reference.
        text += """
extern "C" void pc_init_number_resources() {
    static const bool initialized = [] {
        data_ov002_0210d9a8.Construct(0x8009);
        data_ov002_0210d9e8.Construct(0x800a);
        data_ov002_0210da28.Construct(0x800b);
        data_ov002_0210da08.Construct(0x453);
        return true;
    }();
    (void)initialized;
}
static_assert(sizeof(daObjNumber_c)==0x150 && offsetof(daObjNumber_c,mDelay)==0x14c);
"""
        return '#include <stddef.h>\n' + text
    if 'int daObjPushblock_c::InitResources()' in text:
        anchor = 'int daObjPushblock_c::InitResources()\n{'
        text = text.replace(anchor, anchor + """
    static const bool initialized = [] {
        data_ov002_0210df9c.Construct(0x486);
        data_ov002_0210df94.Construct(0x487);
        return true;
    }();
    (void)initialized;
""")
        return ('#include <stddef.h>\n' + text +
                '\nstatic_assert(sizeof(daObjPushblock_c)==0x4f4 && offsetof(daObjPushblock_c,mLinkedActor)==0x4f0);\n')
    if 'dActor_c *dActor_c::SpawnNumber(' in text:
        text = text.replace('dActor_c *func_ov002_020f0918(dActor_c *number, dActor_c *owner);',
                            'void func_ov002_020f0918(dActor_c *number, dActor_c *owner);')
        text = text.replace('    return func_ov002_020f0918(number, owner);',
                            '    func_ov002_020f0918(number, owner);\n    return number;')
    if 'int Player::func_ov002_020c4188()' in text:
        old='if (obj[0x35] == 0x2a)'
        guarded='if (obj && obj[0x35] == 0x2a)'
        if guarded not in text:
            assert text.count(old)==1, 'Cap intro sound-object release hook changed'
            # Sound emitters can be unavailable on PC, or fail to allocate.
            # Keep original release behavior whenever Spawn returned an actor.
            text=text.replace(old,guarded)
    if any(marker in text for marker in ('native cap callback stride',
            'native silver-star layout','native no-control initialization')):
        return text
    if 'int Player::St_NoControl_Init()' in text:
        start=text.index('  unsigned idx = mNoCtrlKind;',text.index('int Player::St_NoControl_Init()'))
        end=text.index('  return 1;',start)
        text=text[:start]+'''  pc_player_no_control_init(this,
      reinterpret_cast<const int *>(&data_ov002_02110884[mNoCtrlKind]));
'''+text[end:]
        text='extern "C" void pc_player_no_control_init(struct Player *, const int *);\n'+text
        text+='''
// native no-control initialization: dispatch original direct descriptors with
// the native method ABI. These rows are separate from Player::State.
extern "C" void pc_player_no_control_init(Player *self, const int *row) {
    if (self->mNoCtrlKind >= 20 || row[1] != 0) {
        std::fprintf(stderr,"Unsupported Player no-control descriptor\\n");
        std::abort();
    }
    switch (static_cast<unsigned>(row[0])) {
'''
        for target in sorted(set(NO_CONTROL_TARGETS)):
            function=f'func_ov002_{target:08x}'
            call=f'{function}((char *)self)' if target in NO_CONTROL_FREE else f'self->{function}()'
            text+=f'    case 0x{target:08x}: {call}; return;\n'
        text+='''    default:
        std::fprintf(stderr,"Unmapped Player no-control callback %08x\\n",row[0]);
        std::abort();
    }
}
'''
        return '#include <cstdio>\n#include <cstdlib>\n'+text
    elif 'int daObjMarioCap_c::EnterState(void *rec)' in text:
        text = text.replace('typedef int (daObjMarioCap_c::*McapStatePmf)();',
            'struct McapStatePmf { int (*fn)(daObjMarioCap_c *); int adjustment; };\n'
            'static_assert(sizeof(McapStatePmf)==8,"native cap callback stride");')
        start = text.index('    CapEnterSelf *c = (CapEnterSelf *)this;',
                           text.index('int daObjMarioCap_c::EnterState(void *rec)'))
        end = text.index('\n}', start)
        text = text[:start] + '''    mStateEntry = (s32)rec;
    auto *state = static_cast<McapStateRec *>(rec);
    return state->enter.fn ? state->enter.fn(this) : 0;''' + text[end:]
        text = text.replace('CapStateRec *q = *(CapStateRec **)&mStateEntry;',
                            'McapStateRec *q = (McapStateRec *)mStateEntry;')
        text = text.replace('if (q->fn != 0)', 'if (q && q->exec.fn != 0)')
        text = text.replace('(((CapStateSelf *)this)->*(q->fn))();',
                            'q->exec.fn(this);')
        # Static caps have no BCA. Advancing their empty frame controller
        # reaches the recovered modulo-zero path on x86. Only an installed
        # animation has a playback cursor; leave static models at frame zero.
        text = text.replace('mModelAnim.Advance();',
                            'if (mModelAnim.file) mModelAnim.Advance();')
        # Explicit original callback manifest: each ROM descriptor has zero
        # adjustment, and all targets are non-virtual methods of this class.
        defs = []
        for address, method in zip(range(0x0210951c, 0x021095ac, 8), CAP_METHODS):
            name = f'data_ov002_{address:08x}'
            defs += [f'static int pc_cap_{method}(daObjMarioCap_c *p) {{ return p->{method}(); }}',
                     f'extern "C" McapStatePmf {name} = {{pc_cap_{method}, 0}};']
        text += '\n' + '\n'.join(defs) + '\n'
        text += 'static_assert(sizeof(McapStateRec)==16,"native cap state stride");\n'
        text += 'static_assert(sizeof(daObjMarioCap_c)==0x410 && offsetof(daObjMarioCap_c,mStateEntry)==0x3bc,"native cap layout");\n'
    elif 'typedef void (daStar_c::*StateHandler)();' in text:
        # Ordinary mission Stars can share the retail secret-Star path: pose,
        # generic save question, normal camera/control cleanup, no stage reload.
        hooks = {
            'ret0:\n    return 0;\n}\n\n/* -------------------------------------------------------------------------- */\n/* ROM ordinal 15':
            'ret0:\n    return pc_star_should_stay(this) ? 1 : 0;\n}\n\n/* -------------------------------------------------------------------------- */\n/* ROM ordinal 15',
            '} else if (func_ov002_020e9630() != 0) {':
            '} else if (func_ov002_020e9630() != 0 || pc_star_should_stay(this)) {',
            'if (mStarID == 0 || func_ov002_020e9630() != 0) {':
            'if (mStarID == 0 || func_ov002_020e9630() != 0 || pc_star_should_stay(this)) {'
        }
        for old, new in hooks.items():
            assert text.count(old) == 1, 'Star stay hook source changed: ' + old[:65]
            text = text.replace(old, new)
        marker_position = '            ((dCamera_c *)cam)->SetPos(*(const Vector3*)&a->mPosX);'
        assert text.count(marker_position) == 1, 'Star camera marker hook source changed'
        text = text.replace(marker_position, marker_position + '''
            if (std::getenv("SM64DS_PC_STAR_FLOW_TRACE")) {
                std::fprintf(stderr, "[star camera marker] star=%u seq=%u param=%u pos=%d,%d,%d target=%d,%d,%d\\n",
                    unsigned(mStarID), unsigned(mCamSeq), unsigned(a->param1),
                    int(a->mPosX), int(a->mPosY), int(a->mPosZ),
                    int(mPosX), int(mPosY), int(mPosZ));
            }''')
        anchor = 'int daStar_c::func_ov002_020ea3a4() {'
        helper = '''static bool pc_star_should_stay(const daStar_c *star) {
    return pc_star::can_stay(ntr::video_get_settings().stay_in_stage_after_star,
        star->actorID, data_0209f2d8, SublevelToLevel(data_0209f2f8),
        star->mStarID, star->mKind, star->mHomeState);
}

'''
        assert text.count(anchor) == 1
        text = '#include <cstdio>\n#include <cstdlib>\n#include "ntr/video.h"\n#include "hal/star_collection_policy.h"\n' + text.replace(anchor, helper + anchor)
        # The complete table is defined in this TU using native member pointers.
        # Do not copy the DS PMF bytes over it during overlay initialization.
        text += '\nstatic_assert(sizeof(daStar_c)==0x4c4 && offsetof(daStar_c,mMarkerID)==0x434,"native silver-star layout");\n'
        text += 'static_assert(sizeof(daStarBase_c)==0x1dc && offsetof(daStarBase_c,mLinkedStarID)==0x1cc,"native star-marker layout");\n'
        # The recovered no-argument veneer relied on ARM retaining this in r0.
        text = text.replace('_ZN12daStarBase_c7CollectEv();',
                            'static_cast<daStarBase_c *>(dActor_c::FindWithID(mMarkerID))->Collect();')
    else:
        return text
    return '#include <stddef.h>\n' + text
