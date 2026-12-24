#pragma once

#include "../utils/Constants.h"

struct Fuel {

    uint8_t xTile;
    uint8_t yTile;
    uint8_t fuelLeft;
    uint8_t fuelLeft_Init;

    void decFuel()                          { if (this->fuelLeft > 0) this->fuelLeft--; }

    // 0 (empty) to 3 (full).
    uint8_t getFuelLeftPerCent() const {

        uint8_t quarter = (this->fuelLeft * 4) / this->fuelLeft_Init;
        return quarter >= 4 ? 3 : quarter;

    }

};
