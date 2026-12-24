#include "Level.h"

using namespace LevelRecord;

void Level::load(uint8_t number, const uint8_t *record) {

    memcpy(this->_name, record + NAME, LEVEL_NAME_LENGTH);
    this->_number = number;
    this->_width = record[WIDTH];
    this->_height = record[HEIGHT];
    this->_cabX = record[CAB_X] | (record[CAB_X + 1] << 8);
    this->_cabY = record[CAB_Y] | (record[CAB_Y + 1] << 8);
    this->_fuelMax = record[FUEL] * 10;
    this->_faresRequired = record[FARES];
    this->_gateInterval = record[GATE] * 10;
    this->_sides = record[SIDES] | (record[SIDES + 1] << 8);
    this->_gateCounter = 0;
    this->_exitOpen = false;
    this->_fuelCount = 0;

    uint8_t x = 0;
    uint8_t y = 0;

    for (uint8_t i = 0; i < record[RUN_COUNT]; i++) {

        const uint8_t run = record[RUNS + i];
        const uint8_t tile = run & 0x0F;

        for (uint8_t n = 0; n <= (run >> 4) && y < this->_height; n++) {

            this->setTile(x, y, tile);

            if (tile == FUEL1 && this->_fuelCount < FUEL_TILES_MAX) {

                const uint8_t fuel = rnd(FUEL_MIN, FUEL_MAX);
                this->_fuels[this->_fuelCount++] = { x, y, fuel, fuel };

            }

            if (++x == this->_width) {
                x = 0;
                y++;
            }

        }

    }

    this->findStops();

}

void Level::clear(uint8_t number, uint8_t width, uint8_t height) {

    memset(this->_name, 0, sizeof(this->_name));
    memset(this->_tiles, 0, sizeof(this->_tiles));
    this->_number = number;
    this->_width = width;
    this->_height = height;
    this->_fuelMax = 200;
    this->_faresRequired = 4;
    this->_gateInterval = 150;
    this->_sides = 0;
    this->_stopCount = 0;
    this->_fuelCount = 0;
    this->_gateCounter = 0;
    this->_exitOpen = false;
    this->setCab(2 * TILE_SIZE, (2 * TILE_SIZE) + PLAYER_HEIGHT - LANDING_GEAR_HEIGHT);

}

// The tiles stay where they are, counted from the top left; new ones are
// empty. They are moved in place, so from the end if the rows get longer.
void Level::resize(uint8_t width, uint8_t height) {

    const uint8_t oldWidth = this->_width;
    const uint8_t oldHeight = this->_height;
    const uint16_t count = width * height;
    const bool longer = width > oldWidth;

    for (uint16_t i = 0; i < count; i++) {

        const uint16_t to = longer ? count - 1 - i : i;
        const uint8_t x = to % width;
        const uint8_t y = to / width;

        this->_width = oldWidth;
        const uint8_t tile = (x < oldWidth && y < oldHeight) ? this->getTile(x, y) : EMPTY;
        this->_width = width;
        this->setTile(x, y, tile);

    }

    this->_height = height;

    if (this->_cabX > (width - 3) * TILE_SIZE)  this->_cabX = (width - 3) * TILE_SIZE;
    if (this->_cabY > height * TILE_SIZE - (PLAYER_HEIGHT + LANDING_GEAR_HEIGHT)) this->_cabY = height * TILE_SIZE - (PLAYER_HEIGHT + LANDING_GEAR_HEIGHT);

}

bool Level::store(uint8_t *record) {

    this->findStops();
    this->_sides = 0;

    for (uint8_t i = 0; i < this->_stopCount; i++) {
        if (this->customerSide(this->_signX[i], this->_signY[i]) > 0) this->_sides |= 1 << i;
    }

    // Count the runs first: a level that does not fit must not spoil the one saved.

    const uint16_t count = this->_width * this->_height;

    for (uint8_t pass = 0; pass < 2; pass++) {

        uint16_t runs = 0;

        for (uint16_t i = 0; i < count; runs++) {

            const uint8_t tile = this->getTile(i % this->_width, i / this->_width);
            uint8_t n = 1;
            while (n < 16 && i + n < count && this->getTile((i + n) % this->_width, (i + n) / this->_width) == tile) n++;

            if (pass == 1) record[RUNS + runs] = ((n - 1) << 4) | tile;
            i += n;

        }

        if (runs > SAVED_RUNS_MAX) return false;
        record[RUN_COUNT] = runs;

    }

    memcpy(record + NAME, this->_name, LEVEL_NAME_LENGTH);
    record[WIDTH] = this->_width;
    record[HEIGHT] = this->_height;
    record[CAB_X] = this->_cabX & 0xFF;
    record[CAB_X + 1] = this->_cabX >> 8;
    record[CAB_Y] = this->_cabY & 0xFF;
    record[CAB_Y + 1] = this->_cabY >> 8;
    record[FUEL] = this->_fuelMax / 10;
    record[FARES] = this->_faresRequired;
    record[GATE] = this->_gateInterval / 10;
    record[SIDES] = this->_sides & 0xFF;
    record[SIDES + 1] = this->_sides >> 8;

    return true;

}

uint8_t Level::getTile(int16_t x, int16_t y) const {

    if (y >= this->_height) return BRICK;
    if (x < 0 || y < 0 || x >= this->_width) return EMPTY;

    const uint16_t i = (y * this->_width) + x;
    const uint8_t pair = this->_tiles[i / 2];

    return i % 2 == 0 ? pair >> 4 : pair & 0x0F;

}

void Level::setTile(uint8_t x, uint8_t y, uint8_t tile) {

    const uint16_t i = (y * this->_width) + x;
    uint8_t &pair = this->_tiles[i / 2];

    pair = i % 2 == 0 ? (pair & 0x0F) | (tile << 4) : (pair & 0xF0) | tile;

}

uint8_t Level::getLevelData(int16_t x, int16_t y) const {

    const uint8_t tile = this->getTile(x, y);

    switch (tile) {

        case GATE1:

            if (y == 0) return this->_exitOpen ? EMPTY : GATE1;
            if (this->_gateCounter > 0) return EMPTY;

            // An inside gate is upright if it has another above or below it.
            return this->getTile(x, y - 1) == GATE1 || this->getTile(x, y + 1) == GATE1 ? GATE2 : GATE1;

        case LEVE1:
            return this->_gateCounter > 0 ? LEVE2 : LEVE1;

        default:
            return tile;

    }

}

Fuel &Level::getFuel(uint8_t x, uint8_t y) {

    for (uint8_t i = 0; i < this->_fuelCount; i++) {

        if (this->_fuels[i].xTile == x && this->_fuels[i].yTile == y) return this->_fuels[i];

    }

    return this->_fuels[0];

}

// The signs, top row first, left to right: their numbers.
void Level::findStops() {

    this->_stopCount = 0;

    for (uint8_t y = 0; y < this->_height; y++) {

        for (uint8_t x = 0; x < this->_width; x++) {

            if (this->getTile(x, y) == SIGN1 && this->_stopCount < STOPS_MAX) {

                this->_signX[this->_stopCount] = x;
                this->_signY[this->_stopCount++] = y;

            }

        }

    }

}

bool Level::isGround(int16_t x, int16_t y) const {

    if (x < 0 || x >= this->_width) return false;

    switch (this->getTile(x, y)) {

        case BRICK:
        case GRASS:
        case PLAT1:
        case SHADE:
        case ROCKS:
        case METAL:
        case SAND1:
            return true;

        default:
            return false;

    }

}

bool Level::isBlank(int16_t x, int16_t y) const {

    if (x < 0 || x >= this->_width) return false;

    switch (this->getTile(x, y)) {

        case EMPTY:
        case EDGE1:
        case GRASS:
        case LEVE1:
            return true;

        default:
            return false;

    }

}

int8_t Level::customerSide(int16_t x, int16_t y) const {

    const bool bl3 = this->isBlank(x - 3, y);
    const bool bl2 = this->isBlank(x - 2, y);
    const bool bl1 = this->isBlank(x - 1, y);
    const bool br1 = this->isBlank(x + 1, y);
    const bool br2 = this->isBlank(x + 2, y);
    const bool br3 = this->isBlank(x + 3, y);

    const bool gl3 = this->isGround(x - 3, y + 1);
    const bool gl2 = this->isGround(x - 2, y + 1);
    const bool gl1 = this->isGround(x - 1, y + 1);
    const bool gr1 = this->isGround(x + 1, y + 1);
    const bool gr2 = this->isGround(x + 2, y + 1);
    const bool gr3 = this->isGround(x + 3, y + 1);

    if (!gl1 && gr1 && gr2 && br1 && br2)                                           return 1;
    if (gl2 && gl1 && !gr1 && bl2 && bl1)                                           return -1;
    if (!gl2 && gl1 && gr1 && gr2 && bl1 && br1 && br2)                             return -1;
    if (gl2 && gl1 && gr1 && !gr2 && bl2 && bl1 && br1)                             return 1;
    if (gl2 && gl1 && gr1 && gr2 && !bl2 && bl1 && br1 && br2)                      return -1;
    if (gl2 && gl1 && gr1 && gr2 && bl2 && bl1 && br1 && !br2)                      return 1;
    if (gl3 && gl2 && gl1 && bl3 && bl2 && bl1)                                     return -1;
    if (gr1 && gr2 && gr3 && br1 && br2 && br3)                                     return 1;
    if (gl2 && gl1 && gr1 && gr2 && bl2 && bl1 && br1 && br2)                       return rnd(0, 2) == 0 ? -1 : 1;

    return 0;

}
