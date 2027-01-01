// Check the recovered matrix composition used by the water spout.
// The two SDK rotation constructors are modeled from their documented rows.
#include <cmath>
#include <cstdio>
#include <cstdlib>

extern "C" {
short data_02082214[8192];
void Matrix4x3_FromRotationY(void *, int);
void Matrix4x3_ApplyInPlaceToRotationX(void *, short);
struct Vector3 { int x,y,z; };
struct Matrix4x3 { int m[12]; };
void MulVec3Mat4x3(Vector3 *, Matrix4x3 *, Vector3 *);

void func_02052820(int *m,int s,int c) {
    const int v[12]={c,0,-s, 0,4096,0, s,0,c, 0,0,0};
    for(int i=0;i<12;++i)m[i]=v[i];
}
void func_02052800(int *m,int s,int c) {
    const int v[12]={4096,0,0, 0,c,s, 0,-s,c, 0,0,0};
    for(int i=0;i<12;++i)m[i]=v[i];
}
}

int main() {
    for(int i=0;i<4096;++i) {
        const double angle=i*6.283185307179586/4096;
        data_02082214[2*i]=short(std::lround(std::sin(angle)*4096));
        data_02082214[2*i+1]=short(std::lround(std::cos(angle)*4096));
    }
    for(int i=0;i<4096;++i) {
        Matrix4x3 m{};
        Matrix4x3_FromRotationY(&m,i*16);
        Matrix4x3_ApplyInPlaceToRotationX(&m,-0x4000);
        Vector3 input{0,0,100*4096}, output{};
        MulVec3Mat4x3(&input,&m,&output);
        if(std::abs(output.x)>1 || std::abs(output.z)>1 ||
           std::abs(output.y-100*4096)>1) {
            std::fprintf(stderr,"Spout yaw %d produced %d,%d,%d\n",
                         i,output.x,output.y,output.z);
            return 1;
        }
    }
    std::puts("All 4096 spout headings produce upward displacement.");
}
