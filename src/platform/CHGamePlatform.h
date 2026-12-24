#pragma once

// -----------------------------------------------------------------------------
//  The parts of the Pokitto library Space Cab used, rebuilt on CHGame's.
//  Everything draws in the screen's pixels, 128 x 128.
// -----------------------------------------------------------------------------

#include <Arduino.h>
#include <CHGame.h>

#define BTN_LEFT    0
#define BTN_UP      1
#define BTN_RIGHT   2
#define BTN_DOWN    3
#define BTN_A       4
#define BTN_B       5
#define BTN_C       6
#define NUM_BTN     7

namespace CHGamePlatform {

    // The Pokitto's buttons: a count of the frames each has been held
    // (0 = up, 1 = went down this poll, 0xFFFF = came up this poll).
    // C, the Pokitto's third button, is START or SELECT.
    class Buttons {

        public:

            void pollButtons();

            bool pressed(uint8_t b) const                   { return states[b] == 1; }
            bool held(uint8_t b) const                      { return states[b] != 0 && states[b] != 0xFFFF; }

            // Went down this frame, then again every period frames while held.
            bool repeat(uint8_t b, uint8_t period) const    { return held(b) && (period <= 1 || states[b] % period == 1); }

        private:

            uint16_t states[NUM_BTN] = {};

    };

    struct Core {

        static Buttons buttons;
        static uint32_t &frameCount;

    };

    class Display {

        public:

            static void clear(uint8_t c = 0)                { gfx_clear(c); }

            // A sprite (src/images/Sprites.h).
            static void drawBitmap(int16_t x, int16_t y, const uint8_t *image) { sprite4(image, x, y); }

            // A tile, 8 x 8 or 4 x 4 (the small ones' x must be even).
            static void drawTile(int16_t x, int16_t y, const uint32_t *tile);
            static void drawTileSmall(int16_t x, int16_t y, const uint16_t *tile);

            static void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c) { gfx_fillRect(x, y, w, h, c); }
            static void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c);

            // Text in the 3 x 5 font, 4 pixels a character. printNumber pads with
            // zeros to the number of figures given.
            static void print(int16_t x, int16_t y, const char *s, uint8_t c) { text35(x, y, s, c); }
            static void print(int16_t x, int16_t y, char ch, uint8_t c);
            static void printCentred(int16_t y, const char *s, uint8_t c) { text35((GFX_W + 1 - text35Width(s)) / 2, y, s, c); }
            static void printNumber(int16_t x, int16_t y, uint16_t value, uint8_t figures, uint8_t c);

    };

}

// Random numbers, lo .. hi - 1, as the Pokitto's random() gave them (an
// xorshift here: newlib's rand() costs flash).
void rndSeed(uint32_t seed);
int32_t rnd(int32_t lo, int32_t hi);

using PC = CHGamePlatform::Core;
using PD = CHGamePlatform::Display;
