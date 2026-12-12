// Compile the production fragment, with spies in place of the native SDK.
// Checks stay active in Release/NDEBUG builds.
#include <cstdio>
#include <type_traits>
struct Vector3 { int x,y,z; };
struct dCamera_c { int identity; };
struct daOnms_c {
    int state=-1;
    int bounce_calls=0;
    void StateLand(){state=0;}
    void func_ov092_02131578(){state=1;}
    void StateRollPosZ(){state=2;}
    void StateRollNegZ(){state=3;}
    void StateRollNegX(){state=4;}
    void StateRollPosX(){state=5;}
    void StateKnocked(){state=6;}
    int StateBounce(){state=7;++bounce_calls;return 0x1739;}
    void StateSink(){state=8;}
};
#include "onimasu_abi.inc"
static_assert(sizeof(void*)==4,"ONIMASU ABI spy requires the production 32-bit ABI");
static_assert(sizeof(daOnms_cStateEntry)==8,"original callback record width");
static_assert(sizeof(data_ov092_02132568)==72,"all nine original callbacks");
static_assert(std::is_same<decltype(&daOnms_c::StateBounce),int(daOnms_c::*)()>::value,
              "Bounce keeps its actual int return ABI");
dCamera_c *data_0209f318=nullptr;
static dCamera_c *received_camera;
static const Vector3 *received_position;
static int received_strength;
static int calls;
void func_0200d8c8(dCamera_c *camera,const Vector3 *position,int strength) {
    received_camera=camera;received_position=position;received_strength=strength;++calls;
}
int main() {
    daOnms_c first,second;
    for(int i=0;i<9;++i) {
        const auto &record=data_ov092_02132568[i].state;
        if(!record.call || record.adjustment)return 1;
        record.call(&first);
        if(first.state!=i || second.state!=-1)return 2;
        record.call(&second);
        if(second.state!=i)return 3;
        second.state=-1;
    }
    if(first.bounce_calls!=1 || second.bounce_calls!=1)return 4;
    dCamera_c camera{71},other_camera{93};
    Vector3 positions[4]={{1,2,3},{-19,27,41},{81,-105,13},{-307,13,-919}};
    const int strengths[4]={0x5dc000,0xff8000,0xff8000,0x860000};
    for(int i=0;i<4;++i) {
        data_0209f318=(i&1)?&other_camera:&camera;
        pc_onms_earthquake(&first,&positions[i],strengths[i]);
        if(calls!=i+1 || received_camera!=data_0209f318 ||
           received_position!=&positions[i] || received_strength!=strengths[i])return 5;
    }
    data_0209f318=nullptr;
    pc_onms_earthquake(&second,&positions[0],-17);
    if(calls!=4)return 6;
    std::puts("PASS: production ONIMASU 9x8-byte callbacks, true-int Bounce and 3-argument camera forwarding");
    return 0;
}
