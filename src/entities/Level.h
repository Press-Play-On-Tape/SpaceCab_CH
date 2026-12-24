#pragma once

#include "../platform/CHGamePlatform.h"
#include "../utils/Constants.h"
#include "Fuel.h"

// A level as it is stored, in flash (src/levels/Levels.cpp, from
// levels/*.txt) and in the save (the player's own): these bytes, then the
// tiles in runs, (length - 1) << 4 | tile, going on from row to row.
namespace LevelRecord {

    constexpr uint8_t NAME = 0;                         // padded with zeros
    constexpr uint8_t WIDTH = NAME + LEVEL_NAME_LENGTH;
    constexpr uint8_t HEIGHT = WIDTH + 1;
    constexpr uint8_t CAB_X = HEIGHT + 1;               // 2 bytes, in pixels
    constexpr uint8_t CAB_Y = CAB_X + 2;                // 2 bytes
    constexpr uint8_t FUEL = CAB_Y + 2;                 // / 10
    constexpr uint8_t FARES = FUEL + 1;
    constexpr uint8_t GATE = FARES + 1;                 // / 10
    constexpr uint8_t SIDES = GATE + 1;                 // 2 bytes: a bit a sign, 1 if its customer waits on the right
    constexpr uint8_t RUN_COUNT = SIDES + 2;
    constexpr uint8_t RUNS = RUN_COUNT + 1;

    constexpr uint8_t SAVED_RUNS_MAX = 181;             // the save is 244 bytes, with the scores
    constexpr uint8_t SAVED_SIZE = RUNS + SAVED_RUNS_MAX;

}

class Level {

    private:

        char _name[LEVEL_NAME_LENGTH + 1] = {};
        uint8_t _number = 0;
        uint8_t _width = 0;                             // in tiles
        uint8_t _height = 0;
        int16_t _cabX = 0;
        int16_t _cabY = 0;
        uint16_t _fuelMax = 0;
        uint8_t _faresRequired = 0;
        uint16_t _gateInterval = 0;                     // Period of time internal gate is open.
        uint16_t _gateCounter = 0;                      // Gate open countdown.
        bool _exitOpen = false;                         // the gate in the top row

        uint8_t _stopCount = 0;
        uint8_t _signX[STOPS_MAX];
        uint8_t _signY[STOPS_MAX];
        uint16_t _sides = 0;

        Fuel _fuels[FUEL_TILES_MAX];
        uint8_t _fuelCount = 0;

        uint8_t _tiles[LEVEL_TILES_MAX / 2];            // two a byte, the left one in the high 4 bits

    public:

        // Where the screen's top left corner is in the level.
        int16_t xView = 0;
        int16_t yView = 0;

        char *getName()                                 { return this->_name; }
        uint8_t getNumber() const                       { return this->_number; }
        uint8_t getWidthInTiles() const                 { return this->_width; }
        uint8_t getHeightInTiles() const                { return this->_height; }
        int16_t getWidth() const                        { return this->_width * TILE_SIZE; }
        int16_t getHeight() const                       { return this->_height * TILE_SIZE; }
        int16_t getCabX() const                         { return this->_cabX; }
        int16_t getCabY() const                         { return this->_cabY; }
        uint16_t getFuelMax() const                     { return this->_fuelMax; }
        uint8_t getFaresRequired() const                { return this->_faresRequired; }
        uint16_t getGateInterval() const                { return this->_gateInterval; }
        uint8_t getNumberOfStops() const                { return this->_stopCount; }

        uint8_t getSignX(uint8_t i) const               { return this->_signX[i]; }
        uint8_t getSignY(uint8_t i) const               { return this->_signY[i]; }
        uint8_t getCustomerX(uint8_t i) const           { return this->_signX[i] + ((this->_sides >> i) & 1 ? 1 : -1); }

        void setCab(int16_t x, int16_t y)               { this->_cabX = x; this->_cabY = y; }
        void setFuelMax(uint16_t val)                   { this->_fuelMax = val; }
        void setFaresRequired(uint8_t val)              { this->_faresRequired = val; }
        void setGateInterval(uint16_t val)              { this->_gateInterval = val; }

        void load(uint8_t number, const uint8_t *record);
        void clear(uint8_t number, uint8_t width, uint8_t height);
        void resize(uint8_t width, uint8_t height);

        // Writes the level, to save it. False if it has too many runs of tiles.
        bool store(uint8_t *record);

        // The tile as designed: EMPTY off the sides, BRICK below.
        uint8_t getTile(int16_t x, int16_t y) const;
        void setTile(uint8_t x, uint8_t y, uint8_t tile);

        // The tile as it is now: with the gates open or shut, and the lever.
        uint8_t getLevelData(int16_t x, int16_t y) const;

        Fuel &getFuel(uint8_t x, uint8_t y);

        // Which side of a sign its customer can stand on: 1, -1, or 0 for neither.
        int8_t customerSide(int16_t x, int16_t y) const;

        void openExit()                                 { this->_exitOpen = true; }
        void openInternalGate()                         { this->_gateCounter = this->_gateInterval; }
        void decInternalGateCounter()                   { if (this->_gateCounter > 0) this->_gateCounter--; }

    private:

        void findStops();
        bool isGround(int16_t x, int16_t y) const;
        bool isBlank(int16_t x, int16_t y) const;

};
