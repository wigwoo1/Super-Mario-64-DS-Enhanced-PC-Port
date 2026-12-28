#include <cstdint>
#include <cstdio>

static int data_0209f2f8 = 19;
namespace ntr {
static int neutral_controls = 0;
static void input_test_controls(bool active, int buttons, int x, int y) {
    if (active && buttons == 0 && x == 0 && y == 0) ++neutral_controls;
}
}

static bool guard(bool enemy, unsigned uid, uint64_t now, unsigned waypoint) {
#include "moneybags_pursuit_guard.h"
    return false;
}

int main() {
    if (guard(true, 10, 100, 3)) return 1;
    if (guard(true, 10, 1299, 3)) return 2;
    if (!guard(true, 10, 1300, 3) || ntr::neutral_controls != 1) return 3;
    if (!guard(true, 10, 1301, 3) || ntr::neutral_controls != 2) return 4;
    if (guard(true, 11, 1302, 3)) return 5;
    if (guard(false, 11, 2500, 3)) return 6;
    if (guard(true, 11, 2600, 3)) return 7;
    if (!guard(true, 11, 3800, 3)) return 8;
    return 0;
}
