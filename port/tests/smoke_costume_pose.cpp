#include "hal/costume_pose.h"
#include "ntr/mmio.h"
#include <cstdio>

namespace cstd { int fdiv_result(); }
extern "C" int _ZN4cstd11fdiv_resultEv() { return cstd::fdiv_result(); }
// InvMat4x3 uses this copy only for in-place inversion.
extern "C" void Copy48Bytes(int *source,int *destination) {
    std::memmove(destination,source,48);
}

static Matrix4x3 translation(int x,int y,int z) {
    return {{4096,0,0,0,4096,0,0,0,4096,x*4096,y*4096,z*4096}};
}

static void bone(BMD_Bone &value,unsigned index,const char *name,short parent_delta) {
    value.unk_00=index;
    value.unk_04=const_cast<char *>(name);
    std::memcpy(reinterpret_cast<char *>(&value)+8,&parent_delta,sizeof(parent_delta));
}

static bool same(const Matrix4x3 &a,const Matrix4x3 &b) {
    return std::memcmp(&a,&b,sizeof(a))==0;
}

int main() {
    if(!ntr::io_init())return 9;
    BMD_Bone source_bones[2]{},target_bones[4]{};
    bone(source_bones[0],0,"root",0);bone(source_bones[1],1,"head",-1);
    bone(target_bones[0],0,"world",0);bone(target_bones[1],1,"root",-1);
    bone(target_bones[2],2,"head",-1);bone(target_bones[3],3,"prop",-1);
    BMD_File source_file{},target_file{};
    source_file.numBones=2;source_file.bones=source_bones;
    target_file.numBones=4;target_file.bones=target_bones;
    Matrix4x3 source_transforms[]={translation(0,5,0),translation(0,8,0)};
    const Matrix4x3 reference[]={translation(0,0,0),translation(1,5,0),translation(1,9,0),translation(2,9,0)};
    Matrix4x3 target_transforms[4];std::memcpy(target_transforms,reference,sizeof(reference));
    ModelComponents source{},target{};
    source.modelFile=&source_file;source.transforms=source_transforms;
    target.modelFile=&target_file;target.transforms=target_transforms;

    CostumePoseMap map;
    if(!map.prepare(source,target) || !map.apply(source,target))return 1;
    for(unsigned i=0;i<4;++i)if(!same(target_transforms[i],reference[i]))return 2;
    source_transforms[0]=translation(2,5,0);source_transforms[1]=translation(3,8,0);
    if(!map.apply(source,target) || !same(target_transforms[1],translation(3,5,0)) ||
       !same(target_transforms[2],translation(4,9,0)) || !same(target_transforms[3],translation(5,9,0)))return 3;
    // Rotate the source head around Y. The extra target prop follows the
    // target head's mapped transform instead of an unrelated source joint.
    source_transforms[1]={{0,0,-4096,0,4096,0,4096,0,0,3*4096,8*4096,0}};
    const Matrix4x3 expected_head={{0,0,-4096,0,4096,0,4096,0,0,3*4096,9*4096,-4096}};
    const Matrix4x3 expected_prop={{0,0,-4096,0,4096,0,4096,0,0,3*4096,9*4096,-2*4096}};
    if(!map.apply(source,target) || !same(target_transforms[2],expected_head) ||
       !same(target_transforms[3],expected_prop))return 4;
    target_file.numBones=3;if(map.apply(source,target))return 5;target_file.numBones=4;
    CostumePoseMap malformed;
    bone(target_bones[3],3,"root",-1);if(malformed.prepare(source,target))return 6;
    bone(target_bones[3],3,"prop",1);if(malformed.prepare(source,target))return 7;
    bone(target_bones[3],3,"prop",-1);bone(target_bones[2],2,"other",-1);
    if(malformed.prepare(source,target))return 8;
    std::puts("PASS: costume bind-pose mapping, translation, rotation, extra child and invalid topology");
    return 0;
}
