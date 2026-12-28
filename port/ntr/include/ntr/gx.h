// DS geometry engine.
//
// Unlike the 2D engines, 3D is not readable register state -- it is a *stream*.
// Writing a geometry port or pushing a word into the FIFO at 0x4000400 executes a
// command, and the result exists only as the polygons it emitted. A host layer
// that only mirrors registers renders nothing here, which is why this is the one
// part of the port that cannot be done by mapping memory.
//
// SM64DS drives it both ways, so both are implemented:
//
//     *(volatile u32 *)0x4000400 = 0x1a;      // packed command word
//     Copy36Bytes(m, (int *)0x4000400);       // ...then its 9 parameters
//
//     DMAStartTransfer(ch, src, 0x4000400, 0x84400000 | (len >> 2));   // display list
//
// See notes/assessment.md section 2a and docs/mmio-inventory.md.

#ifndef NTR_GX_H
#define NTR_GX_H

#include <stdint.h>
#include <array>

#include "ntr/ppu.h"
#include "ntr/texture.h"

namespace ntr {

// A vertex after the modelview+projection transform, in screen space.
struct GxVertex {
    float x, y, z, w;      // x/y in pixels, z in [0,1] after divide
    float u, v;            // texel coordinates (DS TEXCOORD is 1.4 fixed point)
    uint32_t color;        // 0xAARRGGBB
    float clip_x, clip_y, clip_z; // homogeneous coordinates before division
    float toon_intensity=511; // DS red: 5-bit lighting expanded to 9-bit interpolation.
    float toon_reserved=0; // Keep deterministic alignment in triangle snapshots.
};

// The bound texture travels with the triangle. Material state is set by the
// game's C code around each display list, not inside it, so a triangle's
// texture is whatever was bound when it was assembled.
struct GxTriangle {
    GxVertex v[3];
    const uint32_t *tex;   // decoded RGBA, or null for untextured
    int tw, th;
    uint32_t attributes;
    int viewport_x, viewport_y, viewport_w, viewport_h;
    bool perspective;      // native aspect correction; orthographic UI stays unchanged
    TexturePixelsInfo pixels_info;
    TextureReplacementRef replacement;
    uint8_t texture_address=3; // TEXIMAGE bits16..19: repeat S/T, flip S/T.
    bool camera_space=false;
    uint8_t texture_address_reserved[6]={}; // Deterministic geometry hashes/pump comparisons.
};

// Feed the engine. `gx_write_port` takes a geometry-port address in
// 0x4000440..0x40005FF; `gx_write_fifo` takes a word pushed at 0x4000400.
void gx_write_port(uint32_t addr, uint32_t value);
void gx_write_fifo(uint32_t word);

// Reset the command stream, matrix stacks and polygon list.
void gx_reset();
struct GxFogParameters {
    uint32_t control=0,color=0,offset=0,w_buffer=0;
    uint32_t density[32]{};
};
static_assert(sizeof(GxFogParameters)==144);
GxFogParameters gx_read_fog_parameters();
// Frame-global shading table uploaded by the original game into mapped I/O.
void gx_read_toon_table(uint32_t colors[32],bool &highlight);

// Bind a decoded texture for subsequent geometry. Pass null for untextured.
// Logical dimensions are the original texel coordinate space. Supply them
// when the decoded texture is reduced or replaced; atlas placement/repeats stay fixed.
void gx_bind_texture(const uint32_t *rgba, int width, int height,
                     int logical_width = 0, int logical_height = 0,
                     TexturePixelsInfo pixels_info = {},TextureReplacementRef replacement = {});

// The game path: TEXIMAGE_PARAM / PLTT_BASE writes (ports 0x2A/0x2B) bind by
// decoding lazily out of the mapped VRAM texture/palette slot windows.
void gx_teximage_param(uint32_t value);
void gx_pltt_base(uint32_t value);
size_t gx_texture_cache_entries(); // diagnostics/regression checks
uint64_t gx_texture_cache_bytes();

// Diagnostic stream hash: every word entering the engine since the last
// reset, so smokes can separate "different stream" from "ignored stream".
uint32_t gx_stream_hash_reset();
uint32_t gx_state_hash();  // pos matrix + first slots
int gx_store_count_reset();

// Preload a position-matrix stack slot. Display lists open with MTX_RESTORE
// against slots the *scene* filled in beforehand, so a model drawn on its own
// has to have them set up first. Row-major, row-vector convention.
void gx_set_matrix_slot(int slot, const float m[16]);

// Lighting. The DS computes a vertex's colour when it sees NORMAL, out of the
// current material and the four lights -- so lighting is not a rasteriser stage
// here, it happens during command decode, exactly as on hardware.
//
// Display lists carry NORMAL but never DIF_AMB or LIGHT_*: the material and the
// scene set those. Bind them before submitting geometry.
void gx_set_material(uint32_t dif_amb, uint32_t spe_emi);
void gx_set_light(int index, float dx, float dy, float dz, uint32_t bgr555);
void gx_enable_lights(uint32_t mask);           // bits 0..3

// Polygons emitted since the last gx_reset / SWAP_BUFFERS.
const GxTriangle *gx_polygons(size_t &count);

// Last completed display list, or the current list before the first swap.
const GxTriangle *gx_display_polygons(size_t &count);
// A PC-only sidecar. Keys pair a model instance and mesh with the draw and
// primitive order. The signature must also match before reusing a triangle.
struct GxMotionKey {
    uintptr_t instance=0,mesh=0;
    uint32_t draw=0,primitive=0;
};
struct GxMotionTriangle {
    GxMotionKey key{};
    size_t triangle_index=0;
    std::array<int,4> viewport{};
    std::array<uint64_t,3> local_vertices{};
    std::array<std::array<float,4>,3> clip{};
};
class GxMotionModelScope {
    GxMotionKey previous_{};
    bool active_=false;
public:
    GxMotionModelScope(const void *instance,const void *mesh);
    ~GxMotionModelScope();
    GxMotionModelScope(const GxMotionModelScope &)=delete;
    GxMotionModelScope &operator=(const GxMotionModelScope &)=delete;
};
const GxMotionTriangle *gx_display_motion_triangles(size_t &count);
const GxMotionTriangle *gx_previous_motion_triangles(size_t &count);
void gx_set_temporal_motion(bool active);
// Camera for the same completed geometry frame, before D3D widescreen/depth
// adjustments. Missing data makes optional temporal effects pass through.
struct GxCameraFrame {
    std::array<float,16> view_projection{};
    std::array<float,3> eye{},forward{};
    float near_plane=0,far_plane=0,vertical_fov=0;
    uint64_t serial=0,tick=0;
    uintptr_t owner=0;
    unsigned scene=0;
};
void gx_motion_camera(const int32_t *view,const int32_t *eye,uintptr_t owner,unsigned scene);
GxCameraFrame gx_display_camera();
struct GxCameraPrediction {
    std::array<float,16> clip_transform{};
    float fraction=0;
};
GxCameraPrediction gx_predict_camera(const GxCameraFrame &previous,const GxCameraFrame &current,float tick_age);
GxCameraPrediction gx_camera_prediction();
bool gx_apply_camera_prediction(GxTriangle &triangle,const GxCameraPrediction &prediction);
// Shared homogeneous clipping for the software and native GPU rasterizers.
// out must hold 12 vertices. Returns the clipped polygon's vertex count.
unsigned gx_clip_polygon(const GxTriangle &triangle, GxVertex *out,
                         std::array<float,3> *source_weights=nullptr);

// Rasterise them into fb with a depth buffer. Does not clear fb -- the 3D layer
// composites over whatever the 2D engine already drew.
void gx_render(Framebuffer &fb);
// Diagnostic capture of geometry still awaiting a buffer swap.
void gx_render_pending(Framebuffer &fb);

}  // namespace ntr

#endif  // NTR_GX_H
