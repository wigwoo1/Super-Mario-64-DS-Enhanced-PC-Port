"""Adapt the recovered 3D guessing-game callbacks to native PC ABI records."""
import re

# The original state records name these methods in the recovered scene.
SCENE = {
    '6c4': 'SlotDampen', '6cc': 'Wait', '6dc': 'FlashOnce',
    '6e4': 'RowWait', '6ec': 'SlotKick', '6f4': 'SlotSetup',
    '6fc': 'Play', '70c': 'SlotFall', '714': 'CardSeek',
    '71c': 'RowDecay', '724': 'FlashSync', '72c': 'Fade',
    '734': 'CardExit', '73c': 'RowFade', '74c': 'SlotRise',
    '77c': 'CardTouch', '784': 'FlashQuick', '794': 'Resolve',
    '79c': 'Await', '7a4': 'SlotWait', '7ac': 'Deal', '7b4': 'Results',
}
MODEL = {'704': 'Idle', '754': 'Hit', '764': 'Intro',
         '76c': 'Wait', '774': 'Idle'}
WITH_INDEX = {'6c4', '6e4', '6ec', '6f4', '70c', '714', '71c',
              '734', '73c', '74c', '77c', '7a4'}

# Native pointers in the original overlay, used by DealCards and RenderCards.
POINTER_TABLES = ((('ov006', 0x0213c818), 5, 'ov006'),
                  (('ov006', 0x02133f24), 5, 'ov006'))


def transform(text):
    if 'dScMg3DEsp_c_classInit(void)' not in text:
        raise ValueError('3D guessing scene factory changed')
    text = '#include <new>\n#include "ntr/minigame_callback.h"\n' + text
    # OAM returns null for clipped sprites or an exhausted sprite buffer.
    # The recovered fade code must only modify entries that were emitted.
    for old, new in (
        ('if (PP(c0)->b54e && !PP(c2)->b219)', 'if (r0 && PP(c0)->b54e && !PP(c2)->b219)'),
        ('if ((*((unsigned char *) ((thiz + 0x5000) + 0x291))) == 2)',
         'if (o && (*((unsigned char *) ((thiz + 0x5000) + 0x291))) == 2)'),
    ):
        if text.count(old) != 1:
            raise ValueError('3D sprite fade changed: ' + old)
        text = text.replace(old, new)
    text, count = re.subn(
        r'typedef void \(dScMg3DEsp_c::\*dScMg3DEsp_cState\)\(\);',
        'using dScMg3DEsp_cState = PcMinigameCallback<>;', text)
    if count != 1:
        raise ValueError('3D scene state type changed')
    text, count = re.subn(
        r'typedef void \(dScMg3DEsp_c::\*dScMg3DEsp_cObjState\)\(int\);',
        'using dScMg3DEsp_cObjState = PcMinigameCallback<int>;', text)
    if count != 1:
        raise ValueError('3D object state type changed')
    for suffix, method in {**SCENE, **MODEL}.items():
        name = 'data_ov006_0213c' + suffix
        if suffix in MODEL:
            typ, cls, args = 'dMg3DEspModel_c::State', 'dMg3DEspModel_c', ''
            callback = 'PcMinigameCallback<>'
        else:
            typ = 'dScMg3DEsp_cObjState' if suffix in WITH_INDEX else 'dScMg3DEsp_cState'
            cls = 'dScMg3DEsp_c'
            args = ', int i' if suffix in WITH_INDEX else ''
            callback = 'PcMinigameCallback<int>' if args else 'PcMinigameCallback<>'
        declaration = rf'extern (?:\"C\" )?{re.escape(typ)} {name};'
        replacement = (f'static const {callback} {name}{{'
                       f'+[](void *p{args}) {{ static_cast<{cls} *>(p)->{method}'
                       f'({"i" if args else ""}); }}, 0}};')
        text, count = re.subn(declaration, lambda _: replacement, text)
        if count != 1:
            raise ValueError('3D callback declaration changed: ' + name)
    # The model's state lives at 0x210 as a two-word native callback.
    start = text.index('    int* p = (int*)(((int)c + 0x210));')
    end = text.index('    func_02046208', start)
    text = text[:start] + '    if (!mState || mState == data_ov006_0213c774) return;\n\n' + text[end:]
    # c744 is a second copy of the idle callback in the original data.
    text = text.replace('extern int data_ov006_0213c744[];', '')
    start = text.index('    s32* state = (s32*)((int)c + 0x210);')
    end = text.index('    mModelAnim.Advance();', start)
    text = text[:start] + '    if (!mState || mState == data_ov006_0213c704) return;\n    mState(this);\n\n' + text[end:]
    text, count = re.subn(r'\(this->\*(data_ov006_02141f[\da-f]+)\[([^\]]+)\]\)\(([^)]*)\);',
                          r'\1[\2](this\3);', text)
    # Object dispatch passes an index; scene dispatch takes no extra argument.
    if count != 7:
        raise ValueError(f'3D scene dispatch sites changed: {count}')
    # Correct the indexed form without changing the callback's argument list.
    text = re.sub(r'(data_ov006_02141f(?:1c|5c|74|8c)\[[^\]]+\])\(this([^,][^)]*)\);',
                  r'\1(this, \2);', text)
    factory = r'void \*dScMg3DEsp_c_classInit\(void\)\{[\s\S]*?\n\}'
    text, count = re.subn(factory, '''void *dScMg3DEsp_c_classInit(void)
{
    static_assert(sizeof(dScMg3DEsp_c) == 0x5558, "3D scene layout");
    static_assert(sizeof(dMg3DEspModel_c) == 0x21c, "3D model layout");
    void *storage = fBase_c::operator new(sizeof(dScMg3DEsp_c));
    if (!storage) return nullptr;
    auto *scene = ::new (storage) dScMg3DEsp_c;
    auto *p = reinterpret_cast<char *>(scene);
    ::new (p + 0x4f38) Model;
    ::new (p + 0x4f88) Model;
    ::new (p + 0x4fd8) dMg3DEspModel_c;
    ::new (p + 0x51f4) TextureTransformer;
    return scene;
}''', text)
    if count != 1:
        raise ValueError('3D scene factory changed')
    marker = 's32 dScMg3DEsp_c::Behavior()\n{'
    if text.count(marker) != 1:
        raise ValueError('3D scene behavior changed')
    text = '#include <cstdio>\n#include <cstdlib>\n' + text.replace(
        marker, marker + '''
    if (std::getenv("SM64DS_PC_ESP_TRACE")) {
        static int last = -1, last_phase = -1, calls = 0;
        ++calls;
        if (last != mRoundState || last_phase != mPhase || calls % 120 == 0) {
            last_phase = mPhase;
            last = mRoundState;
            std::fprintf(stderr, "[native 3D ESP] state=%d timer=%d phase=%d\\n",
                         int(mRoundState), int(mTimer), int(mPhase));
        }
    }
''')
    marker = '    n = data_ov006_0212e588[*(int *)(c + 0x5544)];'
    if text.count(marker) != 1:
        raise ValueError('3D deal difficulty table changed')
    text = text.replace(marker, marker + '''
    if (std::getenv("SM64DS_PC_ESP_TRACE"))
        std::fprintf(stderr, "[native 3D ESP deal] difficulty=%d cards=%d\\n",
                     *(int *)(c + 0x5544), n);
''')
    marker = '    if (ok == 0) return;'
    if text.count(marker) != 1:
        raise ValueError('3D card touch changed')
    # Log only accepted hits, after the bounds checks below.
    hit = '    {\n        u8* pc = (u8*)(self + 0x554f);'
    if text.count(hit) != 1:
        raise ValueError('3D card hit changed')
    text = text.replace(hit, '''
    if (std::getenv("SM64DS_PC_ESP_TRACE"))
        std::fprintf(stderr, "[native 3D ESP hit] slot=%d symbol=%d target=%d\\n",
                     idx, *(unsigned char *)(self + 0x521b + n),
                     *(unsigned char *)(self + 0x5551));
''' + hit)
    result = '        if (*(s16 *)(c + 0x5548) > 0)\n            return;'
    if text.count(result) != 1:
        raise ValueError('3D results timer changed')
    text = text.replace(result, result + '''
        if (std::getenv("SM64DS_PC_ESP_TRACE"))
            std::fprintf(stderr, "[native 3D ESP result] correct=%u score=%d\\n",
                unsigned(*(unsigned char *)(c + 0x5550)),
                data_ov004_020beb68 ? *(int *)((char *)data_ov004_020beb68 + 0xb4) : -1);
''')
    reward = '            if (rem == 0 && quot != 0) {'
    if text.count(reward) != 1:
        raise ValueError('3D reward threshold changed')
    text = text.replace(reward, reward + '''
                if (std::getenv("SM64DS_PC_ESP_TRACE"))
                    std::fprintf(stderr, "[native 3D ESP reward] score=%d tier=%d\\n",
                                 quot * 5, quot);
''')
    return text


