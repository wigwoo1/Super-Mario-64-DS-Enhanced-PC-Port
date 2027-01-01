#pragma once

#include "PlayerInput.h"
#include "ntr/input.h"

// Supply the local pen sample while the original Smart Ball update runs.
// Restore the shared player record afterward so other scenes retain ownership.
class SmartBallTouchFrame {
    unsigned slot = 16;
    unsigned char saved[4] = {};
    bool injected = false;
public:
    SmartBallTouchFrame() {
        static bool previous = false;
        const auto input = ntr::input_state();
        slot = unsigned(gActivePlayerSlot) * 4;
        if (slot < 16 && (input.touch || previous)) {
            saved[0]=gTouchHeld[slot]; saved[1]=gTouchEdge[slot];
            saved[2]=gTouchX[slot]; saved[3]=gTouchY[slot];
            gTouchHeld[slot]=input.touch ? 1 : 0;
            gTouchEdge[slot]=input.touch != previous ? 1 : 0;
            gTouchX[slot]=static_cast<unsigned char>(input.touch_x);
            gTouchY[slot]=static_cast<unsigned char>(input.touch_y);
            injected=true;
        }
        previous=input.touch;
    }
    ~SmartBallTouchFrame() {
        if (injected) {
            gTouchHeld[slot]=saved[0]; gTouchEdge[slot]=saved[1];
            gTouchX[slot]=saved[2]; gTouchY[slot]=saved[3];
        }
    }
    SmartBallTouchFrame(const SmartBallTouchFrame&) = delete;
    SmartBallTouchFrame& operator=(const SmartBallTouchFrame&) = delete;
};
