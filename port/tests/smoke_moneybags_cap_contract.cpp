// Compile the original methods against minimal recording substitutes.
// This checks reward routing, not the full in-game collision or animation.
#include <cstdio>

struct Player {
    unsigned short mCapFlags = 0;
    unsigned direct = 0, egg = 0;
    bool invalid = false;
    int IsCollectingCap();
    void RegisterEggCoinCount(unsigned count, bool a, bool b) {
        if (a || b) invalid = true;
        egg += count;
    }
};

void GivePlayerCoins(Player &p, unsigned count, int mode) {
    if (mode) p.invalid = true;
    p.direct += count;
}

struct daGmch_c {
    unsigned deaths = 0;
    void KillAndTrackInDeathTable() { ++deaths; }
    void OnTurnIntoEgg(Player &player);
};

#include "moneybags_cap_contract_methods.h"

int main() {
    for (unsigned flags = 0; flags <= 0xffff; ++flags) {
        Player player;
        player.mCapFlags = static_cast<unsigned short>(flags);
        daGmch_c actor;
        actor.OnTurnIntoEgg(player);
        const bool cap = flags != 0 && (flags & 7) < 5;
        if (player.direct != (cap ? 5u : 0u) ||
            player.egg != (cap ? 0u : 5u) || player.invalid || actor.deaths != 1) {
            std::fprintf(stderr, "Moneybags reward mismatch for cap flags %u\n", flags);
            return 1;
        }
    }
    return 0;
}
