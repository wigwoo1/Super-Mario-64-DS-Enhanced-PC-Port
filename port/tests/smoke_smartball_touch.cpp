#include "hal/smartball_touch.h"
#include <cstdio>

extern "C" {
u8 gTouchHeld[16]={}, gTouchEdge[16]={}, gTouchX[16]={}, gTouchY[16]={};
u8 gActivePlayerSlot=0;
}
namespace ntr {
InputState sample;
InputState input_state() { return sample; }
}
int main() {
    int failures=0;
#define CHECK(x) do { if (!(x)) {std::fprintf(stderr,"line %d: %s\n",__LINE__,#x); ++failures;} } while (0)
    gActivePlayerSlot=1; gTouchHeld[4]=7; gTouchX[4]=42;
    ntr::sample.touch=true; ntr::sample.touch_x=231; ntr::sample.touch_y=120;
    { SmartBallTouchFrame frame; CHECK(gTouchHeld[4]==1 && gTouchEdge[4]==1);
      CHECK(gTouchX[4]==231 && gTouchY[4]==120); }
    CHECK(gTouchHeld[4]==7 && gTouchX[4]==42);
    ntr::sample.touch_y=185;
    { SmartBallTouchFrame frame; CHECK(gTouchHeld[4]==1 && gTouchEdge[4]==0 && gTouchY[4]==185); }
    ntr::sample.touch=false;
    { SmartBallTouchFrame frame; CHECK(gTouchHeld[4]==0 && gTouchEdge[4]==1); }
    { SmartBallTouchFrame frame; CHECK(gTouchHeld[4]==7 && gTouchX[4]==42); }
    return failures ? 1 : 0;
}
