"""Native ABI binding and read-only observations for the original GAME_OVER scene."""
import re
import struct

# Track held keys during the intro; accept navigation only after it. Keep the original touch and commit
# branches as the single paths that actually perform Continue and Quit.
UI_FRAME = r'''
    unsigned short pc_keys=0;
    ntr_input_get_ui_keys(&pc_keys);
    const unsigned short pc_edges=pc_keys & ~pc_game_over_previous_keys;
    pc_game_over_previous_keys=pc_keys;
    if(mIntroPhase>=2 && mCursorState==0) {
        if(pc_edges & 0x0002) goto right;
        if(pc_edges & 0x0001) {
            if(mSelection==0) goto left;
            goto right;
        }
        int pc_selection=-1;
        if(pc_edges & (0x0020|0x0040)) pc_selection=0;
        else if(pc_edges & (0x0010|0x0080)) pc_selection=1;
        if(pc_selection>=0 && mSelection!=pc_selection) {
            mSelection=pc_selection;
            func_ov003_020b0730(0);
        }
    }
'''


def transform_arrows(root, text):
    """Bind the original shared arrow draw calls to overlay 1's native image.

    The generated legacy OAM symbol is a pointer object, while this recovered
    caller declared it as a function and passed the symbol's own address.
    Resolve the actual descriptor through the canonical owning overlay API.
    """
    symbols = (root / 'config/arm9/overlays/ov001/symbols.txt').read_text()
    matches = re.findall(r'^_ZN3OAM14BOUNCING_ARROWE kind:data\([^)]*\) addr:0x([\da-f]+)',
                         symbols, re.M)
    if len(matches) != 1:
        raise ValueError('Original bouncing-arrow symbol ownership changed')
    signature = 'void dScStage_c::RenderBouncingArrows()'
    if text.count(signature) != 1:
        raise ValueError('Original bouncing-arrow function changed')
    start = text.index(signature)
    opening = text.index('{', start)
    depth = 1
    end = opening + 1
    while depth and end < len(text):
        depth += (text[end] == '{') - (text[end] == '}')
        end += 1
    if depth:
        raise ValueError('Original bouncing-arrow body changed')
    body = text[start:end]
    needle = '(void*)_ZN3OAM14BOUNCING_ARROWE'
    if body.count(needle) != 5:
        raise ValueError('Original bouncing-arrow draw calls changed')
    binding = f'port_overlay1_address(0x{int(matches[0], 16):08x}u)'
    text = text[:start] + body.replace(needle, binding) + text[end:]
    declaration = 'extern "C" void *port_overlay1_address(unsigned int);\n'
    if declaration not in text:
        text = declaration + text
    return text


def pointer_table_specs(root):
    """Return link_data's native-pointer recipe after checking original ownership.

    Render reads the first eight entries. The symbol includes a ninth pointer
    to the following sprite record; preserve it too rather than copying any
    original DS addresses into native pointer storage.
    """
    symbols = dict(re.findall(r'^(\S+) kind:data\([^)]*\) addr:0x([\da-f]+)',
                             (root / 'config/arm9/overlays/ov003/symbols.txt').read_text(),
                             re.M))
    table_address = int(symbols['data_ov003_020b1824'], 16)
    next_address = int(symbols['data_ov003_020b1848'], 16)
    first_glyph = int(symbols['data_ov003_020b17e4'], 16)
    if next_address - table_address != 9 * 4 or table_address - first_glyph != 8 * 8:
        raise ValueError('Original GAME_OVER sprite table bounds changed')
    config = (root / 'config/arm9/overlays/ov003/delinks.txt').read_text()
    base = int(re.search(r'\.text\s+start:0x([\da-f]+)', config)[1], 16)
    image = (root / 'extracted/overlays/overlay_0003.bin').read_bytes()
    pointers = struct.unpack_from('<9I', image, table_address - base)
    glyph_addresses = set(range(first_glyph, table_address, 8))
    if set(pointers[:8]) != glyph_addresses or pointers[8] != next_address:
        raise ValueError('Original GAME_OVER sprite pointer ownership changed')
    if any(f'data_ov003_{address:08x}' not in symbols for address in pointers):
        raise ValueError('Original GAME_OVER sprite target has no canonical symbol')
    return ((('ov003', table_address), 9, 'ov003'),)


def transform(root, text):
    config = (root / 'config/arm9/overlays/ov003/delinks.txt').read_text()
    base = int(re.search(r'\.text\s+start:0x([\da-f]+)', config)[1], 16)
    image = (root / 'extracted/overlays/overlay_0003.bin').read_bytes()
    if struct.unpack_from('<IHH', image, 0x020b1750 - base) != (0x020b1118, 8, 11):
        raise ValueError('Original GAME_OVER profile changed')

    def replace(old, new):
        nonlocal text
        if text.count(old) != 1:
            raise ValueError('GAME_OVER source anchor changed: ' + old[:80])
        text = text.replace(old, new, 1)

    # Original slot 5 is the active fader's IsAtStart. A native MSVC vtable
    # has one destructor entry instead of the original two; use its typed API.
    replace('data_0209f5bc->f05()',
            'reinterpret_cast<dFader_c *>(data_0209f5bc)->IsAtStart()')
    text = ('#include "dFader_c.h"\n#include "ntr/rt.h"\n#include "ntr/video.h"\n'
            '#include <cstdio>\n#include <cstdlib>\n#include <cstddef>\n' + text)
    helper = r'''
extern "C" signed char data_0209f2f4;
extern "C" int data_0209e664,data_0209e670;
static void pc_game_over_observe(const char *event,const dScGameOver_c *scene) {
    const char *path=std::getenv("SM64DS_PC_GAME_OVER_TRACE");
    if(!path || !*path)return;
    static FILE *file=nullptr;
    if(!file) {
        file=std::fopen(path,"w");
        if(file)std::fputs("tick,event,uid,intro_phase,cursor_state,selection,commit_timer,flash_timer,lives,fader_ready,main_fill,sub_fill\n",file);
    }
    if(!file)return;
    const int ready=data_0209f5bc?
        reinterpret_cast<dFader_c *>(data_0209f5bc)->IsAtStart():-1;
    std::fprintf(file,"%llu,%s,%u,%u,%u,%u,%u,%u,%d,%d,%d,%d\n",
        static_cast<unsigned long long>(ntr::rt_frame()),event,unsigned(scene->uniqueID),
        unsigned(scene->mIntroPhase),unsigned(scene->mCursorState),
        unsigned(scene->mSelection),unsigned(scene->mCommitTimer),
        unsigned(scene->mFlashTimer),int(data_0209f2f4),ready,data_0209e664,data_0209e670);
    std::fflush(file);
}
struct PcGameOverFrame {
    const dScGameOver_c *scene;
    explicit PcGameOverFrame(const dScGameOver_c *s):scene(s){pc_game_over_observe("before",scene);}
    ~PcGameOverFrame(){pc_game_over_observe("after",scene);}
};
struct PcGameOverRenderFrame {
    const dScGameOver_c *scene;
    explicit PcGameOverRenderFrame(const dScGameOver_c *s):scene(s){pc_game_over_observe("render-before",scene);}
    ~PcGameOverRenderFrame(){pc_game_over_observe("render-after",scene);}
};
static_assert(sizeof(dScGameOver_c)==0x98,"native original GAME_OVER layout");
static_assert(offsetof(dScGameOver_c,mGlyphX)==0x50,"native GAME_OVER glyph offset");
static_assert(offsetof(dScGameOver_c,mCursorState)==0x90,"native GAME_OVER cursor offset");
extern "C" void ntr_input_get_ui_keys(unsigned short *);
static unsigned short pc_game_over_previous_keys=0;

'''
    replace('// @symbol dScGameOver_c_classInit',
            helper + '// @symbol dScGameOver_c_classInit')
    replace('s32 dScGameOver_c::Behavior()\n{',
            's32 dScGameOver_c::Behavior()\n{\n    PcGameOverFrame pc_game_over_frame(this);')
    replace('    if (mIntroPhase < 2)\n        return 1;',
            UI_FRAME + '    if (mIntroPhase < 2)\n        return 1;')
    replace('s32 dScGameOver_c::Render()\n{',
            's32 dScGameOver_c::Render()\n{\n    PcGameOverRenderFrame pc_game_over_render_frame(this);')
    replace('    data_0208ee44 = 1;\n    return 1;',
            '    data_0208ee44 = 1;\n    pc_game_over_previous_keys=0;\n    ntr::video_set_game_over_active(true);\n    pc_game_over_observe("init",this);\n    return 1;')
    replace('s32 dScGameOver_c::CleanupResources()\n{',
            's32 dScGameOver_c::CleanupResources()\n{\n    ntr::video_set_game_over_active(false);\n    pc_game_over_observe("cleanup",this);')
    return text
