#include <cstdint>

struct Vector3 { int x, y, z; };
struct Player {
    int mPlayerNo, mAreaId;
    int mPosX, mPosY, mPosZ;
};
struct daStar_c {
    int markers = 0;
    void AddStarMarker() { ++markers; }
};
static bool event_set, spawn_fails;
static int spawn_calls, last_kind, last_param, last_area, last_parent;
static Vector3 last_pos;
static daStar_c star;
struct dActor_c {
    static daStar_c *Spawn(int kind, int param, Vector3 pos, int, int area, int parent) {
        ++spawn_calls; last_kind=kind; last_param=param; last_pos=pos;
        last_area=area; last_parent=parent;
        return spawn_fails ? nullptr : &star;
    }
};
namespace Event {
int GetBit(unsigned bit) { return bit == 0x1f && event_set; }
void SetBit(unsigned bit) { if (bit == 0x1f) event_set=true; }
}
extern "C" {
signed char data_0209f2f8;
short data_0209f358[2];
int data_0209f394[2];
void GiveCoins(int player, int amount);
}
int SublevelToLevel(int level) { return level; }

// This is the recovered game function, extracted verbatim at build time.
extern "C" {
#include "hundred_coin_trigger.h"
}

int main() {
    Player player{1, 7, 120, 200, -300};
    data_0209f2f8=4; data_0209f358[1]=99;
    func_ov002_020b18f0(reinterpret_cast<char *>(&player));
    if (spawn_calls || event_set) return 1;
    data_0209f358[1]=100; data_0209f2f8=15;
    func_ov002_020b18f0(reinterpret_cast<char *>(&player));
    if (spawn_calls || event_set) return 2;
    data_0209f2f8=14;
    func_ov002_020b18f0(nullptr);
    if (spawn_calls || event_set) return 3;
    spawn_fails=true;
    func_ov002_020b18f0(reinterpret_cast<char *>(&player));
    if (spawn_calls!=1 || event_set || star.markers) return 4;
    spawn_fails=false;
    func_ov002_020b18f0(reinterpret_cast<char *>(&player));
    if (spawn_calls!=2 || !event_set || star.markers!=1 ||
        last_kind!=0xb2 || last_param!=0x20 || last_area!=7 || last_parent!=-1 ||
        last_pos.x!=120 || last_pos.y!=200+0x12c000 || last_pos.z!=-300) return 5;
    func_ov002_020b18f0(reinterpret_cast<char *>(&player));
    if (spawn_calls!=2 || star.markers!=1) return 6;
    // Exercise the original award path, including its call into the trigger.
    // This port targets the original 32-bit pointer ABI.
    static_assert(sizeof(void *) == sizeof(int), "GiveCoins requires the 32-bit host ABI");
    event_set=false; spawn_calls=0; star.markers=0;
    data_0209f394[1]=static_cast<int>(reinterpret_cast<std::intptr_t>(&player));
    data_0209f358[1]=98;
    GiveCoins(1, 1);
    if (data_0209f358[1]!=99 || spawn_calls || event_set) return 7;
    GiveCoins(1, 1);
    if (data_0209f358[1]!=100 || spawn_calls!=1 || !event_set || star.markers!=1) return 8;
    GiveCoins(1, 200);
    if (data_0209f358[1]!=255 || spawn_calls!=1 || star.markers!=1) return 9;
    GiveCoins(1, -300);
    if (data_0209f358[1]!=0 || spawn_calls!=1) return 10;
    return 0;
}
