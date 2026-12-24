#include "SpaceCab.h"

constexpr uint8_t HIGH_SCORE_TOP = 52;
constexpr uint8_t HIGH_SCORE_VERT_SPACING = 10;
constexpr uint8_t HIGH_SCORE_HORIZ_SPACING = 5;
constexpr uint8_t HIGH_SCORE_LETTERS_LEFT = 37;
constexpr uint8_t HIGH_SCORE_NUMBERS_LEFT = 72;
constexpr uint8_t HIGH_SCORE_RIGHT = 97;

void Game::highScore_Init() {

    this->cursor = 0;
    this->state = GameState::HighScore;

}

void Game::highScore() {

    const uint8_t index = this->cookie->lastScoreIndex;

    if (index != NO_SCORE) {

        char &letter = this->cookie->data.initials[index][this->cursor];

        if (PC::buttons.repeat(BTN_UP, 16))         letter = letter == 'Z' ? 'A' : letter + 1;
        else if (PC::buttons.repeat(BTN_DOWN, 16))  letter = letter == 'A' ? 'Z' : letter - 1;

        if (PC::buttons.pressed(BTN_LEFT) && this->cursor > 0)  this->cursor--;
        if (PC::buttons.pressed(BTN_RIGHT) && this->cursor < 2) this->cursor++;

        if (PC::buttons.pressed(BTN_A)) {
            this->cookie->save();
            this->cookie->lastScoreIndex = NO_SCORE;
        }

    }
    else if (PC::buttons.pressed(BTN_A) || PC::buttons.pressed(BTN_B)) {

        this->state = GameState::TitleScreen_Init;

    }


    // Render the state ..

    this->scrollingBackground();
    PD::drawBitmap(28, 26, Images::HighScore);

    for (uint8_t i = 0; i < 5; i++) {

        const uint8_t y = HIGH_SCORE_TOP + (i * HIGH_SCORE_VERT_SPACING);
        const bool editing = i == index;
        const uint8_t colour = editing ? Colour::White : Colour::LightGrey;

        if (editing) {
            PD::drawBitmap(HIGH_SCORE_LETTERS_LEFT - 8, y - 2, Images::HighScore_Highlight);
            PD::drawBitmap(HIGH_SCORE_RIGHT + 4, y - 2, Images::HighScore_Highlight);
        }

        for (uint8_t x = 0; x < 3; x++) {
            if (editing && x == this->cursor && PC::frameCount % 48 >= 24) continue;
            PD::print(HIGH_SCORE_LETTERS_LEFT + (x * HIGH_SCORE_HORIZ_SPACING), y, this->cookie->data.initials[i][x], colour);
        }

        uint16_t score = this->cookie->data.score[i];

        for (int8_t x = 4; x >= 0; x--) {
            PD::print(HIGH_SCORE_NUMBERS_LEFT + (x * HIGH_SCORE_HORIZ_SPACING), y, static_cast<char>('0' + (score % 10)), colour);
            score /= 10;
        }

    }

}
