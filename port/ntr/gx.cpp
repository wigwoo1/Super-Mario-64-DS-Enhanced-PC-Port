// DS geometry engine: command decode, matrix stacks, vertex assembly, raster.
//
// Command encoding and parameter counts from GBATEK. Fixed-point inputs are 4.12
// (fx32); the transform runs in float, which is what any host renderer would do
// and is not a fidelity question for geometry this size.

#include "ntr/gx.h"
#include "ntr/fog.h"

#include "ntr/texture.h"
#include "ntr/texture_assets.h"
#include "ntr/rt.h"
#include "ntr/mmio.h"
#include <set>

#include <cmath>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <tuple>
#include <vector>
#if defined(_WIN32)
#include <DirectXMath.h>
#endif

namespace ntr {
namespace {

constexpr float FX12 = 1.0f / 4096.0f;

// --- matrices ---------------------------------------------------------------
// DS matrices are row-vector convention: v' = v * M, translation in row 3.
struct Mat {
    float m[16];
    static Mat identity() {
        Mat r{};
        r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
        return r;
    }
};

Mat mul(const Mat &a, const Mat &b) {
    Mat r{};
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) {
            float s = 0;
            for (int k = 0; k < 4; ++k) s += a.m[i * 4 + k] * b.m[k * 4 + j];
            r.m[i * 4 + j] = s;
        }
    return r;
}

struct Vec4 { float x, y, z, w; };

Vec4 mul(const Vec4 &v, const Mat &m) {
    return {v.x * m.m[0] + v.y * m.m[4] + v.z * m.m[8] + v.w * m.m[12],
            v.x * m.m[1] + v.y * m.m[5] + v.z * m.m[9] + v.w * m.m[13],
            v.x * m.m[2] + v.y * m.m[6] + v.z * m.m[10] + v.w * m.m[14],
            v.x * m.m[3] + v.y * m.m[7] + v.z * m.m[11] + v.w * m.m[15]};
}

// --- engine state -----------------------------------------------------------
enum MtxMode { MTX_PROJ = 0, MTX_POS = 1, MTX_POSVEC = 2, MTX_TEX = 3 };

struct State {
    int mode = MTX_POS;
    Mat proj = Mat::identity();
    Mat pos = Mat::identity();
    Mat vec = Mat::identity();
    Mat tex = Mat::identity();

    Mat proj_stack[2];
    Mat pos_stack[32];
    Mat vec_stack[32];
    int proj_sp = 0, pos_sp = 0;

    uint32_t color = 0xFFFFFFFFu;
    unsigned toon_red=31;
    uint32_t pending_attributes = 0x001F1080u;
    uint32_t attributes = 0x001F1080u;
    float u = 0, v = 0;                 // current TEXCOORD, in texels
    float raw_u = 0, raw_v = 0;
    unsigned texture_transform = 0;
    const uint32_t *tex_rgba = nullptr; // bound texture (Mat tex above is the
    int tw = 0, th = 0;                 // texture *matrix* -- different thing)
    float texture_u_scale = 1, texture_v_scale = 1;
    uint8_t texture_address=3;
    TexturePixelsInfo pixels_info;
    TextureReplacementRef replacement;
    int prim = -1;                 // BEGIN_VTXS type, -1 when not inside a primitive
    int16_t vx = 0, vy = 0, vz = 0;
    std::vector<GxVertex> strip;   // vertices accumulated in the current primitive
    int strip_parity = 0;

    int vp_x = 0, vp_y = 0, vp_w = SCREEN_W, vp_h = SCREEN_H;

    // Lighting state. diffuse/ambient/specular/emission are 0..1 per channel.
    float diffuse[3] = {1, 1, 1}, ambient[3] = {0, 0, 0};
    float emission[3] = {0, 0, 0};
    struct Light { float dx, dy, dz; float r, g, b; } lights[4] = {};
    uint32_t light_mask = 0;

    std::vector<GxTriangle> tris;
    std::vector<GxTriangle> presented_tris;
    GxMotionKey motion_key{};
    std::map<std::pair<uintptr_t,uintptr_t>,uint32_t> motion_draws;
    std::vector<uint64_t> motion_strip;
    std::vector<GxMotionTriangle> motion_pending,motion_presented,motion_previous;
    bool has_presented_frame = false;
    bool presented_w_buffer = false, next_w_buffer = false;
    GxCameraFrame pending_camera,presented_camera,previous_camera;
    Mat camera_projection{};
    uint64_t frame_serial=0;
};

State g;
int g_store_count;
void prune_vram_cache();

uint32_t bgr555_to_argb(uint16_t c) {
    const uint32_t r = c & 0x1F, gg = (c >> 5) & 0x1F, b = (c >> 10) & 0x1F;
    return 0xFF000000u | ((r << 3 | r >> 2) << 16) | ((gg << 3 | gg >> 2) << 8)
           | (b << 3 | b >> 2);
}

Mat &current_pos() { return g.pos; }

bool temporal_motion=false;
bool track_model_motion() {
    static const bool enabled=[] {
        const char *automation=std::getenv("SM64DS_PC_AUTOMATION_ONLY");
        const char *capture=std::getenv("SM64DS_PC_FSR_SCENE_CAPTURE");
        const char *helper=std::getenv("SM64DS_PC_FSR_HELPER");
        return automation && *automation=='1' && ((capture && *capture) || (helper && *helper));
    }();
    return temporal_motion || enabled;
}

void clear_primitive() {
    g.strip.clear();
    if(track_model_motion())g.motion_strip.clear();
}

// Project a model-space vertex all the way to screen space.
GxVertex project(int16_t x, int16_t y, int16_t z) {
    const Vec4 v{x * FX12, y * FX12, z * FX12, 1.0f};
    const Vec4 c = mul(mul(v, current_pos()), g.proj);

    GxVertex out{};
    out.w = c.w;
    out.clip_x = c.x;
    out.clip_y = c.y;
    out.clip_z = c.z;
    const float iw = (std::fabs(c.w) > 1e-6f) ? 1.0f / c.w : 0.0f;
    // DS screen y runs bottom-up; the framebuffer is top-down.
    out.x = (c.x * iw + 1.0f) * 0.5f * g.vp_w + g.vp_x;
    out.y = (1.0f - (c.y * iw + 1.0f) * 0.5f) * g.vp_h + g.vp_y;
    out.z = (c.z * iw + 1.0f) * 0.5f;
    float u=g.u, tv=g.v;
    if(g.texture_transform==3) {
        // Vertex generation uses the untransformed VTX coordinate. Translation
        // comes from TEXCOORD, not the fourth row of the texture matrix.
        u=g.raw_u+std::floor((v.x*g.tex.m[0]+v.y*g.tex.m[4]+v.z*g.tex.m[8]))/16.0f;
        tv=g.raw_v+std::floor((v.x*g.tex.m[1]+v.y*g.tex.m[5]+v.z*g.tex.m[9]))/16.0f;
    }
    out.u = u * g.texture_u_scale;
    out.v = tv * g.texture_v_scale;
    out.color = g.color;
    out.toon_intensity=g.toon_red?float(g.toon_red*16+15):0;
    return out;
}

void emit_tri(const GxVertex &a, const GxVertex &b, const GxVertex &c) {
    GxTriangle t{};
    t.v[0] = a; t.v[1] = b; t.v[2] = c;
    t.tex = g.tex_rgba; t.tw = g.tw; t.th = g.th;
    t.pixels_info=g.pixels_info;
    t.replacement=g.replacement;
    t.texture_address=g.texture_address;
    t.attributes = g.attributes;
    // Decal mode substitutes texture RGB for material lighting. With its
    // colors disabled, modulate white instead so the vertex lighting remains.
    if(texture_quality()==TextureQuality::None && ((t.attributes>>4)&3)==1)
        t.attributes&=~0x30u;
    t.viewport_x = g.vp_x; t.viewport_y = g.vp_y;
    t.viewport_w = g.vp_w; t.viewport_h = g.vp_h;
    t.perspective = std::fabs(g.proj.m[11])>1e-6f && std::fabs(g.proj.m[15])<1e-6f;
    t.camera_space=t.perspective && g.pending_camera.owner &&
        std::memcmp(g.camera_projection.m,g.proj.m,sizeof(g.proj.m))==0;
    g.tris.push_back(t);
    if(track_model_motion() && g.motion_key.instance) {
        GxMotionTriangle sidecar{};
        sidecar.key=g.motion_key;
        ++g.motion_key.primitive;
        if(t.camera_space && g.motion_strip.size()==g.strip.size()) {
            sidecar.triangle_index=g.tris.size()-1;
            sidecar.viewport={t.viewport_x,t.viewport_y,t.viewport_w,t.viewport_h};
            const GxVertex *vertices[]={&a,&b,&c};
            for(unsigned i=0;i<3;++i) {
                const auto &v=*vertices[i];
                sidecar.local_vertices[i]=g.motion_strip[size_t(vertices[i]-g.strip.data())];
                sidecar.clip[i]={v.clip_x,v.clip_y,v.clip_z,v.w};
            }
            g.motion_pending.push_back(sidecar);
        }
    }
}

// Assemble according to the active BEGIN_VTXS primitive type.
void push_vertex(const GxVertex &v) {
    g.strip.push_back(v);
    const size_t n = g.strip.size();
    switch (g.prim) {
        case 0:                                        // separate triangles
            if (n == 3) { emit_tri(g.strip[0], g.strip[1], g.strip[2]); clear_primitive(); }
            break;
        case 1:                                        // separate quads
            if (n == 4) {
                emit_tri(g.strip[0], g.strip[1], g.strip[2]);
                emit_tri(g.strip[0], g.strip[2], g.strip[3]);
                clear_primitive();
            }
            break;
        case 2:                                        // triangle strip
            if (n >= 3) {
                const GxVertex &p0 = g.strip[n - 3], &p1 = g.strip[n - 2], &p2 = g.strip[n - 1];
                if ((n - 3) & 1) emit_tri(p1, p0, p2);  // alternate winding
                else emit_tri(p0, p1, p2);
            }
            break;
        case 3:                                        // quad strip
            if (n >= 4 && (n % 2) == 0) {
                const GxVertex &p0 = g.strip[n - 4], &p1 = g.strip[n - 3];
                const GxVertex &p2 = g.strip[n - 2], &p3 = g.strip[n - 1];
                emit_tri(p0, p1, p3);
                emit_tri(p0, p3, p2);
            }
            break;
        default: break;
    }
}

void vertex(int16_t x, int16_t y, int16_t z) {
    g.vx = x; g.vy = y; g.vz = z;
    if(g.prim>=0) {
        if(track_model_motion())
            g.motion_strip.push_back(uint64_t(uint16_t(x)) | (uint64_t(uint16_t(y))<<16) |
                                     (uint64_t(uint16_t(z))<<32));
        push_vertex(project(x,y,z));
    }
}

// --- command execution ------------------------------------------------------
void load_mtx(Mat &dst, const uint32_t *p, int n) {
    Mat m = Mat::identity();
    if (n == 16) {
        for (int i = 0; i < 16; ++i) m.m[i] = static_cast<int32_t>(p[i]) * FX12;
    } else {  // 4x3: three rows of 3 plus a translation row
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 3; ++c) m.m[r * 4 + c] = static_cast<int32_t>(p[r * 3 + c]) * FX12;
        m.m[3] = m.m[7] = m.m[11] = 0.0f;
        m.m[15] = 1.0f;
    }
    dst = m;
}

Mat mat_3x3(const uint32_t *p) {
    Mat m = Mat::identity();
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c) m.m[r * 4 + c] = static_cast<int32_t>(p[r * 3 + c]) * FX12;
    return m;
}

void exec(uint8_t cmd, const uint32_t *p, int np) {
    (void)np;
    switch (cmd) {
        case 0x00: break;                                        // NOP
        case 0x10: g.mode = p[0] & 3; break;                     // MTX_MODE
        case 0x11:                                               // MTX_PUSH
            if (g.mode == MTX_PROJ) { if (g.proj_sp < 1) g.proj_stack[g.proj_sp++] = g.proj; }
            else if (g.pos_sp < 31) { g.pos_stack[g.pos_sp] = g.pos; g.vec_stack[g.pos_sp] = g.vec; ++g.pos_sp; }
            break;
        case 0x12: {                                             // MTX_POP
            int n = static_cast<int32_t>(p[0] << 26) >> 26;      // signed 6-bit
            if (g.mode == MTX_PROJ) { if (g.proj_sp > 0) g.proj = g.proj_stack[--g.proj_sp]; }
            else { g.pos_sp -= n; if (g.pos_sp < 0) g.pos_sp = 0;
                   if (g.pos_sp < 31) { g.pos = g.pos_stack[g.pos_sp]; g.vec = g.vec_stack[g.pos_sp]; } }
            break;
        }
        case 0x13: {                                             // MTX_STORE
            ++g_store_count;
            const int i = p[0] & 31;
            if (g.mode == MTX_PROJ) g.proj_stack[0] = g.proj;
            else { g.pos_stack[i] = g.pos; g.vec_stack[i] = g.vec; }
            break;
        }
        case 0x14: {                                             // MTX_RESTORE
            const int i = p[0] & 31;
            if (g.mode == MTX_PROJ) g.proj = g.proj_stack[0];
            else { g.pos = g.pos_stack[i]; g.vec = g.vec_stack[i]; }
            break;
        }
        case 0x15:                                               // MTX_IDENTITY
            if (g.mode == MTX_PROJ) g.proj = Mat::identity();
            else if (g.mode == MTX_TEX) g.tex = Mat::identity();
            else { g.pos = Mat::identity(); if (g.mode == MTX_POSVEC) g.vec = Mat::identity(); }
            break;
        case 0x16: case 0x17: {                                  // MTX_LOAD_4x4 / 4x3
            Mat m; load_mtx(m, p, cmd == 0x16 ? 16 : 12);
            if (g.mode == MTX_PROJ) g.proj = m;
            else if (g.mode == MTX_TEX) g.tex = m;
            else { g.pos = m; if (g.mode == MTX_POSVEC) g.vec = m; }
            break;
        }
        case 0x18: case 0x19: case 0x1A: {                       // MTX_MULT_4x4 / 4x3 / 3x3
            Mat m;
            if (cmd == 0x1A) m = mat_3x3(p);
            else load_mtx(m, p, cmd == 0x18 ? 16 : 12);
            if (g.mode == MTX_PROJ) g.proj = mul(m, g.proj);
            else if (g.mode == MTX_TEX) g.tex = mul(m, g.tex);
            else { g.pos = mul(m, g.pos); if (g.mode == MTX_POSVEC) g.vec = mul(m, g.vec); }
            break;
        }
        case 0x1B: {                                             // MTX_SCALE
            Mat m = Mat::identity();
            m.m[0] = static_cast<int32_t>(p[0]) * FX12;
            m.m[5] = static_cast<int32_t>(p[1]) * FX12;
            m.m[10] = static_cast<int32_t>(p[2]) * FX12;
            if (g.mode == MTX_PROJ) g.proj = mul(m, g.proj);
            else if (g.mode == MTX_TEX) g.tex = mul(m, g.tex);
            else g.pos = mul(m, g.pos);
            break;
        }
        case 0x1C: {                                             // MTX_TRANS
            Mat m = Mat::identity();
            m.m[12] = static_cast<int32_t>(p[0]) * FX12;
            m.m[13] = static_cast<int32_t>(p[1]) * FX12;
            m.m[14] = static_cast<int32_t>(p[2]) * FX12;
            if (g.mode == MTX_PROJ) g.proj = mul(m, g.proj);
            else if (g.mode == MTX_TEX) g.tex = mul(m, g.tex);
            else { g.pos = mul(m, g.pos); if (g.mode == MTX_POSVEC) g.vec = mul(m, g.vec); }
            break;
        }
        case 0x20: g.toon_red=p[0]&31; g.color = bgr555_to_argb(static_cast<uint16_t>(p[0] & 0x7FFF)); break;
        case 0x21: {                                             // NORMAL
            // 3 x 10-bit signed, 1.9 fixed point.
            auto n10 = [](uint32_t v) {
                return (static_cast<int32_t>(v << 22) >> 22) / 512.0f;
            };
            float nx = n10(p[0] & 0x3FF);
            float ny = n10((p[0] >> 10) & 0x3FF);
            float nz = n10((p[0] >> 20) & 0x3FF);

            if(g.texture_transform==2) {
                // NORMAL updates texture coordinates before the lighting
                // normal is transformed/normalized by the directional matrix.
                g.u=g.raw_u+std::floor(nx*g.tex.m[0]+ny*g.tex.m[4]+nz*g.tex.m[8])/16.0f;
                g.v=g.raw_v+std::floor(nx*g.tex.m[1]+ny*g.tex.m[5]+nz*g.tex.m[9])/16.0f;
            }

            // Normals are transformed by the directional matrix, not position.
            const Mat &v = g.vec;
            const float tx = nx * v.m[0] + ny * v.m[4] + nz * v.m[8];
            const float ty = nx * v.m[1] + ny * v.m[5] + nz * v.m[9];
            const float tz = nx * v.m[2] + ny * v.m[6] + nz * v.m[10];
            const float len = std::sqrt(tx * tx + ty * ty + tz * tz);
            nx = len > 1e-6f ? tx / len : 0;
            ny = len > 1e-6f ? ty / len : 0;
            nz = len > 1e-6f ? tz / len : 1;

            float c[3] = {g.emission[0], g.emission[1], g.emission[2]};
            for (int i = 0; i < 4; ++i) {
                if (!((g.light_mask >> i) & 1)) continue;
                const State::Light &L = g.lights[i];
                // GBATEK: diffuse level is max(0, -dot(light_vector, normal)).
                float d = -(L.dx * nx + L.dy * ny + L.dz * nz);
                if (d < 0) d = 0;
                const float lc[3] = {L.r, L.g, L.b};
                for (int k = 0; k < 3; ++k)
                    c[k] += g.diffuse[k] * lc[k] * d + g.ambient[k] * lc[k];
            }
            auto ch = [](float f) {
                const int i = static_cast<int>(f * 255.0f + 0.5f);
                return static_cast<uint32_t>(i < 0 ? 0 : (i > 255 ? 255 : i));
            };
            g.toon_red=static_cast<unsigned>(std::max(0,std::min(31,int(c[0]*31))));
            g.color = 0xFF000000u | (ch(c[0]) << 16) | (ch(c[1]) << 8) | ch(c[2]);
            break;
        }
        case 0x22:                                               // TEXCOORD (1.4 fx)
            g.raw_u = static_cast<int16_t>(p[0] & 0xFFFF) / 16.0f;
            g.raw_v = static_cast<int16_t>(p[0] >> 16) / 16.0f;
            g.u=g.raw_u;g.v=g.raw_v;
            if(g.texture_transform==1) {
                // DS mode1 latches the matrix result on TEXCOORD. Both implicit
                // input components are 1/16, including the translation weight.
                g.u=std::floor((g.raw_u*g.tex.m[0]+g.raw_v*g.tex.m[4]+(g.tex.m[8]+g.tex.m[12])/16.0f)*16.0f)/16.0f;
                g.v=std::floor((g.raw_u*g.tex.m[1]+g.raw_v*g.tex.m[5]+(g.tex.m[9]+g.tex.m[13])/16.0f)*16.0f)/16.0f;
            }
            break;
        case 0x23:                                               // VTX_16
            vertex(static_cast<int16_t>(p[0] & 0xFFFF), static_cast<int16_t>(p[0] >> 16),
                   static_cast<int16_t>(p[1] & 0xFFFF));
            break;
        case 0x24: {                                             // VTX_10  (s4.6 -> 4.12)
            auto s10 = [](uint32_t v) { return static_cast<int16_t>((static_cast<int32_t>(v << 22) >> 22) << 6); };
            vertex(s10(p[0] & 0x3FF), s10((p[0] >> 10) & 0x3FF), s10((p[0] >> 20) & 0x3FF));
            break;
        }
        case 0x25: vertex(static_cast<int16_t>(p[0] & 0xFFFF), static_cast<int16_t>(p[0] >> 16), g.vz); break;
        case 0x26: vertex(static_cast<int16_t>(p[0] & 0xFFFF), g.vy, static_cast<int16_t>(p[0] >> 16)); break;
        case 0x27: vertex(g.vx, static_cast<int16_t>(p[0] & 0xFFFF), static_cast<int16_t>(p[0] >> 16)); break;
        case 0x28: {                                             // VTX_DIFF
            auto d10 = [](uint32_t v) { return static_cast<int32_t>(v << 22) >> 22; };
            vertex(static_cast<int16_t>(g.vx + d10(p[0] & 0x3FF)),
                   static_cast<int16_t>(g.vy + d10((p[0] >> 10) & 0x3FF)),
                   static_cast<int16_t>(g.vz + d10((p[0] >> 20) & 0x3FF)));
            break;
        }
        case 0x29: g.pending_attributes = p[0]; break;           // POLYGON_ATTR
        case 0x2A: gx_teximage_param(p[0]); break;               // TEXIMAGE_PARAM
        case 0x2B: gx_pltt_base(p[0]); break;                    // PLTT_BASE
        case 0x30: {                                             // DIF_AMB
            auto unpack = [](uint32_t v, float *o) {
                o[0] = (v & 0x1F) / 31.0f;
                o[1] = ((v >> 5) & 0x1F) / 31.0f;
                o[2] = ((v >> 10) & 0x1F) / 31.0f;
            };
            unpack(p[0] & 0x7FFF, g.diffuse);
            unpack((p[0] >> 16) & 0x7FFF, g.ambient);
            // Bit 15 sets the vertex colour to the diffuse colour immediately,
            // which is what an unlit polygon then draws with.
            if ((p[0] >> 15) & 1) {
                g.toon_red=p[0]&31;
                auto ch = [](float f) { return static_cast<uint32_t>(f * 255.0f + 0.5f); };
                g.color = 0xFF000000u | (ch(g.diffuse[0]) << 16)
                          | (ch(g.diffuse[1]) << 8) | ch(g.diffuse[2]);
            }
            break;
        }
        case 0x31: {                                             // SPE_EMI
            g.emission[0] = ((p[0] >> 16) & 0x1F) / 31.0f;
            g.emission[1] = ((p[0] >> 21) & 0x1F) / 31.0f;
            g.emission[2] = ((p[0] >> 26) & 0x1F) / 31.0f;
            break;
        }
        case 0x32: {                                             // LIGHT_VECTOR
            const int i = (p[0] >> 30) & 3;
            auto n10 = [](uint32_t v) {
                return (static_cast<int32_t>(v << 22) >> 22) / 512.0f;
            };
            g.lights[i].dx = n10(p[0] & 0x3FF);
            g.lights[i].dy = n10((p[0] >> 10) & 0x3FF);
            g.lights[i].dz = n10((p[0] >> 20) & 0x3FF);
            break;
        }
        case 0x33: {                                             // LIGHT_COLOR
            const int i = (p[0] >> 30) & 3;
            g.lights[i].r = (p[0] & 0x1F) / 31.0f;
            g.lights[i].g = ((p[0] >> 5) & 0x1F) / 31.0f;
            g.lights[i].b = ((p[0] >> 10) & 0x1F) / 31.0f;
            break;
        }
        case 0x34: break;                                        // SHININESS
        case 0x40:                                               // BEGIN_VTXS
            g.attributes = g.pending_attributes;
            g.light_mask = g.attributes & 0xF;
            g.prim = p[0] & 3;
            clear_primitive();
            g.strip_parity = 0;
            break;
        case 0x41: g.prim = -1; clear_primitive(); break;      // END_VTXS
        case 0x50:                                              // SWAP_BUFFERS
            if (std::getenv("SM64DS_PC_AUTOMATION_ONLY") && std::getenv("SM64DS_PC_MUGEN_TRACE")) {
                static uint32_t previous_control=~0u, previous_color=~0u, previous_offset=~0u;
                static unsigned reports=0;
                const uint32_t control=static_cast<uint32_t>(io_read(0x04000060,2));
                const uint32_t color=static_cast<uint32_t>(io_read(0x04000358,4));
                const uint32_t offset=static_cast<uint32_t>(io_read(0x0400035c,2));
                if ((control!=previous_control || color!=previous_color || offset!=previous_offset) && reports<32) {
                    unsigned fog_polygons=0;
                    for (const auto &tri:g.tris) fog_polygons+=(tri.attributes & 0x8000u)!=0;
                    std::fprintf(stderr,"[native fog registers] control=%04x color=%08x offset=%04x swap=%x fog_polygons=%u total=%zu table0=%02x table31=%02x\n",
                        control,color,offset,unsigned(p[0]),fog_polygons,g.tris.size(),
                        unsigned(io_read(0x04000360,1)),unsigned(io_read(0x0400037f,1)));
                    previous_control=control; previous_color=color; previous_offset=offset; ++reports;
                }
            }
            if (const char *trace = std::getenv("SM64DS_PC_RENDER_TRACE")) {
                static unsigned logged = 0;
                if (trace[0] && trace[0] != '0' && !g.tris.empty() && logged++ < 64) {
                    size_t behind = 0, crossing = 0, outside_depth = 0;
                    float min_w = 1e30f, max_w = -1e30f;
                    for (const auto &triangle : g.tris) {
                        unsigned negative = 0;
                        for (const auto &v : triangle.v) {
                            negative += v.w <= 0;
                            min_w = std::fmin(min_w, v.w);
                            max_w = std::fmax(max_w, v.w);
                            outside_depth += v.z < 0 || v.z > 1;
                        }
                        behind += negative == 3;
                        crossing += negative != 0 && negative != 3;
                    }
                    std::fprintf(stderr,
                        "[render] swap=%u triangles=%zu behind=%zu crossing=%zu outside-depth=%zu w=%g..%g proj=%g,%g,%g,%g,%g\n",
                        logged, g.tris.size(), behind, crossing, outside_depth,
                        min_w, max_w, g.proj.m[0], g.proj.m[5], g.proj.m[10],
                        g.proj.m[11], g.proj.m[14]);
                }
            }
            // Publish this geometry frame and empty the old rendering buffer
            // for the next submission. Keep the completed frame available
            // between simulation ticks (including 120/240 Hz presentation).
            g.presented_tris.swap(g.tris);
            g.tris.clear();
            if(track_model_motion()) {
                g.motion_previous.swap(g.motion_presented);
                g.motion_presented.swap(g.motion_pending);
                g.motion_pending.clear();
                g.motion_draws.clear();
            }
            g.has_presented_frame = true;
            // Swap attributes apply to the geometry submitted after this command.
            g.presented_w_buffer = g.next_w_buffer;
            g.next_w_buffer = (p[0] & 2u) != 0;
            g.previous_camera=g.presented_camera;
            g.presented_camera=g.pending_camera;
            g.presented_camera.serial=++g.frame_serial;
            g.pending_camera={};
            prune_vram_cache();
            break;
        case 0x60:                                               // VIEWPORT
            g.vp_x = p[0] & 0xFF;
            g.vp_y = (p[0] >> 8) & 0xFF;
            g.vp_w = ((p[0] >> 16) & 0xFF) - g.vp_x + 1;
            g.vp_h = ((p[0] >> 24) & 0xFF) - g.vp_y + 1;
            break;
        default: break;
    }
}

// GBATEK parameter counts, indexed by command byte.
int param_count(uint8_t cmd) {
    switch (cmd) {
        case 0x00: case 0x11: case 0x15: case 0x41: return 0;
        case 0x16: case 0x18: return 16;
        case 0x17: case 0x19: return 12;
        case 0x1A: return 9;
        case 0x1B: case 0x1C: case 0x70: return 3;
        case 0x23: case 0x71: return 2;
        case 0x34: return 32;
        default: return 1;
    }
}

// --- packed FIFO state machine ---------------------------------------------
uint8_t g_queue[4];
int g_queued = 0, g_qpos = 0;
uint32_t g_params[32];
int g_have = 0;

void feed(uint32_t word) {
    if (g_queued == 0) {                       // expecting a command word
        for (int i = 0; i < 4; ++i) g_queue[i] = static_cast<uint8_t>(word >> (i * 8));
        g_queued = 4;
        g_qpos = 0;
        g_have = 0;
        // Commands taking no parameters execute immediately.
        while (g_qpos < g_queued && param_count(g_queue[g_qpos]) == 0) {
            exec(g_queue[g_qpos], nullptr, 0);
            ++g_qpos;
        }
        if (g_qpos >= g_queued) g_queued = 0;
        return;
    }
    const uint8_t cmd = g_queue[g_qpos];
    g_params[g_have++] = word;
    if (g_have >= param_count(cmd)) {
        exec(cmd, g_params, g_have);
        g_have = 0;
        ++g_qpos;
        while (g_qpos < g_queued && param_count(g_queue[g_qpos]) == 0) {
            exec(g_queue[g_qpos], nullptr, 0);
            ++g_qpos;
        }
        if (g_qpos >= g_queued) g_queued = 0;
    }
}

// --- direct port writes -----------------------------------------------------
uint8_t g_port_cmd = 0;
uint32_t g_port_params[32];
int g_port_have = 0;

}  // namespace

void gx_stream_note(uint32_t w);
void gx_write_fifo(uint32_t word) { gx_stream_note(word); feed(word); }

void gx_set_matrix_slot(int slot, const float m[16]) {
    if (slot < 0 || slot >= 32) return;
    Mat mm;
    for (int i = 0; i < 16; ++i) mm.m[i] = m[i];
    g.pos_stack[slot] = mm;
    g.vec_stack[slot] = mm;
}

void gx_set_material(uint32_t dif_amb, uint32_t spe_emi) {
    exec(0x30, &dif_amb, 1);
    exec(0x31, &spe_emi, 1);
}

void gx_set_light(int index, float dx, float dy, float dz, uint32_t bgr555) {
    if (index < 0 || index > 3) return;
    const float len = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (len > 1e-6f) { dx /= len; dy /= len; dz /= len; }
    g.lights[index] = {dx, dy, dz,
                       (bgr555 & 0x1F) / 31.0f, ((bgr555 >> 5) & 0x1F) / 31.0f,
                       ((bgr555 >> 10) & 0x1F) / 31.0f};
}

void gx_enable_lights(uint32_t mask) {
    g.pending_attributes = (g.pending_attributes & ~0xFu) | (mask & 0xF);
}

void gx_bind_texture(const uint32_t *rgba, int width, int height, int logical_width, int logical_height,
                     TexturePixelsInfo pixels_info,TextureReplacementRef replacement) {
    g.tex_rgba = rgba;
    g.tw = width;
    g.th = height;
    g.pixels_info=pixels_info;
    g.replacement=replacement;
    g.texture_u_scale=logical_width>0?static_cast<float>(width)/logical_width:1;
    g.texture_v_scale=logical_height>0?static_cast<float>(height)/logical_height:1;
}

// --- VRAM-sourced texturing: the game path ----------------------------------
// The game binds textures by writing TEXIMAGE_PARAM / PLTT_BASE around each
// display list; the texel data was already uploaded through GX::LoadTex into
// the mapped texture-slot window and palettes through GX::LoadTexPltt. On
// hardware the slot addresses come from bank assignment; the port's HAL
// points the game's upload-base globals at these same windows, so a slot
// offset here is a plain host address.
namespace {

constexpr uintptr_t TEX_SLOT_BASE  = 0x06800000u;   // texture slots, mapped
constexpr uintptr_t PLTT_SLOT_BASE = 0x06880000u;   // palette slots, mapped

uint32_t g_teximage, g_plttbase;
using VramTextureKey=std::tuple<uint64_t,TextureRole,TextureQuality,TextureBackend>;
struct CachedTexture {std::vector<uint32_t> pixels;int width=0,height=0;TexturePixelsInfo info;};
std::map<VramTextureKey,CachedTexture> g_vram_tex_cache;
void prune_vram_cache() {
    // Raw pointers in either geometry buffer must survive presentation.
    // Retire obsolete palettes/modes only after no submitted polygon uses them.
    std::set<const uint32_t *> used{g.tex_rgba};
    for(const auto &t:g.tris)used.insert(t.tex);
    for(const auto &t:g.presented_tris)used.insert(t.tex);
    for(auto it=g_vram_tex_cache.begin();it!=g_vram_tex_cache.end();)
        if(!used.count(it->second.pixels.data()))it=g_vram_tex_cache.erase(it);else ++it;
}
void bind_from_vram() {
    g.texture_address=(g_teximage>>16)&15;
    g.texture_transform=g_teximage>>30;
    const uint32_t fmt = (g_teximage >> 26) & 7;
    if (fmt == 0) { gx_bind_texture(nullptr, 0, 0); return; }
    TextureDesc d;
    const uint32_t off=(g_teximage&0xffff)<<3;
    d.width=8<<((g_teximage>>20)&7);d.height=8<<((g_teximage>>23)&7);
    d.format=static_cast<int>(fmt);d.color0_transparent=(g_teximage>>29)&1;
    d.data=reinterpret_cast<const uint8_t *>(TEX_SLOT_BASE+off);d.data_len=0x80000-static_cast<int32_t>(off);
    if(fmt==5) {
        d.index=reinterpret_cast<const uint8_t *>(TEX_SLOT_BASE+0x20000+off/2);
        d.index_len=0x20000-static_cast<int32_t>(off/2);
    }
    const uint32_t pal_off=g_plttbase*(fmt==2?8u:16u);
    if(fmt!=7) {
        if(pal_off>=0x18000) {gx_bind_texture(nullptr,0,0);return;}
        d.pal=reinterpret_cast<const uint8_t *>(PLTT_SLOT_BASE+pal_off);d.pal_len=0x18000-static_cast<int32_t>(pal_off);
    }
    const auto &origin=texture_model_current();d.role=origin.role;
    d.defer_replacement=texture_backend()!=TextureBackend::CpuDecode;
    const uint64_t content=texture_replacement_key(d);
    if(std::getenv("SM64DS_PC_DSMT_DUMP") && (rt_frame()==1180 || rt_frame()==1780)) {
        std::fprintf(stderr,"[menu texture] param=%08x palette=%08x key=%016llx size=%dx%d\n",g_teximage,g_plttbase,(unsigned long long)content,d.width,d.height);
        if(rt_frame()==1780) {
            std::fprintf(stderr,"[menu texture matrix] mode=%u values=",g_teximage>>30);
            for(int i=0;i<16;++i)std::fprintf(stderr,"%s%g",i?",":"",g.tex.m[i]);
            std::fputc('\n',stderr);
        }
    }
    const auto key=std::make_tuple(content,d.role,texture_quality(),texture_backend());
    auto it=g_vram_tex_cache.find(key);
    if(it==g_vram_tex_cache.end()) {
        CachedTexture decoded;decoded.width=d.width;decoded.height=d.height;
        if(!texture_decode(d,decoded.pixels,&decoded.width,&decoded.height)) {gx_bind_texture(nullptr,0,0);return;}
        decoded.info=texture_pixels_info(decoded.pixels.data(),decoded.width,decoded.height);
        it=g_vram_tex_cache.emplace(key,std::move(decoded)).first;
        const char *trace=std::getenv("SM64DS_PC_TEXTURE_OWNERSHIP_TRACE");
        if(trace&&trace[0]&&trace[0]!='0')
            std::fprintf(stderr,"[texture bind] key=%016llx role=%u quality=%u original=%dx%d decoded=%dx%d model=%s consumer=%u\n",
                static_cast<unsigned long long>(content),static_cast<unsigned>(d.role),static_cast<unsigned>(texture_quality()),
                d.width,d.height,it->second.width,it->second.height,origin.path.c_str(),static_cast<unsigned>(texture_consumer_role()));
    }
    TextureReplacementRef replacement;
    replacement.key=content;replacement.role=d.role;
    replacement.eligible=texture_backend()==TextureBackend::NativeGpu && d.role!=TextureRole::Unknown;
    gx_bind_texture(it->second.pixels.data(),it->second.width,it->second.height,d.width,d.height,it->second.info,replacement);
}

}  // namespace

void gx_teximage_param(uint32_t v) { g_teximage = v; bind_from_vram(); }
void gx_pltt_base(uint32_t v) { g_plttbase = v; bind_from_vram(); }
size_t gx_texture_cache_entries() {return g_vram_tex_cache.size();}
uint64_t gx_texture_cache_bytes() {uint64_t bytes=0;for(const auto &entry:g_vram_tex_cache)bytes+=entry.second.pixels.size()*4ull;return bytes;}

// Diagnostic: a running hash of every word entering the engine, so a smoke
// can tell "the game emitted a different stream" from "the decode ignored
// it". Reset returns the previous value.
static uint32_t g_stream_hash = 2166136261u;
void gx_stream_note(uint32_t w) { g_stream_hash = (g_stream_hash ^ w) * 16777619u; }
uint32_t gx_stream_hash_reset()
{
    const uint32_t h = g_stream_hash;
    g_stream_hash = 2166136261u;
    return h;
}

int gx_store_count_reset() { int n = g_store_count; g_store_count = 0; return n; }

uint32_t gx_state_hash()
{
    uint32_t h = 2166136261u;
    const unsigned char *b = reinterpret_cast<const unsigned char *>(&g.pos);
    for (size_t i = 0; i < sizeof(Mat); ++i) h = (h ^ b[i]) * 16777619u;
    b = reinterpret_cast<const unsigned char *>(g.pos_stack);
    for (size_t i = 0; i < sizeof(Mat) * 4; ++i) h = (h ^ b[i]) * 16777619u;
    return h;
}

void gx_write_port(uint32_t addr, uint32_t value) {
    gx_stream_note(addr ^ value);
    const uint8_t cmd = static_cast<uint8_t>((addr - 0x04000400u) >> 2);
    const int need = param_count(cmd);
    if (need <= 1) {
        exec(cmd, &value, 1);
        return;
    }
    // Multi-parameter ports are written repeatedly; accumulate until satisfied.
    if (cmd != g_port_cmd) { g_port_cmd = cmd; g_port_have = 0; }
    if (g_port_have < 32) g_port_params[g_port_have++] = value;
    if (g_port_have >= need) {
        exec(cmd, g_port_params, g_port_have);
        g_port_have = 0;
        g_port_cmd = 0;
    }
}

void gx_reset() {
    g = State{};
    // VRAM-decoded texture cache: uploads can be replaced between scenes
    // (the soak reuses slot offsets per model), so stale entries must go.
    g_vram_tex_cache.clear();
    g_teximage = g_plttbase = 0;
    // The stack slots must start as identity, not zero. Model display lists open
    // with MTX_RESTORE against a slot the *scene* filled in earlier; rendering a
    // model on its own would otherwise load an all-zero matrix and collapse every
    // vertex onto the origin -- geometry decodes fine and nothing draws.
    for (int i = 0; i < 32; ++i) {
        g.pos_stack[i] = Mat::identity();
        g.vec_stack[i] = Mat::identity();
    }
    g.proj_stack[0] = g.proj_stack[1] = Mat::identity();
    g_queued = g_qpos = g_have = 0;
    g_port_cmd = 0; g_port_have = 0;
}

const GxTriangle *gx_polygons(size_t &count) {
    count = g.tris.size();
    return g.tris.empty() ? nullptr : g.tris.data();
}

namespace {
GxVertex interpolate_clip_vertex(const GxVertex &a, const GxVertex &b, float t) {
    GxVertex v{};
    auto lerp = [t](float first, float last) { return first + (last - first) * t; };
    v.clip_x = lerp(a.clip_x, b.clip_x);
    v.clip_y = lerp(a.clip_y, b.clip_y);
    v.clip_z = lerp(a.clip_z, b.clip_z);
    v.w = lerp(a.w, b.w);
    v.u = lerp(a.u, b.u); v.v = lerp(a.v, b.v);
    v.toon_intensity=lerp(a.toon_intensity,b.toon_intensity);
    for (int shift = 0; shift < 32; shift += 8) {
        const float channel = lerp((a.color >> shift) & 255, (b.color >> shift) & 255);
        v.color |= static_cast<uint32_t>(channel + 0.5f) << shift;
    }
    return v;
}

unsigned clip_triangle(const GxTriangle &triangle, std::array<GxVertex, 12> &vertices,
                       std::array<float,3> *source_weights=nullptr) {
    // Far-plane intersections are hidden unless POLYGON_ATTR explicitly allows
    // clipping. All other sides are clipped in homogeneous space before divide.
    if (!(triangle.attributes & (1u << 12)))
        for (const auto &v : triangle.v) if (v.clip_z > v.w) return 0;
    std::array<GxVertex, 12> current{}, next{};
    std::array<std::array<float,3>,12> current_weights, next_weights;
    unsigned count = 3;
    for (unsigned i = 0; i < count; ++i) current[i] = triangle.v[i];
    if(source_weights) {
        for(unsigned i=0;i<3;++i) {
            current_weights[i]={};
            current_weights[i][i]=1;
        }
    }
    auto distance = [](const GxVertex &v, unsigned plane) {
        switch (plane) {
            case 0: return v.w + v.clip_x;
            case 1: return v.w - v.clip_x;
            case 2: return v.w + v.clip_y;
            case 3: return v.w - v.clip_y;
            case 4: return v.w + v.clip_z;
            case 5: return v.w - v.clip_z;
            default: return v.w - 1e-6f; // avoid dividing camera-apex vertices
        }
    };
    for (unsigned plane = 0; plane < 7 && count; ++plane) {
        unsigned written = 0;
        GxVertex previous = current[count - 1];
        float previous_distance = distance(previous, plane);
        for (unsigned i = 0; i < count; ++i) {
            const GxVertex &vertex = current[i];
            const float vertex_distance = distance(vertex, plane);
            if ((previous_distance >= 0) != (vertex_distance >= 0)) {
                if (written == next.size()) return 0;
                const float fraction=previous_distance / (previous_distance - vertex_distance);
                if(source_weights) {
                    const auto &a=current_weights[i?i-1:count-1];
                    const auto &b=current_weights[i];
                    for(unsigned j=0;j<3;++j)next_weights[written][j]=a[j]+(b[j]-a[j])*fraction;
                }
                next[written++] = interpolate_clip_vertex(previous, vertex,fraction);
            }
            if (vertex_distance >= 0) {
                if (written == next.size()) return 0;
                if(source_weights)next_weights[written]=current_weights[i];
                next[written++] = vertex;
            }
            previous = vertex;
            previous_distance = vertex_distance;
        }
        current = next;
        if(source_weights)std::copy_n(next_weights.begin(),written,current_weights.begin());
        count = written;
    }
    for (unsigned i = 0; i < count; ++i) {
        GxVertex &v = current[i];
        const float reciprocal_w = 1.0f / v.w;
        v.x = (v.clip_x * reciprocal_w + 1) * 0.5f * triangle.viewport_w + triangle.viewport_x;
        v.y = (1 - v.clip_y * reciprocal_w) * 0.5f * triangle.viewport_h + triangle.viewport_y;
        v.z = (v.clip_z * reciprocal_w + 1) * 0.5f;
    }
    vertices = current;
    if(source_weights)std::copy_n(current_weights.begin(),count,source_weights);
    return count;
}
}

const GxTriangle *gx_display_polygons(size_t &count) {
    const auto &triangles = g.has_presented_frame ? g.presented_tris : g.tris;
    count = triangles.size();
    return triangles.empty() ? nullptr : triangles.data();
}
GxMotionModelScope::GxMotionModelScope(const void *instance,const void *mesh) {
    if(!track_model_motion())return;
    active_=true;
    previous_=g.motion_key;
    const auto key=std::make_pair(reinterpret_cast<uintptr_t>(instance),reinterpret_cast<uintptr_t>(mesh));
    g.motion_key={key.first,key.second,g.motion_draws[key]++,0};
}
GxMotionModelScope::~GxMotionModelScope() {
    if(active_)g.motion_key=previous_;
}
const GxMotionTriangle *gx_display_motion_triangles(size_t &count) {
    count=g.motion_presented.size();
    return g.motion_presented.data();
}
const GxMotionTriangle *gx_previous_motion_triangles(size_t &count) {
    count=g.motion_previous.size();
    return g.motion_previous.data();
}
void gx_set_temporal_motion(bool active) {
    temporal_motion=active;
    if(active)return;
    g.motion_pending.clear();
    g.motion_presented.clear();
    g.motion_previous.clear();
    g.motion_draws.clear();
    g.motion_strip.clear();
}
void gx_motion_camera(const int32_t *view,const int32_t *eye,uintptr_t owner,unsigned scene) {
    g.pending_camera={};
    if(!view || !eye || !owner || std::fabs(g.proj.m[11])<1e-6f || std::fabs(g.proj.m[15])>1e-6f)
        return;
    Mat camera=Mat::identity();
    for(unsigned row=0;row<4;++row)
        for(unsigned col=0;col<3;++col)camera.m[row*4+col]=view[row*3+col]*FX12;
    const auto transform=mul(camera,g.proj);
    g.camera_projection=g.proj;
    std::copy_n(transform.m,16,g.pending_camera.view_projection.begin());
    const float depth_scale=g.proj.m[10],depth_offset=g.proj.m[14],w_scale=g.proj.m[11];
    g.pending_camera.near_plane=std::fabs(depth_offset/(depth_scale+w_scale));
    g.pending_camera.far_plane=std::fabs(depth_offset/(depth_scale-w_scale));
    g.pending_camera.vertical_fov=2*std::atan(std::fabs(w_scale/g.proj.m[5]));
    for(unsigned i=0;i<3;++i) {
        g.pending_camera.eye[i]=eye[i]*FX12;
        g.pending_camera.forward[i]=-camera.m[i*4+2];
    }
    g.pending_camera.owner=owner;
    g.pending_camera.scene=scene;
    g.pending_camera.tick=rt_frame();
}
GxCameraFrame gx_display_camera() { return g.presented_camera; }

GxCameraPrediction gx_predict_camera(const GxCameraFrame &previous,const GxCameraFrame &current,float tick_age) {
    GxCameraPrediction result;
#if defined(_WIN32)
    if(!current.owner || current.owner!=previous.owner || current.scene!=previous.scene ||
       current.tick<=previous.tick || current.tick-previous.tick>4 || tick_age<=0 || tick_age>4 ||
       current.view_projection==previous.view_projection)return result;
    float distance=0,alignment=0;
    for(unsigned i=0;i<3;++i) {
        const float step=current.eye[i]-previous.eye[i];
        distance+=step*step;
        alignment+=current.forward[i]*previous.forward[i];
    }
    if(distance>64*64 || alignment<0.98f)return result;

    using namespace DirectX;
    XMFLOAT4X4 previous_matrix,current_matrix,delta;
    std::memcpy(previous_matrix.m,previous.view_projection.data(),sizeof(previous_matrix.m));
    std::memcpy(current_matrix.m,current.view_projection.data(),sizeof(current_matrix.m));
    XMVECTOR determinant;
    const auto inverse=XMMatrixInverse(&determinant,XMLoadFloat4x4(&current_matrix));
    const auto det=XMVectorGetX(determinant);
    if(!std::isfinite(det) || std::fabs(det)<1e-8f)return result;
    XMStoreFloat4x4(&delta,XMMatrixMultiply(inverse,XMLoadFloat4x4(&previous_matrix)));
    // Predict only within the next camera interval. The renderer borrows
    // camera motion without advancing the world or adding an input delay.
    result.fraction=std::min(0.95f,tick_age/float(current.tick-previous.tick));
    for(unsigned i=0;i<4;++i)for(unsigned j=0;j<4;++j) {
        const float identity=i==j?1.0f:0.0f;
        result.clip_transform[i*4+j]=identity+result.fraction*(identity-delta.m[i][j]);
    }
#endif
    return result;
}

GxCameraPrediction gx_camera_prediction() {
    const auto frame=rt_frame();
    if(frame<=g.presented_camera.tick || frame-g.presented_camera.tick>5)return {};
    const float age=float(frame-g.presented_camera.tick-1)+rt_presentation_phase();
    return gx_predict_camera(g.previous_camera,g.presented_camera,age);
}

bool gx_apply_camera_prediction(GxTriangle &triangle,const GxCameraPrediction &prediction) {
    if(!triangle.camera_space || prediction.fraction==0)return false;
    Mat transform;
    std::copy_n(prediction.clip_transform.begin(),16,transform.m);
    for(auto &vertex:triangle.v) {
        const auto clip=mul(Vec4{vertex.clip_x,vertex.clip_y,vertex.clip_z,vertex.w},transform);
        vertex.clip_x=clip.x;
        vertex.clip_y=clip.y;
        vertex.clip_z=clip.z;
        vertex.w=clip.w;
    }
    return true;
}

unsigned gx_clip_polygon(const GxTriangle &triangle, GxVertex *out,
                         std::array<float,3> *source_weights) {
    std::array<GxVertex,12> vertices;
    const unsigned count = clip_triangle(triangle,vertices,source_weights);
    for (unsigned i=0;i<count;++i) out[i]=vertices[i];
    return count;
}

GxFogParameters gx_read_fog_parameters() {
    GxFogParameters p;
    p.control=static_cast<uint32_t>(io_read(0x04000060,2));
    p.w_buffer=g.presented_w_buffer?1u:0u;
    if(p.control & 0x80u) {
        p.color=static_cast<uint32_t>(io_read(0x04000358,4));
        p.offset=static_cast<uint32_t>(io_read(0x0400035c,2)) & 0x7fffu;
        for(unsigned i=0;i<32;++i)p.density[i]=static_cast<uint32_t>(io_read(0x04000360+i,1)) & 127u;
    }
    return p;
}
void gx_read_toon_table(uint32_t colors[32],bool &highlight) {
    highlight=(io_read(0x04000060,2)&2)!=0;
    for(unsigned i=0;i<32;++i)colors[i]=bgr555_to_argb(static_cast<uint16_t>(io_read(0x04000380+i*2,2)));
}

static void gx_render_layer(Framebuffer &fb, bool pending) {
    static float depth[SCREEN_H][SCREEN_W], fog_depth[SCREEN_H][SCREEN_W];
    static uint8_t fog_flags[SCREEN_H][SCREEN_W];
    const uint32_t fog_control=static_cast<uint32_t>(io_read(0x04000060,2));
    // Alpha-only fog needs the 3D/2D compositor's alpha channel. Leave it
    // unchanged until that path supports it.
    const bool rgb_fog=(fog_control & 0xc0u)==0x80u;
    const uint32_t fog_color=rgb_fog?static_cast<uint32_t>(io_read(0x04000358,4)):0;
    const uint16_t fog_offset=rgb_fog?static_cast<uint16_t>(io_read(0x0400035c,2)):0;
    uint8_t fog_table[32]{};
    if(rgb_fog) for(unsigned i=0;i<32;++i)
        fog_table[i]=static_cast<uint8_t>(io_read(0x04000360+i,1));
    static uint8_t polygon_id[SCREEN_H][SCREEN_W],shadow_mask[SCREEN_H][SCREEN_W],translucent_id[SCREEN_H][SCREEN_W];
    std::memset(polygon_id,0,sizeof(polygon_id));
    std::memset(shadow_mask,0,sizeof(shadow_mask));
    std::memset(translucent_id,0xff,sizeof(translucent_id));
    for (int y = 0; y < SCREEN_H; ++y)
        for (int x = 0; x < SCREEN_W; ++x) depth[y][x] = 1e30f;
    if(rgb_fog) {
        const uint32_t clear=static_cast<uint32_t>(io_read(0x04000350,4));
        // The opaque rear plane is already present in the input framebuffer.
        // Mark it as drawn so its fog flag is honored even without polygons.
        // Translucent rear planes need separate 3D/2D alpha compositing.
        const bool clear_fog=(clear&0x8000u) && ((clear>>16)&31u)==31u;
        std::memset(fog_flags,clear_fog?3:0,sizeof(fog_flags));
        const float clear_depth=float(io_read(0x04000354,2)&0x7fff);
        for(auto &row:fog_depth) for(auto &value:row) value=clear_depth;
    }

    // Standalone model probes may rasterize before issuing their first swap.
    // Once the real game swaps, display only its last completed frame.
    const auto &triangles = !pending && g.has_presented_frame ? g.presented_tris : g.tris;
    std::map<std::tuple<const uint32_t *,int,int>,bool> alpha_cache;
    bool rendered_shadow=false;
    bool toon_loaded=false,highlight=false;uint32_t toon[32]={};
    for(unsigned pass=0;pass<2;++pass) for (const GxTriangle &source : triangles) {
        const unsigned mode=(source.attributes>>4)&3,id=(source.attributes>>24)&63;
        if(mode==2 && !toon_loaded){gx_read_toon_table(toon,highlight);toon_loaded=true;}
        const unsigned alpha=(source.attributes>>16)&31;
        const bool shadow=mode==3,translucent=alpha>0 && alpha<31;
        bool partial=false;
        if(mode!=1 && source.tex && source.tw>0 && source.th>0) {
            const auto key=std::make_tuple(source.tex,source.tw,source.th);
            auto found=alpha_cache.find(key);
            if(found==alpha_cache.end()) {
                for(int i=0;i<source.tw*source.th;++i)
                    partial|=(source.tex[i]>>24)>0 && (source.tex[i]>>24)<255;
                found=alpha_cache.emplace(key,partial).first;
            }
            partial=found->second;
        }
        if(!pass && (shadow || translucent)) continue;
        if(pass && !shadow && !translucent && !partial) continue;
        if(shadow && !id && rendered_shadow) {
            std::memset(shadow_mask,0,sizeof(shadow_mask));rendered_shadow=false;
        }
        if(shadow && id) rendered_shadow=true;
        std::array<GxVertex, 12> vertices;
        const unsigned count = clip_triangle(source, vertices);
        for (unsigned index = 1; index + 1 < count; ++index) {
        GxTriangle t = source;
        t.v[0] = vertices[0]; t.v[1] = vertices[index]; t.v[2] = vertices[index + 1];
        const GxVertex &a = t.v[0], &b = t.v[1], &c = t.v[2];
        const float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
        if (std::fabs(area) < 1e-6f) continue;

        // POLYGON_ATTR is latched by BEGIN_VTXS. Screen Y is inverted, so
        // front-facing triangles have negative area in framebuffer coordinates.
        if (!(t.attributes & (area < 0 ? (1u << 7) : (1u << 6)))) continue;

        int minx = static_cast<int>(std::floor(std::fmin(a.x, std::fmin(b.x, c.x))));
        int maxx = static_cast<int>(std::ceil(std::fmax(a.x, std::fmax(b.x, c.x))));
        int miny = static_cast<int>(std::floor(std::fmin(a.y, std::fmin(b.y, c.y))));
        int maxy = static_cast<int>(std::ceil(std::fmax(a.y, std::fmax(b.y, c.y))));
        if (minx < 0) minx = 0;
        if (miny < 0) miny = 0;
        if (maxx > SCREEN_W - 1) maxx = SCREEN_W - 1;
        if (maxy > SCREEN_H - 1) maxy = SCREEN_H - 1;

        for (int y = miny; y <= maxy; ++y) {
            for (int x = minx; x <= maxx; ++x) {
                const float px = x + 0.5f, py = y + 0.5f;
                float w0 = ((b.x - a.x) * (py - a.y) - (b.y - a.y) * (px - a.x)) / area;
                float w1 = ((c.x - b.x) * (py - b.y) - (c.y - b.y) * (px - b.x)) / area;
                float w2 = ((a.x - c.x) * (py - c.y) - (a.y - c.y) * (px - c.x)) / area;
                // Accept either winding; back-face culling is a POLYGON_ATTR job.
                if (!((w0 >= 0 && w1 >= 0 && w2 >= 0) || (w0 <= 0 && w1 <= 0 && w2 <= 0)))
                    continue;
                const float l0 = w1, l1 = w2, l2 = w0;   // barycentric for a, b, c
                const float z = l0 * a.z + l1 * b.z + l2 * c.z;
                const bool depth_pass=source.attributes&(1u<<14)?z==depth[y][x]:z<depth[y][x];
                // Depth is written only after the texel passes the alpha test
                // below -- a transparent texel must not occlude what is behind it.
                // Texture interpolation uses reciprocal clip W. Affine UV
                // interpolation stretches textures under the game's camera.
                uint32_t texel = 0xFFFFFFFFu;
                if (t.tex && t.tw > 0 && t.th > 0) {
                    const float reciprocal_w = l0 / a.w + l1 / b.w + l2 / c.w;
                    const float uu = (l0 * a.u / a.w + l1 * b.u / b.w + l2 * c.u / c.w) / reciprocal_w;
                    const float vv = (l0 * a.v / a.w + l1 * b.v / b.w + l2 * c.v / c.w) / reciprocal_w;
                    const auto address=[](float coord,int size,bool repeat,bool flip) {
                        int i=static_cast<int>(std::floor(coord));
                        if(!repeat)return std::max(0,std::min(size-1,i));
                        const int period=flip?2*size:size;
                        i%=period;if(i<0)i+=period;
                        return flip && i>=size?2*size-1-i:i;
                    };
                    const int ui=address(uu,t.tw,t.texture_address&1,t.texture_address&4);
                    const int vi=address(vv,t.th,t.texture_address&2,t.texture_address&8);
                    texel = t.tex[vi * t.tw + ui];
                }
                const unsigned poly_alpha=alpha?alpha:31;
                const unsigned tex_alpha=((texel>>24)*31+127)/255;
                const unsigned pixel_alpha=mode==1?poly_alpha:((tex_alpha+1)*(poly_alpha+1)-1)/32;
                if(!pixel_alpha) continue;
                if(!alpha) {
                    // Wireframe triangles retain only a half-pixel edge band.
                    const float edge0=std::fabs(w0*area)/std::hypot(b.x-a.x,b.y-a.y);
                    const float edge1=std::fabs(w1*area)/std::hypot(c.x-b.x,c.y-b.y);
                    const float edge2=std::fabs(w2*area)/std::hypot(a.x-c.x,a.y-c.y);
                    if(std::fmin(edge0,std::fmin(edge1,edge2))>.5f) continue;
                }
                if(!shadow && ((!pass && pixel_alpha<31) || (pass && pixel_alpha==31))) continue;
                if(shadow) {
                    if(!id) {
                        if(!depth_pass) shadow_mask[y][x]=1;
                        continue; // A mask can never write visible color/depth.
                    }
                    if(polygon_id[y][x]==id) { shadow_mask[y][x]=0;continue; }
                    if(!shadow_mask[y][x] || !depth_pass) continue;
                    shadow_mask[y][x]=0;
                } else if(!depth_pass || (pixel_alpha<31 && translucent_id[y][x]==id)) continue;

                // Round, do not truncate: barycentrics sum to 0.9999 rather than
                // exactly 1, and a truncating cast bands a flat surface 255/254.
                const unsigned intensity=static_cast<unsigned>(std::max(0,std::min(511,int(l0*a.toon_intensity+l1*b.toon_intensity+l2*c.toon_intensity+0.0001f))));
                const float red=(intensity>>3)*(255.0f/63);
                const unsigned toon_index=intensity>>4;
                auto ch = [&](int sh) {
                    const float v = l0 * ((a.color >> sh) & 0xFF)
                                    + l1 * ((b.color >> sh) & 0xFF)
                                    + l2 * ((c.color >> sh) & 0xFF);
                    const float m = ((texel >> sh) & 0xFF) / 255.0f;
                    const float shade=static_cast<float>((toon[toon_index]>>sh)&255);
                    const float result=mode==2?(highlight?red*m+shade:shade*m):
                        mode==1?v*(1-(texel>>24)/255.0f)+((texel>>sh)&255)*(texel>>24)/255.0f:v*m;
                    const int i = static_cast<int>(result + 0.5f);
                    const unsigned color=static_cast<unsigned>(i < 0 ? 0 : (i > 255 ? 255 : i));
                    return pixel_alpha==31?color:
                        (color*(pixel_alpha+1)+((fb.px[y][x]>>sh)&255)*(31-pixel_alpha)+16)/32;
                };
                if(!shadow && (pixel_alpha==31 || (source.attributes&(1u<<11)))) {
                    depth[y][x] = z;
                    if(rgb_fog) {
                        const float reciprocal=l0/a.w+l1/b.w+l2/c.w;
                        fog_depth[y][x]=g.presented_w_buffer && reciprocal>0
                            ? 8.0f/reciprocal : std::clamp(z,0.0f,1.0f)*32767.0f;
                    }
                }
                if(rgb_fog && !shadow) {
                    const uint8_t enabled=(source.attributes & 0x8000u)!=0;
                    // Bit 1 records a drawn pixel, bit 0 its accumulated fog flag.
                    const uint8_t old=fog_flags[y][x];
                    fog_flags[y][x]=2u | (pixel_alpha==31?enabled:(enabled && (old & 1u)));
                }
                if(rgb_fog && shadow) {
                    // A rendered shadow can suppress the receiver's fog flag.
                    // Mask-only and rejected shadow pixels already continued.
                    if(!(source.attributes & 0x8000u)) fog_flags[y][x]&=~uint8_t(1);
                }
                if(!shadow)translucent_id[y][x]=pixel_alpha<31?static_cast<uint8_t>(id):0xff;
                polygon_id[y][x]=static_cast<uint8_t>(id);
                fb.px[y][x] = 0xFF000000u | (ch(16) << 16) | (ch(8) << 8) | ch(0);
            }
        }
        }
    }
    if(rgb_fog) {
        const uint32_t target=bgr555_to_argb(static_cast<uint16_t>(fog_color));
        for(int y=0;y<SCREEN_H;++y) for(int x=0;x<SCREEN_W;++x) {
            if(fog_flags[y][x]!=3) continue;
            const float d=fog_density(fog_depth[y][x],fog_offset,(fog_control>>8)&15,fog_table);
            fb.px[y][x]=fog_rgb(fb.px[y][x],target,d);
        }
    }
}

void gx_render(Framebuffer &fb) { gx_render_layer(fb,false); }
void gx_render_pending(Framebuffer &fb) { gx_render_layer(fb,true); }

}  // namespace ntr
