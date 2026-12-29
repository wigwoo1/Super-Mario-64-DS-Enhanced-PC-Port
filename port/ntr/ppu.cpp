// DS 2D engine, text-mode backgrounds.
//
// Register layout from GBATEK. The address arithmetic is cross-checked against
// the decomp's own G2::GetBG0ScrPtr, which computes
//
//     0x6000000 + ((DISPCNT & 0x38000000) >> 27 << 16) + ((BG0CNT & 0x1f00) >> 8 << 11)
//
// i.e. DISPCNT bits 27-29 select a 64K screen-base offset and BGxCNT bits 8-12 a
// 2K screen block. Those two shifts are the ones most likely to be wrong, so they
// are taken from code that is byte-verified against the ROM rather than from docs.

#include "ntr/ppu.h"
#include "ntr/fog.h"

#include "ntr/mmio.h"
#include "ntr/minimap_layout.h"
#include "ntr/rt.h"
#include "ntr/texture.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace ntr {
namespace {

// Engine A registers start at 0x4000000, engine B at 0x4001000. Engine B has no
// DISPCNT char/screen base offset -- those bits are engine A only -- and its BG
// VRAM and palette live elsewhere.
struct EngineMap {
    uint32_t reg_base;
    uint32_t vram_base;
    uint32_t pltt_base;
    bool has_base_offset;
};

constexpr EngineMap kEngines[2] = {
    {0x04000000u, 0x06000000u, 0x05000000u, true},
    {0x04001000u, 0x06200000u, 0x05000400u, false},
};

inline uint16_t rd16(uint32_t a) { return *reinterpret_cast<volatile uint16_t *>(a); }
inline uint32_t rd32(uint32_t a) { return *reinterpret_cast<volatile uint32_t *>(a); }

// DS palettes are BGR555.
inline uint32_t bgr555(uint16_t c) {
    const uint32_t r = (c >> 0) & 0x1F, g = (c >> 5) & 0x1F, b = (c >> 10) & 0x1F;
    return 0xFF000000u | ((r << 3 | r >> 2) << 16) | ((g << 3 | g >> 2) << 8)
           | (b << 3 | b >> 2);
}

// Alpha blending uses 1/16 coefficients in the DS's five-bit color space.
uint32_t blend_rgb555(uint32_t source,uint32_t destination,unsigned eva,unsigned evb) {
    uint16_t result=0;
    for(unsigned channel=0;channel<3;++channel) {
        const unsigned shift=16-8*channel;
        const unsigned a=(source>>(shift+3))&31u, b=(destination>>(shift+3))&31u;
        const unsigned value=std::min(31u,(a*eva+b*evb)>>4);
        result|=static_cast<uint16_t>(value<<(5*channel));
    }
    return bgr555(result);
}

// Text-mode screen sizes, in tiles.
void text_size(unsigned sz, int &tw, int &th) {
    tw = (sz & 1) ? 64 : 32;
    th = (sz & 2) ? 64 : 32;
}

struct BgConfig {
    bool enabled;
    int priority;
    uint32_t screen;      // tilemap address
    uint32_t chars;       // tile data address
    bool bpp8;
    int tiles_w, tiles_h;
    int hofs, vofs;
    bool affine, map16, wrap;
    bool extended_palette;
    uint32_t palette;
    int pa, pb, pc, pd, ref_x, ref_y;
};

BgConfig read_bg(const EngineMap &em, int bg, uint32_t dispcnt) {
    BgConfig c{};
    c.enabled = (dispcnt >> (8 + bg)) & 1;
    if (!c.enabled) return c;

    const uint16_t cnt = rd16(em.reg_base + 0x08 + bg * 2);
    c.priority = cnt & 3;
    c.bpp8 = (cnt >> 7) & 1;

    const uint32_t char_off = em.has_base_offset ? ((dispcnt >> 24) & 7) << 16 : 0;
    const uint32_t scr_off = em.has_base_offset ? ((dispcnt >> 27) & 7) << 16 : 0;

    c.screen = em.vram_base + scr_off + (((cnt >> 8) & 0x1F) << 11);
    c.chars = em.vram_base + char_off + (((cnt >> 2) & 15) << 14);

    text_size((cnt >> 14) & 3, c.tiles_w, c.tiles_h);
    const unsigned mode = dispcnt & 7;
    const bool plain_affine = (bg == 3 && (mode == 1 || mode == 2)) ||
                              (bg == 2 && (mode == 2 || mode == 4));
    const bool extended = (bg == 3 && mode >= 3 && mode <= 5) ||
                          (bg == 2 && mode == 5);
    c.affine = plain_affine || (extended && !(cnt & 0x80));
    c.map16 = !plain_affine;
    if (c.affine) {
        c.bpp8 = true;
        c.tiles_w = c.tiles_h = 16 << ((cnt >> 14) & 3);
        c.wrap = (cnt & 0x2000) != 0;
        const uint32_t affine_regs = em.reg_base + 0x20 + (bg - 2) * 16;
        c.pa = (int16_t)rd16(affine_regs);
        c.pb = (int16_t)rd16(affine_regs + 2);
        c.pc = (int16_t)rd16(affine_regs + 4);
        c.pd = (int16_t)rd16(affine_regs + 6);
        c.ref_x = (int32_t)(rd32(affine_regs + 8) << 4) >> 4;
        c.ref_y = (int32_t)(rd32(affine_regs + 12) << 4) >> 4;
    }
    c.palette = em.pltt_base;
    // The sub-engine's extended BG palette occupies VRAM H in LCDC space.
    // The game's GXS uploader writes this same memory before mapping H back.
    c.extended_palette = em.reg_base == 0x04001000 && (dispcnt & (1u << 30)) &&
                         c.bpp8 && !plain_affine;
    if (c.extended_palette) {
        const int slot = bg < 2 && (cnt & 0x2000) ? bg + 2 : bg;
        c.palette = 0x06898000 + slot * 0x2000;
    }

    // BGxHOFS/BGxVOFS are write-only 9-bit scroll registers, 4 bytes per BG.
    c.hofs = rd16(em.reg_base + 0x10 + bg * 4) & 0x1FF;
    c.vofs = rd16(em.reg_base + 0x12 + bg * 4) & 0x1FF;
    return c;
}

// One text-mode screen entry: tile 0-9, hflip 10, vflip 11, palette 12-15.
inline uint32_t screen_entry_addr(const BgConfig &c, int tx, int ty) {
    // 512-wide/tall maps are stored as consecutive 32x32 blocks of 2KB.
    const int bx = tx >> 5, by = ty >> 5;
    const int blocks_w = c.tiles_w >> 5;
    const int block = by * blocks_w + bx;
    return c.screen + block * 0x800 + (((ty & 31) * 32 + (tx & 31)) * 2);
}

bool sample_bg_tiles(const BgConfig &c,int px,int py,uint32_t &out) {
    const uint32_t entry = c.affine ? c.screen + ((py >> 3) * c.tiles_w + (px >> 3)) * (c.map16 ? 2 : 1)
                                    : screen_entry_addr(c, px >> 3, py >> 3);
    const uint16_t se = c.map16 || !c.affine ? rd16(entry) :
        *reinterpret_cast<volatile uint8_t *>(entry);
    const int tile = se & 0x3FF;
    int fx = px & 7, fy = py & 7;
    if (se & 0x400) fx = 7 - fx;
    if (se & 0x800) fy = 7 - fy;

    uint32_t index;
    if (c.bpp8) {
        index = *reinterpret_cast<volatile uint8_t *>(c.chars + tile * 64 + fy * 8 + fx);
        if (index == 0) return false;
        if (c.extended_palette) index += ((se >> 12) & 15) * 256;
    } else {
        const uint8_t pair =
            *reinterpret_cast<volatile uint8_t *>(c.chars + tile * 32 + fy * 4 + (fx >> 1));
        index = (fx & 1) ? (pair >> 4) : (pair & 0xF);
        if (index == 0) return false;
        index += ((se >> 12) & 0xF) * 16;
    }
    out = bgr555(rd16(c.palette + index * 2));
    return true;
}

// Returns false where the background is transparent at this pixel.
bool sample_bg(const EngineMap &, const BgConfig &c, int x, int y, uint32_t &out) {
    int px, py;
    if (c.affine) {
        px = (c.ref_x + c.pa * x + c.pb * y) >> 8;
        py = (c.ref_y + c.pc * x + c.pd * y) >> 8;
        if (!c.wrap && (px < 0 || py < 0 || px >= c.tiles_w * 8 || py >= c.tiles_h * 8))
            return false;
        px &= c.tiles_w * 8 - 1;
        py &= c.tiles_h * 8 - 1;
    } else {
        px = (x + c.hofs) & (c.tiles_w * 8 - 1);
        py = (y + c.vofs) & (c.tiles_h * 8 - 1);
    }
    return sample_bg_tiles(c,px,py,out);
}

struct MinimapAtlas {
    uint32_t content_revision=0,screen=0,chars=0,palette=0;
    int side=0;
    uint64_t key=0;
    int fitted_scale=0;
} minimap_atlas;
struct MinimapPack {
    uint32_t epoch=0;
    uint64_t key=0;
    int width=0,height=0;
    std::vector<uint32_t> pixels;
} minimap_pack;
uint32_t minimap_content_revision=0;

// Window controls are latched per visible line because HBlank handlers can
// change WIN0H/WIN1H between lines (Wanted's expanding iris does this).
struct WindowState {
    uint32_t control;
    uint16_t h[2], v[2], inside, outside;
};
WindowState window_lines[2][SCREEN_H];
bool window_line_valid[SCREEN_H]{};
uint64_t window_frame = ~uint64_t(0);
const Framebuffer *last_bg_frame[2]{};
uint8_t last_bg_mask[2]{0x0f,0x0f};

WindowState read_windows(Engine eng) {
    const uint32_t base=kEngines[eng].reg_base;
    return {rd32(base), {rd16(base+0x40),rd16(base+0x42)},
            {rd16(base+0x44),rd16(base+0x46)},rd16(base+0x48),rd16(base+0x4a)};
}
WindowState windows_at(Engine eng,int y) {
    return window_frame==rt_frame() && window_line_valid[y]
        ? window_lines[eng][y] : read_windows(eng);
}
bool window_contains(uint16_t range,int coordinate) {
    const int start=range>>8, end=range&255;
    return start<=end ? coordinate>=start && coordinate<end
                      : coordinate>=start || coordinate<end;
}
uint8_t window_mask(const WindowState &w,int x,int y,bool object_window) {
    if(!(w.control&0xe000)) return 0x3f;
    for(int i=0;i<2;++i)
        if((w.control&(0x2000u<<i)) && window_contains(w.h[i],x) &&
           window_contains(w.v[i],y)) return (w.inside>>(8*i))&0x3f;
    if((w.control&0x9000)==0x9000 && object_window) return (w.outside>>8)&0x3f;
    return w.outside&0x3f;
}
struct ObjPlane {
    uint32_t color[SCREEN_H][SCREEN_W];
    uint8_t priority[SCREEN_H][SCREEN_W];
    // Zero denotes a normal OBJ, one a semi-transparent OBJ, and 2..16
    // the bitmap OBJ's per-object alpha coefficient.
    uint8_t bitmap_alpha[SCREEN_H][SCREEN_W];
    bool window[SCREEN_H][SCREEN_W];
};
void raster_objects(Engine eng,ObjPlane &out);

}  // namespace

void ppu_begin_window_frame() {
    window_frame=rt_frame();
    std::memset(window_line_valid,0,sizeof(window_line_valid));
}
void ppu_capture_window_line(int y) {
    if(y<0 || y>=SCREEN_H) return;
    window_lines[0][y]=read_windows(ENGINE_A);
    window_lines[1][y]=read_windows(ENGINE_B);
    window_line_valid[y]=true;
}

uint8_t ppu_backgrounds_above_3d() {
    const uint32_t control=rd32(0x04000000);
    if((control & 0x00010108u)!=0x00010108u) return 0;
    if((control & 0x80u) || ((control>>16)&3u)!=1) return 0;
    const unsigned priority=rd16(0x04000008)&3;
    uint8_t mask=0;
    for(unsigned bg=1;bg<4;++bg)
        if((control & (1u<<(8+bg))) && (rd16(0x04000008+bg*2)&3)<priority)
            mask|=static_cast<uint8_t>(1u<<bg);
    return mask;
}

bool ppu_geometry_active() {
    const uint32_t control=rd32(0x04000000);
    return !(control&0x80u) && ((control>>16)&3u)==1 &&
           (control&0x108u)==0x108u;
}

void ppu_scanout(Engine eng, Framebuffer &fb, bool transparent_backdrop,
                 uint8_t background_mask,uint8_t *visible_bg3,bool fog_rear_plane) {
    if(visible_bg3)std::fill_n(visible_bg3,SCREEN_W*SCREEN_H,0);
    const EngineMap &em = kEngines[eng];
    const uint32_t dispcnt = rd32(em.reg_base);

    // Display mode 0 is "display off" -- the DS shows white, not black.
    const unsigned disp_mode = (dispcnt >> 16) & 3;
    const bool forced_blank = (dispcnt >> 7) & 1;
    if (disp_mode == 0 || forced_blank) {
        const uint32_t blank = transparent_backdrop ? 0x00000000u : 0xFFFFFFFFu;
        for (int y = 0; y < SCREEN_H; ++y)
            for (int x = 0; x < SCREEN_W; ++x) fb.px[y][x] = blank;
        return;
    }

    // The opaque 3D rear-plane belongs to BG0, ahead of lower-priority
    // backgrounds and the palette backdrop. It is not palette entry zero.
    // Keep transparent clears unchanged; translucent/bitmap rear-planes need
    // their own 3D compositing support rather than an opaque replacement.
    const uint32_t clear = eng == ENGINE_A ? rd32(0x04000350) : 0;
    const bool opaque_rear_plane = eng == ENGINE_A && disp_mode == 1 &&
        (dispcnt & 0x108u) == 0x108u && (background_mask & 1u) &&
        !(rd16(0x04000060) & (1u << 14)) && ((clear >> 16) & 31u) == 31u;
    uint32_t rear_color = bgr555(static_cast<uint16_t>(clear));
    // GPU geometry is drawn over this scanout. The software geometry pass
    // applies fog itself, so only pre-fog the rear plane for GPU scanout.
    const uint32_t fog_control=fog_rear_plane && opaque_rear_plane ? rd16(0x04000060) : 0;
    if((clear&0x8000u) && (fog_control&0xc0u)==0x80u) {
        uint8_t table[32];
        for(unsigned i=0;i<32;++i)table[i]=*reinterpret_cast<volatile uint8_t *>(0x04000360+i);
        const float density=fog_density(float(rd16(0x04000354)&0x7fffu),
            rd16(0x0400035c)&0x7fffu,(fog_control>>8)&15u,table);
        rear_color=fog_rgb(rear_color,bgr555(rd16(0x04000358)),density);
    }
    const unsigned rear_priority = rd16(em.reg_base + 8) & 3u;
    const unsigned rear_scroll = rd16(em.reg_base + 0x10) & 511u;
    BgConfig bgs[4];
    for (int i = 0; i < 4; ++i) {
        bgs[i] = read_bg(em, i, dispcnt);
        bgs[i].enabled = bgs[i].enabled && (background_mask & (1u << i));
        // Main BG0 selects the geometry engine when DISPCNT bit 3 is set.
        // Its tile VRAM is then unrelated data, not a second 2D background.
        if (eng == ENGINE_A && i == 0 && (dispcnt & (1u << 3)))
            bgs[i].enabled = false;
    }
    if (eng == ENGINE_B && std::getenv("SM64DS_PC_TRACE")) {
        static uint32_t last_mode = ~0u;
        static uint16_t last_map = 0xffff;
        const uint16_t map_cnt = rd16(em.reg_base + 0x0e);
        if (dispcnt != last_mode || map_cnt != last_map) {
            std::fprintf(stderr,
                "[map screen] DISPCNT=%08x BG3CNT=%04x matrix=%d,%d,%d,%d origin=%08x,%08x screen=%08x chars=%08x\n",
                dispcnt, map_cnt,
                (int16_t)rd16(em.reg_base + 0x30), (int16_t)rd16(em.reg_base + 0x32),
                (int16_t)rd16(em.reg_base + 0x34), (int16_t)rd16(em.reg_base + 0x36),
                rd32(em.reg_base + 0x38), rd32(em.reg_base + 0x3c),
                bgs[3].screen, bgs[3].chars);
            last_mode = dispcnt;
            last_map = map_cnt;
            for (int bg = 0; bg < 4; ++bg)
                std::fprintf(stderr, "[map layer] bg=%d enabled=%d priority=%d cnt=%04x screen=%08x chars=%08x entry0=%04x\n",
                    bg, bgs[bg].enabled, bgs[bg].priority, rd16(em.reg_base+8+bg*2),
                    bgs[bg].screen, bgs[bg].chars, bgs[bg].enabled ? rd16(bgs[bg].screen) : 0);
        }
    }
#if defined(_WIN32)
    if (eng == ENGINE_A) {
        static uint32_t last_dispcnt = ~0u;
        static uint16_t last_bg0cnt = 0xffffu;
        const char *trace = std::getenv("SM64DS_PC_TRACE");
        const uint16_t bg0cnt = rd16(em.reg_base + 0x08);
        if (trace && trace[0] && trace[0] != '0' &&
            (dispcnt != last_dispcnt || bg0cnt != last_bg0cnt)) {
            const BgConfig &c = bgs[0];
            if(c.enabled) {
            std::fprintf(stderr,
                "[sm64ds] PPU BG0 enabled=%d DISPCNT=%08x CNT=%04x screen=%08x chars=%08x bpp8=%d size=%dx%d map00=%04x map-row3=%04x,%04x,%04x,%04x,%04x,%04x,%04x,%04x tile31=%02x,%02x,%02x,%02x,%02x,%02x,%02x,%02x tileff=%02x,%02x,%02x,%02x,%02x,%02x,%02x,%02x pal=%04x,%04x,%04x,%04x,%04x,%04x,%04x,%04x,%04x,%04x,%04x,%04x,%04x,%04x,%04x\n",
                c.enabled, dispcnt, bg0cnt, c.screen, c.chars,
                c.bpp8, c.tiles_w, c.tiles_h,
                rd16(screen_entry_addr(c, 0, 0)),
                rd16(screen_entry_addr(c, 0, 3)), rd16(screen_entry_addr(c, 1, 3)),
                rd16(screen_entry_addr(c, 2, 3)), rd16(screen_entry_addr(c, 3, 3)),
                rd16(screen_entry_addr(c, 4, 3)), rd16(screen_entry_addr(c, 5, 3)),
                rd16(screen_entry_addr(c, 6, 3)), rd16(screen_entry_addr(c, 7, 3)),
                *reinterpret_cast<volatile uint8_t *>(c.chars + 0x31 * 32),
                *reinterpret_cast<volatile uint8_t *>(c.chars + 0x31 * 32 + 1),
                *reinterpret_cast<volatile uint8_t *>(c.chars + 0x31 * 32 + 2),
                *reinterpret_cast<volatile uint8_t *>(c.chars + 0x31 * 32 + 3),
                *reinterpret_cast<volatile uint8_t *>(c.chars + 0x31 * 32 + 4),
                *reinterpret_cast<volatile uint8_t *>(c.chars + 0x31 * 32 + 5),
                *reinterpret_cast<volatile uint8_t *>(c.chars + 0x31 * 32 + 6),
                *reinterpret_cast<volatile uint8_t *>(c.chars + 0x31 * 32 + 7),
                *reinterpret_cast<volatile uint8_t *>(c.chars + 0xFF * 32),
                *reinterpret_cast<volatile uint8_t *>(c.chars + 0xFF * 32 + 1),
                *reinterpret_cast<volatile uint8_t *>(c.chars + 0xFF * 32 + 2),
                *reinterpret_cast<volatile uint8_t *>(c.chars + 0xFF * 32 + 3),
                *reinterpret_cast<volatile uint8_t *>(c.chars + 0xFF * 32 + 4),
                *reinterpret_cast<volatile uint8_t *>(c.chars + 0xFF * 32 + 5),
                *reinterpret_cast<volatile uint8_t *>(c.chars + 0xFF * 32 + 6),
                *reinterpret_cast<volatile uint8_t *>(c.chars + 0xFF * 32 + 7),
                rd16(em.pltt_base + 2), rd16(em.pltt_base + 4),
                rd16(em.pltt_base + 6), rd16(em.pltt_base + 8),
                rd16(em.pltt_base + 10), rd16(em.pltt_base + 12),
                rd16(em.pltt_base + 14), rd16(em.pltt_base + 16),
                rd16(em.pltt_base + 18), rd16(em.pltt_base + 20),
                rd16(em.pltt_base + 22), rd16(em.pltt_base + 24),
                rd16(em.pltt_base + 26), rd16(em.pltt_base + 28),
                rd16(em.pltt_base + 30));
            } else {
                std::fprintf(stderr,"[sm64ds] PPU BG0 disabled DISPCNT=%08x CNT=%04x\n",dispcnt,bg0cnt);
            }
            for (int bg = 1; bg < 4; ++bg) {
                const BgConfig &other = bgs[bg];
                std::fprintf(stderr,
                    "[sm64ds] PPU BG%d enabled=%d CNT=%04x screen=%08x chars=%08x map00=%04x\n",
                    bg, other.enabled, rd16(em.reg_base + 0x08 + bg * 2),
                    other.screen, other.chars,
                    other.enabled ? rd16(screen_entry_addr(other, 0, 0)) : 0);
            }
            if (c.enabled && c.screen == 0x0600F800u && c.tiles_w == 32) {
                for (int row = 0; row < 24; ++row) {
                    std::fprintf(stderr, "[sm64ds] PPU title row %02d: ", row);
                    for (int col = 0; col < 32; ++col) {
                        const unsigned tile = rd16(screen_entry_addr(c, col, row)) & 0x3ff;
                        const char ch = tile == 0xff ? ' '
                            : tile >= 32 && tile < 127 ? static_cast<char>(tile) : '#';
                        std::fputc(ch, stderr);
                    }
                    std::fputc('\n', stderr);
                }
            }
            std::fflush(stderr);
            last_dispcnt = dispcnt;
            last_bg0cnt = bg0cnt;
        }
    }
#endif

    // Evaluate only enabled layers, front to back. A transparent texel
    // falls through to the next layer; BG number breaks priority ties.
    int ordered[4], layer_count=0;
    for(int priority=0;priority<4;++priority)
        for(int bg=0;bg<4;++bg)
            if((bgs[bg].enabled && bgs[bg].priority==priority) ||
               (bg==0 && opaque_rear_plane && rear_priority==unsigned(priority)))
                ordered[layer_count++]=bg;
    const bool has_obj_window=layer_count && (dispcnt&0x9000)==0x9000;
    ObjPlane objects;
    if(has_obj_window)raster_objects(eng,objects);
    last_bg_frame[eng]=&fb;
    last_bg_mask[eng]=background_mask;
    const uint32_t backdrop = bgr555(rd16(em.pltt_base));
    const uint32_t uncovered = transparent_backdrop ? (backdrop & 0x00FFFFFFu) : backdrop;
    const uint16_t blend_control=rd16(em.reg_base+0x50);
    const bool alpha_blend=(blend_control&0xc0u)==0x40u;
    const uint16_t coefficients=rd16(em.reg_base+0x52);
    const unsigned eva=std::min(16u,unsigned(coefficients&31u));
    const unsigned evb=std::min(16u,unsigned((coefficients>>8)&31u));

    for(int y=0;y<SCREEN_H;++y) {
        if(!layer_count) {
            std::fill_n(fb.px[y],SCREEN_W,uncovered);
            continue;
        }
        const auto windows=windows_at(eng,y);
        for(int x=0;x<SCREEN_W;++x) {
            const auto visible=window_mask(windows,x,y,has_obj_window && objects.window[y][x]);
            uint32_t color=uncovered;
            int first=-1;
            bool blend_first=false;
            for(int i=0;i<layer_count;++i) {
                const int bg=ordered[i];
                if(!(visible&(1u<<bg)))continue;
                uint32_t pixel;
                if(bg==0 && opaque_rear_plane) {
                    if(((x+rear_scroll)&511u)>=SCREEN_W)continue;
                    pixel=rear_color;
                } else if(!sample_bg(em,bgs[bg],x,y,pixel)) {
                    continue;
                }
                if(first<0) {
                    color=pixel;
                    first=bg;
                    if(visible_bg3)visible_bg3[y*SCREEN_W+x]=bg==3;
                    blend_first=alpha_blend && (visible&0x20u) && (blend_control&(1u<<bg));
                    if(!blend_first)break;
                    continue;
                }
                // Only the next visible background can supply the second target.
                if(blend_control&(1u<<(8+bg)))color=blend_rgb555(color,pixel,eva,evb);
                blend_first=false;
                break;
            }
            if(blend_first && !transparent_backdrop && (blend_control&(1u<<13)))
                color=blend_rgb555(color,backdrop,eva,evb);
            fb.px[y][x]=color;
        }
    }
    if (eng == ENGINE_B && (dispcnt & 7) == 3) {
        static bool sub_layers_captured = false;
        const char *prefix = std::getenv("SM64DS_PC_SUB_LAYERS");
        const char *after_text = std::getenv("SM64DS_PC_SUB_LAYERS_AFTER");
        const uint64_t after = after_text && after_text[0]
            ? std::strtoull(after_text, nullptr, 10) : 0;
        if (!sub_layers_captured && prefix && prefix[0] && rt_frame() >= after) {
            Framebuffer layer;
            for (int bg = 0; bg < 4; ++bg) {
                for (int y = 0; y < SCREEN_H; ++y)
                    for (int x = 0; x < SCREEN_W; ++x) {
                        uint32_t pixel = backdrop;
                        if (bgs[bg].enabled) sample_bg(em, bgs[bg], x, y, pixel);
                        layer.px[y][x] = pixel;
                    }
                char path[1024];
                std::snprintf(path, sizeof(path), "%s-bg%d.bmp", prefix, bg);
                ppu_write_bmp(path, layer);
            }
            Framebuffer coverage;
            for (int y = 0; y < SCREEN_H; ++y)
                for (int x = 0; x < SCREEN_W; ++x)
                    coverage.px[y][x] = (fb.px[y][x] >> 24)
                        ? 0xFFFFFFFFu : 0xFF000000u;
            char coverage_path[1024];
            std::snprintf(coverage_path, sizeof(coverage_path), "%s-coverage.bmp", prefix);
            ppu_write_bmp(coverage_path, coverage);
            sub_layers_captured = true;
        }
    }
}

// --- OBJ layer --------------------------------------------------------------
// GBATEK "LCD OBJ": 128 OAM entries per engine; tiles in the engine's OBJ
// VRAM region, palette at pltt+0x200. Sizes come from the shape/size table.
// Affine params sit in the filler word of entries group*4+0..3 (pa,pb,pc,pd).
namespace {
void raster_objects(Engine eng, ObjPlane &out) {
    std::memset(&out,0,sizeof(out));
    static const int kSizes[3][4][2] = {
        {{8, 8}, {16, 16}, {32, 32}, {64, 64}},    // square
        {{16, 8}, {32, 8}, {32, 16}, {64, 32}},    // wide
        {{8, 16}, {8, 32}, {16, 32}, {32, 64}},    // tall
    };
    const uint32_t oam_base = eng == ENGINE_A ? 0x07000000u : 0x07000400u;
    const uint32_t obj_vram = eng == ENGINE_A ? 0x06400000u : 0x06600000u;
    const uint32_t obj_pltt = kEngines[eng].pltt_base + 0x200u;
    // DISPCNT bit 4: OBJ 1D mapping; bits 20-21: tile-index boundary shift.
    const uint32_t dispcnt = rd32(kEngines[eng].reg_base);
    if(!(dispcnt & (1u<<12))) return;
    // Sub OBJ extended palettes live in VRAM I (LCDC 068a0000).
    // GX::SetBankForSubOBJExtPltt selects I with VRAMCNT_I=83 and bit31.
    const bool sub_obj_extended = eng == ENGINE_B && (dispcnt & (1u << 31)) &&
        ((*reinterpret_cast<volatile uint8_t *>(0x04000249u) & 0x87u) == 0x83u);
    const bool mapping_1d = (dispcnt & (1u << 4)) != 0;
    const uint32_t boundary = 32u << ((dispcnt >> 20) & 3);
    unsigned onscreen_objects = 0;
    unsigned drawn_pixels = 0;
    unsigned bitmap_objects = 0, bitmap_pixels = 0;
    uint32_t oam_signature = 2166136261u;
    for (unsigned byte = 0; byte < 0x400; ++byte) {
        oam_signature = (oam_signature ^ *reinterpret_cast<volatile uint8_t *>(oam_base + byte)) * 16777619u;
    }

    for (int i = 127; i >= 0; --i) {           // low index on top: draw high first
        const uint16_t a0 = rd16(oam_base + i * 8u);
        const uint16_t a1 = rd16(oam_base + i * 8u + 2);
        const uint16_t a2 = rd16(oam_base + i * 8u + 4);
        const bool affine = a0 & 0x100;
        if (!affine && (a0 & 0x200)) continue;             // disabled
        const unsigned mode=(a0>>10)&3;
        const unsigned bitmap_alpha=mode==3 ? ((a2>>12)&15u) : 0;
        const unsigned bitmap_mapping=(dispcnt>>5)&3u;
        if(mode==3 && (!bitmap_alpha || bitmap_mapping==3))continue;
        const bool is_window=mode==2;
        if(is_window && !(dispcnt&0x8000)) continue;
        const unsigned priority=(a2>>10)&3;
        const int shape = (a0 >> 14) & 3;
        if (shape == 3) continue;
        const int size = (a1 >> 14) & 3;
        const int w = kSizes[shape][size][0], h = kSizes[shape][size][1];
        const bool dbl = affine && (a0 & 0x200);
        const int bw = dbl ? w * 2 : w, bh = dbl ? h * 2 : h;
        int x = a1 & 0x1FF, y = a0 & 0xFF;
        if (x >= 256) x -= 512;
        if (y >= 192 && y >= 256 - bh) y -= 256;
        if (x < SCREEN_W && x + bw > 0 && y < SCREEN_H && y + bh > 0) {
            ++onscreen_objects;
            if(mode==3)++bitmap_objects;
        }
        const bool c256 = a0 & 0x2000;
        const bool hflip = !affine && (a1 & 0x1000);
        const bool vflip = !affine && (a1 & 0x2000);
        const uint32_t tile = a2 & 0x3FF;
        const uint32_t pal = (a2 >> 12) & 0xF;

        int pa = 256, pb = 0, pc = 0, pd = 256;
        if (affine) {
            const int grp = (a1 >> 9) & 0x1F;
            pa = (int16_t)rd16(oam_base + (grp * 4 + 0) * 8u + 6);
            pb = (int16_t)rd16(oam_base + (grp * 4 + 1) * 8u + 6);
            pc = (int16_t)rd16(oam_base + (grp * 4 + 2) * 8u + 6);
            pd = (int16_t)rd16(oam_base + (grp * 4 + 3) * 8u + 6);
        }

        for (int sy = 0; sy < bh; ++sy) {
            const int py = y + sy;
            if (py < 0 || py >= SCREEN_H) continue;
            for (int sx = 0; sx < bw; ++sx) {
                const int px = x + sx;
                if (px < 0 || px >= SCREEN_W) continue;
                // texel coordinate: affine maps through the matrix around the
                // box center; plain is direct with optional flips.
                int tx, ty;
                if (affine) {
                    const int cx = sx - bw / 2, cy = sy - bh / 2;
                    tx = ((pa * cx + pb * cy) >> 8) + w / 2;
                    ty = ((pc * cx + pd * cy) >> 8) + h / 2;
                    if (tx < 0 || tx >= w || ty < 0 || ty >= h) continue;
                } else {
                    tx = hflip ? w - 1 - sx : sx;
                    ty = vflip ? h - 1 - sy : sy;
                }
                if(mode==3) {
                    uint32_t address, stride;
                    if(bitmap_mapping==2) {
                        address=tile << (7+((dispcnt>>22)&1u));
                        stride=unsigned(w)*2;
                    } else {
                        const uint32_t low_mask=bitmap_mapping==1 ? 31u : 15u;
                        address=((tile&low_mask)<<4)+((tile&~low_mask)<<7);
                        stride=bitmap_mapping==1 ? 512u : 256u;
                    }
                    const uint32_t mask=eng==ENGINE_A ? 0x3ffffu : 0x1ffffu;
                    const uint16_t pixel=rd16(obj_vram+((address+unsigned(ty)*stride+unsigned(tx)*2)&mask));
                    if(!(pixel&0x8000u))continue;
                    if(!out.color[py][px] || priority<=out.priority[py][px]) {
                        out.color[py][px]=bgr555(pixel);
                        out.priority[py][px]=static_cast<uint8_t>(priority);
                        out.bitmap_alpha[py][px]=static_cast<uint8_t>(bitmap_alpha+1);
                        ++drawn_pixels;
                        ++bitmap_pixels;
                    }
                    continue;
                }
                const int tcol = tx >> 3, trow = ty >> 3;
                const int fx = tx & 7, fy = ty & 7;
                // 1D mapping: tiles of one sprite are consecutive.
                const int tiles_per_row = w / 8;
                const uint32_t tno = trow * tiles_per_row + tcol;
                const uint32_t tile_bytes = c256 ? 64u : 32u;
                uint32_t index;
                if (c256) {
                    const uint32_t addr = mapping_1d
                        ? obj_vram + tile * boundary + tno * tile_bytes + fy * 8u + fx
                        : obj_vram + (tile >> 5) * 1024u + (tile & 31u) * 32u
                            + trow * 1024u + tcol * tile_bytes + fy * 8u + fx;
                    index = *reinterpret_cast<volatile uint8_t *>(addr);
                    if (!index) continue;
                    if(is_window) out.window[py][px]=true;
                    else if(!out.color[py][px] || priority<=out.priority[py][px]) {
                        const uint32_t palette_base = sub_obj_extended
                            ? 0x068a0000u + pal * 512u : obj_pltt;
                        out.color[py][px]=bgr555(rd16(palette_base+index*2u));
                        out.priority[py][px]=static_cast<uint8_t>(priority);
                        out.bitmap_alpha[py][px]=mode==1 ? 1 : 0;
                        ++drawn_pixels;
                    }
                } else {
                    const uint32_t addr = mapping_1d
                        ? obj_vram + tile * boundary + tno * tile_bytes + fy * 4u + fx / 2
                        : obj_vram + (tile >> 5) * 1024u + (tile & 31u) * 32u
                            + trow * 1024u + tcol * tile_bytes + fy * 4u + fx / 2;
                    const uint8_t b = *reinterpret_cast<volatile uint8_t *>(addr);
                    index = (fx & 1) ? (b >> 4) : (b & 0xF);
                    if (!index) continue;
                    if(is_window) out.window[py][px]=true;
                    else if(!out.color[py][px] || priority<=out.priority[py][px]) {
                        out.color[py][px]=bgr555(rd16(obj_pltt+(pal*16u+index)*2u));
                        out.priority[py][px]=static_cast<uint8_t>(priority);
                        out.bitmap_alpha[py][px]=mode==1 ? 1 : 0;
                        ++drawn_pixels;
                    }
                }
            }
        }
    }

#if defined(_WIN32)
    // Optional diagnostics for locating scenes that actually use bitmap OBJ.
    if(const char *trace=std::getenv("CODEX_BITMAP_OBJ_TRACE");
       trace && trace[0] && trace[0]!='0') {
        static uint64_t scans[2]{};
        static bool seen_bitmap[2]{};
        const auto scan=++scans[eng];
        if((bitmap_objects && !seen_bitmap[eng]) || scan%300==0) {
            std::fprintf(stderr,"[bitmap OBJ] engine=%u scan=%llu objects=%u pixels=%u\n",
                unsigned(eng),static_cast<unsigned long long>(scan),bitmap_objects,bitmap_pixels);
        }
        seen_bitmap[eng]|=bitmap_objects!=0;
    }
    if (eng == ENGINE_B) {
        static uint64_t scans = 0;
        ++scans;
        const char *trace = std::getenv("SM64DS_PC_TRACE_OAM");
        if (trace && trace[0] && trace[0] != '0' && scans % 300 == 0) {
            int first = -1;
            for (int i = 0; i < 128; ++i) {
                const uint16_t a0 = rd16(oam_base + i * 8u);
                if ((a0 & 0x200u) == 0 && ((a0 >> 14) & 3u) != 3u) {
                    first = i;
                    break;
                }
            }
            const uint16_t a0 = first >= 0 ? rd16(oam_base + first * 8u) : 0;
            const uint16_t a1 = first >= 0 ? rd16(oam_base + first * 8u + 2) : 0;
            const uint16_t a2 = first >= 0 ? rd16(oam_base + first * 8u + 4) : 0;
            const uint32_t tile_base = obj_vram + (a2 & 0x3ffu) * boundary;
            const uint32_t selected_palette = obj_pltt + ((a2 >> 12) & 0xfu) * 32u;
            std::fprintf(stderr,
                "[sub OBJ detail] scan=%llu index=%d attr=%04x,%04x,%04x boundary=%u dispcnt=%08x tile=%08x bytes=%02x,%02x,%02x,%02x,%02x,%02x,%02x,%02x pal10=%04x,%04x,%04x,%04x,%04x,%04x,%04x,%04x,%04x,%04x,%04x,%04x,%04x,%04x,%04x,%04x\n",
                static_cast<unsigned long long>(scans), first, a0, a1, a2, boundary,
                dispcnt, tile_base,
                *reinterpret_cast<volatile uint8_t *>(tile_base + 0),
                *reinterpret_cast<volatile uint8_t *>(tile_base + 1),
                *reinterpret_cast<volatile uint8_t *>(tile_base + 2),
                *reinterpret_cast<volatile uint8_t *>(tile_base + 3),
                *reinterpret_cast<volatile uint8_t *>(tile_base + 4),
                *reinterpret_cast<volatile uint8_t *>(tile_base + 5),
                *reinterpret_cast<volatile uint8_t *>(tile_base + 6),
                *reinterpret_cast<volatile uint8_t *>(tile_base + 7),
                rd16(selected_palette), rd16(selected_palette + 2),
                rd16(selected_palette + 4), rd16(selected_palette + 6),
                rd16(selected_palette + 8), rd16(selected_palette + 10),
                rd16(selected_palette + 12), rd16(selected_palette + 14),
                rd16(selected_palette + 16), rd16(selected_palette + 18),
                rd16(selected_palette + 20), rd16(selected_palette + 22),
                rd16(selected_palette + 24), rd16(selected_palette + 26),
                rd16(selected_palette + 28), rd16(selected_palette + 30));
            std::fflush(stderr);
        }
        if (trace && trace[0] && trace[0] != '0' && scans % 300 == 0) {
            std::fprintf(stderr,
                "[sub OBJ] scan=%llu signature=%08x onscreen_objects=%u drawn_pixels=%u first_attr=%04x,%04x,%04x\n",
                static_cast<unsigned long long>(scans), oam_signature,
                onscreen_objects, drawn_pixels,
                rd16(oam_base), rd16(oam_base + 2), rd16(oam_base + 4));
            std::fflush(stderr);
        }
    }
#endif
}

} // namespace

void ppu_scanout_obj(Engine eng,Framebuffer &fb,uint8_t *visible_bg3,
                     Framebuffer *visible_objects, unsigned max_priority) {
    ObjPlane objects;
    raster_objects(eng,objects);
    if(visible_objects)std::memset(visible_objects,0,sizeof(*visible_objects));
    const EngineMap &em=kEngines[eng];
    const uint32_t control=rd32(em.reg_base);
    const uint8_t backgrounds=last_bg_frame[eng]==&fb ? last_bg_mask[eng] : 0x0f;
    BgConfig bgs[4];
    for(int i=0;i<4;++i) {
        bgs[i]=read_bg(em,i,control);
        bgs[i].enabled=bgs[i].enabled && (backgrounds&(1u<<i)) &&
            !(eng==ENGINE_A && i==0 && (control&8));
    }
    for(int y=0;y<SCREEN_H;++y) {
        const WindowState windows=windows_at(eng,y);
        for(int x=0;x<SCREEN_W;++x) {
            if(!objects.color[y][x] || objects.priority[y][x]>max_priority) continue;
            const uint8_t layers=window_mask(windows,x,y,objects.window[y][x]);
            if(!(layers&0x10)) continue;
            bool covered=false;
            for(int bg=0;bg<4;++bg) {
                uint32_t ignored;
                // OBJ wins equal-priority BG ties. Transparent BG texels do not occlude.
                if((layers&(1u<<bg)) && bgs[bg].enabled &&
                   bgs[bg].priority<objects.priority[y][x] &&
                   sample_bg(em,bgs[bg],x,y,ignored)) { covered=true;break; }
            }
            if(!covered) {
                uint32_t color=objects.color[y][x];
                const unsigned alpha=objects.bitmap_alpha[y][x];
                if(alpha && alpha<16) {
                    // Only the nearest visible background can be the second
                    // target. An unselected layer must block layers behind it.
                    int nearest=-1, priority=4;
                    for(int bg=0;bg<4;++bg) {
                        uint32_t ignored;
                        if((layers&(1u<<bg)) && bgs[bg].enabled &&
                           bgs[bg].priority<priority && sample_bg(em,bgs[bg],x,y,ignored)) {
                            nearest=bg;priority=bgs[bg].priority;
                        }
                    }
                    const uint16_t blend_control=rd16(em.reg_base+0x50);
                    const unsigned target=nearest<0 ? 13u : 8u+unsigned(nearest);
                    if(blend_control&(1u<<target)) {
                        const uint16_t coefficients=rd16(em.reg_base+0x52);
                        const unsigned eva=alpha==1 ? std::min(16u,unsigned(coefficients&31u)) : alpha;
                        const unsigned evb=alpha==1 ? std::min(16u,unsigned((coefficients>>8)&31u)) : 16-alpha;
                        color=blend_rgb555(color,fb.px[y][x],eva,evb);
                    }
                }
                fb.px[y][x]=color;
                if(visible_objects)visible_objects->px[y][x]=color;
                if(visible_bg3)visible_bg3[y*SCREEN_W+x]=0;
            }
        }
    }
}

void ppu_minimap_content_changed() {
    ++minimap_content_revision;
    minimap_pack={};
}

static BgConfig minimap_background() {
    const auto &engine=kEngines[ENGINE_B];
    const uint32_t display=rd32(engine.reg_base);
    const auto bg=read_bg(engine,3,display);
    if(!bg.enabled || !bg.affine || !bg.map16 || !bg.bpp8 ||
       (bg.tiles_w!=16 && bg.tiles_w!=32) || (display&0x30080)!=0x10000)return {};
    return bg;
}

static void refresh_minimap_atlas(const BgConfig &bg) {
    const int side=bg.tiles_w*8;
    if(minimap_atlas.content_revision!=minimap_content_revision || minimap_atlas.screen!=bg.screen ||
       minimap_atlas.chars!=bg.chars || minimap_atlas.palette!=bg.palette || minimap_atlas.side!=side) {
        std::vector<uint32_t> original(size_t(side)*side,0);
        int radius_squared=0;
        for(int y=0;y<side;++y)for(int x=0;x<side;++x) {
            if(!sample_bg_tiles(bg,x,y,original[size_t(y)*side+x]))continue;
            const int dx=std::max(std::abs(x-side/2),std::abs(x+1-side/2));
            const int dy=std::max(std::abs(y-side/2),std::abs(y+1-side/2));
            radius_squared=std::max(radius_squared,dx*dx+dy*dy);
        }
        constexpr int safe_height=SCREEN_H-16;
        const int scale=int(std::ceil(std::sqrt(double(radius_squared))*8192/safe_height));
        const auto key=texture_pixels_key(original.data(),side,side);
        minimap_atlas={minimap_content_revision,bg.screen,bg.chars,bg.palette,side,key,scale};
        if(const char *trace=std::getenv("SM64DS_PC_MINIMAP_PACK_TRACE");trace && trace[0]=='1')
            std::fprintf(stderr,"[minimap pack] key=%016llx size=%dx%d screen=%08x revision=%u fit_scale=%d\n",
                static_cast<unsigned long long>(key),side,side,bg.screen,minimap_content_revision,scale);
    }
}

int ppu_minimap_fit_scale(int map_side,int inverse_scale) {
    const auto bg=minimap_background();
    if(!bg.enabled || bg.tiles_w*8!=map_side)
        return minimap_rotation_fit_scale(map_side,inverse_scale);
    refresh_minimap_atlas(bg);
    return std::max(inverse_scale,minimap_atlas.fitted_scale);
}

PpuMinimapView ppu_minimap_view() {
    const char *trace=std::getenv("SM64DS_PC_MINIMAP_PACK_TRACE");
    if(!texture_minimap_pack_available() && !(trace && trace[0]=='1'))return {};
    const auto bg=minimap_background();
    if(!bg.enabled)return {};
    refresh_minimap_atlas(bg);
    const int side=bg.tiles_w*8;
    return {minimap_atlas.key,side,bg.pa,bg.pb,bg.pc,bg.pd,bg.ref_x,bg.ref_y,bg.wrap};
}

bool ppu_minimap_pack_ready(const PpuMinimapView &view,bool enabled) {
    const auto epoch=texture_replacement_epoch();
    if(minimap_pack.epoch!=epoch || minimap_pack.key!=view.key)
        minimap_pack={epoch,0,0,0,{}};
    if(!enabled || !view.key)return false;
    if(minimap_pack.key==view.key)return !minimap_pack.pixels.empty();
    minimap_pack.key=view.key;
    if(!texture_load_replacement_pixels(view.key,TextureReplacementRoute::MinimapSupir,
        minimap_pack.pixels,minimap_pack.width,minimap_pack.height))return false;
    if(minimap_pack.width<view.side || minimap_pack.height!=minimap_pack.width) {
        minimap_pack.pixels.clear();
        return false;
    }
    return true;
}

void ppu_minimap_pack_draw(const PpuMinimapView &view,const uint32_t *original,const uint8_t *visible_bg3,
                           unsigned width,unsigned height,std::vector<uint32_t> &out) {
    const auto &image=minimap_pack;
    if(!original || !visible_bg3 || !width || !height || image.pixels.empty() || image.key!=view.key || !view.side){
        out.clear();
        return;
    }
    const float u=float(SCREEN_W)/width,v=float(SCREEN_H)/height;
    const float scale=float(image.width)/view.side/256.0f;
    out.resize(size_t(width)*height);
    for(unsigned y=0;y<height;++y) {
        const float sy=(y+0.5f)*v;
        const size_t row=std::min(unsigned(sy),unsigned(SCREEN_H-1))*SCREEN_W;
        const float ref_x=(view.ref_x+view.pb*sy)*scale;
        const float ref_y=(view.ref_y+view.pd*sy)*scale;
        for(unsigned x=0;x<width;++x) {
            const float sx=(x+0.5f)*u;
            const size_t source=row+std::min(unsigned(sx),unsigned(SCREEN_W-1));
            const uint32_t color=original[source];
            auto &pixel=out[size_t(y)*width+x];
            pixel=color;
            if(!visible_bg3[source] || !(color>>24))continue;
            int tx=int(std::floor(ref_x+view.pa*sx*scale)),ty=int(std::floor(ref_y+view.pc*sx*scale));
            if(view.wrap) {
                tx=((tx%image.width)+image.width)%image.width;
                ty=((ty%image.height)+image.height)%image.height;
            } else {
                tx=std::clamp(tx,0,image.width-1);
                ty=std::clamp(ty,0,image.height-1);
            }
            const uint32_t replacement=image.pixels[size_t(ty)*image.width+tx];
            const uint32_t alpha=replacement>>24;
            if(alpha==255)pixel=(color&0xff000000u)|(replacement&0xffffffu);
            else if(alpha) {
                pixel=color&0xff000000u;
                for(unsigned shift=0;shift<24;shift+=8) {
                    const unsigned a=(color>>shift)&255,b=(replacement>>shift)&255;
                    pixel|=((a*(255-alpha)+b*alpha+127)/255)<<shift;
                }
            }
        }
    }
}

bool ppu_write_bmp(const char *path, const Framebuffer &fb) {
    std::FILE *f = std::fopen(path, "wb");
    if (!f) return false;

    const uint32_t stride = SCREEN_W * 3;
    const uint32_t pad = (4 - (stride & 3)) & 3;
    const uint32_t img = (stride + pad) * SCREEN_H;
    const uint32_t off = 54;

    uint8_t hdr[54] = {};
    hdr[0] = 'B'; hdr[1] = 'M';
    const uint32_t total = off + img;
    std::memcpy(hdr + 2, &total, 4);
    std::memcpy(hdr + 10, &off, 4);
    const uint32_t dib = 40;
    std::memcpy(hdr + 14, &dib, 4);
    const int32_t w = SCREEN_W, h = SCREEN_H;
    std::memcpy(hdr + 18, &w, 4);
    std::memcpy(hdr + 22, &h, 4);
    const uint16_t planes = 1, bpp = 24;
    std::memcpy(hdr + 26, &planes, 2);
    std::memcpy(hdr + 28, &bpp, 2);
    std::memcpy(hdr + 34, &img, 4);
    std::fwrite(hdr, 1, sizeof hdr, f);

    const uint8_t zero[3] = {0, 0, 0};
    for (int y = SCREEN_H - 1; y >= 0; --y) {          // BMP rows run bottom-up
        for (int x = 0; x < SCREEN_W; ++x) {
            const uint32_t c = fb.px[y][x];
            const uint8_t bgr[3] = {static_cast<uint8_t>(c), static_cast<uint8_t>(c >> 8),
                                    static_cast<uint8_t>(c >> 16)};
            std::fwrite(bgr, 1, 3, f);
        }
        if (pad) std::fwrite(zero, 1, pad, f);
    }
    std::fclose(f);
    return true;
}

}  // namespace ntr
