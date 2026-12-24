#include <Arduino.h>
#line 1 "/Users/simonholmes/projects/SpaceCab_CH/SpaceCab_CH.ino"
// Space Cab, for CHGame.
//
// Pick up the customers, take them where they want to go, and leave through
// the gate in the roof. The original is Press Play On Tape's Pokitto game
// (its files are kept in original/), itself from the Arduboy game by
// @Vampirics and @filmote: a tribute to Space Taxi.
//
// The art is in art/*.png, at the size it is drawn: edit those, then run
// python3 scripts/make_art.py to rebuild src/images/Sprites.*. The levels
// are in levels/*.txt: python3 scripts/make_levels.py.

// Arduino finds libraries from the sketch's own includes, so both are named here.
#include <CHGame.h>
#include <CHGfx.h>

#include "src/SpaceCab.h"
#include "src/utils/Palettes.h"

Game game;
GameCookie cookie;

void setup() {

    chgame.boot();
    dbg::begin("SPACECAB 1.0");
    gfx_begin(GFX_DIV2, GFX_12BPP);
    pal::init(Palettes::Splash);        // the splash's own colours; the game's come in after it
    pal::setCycling(false);             // 14 and 15 are the game's colours, not FX_A/FX_B
    chgame.setFrameRate(60);

    cookie.load();
    game.setup(&cookie);

}

void loop() {

    dbg::poll();
    if (!chgame.nextFrame()) return;
    chgame.pollButtons();

    pal::tick();
    audio::update();
    gfx_wait();                         // the last frame has gone: draw this one
    cookie.flush();                     // a changed save is written here, clear of the flush
    pal::commit();

    game.loop();                        // the original game updates and draws in one pass

    gfx_flushAsync();

}
