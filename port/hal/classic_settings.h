#pragma once
#include <cstdlib>
namespace pc_classic {
// Explicit experiment flags remain available for isolated developer probes.
inline bool experiment_enabled(const char *name, bool setting) {
    const char *override_value = std::getenv(name);
    return override_value ? override_value[0] == '1' : setting;
}
}
