#include <cstdint>
#include <cstdio>

using u8 = std::uint8_t;
using u16 = std::uint16_t;
using s16 = std::int16_t;
enum { CLOCK_SETTING_SLOW=0, CLOCK_SETTING_FAST=1,
       CLOCK_SETTING_RANDOM=2, CLOCK_SETTING_STOPPED=3 };
static int data_02092110;
static u8 data_0209f2c0;
static s16 data_ov013_021116ac[2] = {-384, -32};
static bool area_visible;
static int IsAreaShowing(int) { return area_visible; }

struct daObjClock_c {
    s16 mAngleZ;
    u8 mHandIndex;
    int mAreaId;
    int matrices;
    void func_ov013_02111430() { ++matrices; }
    int Behavior();
};
#include "clock_behavior_test.inc"

static int failures;
static void check(bool ok, const char *description) {
    if (!ok) { std::fprintf(stderr, "FAIL: %s\n", description); ++failures; }
}

int main() {
    daObjClock_c hand{};
    hand.mHandIndex=0;
    data_02092110=-1;
    area_visible=true;
    hand.Behavior();
    check(hand.mAngleZ==-384, "long hand advances while in castle");
    hand.mHandIndex=1;
    hand.Behavior();
    check(hand.mAngleZ==-416, "short hand advances while in castle");

    data_02092110=27; // A pending level transition selects the clock setting.
    hand.mHandIndex=0;
    const unsigned angles[] = {0,0x1fff,0x2000,0x5fff,0x6000,0x9fff,0xa000,0xdfff,0xe000,0xffff};
    const unsigned modes[] = {3,3,0,0,2,2,1,1,3,3};
    for (unsigned i=0;i<sizeof(angles)/sizeof(angles[0]);++i) {
        hand.mAngleZ=static_cast<s16>(-angles[i]);
        data_0209f2c0=0xff;
        hand.Behavior();
        check(data_0209f2c0==modes[i], "quadrant boundary selects original speed");
    }
    data_0209f2c0=0xff;
    area_visible=false;
    hand.Behavior();
    check(data_0209f2c0==0xff, "hidden area cannot select speed");
    area_visible=true;
    hand.mHandIndex=1;
    hand.Behavior();
    check(data_0209f2c0==0xff, "short hand cannot select speed");
    check(hand.matrices==14, "each behavior updates the model transform");
    return failures ? 1 : 0;
}


