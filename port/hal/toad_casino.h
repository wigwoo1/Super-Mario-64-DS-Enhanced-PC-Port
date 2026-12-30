#pragma once

#include <new>
#include <cstdio>
#include <cstdlib>
#include "costume_pose.h"
#include "SharedFilePtr.h"
#include "daKinopio_c.h"
#include "ntr/rt.h"
#include "ntr/video.h"

// Host-only costume. Use the supplied casino asset from the local
// file system; keep the adventure model and its animation/collision intact.
struct PcToadCasinoFile : SharedFilePtr { unsigned storage[2]; };
static_assert(sizeof(PcToadCasinoFile)==8);
static PcToadCasinoFile pc_toad_casino_file;
static bool pc_toad_casino_file_ready;

struct PcToadCasinoSlot {
    const daKinopio_c *actor=nullptr;
    alignas(Model) unsigned char storage[sizeof(Model)]{};
    Model *model=nullptr;
    CostumePoseMap pose;
    std::array<Matrix4x3,32> source_rest{};
    unsigned source_count=0;
    bool attempted=false, visible=false;
};
static PcToadCasinoSlot pc_toad_casino_slots[16];

static bool pc_toad_casino_enabled() {
    return ntr::video_get_settings().toad_casino ||
        (std::getenv("SM64DS_PC_AUTOMATION_ONLY") && std::getenv("SM64DS_PC_TEST_TOAD_CASINO"));
}

static void pc_toad_casino_cleanup(const daKinopio_c *actor) {
    for(auto &slot:pc_toad_casino_slots)if(slot.actor==actor) {
        if(slot.model) {
            slot.model->~Model();
            pc_toad_casino_file.Release();
            std::fprintf(stderr,"[native Toad costume] release id=%u tick=%llu\n",actor->uniqueID,
                static_cast<unsigned long long>(ntr::rt_frame()));
        }
        slot.actor=nullptr;slot.model=nullptr;
        slot.attempted=false;slot.visible=false;slot.source_count=0;
        return;
    }
}

static bool pc_toad_casino_load(daKinopio_c *actor,PcToadCasinoSlot &slot) {
    auto reference=actor->mModelAnim.data;
    if(!reference.modelFile || reference.modelFile->numBones!=slot.source_count)return false;
    reference.transforms=slot.source_rest.data();
    if(!pc_toad_casino_file_ready) {
        // Existing casino Toad model handle in the supported cartridge.
        pc_toad_casino_file.Construct(0x205);
        pc_toad_casino_file_ready=true;
    }
    auto *file=static_cast<BMD_File *>(Model::LoadFile(pc_toad_casino_file));
    if(!file)return false;
    slot.model=::new (slot.storage) Model();
    // The current animated Toad may already have been walking or talking.
    // Use its original bind matrices saved at InitResources, never its
    // current pose, to calculate the target's rest-pose corrections.
    if(!slot.model->Model::DoSetFile(reinterpret_cast<char *>(file),1,0x16) ||
       !slot.pose.prepare(reference,slot.model->data)) {
        slot.model->~Model();slot.model=nullptr;
        pc_toad_casino_file.Release();
        return false;
    }
    // The separate serving tray is a minigame prop.
    for(unsigned i=0;i<file->numMaterials;++i) {
        if(file->materials[i].name && std::strcmp(file->materials[i].name,"mat_kinopio_tray")==0)
            slot.model->data.materials[i].flags|=0x80000000u;
    }
    std::fprintf(stderr,"[native Toad costume] ready id=%u tick=%llu source_bones=%u target_bones=%u\n",
        actor->uniqueID,static_cast<unsigned long long>(ntr::rt_frame()),slot.source_count,file->numBones);
    return true;
}

static void pc_toad_casino_update(daKinopio_c *actor) {
    for(auto &slot:pc_toad_casino_slots)if(slot.actor==actor) {
        if(!pc_toad_casino_enabled()) {
            if(!slot.model)slot.attempted=false;
            return;
        }
        if(!slot.model && !slot.attempted) {
            slot.attempted=true;
            if(!pc_toad_casino_load(actor,slot))std::fprintf(stderr,
                "[native Toad costume] fallback id=%u tick=%llu\n",actor->uniqueID,
                static_cast<unsigned long long>(ntr::rt_frame()));
        }
        return;
    }
}

static void pc_toad_casino_init(daKinopio_c *actor) {
    pc_toad_casino_cleanup(actor);
    auto &source=actor->mModelAnim.data;
    if(!source.modelFile || !source.transforms || !source.modelFile->numBones || source.modelFile->numBones>32)return;
    for(auto &slot:pc_toad_casino_slots)if(!slot.actor) {
        slot.actor=actor;
        slot.source_count=source.modelFile->numBones;
        std::memcpy(slot.source_rest.data(),source.transforms,slot.source_count*sizeof(Matrix4x3));
        pc_toad_casino_update(actor);
        return;
    }
    if(pc_toad_casino_enabled())std::fprintf(stderr,"[native Toad costume] fallback id=%u tick=%llu\n",actor->uniqueID,
        static_cast<unsigned long long>(ntr::rt_frame()));
}

static bool pc_toad_casino_render(daKinopio_c *actor) {
    for(auto &slot:pc_toad_casino_slots)if(slot.actor==actor) {
        const bool visible=pc_toad_casino_enabled() && slot.model &&
            slot.pose.apply(actor->mModelAnim.data,slot.model->data);
        if(visible!=slot.visible) {
            slot.visible=visible;
            std::fprintf(stderr,"[native Toad costume] %s id=%u tick=%llu\n",visible?"show":"hide",actor->uniqueID,
                static_cast<unsigned long long>(ntr::rt_frame()));
        }
        if(!visible)return false;
        slot.model->mat4x3=actor->mModelAnim.mat4x3;
        slot.model->ApplyOpacity(actor->mOpacity>>3,1);
        slot.model->Model::Render(nullptr);
        if(ntr::rt_frame()%61==0)std::fprintf(stderr,
            "[native Toad costume] render id=%u tick=%llu opacity=%u head=%d,%d\n",
            actor->uniqueID,static_cast<unsigned long long>(ntr::rt_frame()),actor->mOpacity,
            actor->mHeadYaw,actor->mHeadPitch);
        return true;
    }
    return false;
}
