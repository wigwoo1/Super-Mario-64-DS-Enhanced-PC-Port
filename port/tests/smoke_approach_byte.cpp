int ApproachLinear2(int &, int, int);

static int approach_byte(unsigned char &value, int target, int step) {
    return ApproachLinear2(*reinterpret_cast<int *>(&value), target, step);
}

int main() {
    // Moneybags' opacity shares a word with its reveal phase and timer.
    alignas(int) unsigned char fields[] = {1, 2, 120, 0xa5};
    int ticks = 0;
    while (!approach_byte(fields[0], 31, 2)) {
        if (++ticks > 20 || fields[1] != 2 || fields[2] != 120 || fields[3] != 0xa5) return 1;
    }
    if (fields[0] != 31 || ticks != 14 || fields[1] != 2 || fields[2] != 120 || fields[3] != 0xa5) return 2;
    if (approach_byte(fields[0], 1, 2) || fields[0] != 29) return 3;
    fields[0] = 2;
    if (!approach_byte(fields[0], 1, 2) || fields[0] != 1) return 4;
    if (!approach_byte(fields[0], 1, 0) || approach_byte(fields[0], 31, 0) || fields[0] != 1) return 5;
    // Check the cartridge's signed-short arithmetic and byte writeback.
    fields[0] = 250;
    if (!approach_byte(fields[0], 255, -10) || fields[0] != 255) return 6;
    fields[0] = 200;
    if (!approach_byte(fields[0], 31, 300) || fields[0] != 31) return 7;
    return 0;
}
