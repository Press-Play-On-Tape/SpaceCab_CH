#pragma once

// -----------------------------------------------------------------------------
//  Sound on CHGame's buzzer.
//
//  The Pokitto streamed voices, effects and a theme from its SD card
//  (original/music/SPCAB_FILES). CHGame plays one note at a time, so each
//  effect is a step table (a pitch, the pitch it sweeps to, a length), and
//  the theme is a new tune written for the buzzer. The game plays the
//  customers' sounds 5 semitones higher for the women.
// -----------------------------------------------------------------------------

#include <CHGame.h>
#include "../utils/Constants.h"

namespace Sounds {

    // A customer run over: a yelp, down.
    AUDIO_STEPS(OUCH) = { AUDIO_STEP(1300, 1700, 50), AUDIO_STEP(1700, 500, 220) };

    // Paid: ker-ching.
    AUDIO_STEPS(KACHING) = { AUDIO_STEP(1600, 0, 40), AUDIO_REST(30), AUDIO_STEP(2637, 0, 60), AUDIO_STEP(3520, 0, 200) };

    // The cab blows up: a ragged rumble, down.
    AUDIO_STEPS(EXPLOSION) = { AUDIO_STEP(900, 200, 60), AUDIO_STEP(700, 160, 70), AUDIO_STEP(1000, 140, 80),
                               AUDIO_STEP(500, 120, 100), AUDIO_STEP(400, 100, 140), AUDIO_STEP(240, 80, 260) };

    // "Hey, taxi!": a two-note whistle.
    AUDIO_STEPS(HAIL) = { AUDIO_STEP(1200, 1900, 110), AUDIO_REST(60), AUDIO_STEP(1500, 2100, 90), AUDIO_STEP(2100, 1200, 170) };

    // "To the gate": up, up and away.
    AUDIO_STEPS(TO_GATE) = { AUDIO_STEP(1047, 0, 80), AUDIO_STEP(1319, 0, 80), AUDIO_STEP(1568, 0, 80), AUDIO_STEP(2093, 2600, 220) };

    // "Take me to ..": a chirp, then as many blips as the sign's number.
    #define BLIP AUDIO_REST(80), AUDIO_STEP(2000, 0, 60)
    AUDIO_STEPS(GO_TO) = { AUDIO_STEP(1000, 1600, 120), AUDIO_REST(60), BLIP, BLIP, BLIP, BLIP, BLIP, BLIP, BLIP, BLIP, BLIP };
    #undef BLIP
    #define GO_TO_SIGN(n) { GO_TO, 2 + ((n) * 2), 3 }

    // In the order of SoundEffect (src/utils/Constants.h), with their priorities.
    static const audio::Effect EFFECTS[] = {
        AUDIO_EFFECT(OUCH, 4),
        AUDIO_EFFECT(KACHING, 4),
        AUDIO_EFFECT(EXPLOSION, 5),
        AUDIO_EFFECT(HAIL, 2),
        AUDIO_EFFECT(TO_GATE, 3),
        GO_TO_SIGN(1), GO_TO_SIGN(2), GO_TO_SIGN(3), GO_TO_SIGN(4), GO_TO_SIGN(5),
        GO_TO_SIGN(6), GO_TO_SIGN(7), GO_TO_SIGN(8), GO_TO_SIGN(9),
    };

    static_assert(sizeof(EFFECTS) / sizeof(EFFECTS[0]) == static_cast<uint8_t>(SoundEffect::Count), "an effect for each SoundEffect");


    // The theme, on the title and the high scores: (MIDI note, length) pairs, 0 = a rest.
    static const uint8_t THEME_NOTES[] = {
        84,2, 88,1, 91,2, 93,1, 91,2,   0,1, 88,1, 91,2,  0,4,
        84,2, 88,1, 91,2, 93,1, 96,2,   0,1, 93,1, 91,2,  0,4,
        89,2, 93,1, 96,2, 98,1, 96,2,   0,1, 93,1, 89,2,  0,4,
        91,2, 88,1, 86,2, 88,1, 84,4,   0,2, 79,1, 83,1,  0,2,
    };

    static const audio::Melody THEME = { THEME_NOTES, sizeof(THEME_NOTES) / 2, 110, 16 };

}
