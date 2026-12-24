#include "CHGamePlatform.h"

namespace CHGamePlatform {

    // -------------------------------------------------------------------------
    //  Buttons

    Buttons Core::buttons;
    uint32_t &Core::frameCount = chgame.frameCount;

    void Buttons::pollButtons() {

        const uint8_t now = chgame.buttons();
        static const uint8_t masks[NUM_BTN] = {
            LEFT_BUTTON, UP_BUTTON, RIGHT_BUTTON, DOWN_BUTTON, A_BUTTON, B_BUTTON, START_BUTTON | SELECT_BUTTON
        };

        for (uint8_t i = 0; i < NUM_BTN; i++) {

            if (now & masks[i]) {
                if (states[i] == 0xFFFF) states[i] = 0;
                if (states[i] < 0xFFFE) states[i]++;
            }
            else {
                states[i] = held(i) ? 0xFFFF : 0;
            }

        }

    }


    // -------------------------------------------------------------------------
    //  Display
    //
    //  A screenful of level is 256 tiles, too many for sprite4() at 60 frames
    //  a second, so the tiles are solid blocks copied a word (8 pixels) at a
    //  time. The framebuffer has the left pixel in the low 4 bits, as the
    //  tiles do.

    void Display::drawTile(int16_t x, int16_t y, const uint32_t *tile) {

        if (x <= -8 || x >= GFX_W || y <= -8 || y >= GFX_H) return;

        const int16_t column = x >> 3;                  // the word its left edge is in (-1: off the left)
        const uint8_t shift = (x & 7) * 4;

        int8_t from = y < 0 ? -y : 0;
        int8_t to = y > GFX_H - 8 ? GFX_H - y : 8;

        uint32_t *row = reinterpret_cast<uint32_t *>(gfx_fb) + (y + from) * (GFX_FB_STRIDE / 4);

        if (shift == 0) {

            for (int8_t i = from; i < to; i++, row += GFX_FB_STRIDE / 4) row[column] = tile[i];
            return;

        }

        const uint32_t mask = 0xFFFFFFFFu << shift;     // the pixels that are the tile's in the first word
        const bool left = column >= 0;
        const bool right = column + 1 < GFX_W / 8;

        for (int8_t i = from; i < to; i++, row += GFX_FB_STRIDE / 4) {
            if (left)  row[column] = (row[column] & ~mask) | (tile[i] << shift);
            if (right) row[column + 1] = (row[column + 1] & mask) | (tile[i] >> (32 - shift));
        }

    }

    void Display::drawTileSmall(int16_t x, int16_t y, const uint16_t *tile) {

        const int16_t column = x >> 1;

        for (uint8_t i = 0; i < 4; i++, y++) {

            if (y < 0 || y >= GFX_H) continue;

            uint8_t *row = gfx_fb + y * GFX_FB_STRIDE;
            if (column >= 0 && column < GFX_FB_STRIDE)          row[column] = tile[i] & 0xFF;
            if (column + 1 >= 0 && column + 1 < GFX_FB_STRIDE)  row[column + 1] = tile[i] >> 8;

        }

    }

    void Display::drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c) {

        gfx_hline(x, y, w, c);
        gfx_hline(x, y + h - 1, w, c);
        gfx_vline(x, y, h, c);
        gfx_vline(x + w - 1, y, h, c);

    }

    void Display::print(int16_t x, int16_t y, char ch, uint8_t c) {

        const char s[2] = { ch, 0 };
        text35(x, y, s, c);

    }

    void Display::printNumber(int16_t x, int16_t y, uint16_t value, uint8_t figures, uint8_t c) {

        char buffer[6];
        buffer[figures] = 0;

        for (uint8_t i = figures; i > 0; i--) {
            buffer[i - 1] = '0' + (value % 10);
            value /= 10;
        }

        text35(x, y, buffer, c);

    }

}


// -----------------------------------------------------------------------------
//  Random numbers

static uint32_t rndState = 0x9E3779B9;

void rndSeed(uint32_t seed) {

    rndState = seed != 0 ? seed : 0x9E3779B9;

}

int32_t rnd(int32_t lo, int32_t hi) {

    if (lo >= hi) return lo;

    uint32_t x = rndState;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rndState = x;

    return lo + (int32_t)(x % (uint32_t)(hi - lo));

}
