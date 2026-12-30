#pragma once
#include <cstdint>

namespace ntr {

// Local progression awards corresponding to reference achievements 91455-91461.
// Profile storage and notification state are independent of cartridge saves.
void achievement_star_credit(unsigned before, unsigned after);
// Return a slide-in phase in 1..12, or zero when the popup is hidden.
unsigned achievement_banner_phase(uint64_t tick, bool safe_to_display, bool enabled);
// The active award ID distinguishes banners in the cached HUD layer.
unsigned achievement_banner_id();
void achievement_draw_banner(uint32_t *pixels, unsigned width, unsigned height, unsigned phase);

}

extern "C" void pc_achievement_star_credit(unsigned before, unsigned after);
