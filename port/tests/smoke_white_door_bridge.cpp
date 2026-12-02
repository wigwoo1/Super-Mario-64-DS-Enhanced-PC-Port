// Exercise the actual flat native wrapper with the original Player caller's
// (spawned Star address, Player pointer) contract. This is ABI coverage, not
// gameplay, save or prerequisite acceptance.
#include <cstdio>
#include <cstring>

static_assert(sizeof(void *) == 4, "Original flat bridge requires x86 pointers");
static void *receiver;
static void *player_argument;
static unsigned calls;

struct daStar_c {
    unsigned sentinel;
    void func_ov002_020e7090(int player) {
        receiver = this;
        player_argument = reinterpret_cast<void *>(player);
        ++calls;
    }
};

extern "C" {
#include "white_door_bridge.inc"
}

int main() {
    daStar_c stars[] = {{0x10203040}, {0x50607080}, {0x90a0b0c0}};
    unsigned players[][4] = {{1, 2, 3, 4}, {5, 6, 7, 8}, {9, 10, 11, 12}};
    unsigned original_players[3][4];
    std::memcpy(original_players, players, sizeof(players));
    for (unsigned i = 0; i != 3; ++i) {
        calls = 0;
        receiver = player_argument = nullptr;
        const unsigned sentinel = stars[i].sentinel;
        // Same argument order and widths as Player::func_ov002_020c8714.
        _ZN8daStar_c19func_ov002_020e7090Ei(reinterpret_cast<int>(&stars[i]), players[i]);
        if (calls != 1 || receiver != &stars[i] || player_argument != players[i]) {
            std::fprintf(stderr, "FAIL: native white-door bridge exchanged Star receiver and Player argument\n");
            return 1;
        }
        if (stars[i].sentinel != sentinel || std::memcmp(players, original_players, sizeof(players))) {
            std::fprintf(stderr, "FAIL: bridge changed unrelated object storage\n");
            return 1;
        }
    }
    std::puts("PASS: actual native Star bridge retains original receiver/player order for three distinct object pairs");
    return 0;
}
