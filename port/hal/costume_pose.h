#pragma once

#include <array>
#include <cstring>
#include "common.h"
#include "Model.h"

extern "C" {
int InvMat4x3(int *source, int *destination);
void MulMat4x3Mat4x3(void *first, void *second, void *destination);
}

// The two models have already been loaded by the native Model loader. Pose
// matrices are model-space/global bone transforms, one per original bone index.
// Preserve the target's own rest pose and apply the source's animated change.
class CostumePoseMap {
    static constexpr unsigned capacity=32;
    struct Joint {
        Matrix4x3 offset{};
        int source=-1;
        int parent=-1;
    };
    std::array<Joint,capacity> joints{};
    unsigned source_count=0, target_count=0;

    static int parent_index(const BMD_Bone &bone,unsigned index) {
        short delta;
        std::memcpy(&delta,reinterpret_cast<const char *>(&bone)+8,sizeof(delta));
        return delta?int(index)+delta:-1;
    }
    static const char *name(const BMD_Bone &bone) {
        return static_cast<const char *>(bone.unk_04);
    }

public:
    bool prepare(ModelComponents &source,ModelComponents &target) {
        source_count=target_count=0;
        if(!source.modelFile || !target.modelFile || !source.transforms || !target.transforms)return false;
        const auto &source_file=*source.modelFile, &target_file=*target.modelFile;
        if(!source_file.numBones || source_file.numBones>capacity ||
           !target_file.numBones || target_file.numBones>capacity)return false;
        std::array<bool,capacity> matched{};
        for(unsigned i=0;i<target_file.numBones;++i) {
            const auto &bone=target_file.bones[i];
            if(bone.unk_00!=i || !name(bone))return false;
            auto &joint=joints[i];joint={};
            joint.parent=parent_index(bone,i);
            if(joint.parent>=int(i) || joint.parent< -1)return false;
            for(unsigned j=0;j<source_file.numBones;++j) {
                const auto &original=source_file.bones[j];
                if(original.unk_00!=j || !name(original))return false;
                if(std::strcmp(name(original),name(bone))==0) {
                    if(joint.source!=-1 || matched[j])return false;
                    joint.source=int(j);matched[j]=true;
                }
            }
            Matrix4x3 inverse{};
            Matrix4x3 *reference=joint.source>=0?&source.transforms[joint.source]:
                joint.parent>=0?&target.transforms[joint.parent]:nullptr;
            if(reference) {
                if(InvMat4x3(reference->m,inverse.m)!=0)return false;
                MulMat4x3Mat4x3(&target.transforms[i],&inverse,&joint.offset);
            } else joint.offset=target.transforms[i];
        }
        for(unsigned i=0;i<source_file.numBones;++i)if(!matched[i])return false;
        source_count=source_file.numBones;target_count=target_file.numBones;
        return true;
    }

    bool apply(ModelComponents &source, ModelComponents &target) {
        if(!source_count || !target_count || !source.modelFile || !target.modelFile ||
           !source.transforms || !target.transforms || source.modelFile->numBones!=source_count ||
           target.modelFile->numBones!=target_count)return false;
        for(unsigned i=0;i<target_count;++i) {
            auto &joint=joints[i];
            Matrix4x3 *pose=joint.source>=0?&source.transforms[joint.source]:
                joint.parent>=0?&target.transforms[joint.parent]:nullptr;
            if(pose)MulMat4x3Mat4x3(&joint.offset,pose,&target.transforms[i]);
            else target.transforms[i]=joint.offset;
        }
        return true;
    }
};
