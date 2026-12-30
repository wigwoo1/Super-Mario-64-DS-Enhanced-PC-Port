#include "common.h"
#include "Player.h"
#include "SharedFilePtr.h"
#include "costume_pose.h"
#include "luigi_costume.h"
#include "ntr/rt.h"
#include "ntr/video.h"
#include <cstdio>
#include <cstdlib>
#include <new>
#include <vector>

extern "C" {
u32 func_02046564(BMD_File *file);
void func_020462d0(ModelComponents *components, BMD_File *file, void *buffer);
}

namespace {
struct CostumeFile : SharedFilePtr { unsigned storage[2]; };
static_assert(sizeof(CostumeFile)==8);
CostumeFile costume_file;
bool file_ready;

struct CostumeSlot {
    Player *player=nullptr;
    alignas(Model) unsigned char storage[sizeof(Model)]{};
    Model *model=nullptr;
    BMD_File *source_file=nullptr;
    CostumePoseMap pose;
    bool visible=false;
};
CostumeSlot slots[4];

bool enabled() {
    return ntr::video_get_settings().luigi_casino ||
        (std::getenv("SM64DS_PC_AUTOMATION_ONLY") && std::getenv("SM64DS_PC_TEST_LUIGI_CASINO"));
}

unsigned long long tick() { return static_cast<unsigned long long>(ntr::rt_frame()); }

void release(CostumeSlot &slot) {
    if(slot.model) {
        slot.model->~Model();
        costume_file.Release();
        std::fprintf(stderr,"[native Luigi costume] release id=%u tick=%llu\n",slot.player->uniqueID,tick());
    }
    slot=CostumeSlot{};
}

bool load(Player *player,CostumeSlot &slot,Model &body) {
    auto *source=body.data.modelFile;
    if(!source || source->numBones!=16 || !body.data.transforms)return false;
    // Rebuild the original bind pose in temporary storage. The live model's
    // bone records already contain animation values, so copying those would
    // incorrectly bake the current frame into the costume's reference pose.
    const auto bytes=func_02046564(source);
    if(!bytes || bytes>65536)return false;
    std::vector<u32> scratch((bytes+3)/4,0);
    ModelComponents reference{};
    func_020462d0(&reference,source,scratch.data());
    reference.UpdateVertsUsingBones();
    if(!file_ready) {
        costume_file.Construct(0x208);
        file_ready=true;
    }
    auto *file=static_cast<BMD_File *>(Model::LoadFile(costume_file));
    if(!file)return false;
    slot.model=::new (slot.storage) Model();
    if(!slot.model->Model::DoSetFile(reinterpret_cast<char *>(file),1,1) ||
       !slot.pose.prepare(reference,slot.model->data)) {
        slot.model->~Model();slot.model=nullptr;
        costume_file.Release();
        return false;
    }
    // Ball and cards are separate materials in the supplied casino model.
    for(unsigned i=0;i<file->numMaterials;++i) {
        const char *name=file->materials[i].name;
        if(name && (!std::strcmp(name,"mat_ball") || !std::strcmp(name,"mat_card")))
            slot.model->data.materials[i].flags|=0x80000000u;
    }
    slot.source_file=source;
    std::fprintf(stderr,"[native Luigi costume] ready id=%u tick=%llu source_bones=%u target_bones=%u\n",
        player->uniqueID,tick(),source->numBones,file->numBones);
    return true;
}
}

void pc_luigi_costume_cleanup(Player *player) {
    for(auto &slot:slots)if(slot.player==player) {
        release(slot);
        return;
    }
}

void pc_luigi_costume_update(Player *player) {
    const bool wanted=enabled() && player->mCharacter==1 && player->mBodyModels[1];
    Model *body=wanted?static_cast<Model *>(player->mBodyModels[1]):nullptr;
    CostumeSlot *available=nullptr;
    for(auto &slot:slots) {
        if(slot.player==player) {
            if(!wanted) {
                if(!slot.model)release(slot);
                return;
            }
            if(slot.model && slot.source_file!=body->data.modelFile)release(slot);
            else return;
        }
        if(!available && !slot.player)available=&slot;
    }
    if(!wanted || !available)return;
    available->player=player;
    if(!load(player,*available,*body))
        std::fprintf(stderr,"[native Luigi costume] fallback id=%u tick=%llu\n",player->uniqueID,tick());
}

Model *pc_luigi_costume_model(Player *player,Model *body) {
    for(auto &slot:slots)if(slot.player==player) {
        // The casino model has a cap built into its geometry. Keep the
        // original hatless and wing-cap appearance for those render states.
        const bool visible=enabled() && player->mCharacter==1 && player->mBodyModelId==1 &&
            !player->pad_701[0] && !player->unk_700 &&
            body==static_cast<Model *>(player->mBodyModels[1]) && slot.model &&
            body->data.modelFile==slot.source_file && slot.pose.apply(body->data,slot.model->data);
        if(visible!=slot.visible) {
            slot.visible=visible;
            std::fprintf(stderr,"[native Luigi costume] %s id=%u tick=%llu\n",visible?"show":"hide",player->uniqueID,tick());
        }
        if(!visible)return nullptr;
        slot.model->mat4x3=body->mat4x3;
        // The normal Luigi model has a second set of cutout textures for
        // Vanish Luigi. The supplied casino model has no matching variant.
        // Its own materials use native polygon opacity instead: the normal
        // local body/head vanish textures retain roughly one third coverage.
        // Use the same cached render-state flag as the original texture
        // sequence so the suit becomes translucent and restores on expiry.
        const unsigned opacity=player->mPlayerTexFrame ?
            (unsigned(player->mOpacity)*11u+15u)/31u : player->mOpacity;
        slot.model->ApplyOpacity(opacity,0);
        if(ntr::rt_frame()%61==0)std::fprintf(stderr,
            "[native Luigi costume] render id=%u tick=%llu opacity=%u vanish=%u native_opacity=%u\n",
            player->uniqueID,tick(),opacity,player->mPlayerTexFrame,player->mOpacity);
        return slot.model;
    }
    return nullptr;
}
