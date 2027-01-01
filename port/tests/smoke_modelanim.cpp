// Gate-7 smoke: the game owns frame progression.
//
// Gates 4c/5 posed the piano by handing UpdateBones a loop counter; here
// ModelAnim runs the show: SetAnim installs the animation with the game's
// flag/speed packing, dExtFrameCtrl_c::Advance steps currFrame each fiber frame
// (fx12 speed, loop-mode modulo), and ModelAnim::UpdateVerts converts the
// fx frame to the sampler index exactly as every actor does. The wrap
// check is the point: after numFrames advances at speed 1.0 the game's
// modulo lands back on frame 0, and the pose there must hash equal to the
// first frame's pose -- loop closure through the game's own arithmetic.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "Model.h"
#include "dExtFrameCtrl_c.h"
#include "ModelAnim.h"
#include "TextureSequence.h"

#include "ntr/gx.h"
#include "ntr/mmio.h"
#include "ntr/rt.h"

#include "fault_probe.h"

extern "C" int _ZN4cstd6strcmpEPKcS1_(const char *a, const char *b) { return std::strcmp(a, b); }

extern "C" {
void *_ZN13SharedFilePtr8LoadFileEv(void *);
void *_ZN9ModelAnimC1Ev(void *self);
struct SharedFilePtrC { u16 fileID; u8 numRefs; void *filePtr; };
SharedFilePtrC *_ZN13SharedFilePtr9ConstructEj(SharedFilePtrC *self, u32 ov0FileID);
void *_ZN4Heap13SetupRootHeapEv(void);
void _ZN9ModelAnim7SetAnimEP8BCA_Filei5Fix12IiEj(void *self, void *bca,
                                                 int flags, int speed, u16 start);
extern Matrix4x3 data_0209b3ec;
}

enum { NUM_FRAMES = 15 };   /* piano_attack.bca */

static int g_failures;
#define CHECK(cond) \
    do { if (!(cond)) { ++g_failures; \
        fprintf(stderr, "FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)

static ModelAnim *g_ma;
static unsigned g_hash[NUM_FRAMES + 1];
static int g_frames_run;

static void ident_fx(void *m)
{
    memset(m, 0, 48);
    ((int *)m)[0] = ((int *)m)[4] = ((int *)m)[8] = 0x1000;
}

static void reset_scene()
{
    ntr::gx_reset();
    NTR_MMIO(uint32_t, 0x04000440) = 0;
    NTR_MMIO(uint32_t, 0x04000454) = 0;
    NTR_MMIO(uint32_t, 0x04000440) = 1;
    NTR_MMIO(uint32_t, 0x04000454) = 0;
    NTR_MMIO(uint32_t, 0x04000580) = 0u | (0u << 8) | (255u << 16) | (191u << 24);
    ntr::gx_set_light(0, -0.4f, -0.6f, -0.7f, 0x7FFF);
    ntr::gx_enable_lights(0x1);
}

static unsigned pose_hash(const ntr::GxTriangle *t,size_t n)
{
    unsigned h = 2166136261u;
    auto bytes = [&h](const void *data,size_t size) {
        const auto *b=static_cast<const unsigned char *>(data);
        for(size_t i=0;i<size;++i)h=(h^b[i])*16777619u;
    };
    for(size_t i=0;i<n;++i) {
        // Cache reloads may allocate identical pixels at a different address.
        // Keep all geometry/material bytes, then hash texture presence/content
        // instead of that process-local allocation address.
        auto pose=t[i];pose.tex=nullptr;
        bytes(&pose,sizeof(pose));
        const bool textured=t[i].tex!=nullptr;bytes(&textured,sizeof(textured));
        if(textured)bytes(t[i].tex,size_t(t[i].tw)*t[i].th*sizeof(uint32_t));
    }
    return n ? h : 0;
}

static unsigned tri_hash()
{
    size_t n=0;const auto *triangles=ntr::gx_polygons(n);
    return pose_hash(triangles,n);
}

// The game-shaped loop: the actor pattern verbatim -- advance the
// animation, re-skin, render, block at VBlank.
static void game_main()
{
    for (int i = 0; i <= NUM_FRAMES; ++i) {
        g_ma->ModelAnim::UpdateVerts();
        reset_scene();
        g_ma->Model::Render(NULL);
        g_hash[i] = tri_hash();
        ++g_frames_run;
        g_ma->dExtFrameCtrl_c::Advance();
        ntr::rt_vblank_wait();
    }
}

static bool frame_hook(uint64_t) { return true; }

// Exercise the actual model and all eight frame files loaded by the Cup scene.
// The original scene also uses a separate blend model and texture sequences;
// this test checks the underlying skeletal poses independently of the UI.
static void check_cup_model_resources()
{
    SharedFilePtrC modelFile;
    _ZN13SharedFilePtr9ConstructEj(&modelFile, 0x286);
    void *file = Model::LoadFile(*(SharedFilePtr *)&modelFile);
    CHECK(file != nullptr);
    if (!file) return;
    alignas(ModelAnim) static char storage[sizeof(ModelAnim)];
    _ZN9ModelAnimC1Ev(storage);
    auto *model = reinterpret_cast<ModelAnim *>(storage);
    const int loaded = model->Model::DoSetFile(static_cast<char *>(file), 0, -1);
    CHECK(loaded == 1);
    if (!loaded) return;
    ident_fx(&model->mat4x3);
    SharedFilePtrC secondModel;
    _ZN13SharedFilePtr9ConstructEj(&secondModel, 0x200);
    void *second = Model::LoadFile(*(SharedFilePtr *)&secondModel);
    CHECK(second != nullptr);
    if (!second) return;
    for (unsigned id = 0x1f1; id <= 0x1ff; id += 2) {
        SharedFilePtrC textureFile;
        _ZN13SharedFilePtr9ConstructEj(&textureFile, id);
        auto *texture = static_cast<BTP_File *>(_ZN13SharedFilePtr8LoadFileEv(&textureFile));
        if (texture && textureFile.numRefs == 1) TextureSequence::UpdateFileOffsets(*texture);
        CHECK(texture != nullptr);
        if (!texture) continue;
        TextureSequence::Prepare(*static_cast<BMD_File *>(file), *texture);
        std::printf("Cup texture sequence %03x prepared\n", id);
    }
    unsigned varying = 0;
    for (unsigned id = 0x1f0; id <= 0x1fe; id += 2) {
        SharedFilePtrC animFile;
        _ZN13SharedFilePtr9ConstructEj(&animFile, id);
        void *anim = dExtFrameCtrl_c::LoadFile(*(SharedFilePtr *)&animFile);
        CHECK(anim != nullptr);
        if (!anim) continue;
        _ZN9ModelAnim7SetAnimEP8BCA_Filei5Fix12IiEj(model, anim, 0, 0x1000, 0);
        const unsigned frames = (model->numFramesAndFlags & ~0xc0000000u) >> 12;
        CHECK(frames > 0 && frames <= 4096);
        if (!frames || frames > 4096) continue;
        unsigned first = 0, changed = 0;
        const unsigned steps = frames < 120 ? frames : 120;
        for (unsigned i = 0; i < steps; ++i) {
            model->ModelAnim::UpdateVerts();
            reset_scene();
            model->Model::Render(nullptr);
            size_t count = 0;
            ntr::gx_polygons(count);
            CHECK(count > 0);
            const unsigned hash = tri_hash();
            if (!i) first = hash;
            else if (hash != first) ++changed;
            model->dExtFrameCtrl_c::Advance();
        }
        if (changed) ++varying;
        std::printf("Cup animation %03x: %u frames, %u differing poses\n", id, frames, changed);
    }
    CHECK(varying > 0);
}

int main(void)
{
    PORT_INSTALL_FAULT_PROBE();
    {
        uint32_t first=0xff123456,second=first;
        ntr::GxTriangle a{};a.tex=&first;a.tw=a.th=1;
        auto b=a;b.tex=&second;
        CHECK(pose_hash(&a,1)==pose_hash(&b,1));
        second^=1;CHECK(pose_hash(&a,1)!=pose_hash(&b,1));
        second=first;b.v[0].x=1;CHECK(pose_hash(&a,1)!=pose_hash(&b,1));
        b=a;b.tex=nullptr;CHECK(pose_hash(&a,1)!=pose_hash(&b,1));
    }
    if (!ntr::io_init()) { fprintf(stderr, "io_init failed\n"); return 2; }
    CHECK(_ZN4Heap13SetupRootHeapEv() != NULL);
    ident_fx(&data_0209b3ec);

    SharedFilePtrC mp;
    _ZN13SharedFilePtr9ConstructEj(&mp, 1034);          /* piano.bmd */
    static char storage[0x70];
    g_ma = (ModelAnim *)storage;
    _ZN9ModelAnimC1Ev(storage);
    void *file = Model::LoadFile(*(SharedFilePtr *)&mp);
    CHECK(file != NULL);
    CHECK(g_ma->Model::DoSetFile((char *)file, 0, -1) == 1);
    ident_fx(&g_ma->mat4x3);

    SharedFilePtrC ap;
    _ZN13SharedFilePtr9ConstructEj(&ap, 1036);          /* piano_attack.bca */
    void *bca = dExtFrameCtrl_c::LoadFile(*(SharedFilePtr *)&ap);
    CHECK(bca != NULL);

    /* the game's install: loop mode (flags 0), speed 1.0 (fx12), frame 0 */
    _ZN9ModelAnim7SetAnimEP8BCA_Filei5Fix12IiEj(g_ma, bca, 0, 0x1000, 0);
    CHECK(g_ma->currFrame == 0);
    CHECK((g_ma->numFramesAndFlags & ~0xc0000000) == (NUM_FRAMES << 12));

    const uint64_t frames = ntr::rt_run(game_main, frame_hook, NUM_FRAMES + 2);
    printf("  fiber frames: %llu, poses rendered: %d\n",
           (unsigned long long)frames, g_frames_run);
    CHECK(g_frames_run == NUM_FRAMES + 1);

    /* poses vary across the cycle... */
    int distinct = 1;
    for (int i = 1; i < NUM_FRAMES; ++i)
        if (g_hash[i] != g_hash[0]) { distinct = 1; break; }
    int varying = 0;
    for (int i = 1; i < NUM_FRAMES; ++i)
        if (g_hash[i] != g_hash[i - 1]) ++varying;
    printf("  varying transitions: %d/%d\n", varying, NUM_FRAMES - 1);
    CHECK(varying > NUM_FRAMES / 2);
    (void)distinct;

    /* ...and the game's modulo closes the loop: pose[15] == pose[0] */
    printf("  wrap: pose[0] %08x, pose[%d] %08x\n", g_hash[0], NUM_FRAMES,
           g_hash[NUM_FRAMES]);
    CHECK(g_hash[NUM_FRAMES] == g_hash[0]);
    CHECK(g_ma->currFrame == 0x1000);   /* advanced once past the wrap */

    check_cup_model_resources();

    if (g_failures) {
        fprintf(stderr, "smoke_modelanim: %d FAILURE(S)\n", g_failures);
        return 1;
    }
    printf("smoke_modelanim: all checks passed (the game advanced, wrapped "
           "and re-posed its own animation)\n");
    return 0;
}
