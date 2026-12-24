#pragma once

// The art: every picture is a PNG in art/, built into Sprites.h / Sprites.cpp
// by scripts/make_art.py. The sets the game picks from by number are here
// (Images.cpp). Those of the cab go by which way it faces: 0 right, 1 left.

#include "Sprites.h"

namespace Images {

    extern const uint8_t * const Cab[2];
    extern const uint8_t * const Cab_Gear[2];           // landing gear down
    extern const uint8_t * const Thruster[2][2];        // two frames each way
    extern const uint8_t * const Explode[4][2];         // played from the last to the first
    extern const uint8_t * const Customer_Wave[2];
    extern const uint8_t * const Customer_Left[2];
    extern const uint8_t * const Customer_Right[2];
    extern const uint8_t * const Hail_Numbers[9];
    extern const uint8_t * const Dollars[5];
    extern const uint8_t * const Arrows[8];             // by Direction
    extern const uint8_t * const Sounds[4];             // by SoundSetting

}
