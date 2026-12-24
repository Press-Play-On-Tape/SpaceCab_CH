#include "SpaceCab.h"

// How the stars fly out from the middle, in 1/256 of a pixel a frame.
static const int16_t offsets[MAX_STARS][2] = {
    { 256, 0 },     { 237, 98 },    { 181, 181 },   { 98, 237 },    { 0, 256 },     { -98, 237 },   { -181, 181 },  { -237, 98 },
    { -256, 0 },    { -237, -98 },  { -181, -181 }, { -98, -237 },  { 0, -256 },    { 98, -237 },   { 181, -181 },  { 237, -98 },
    { 354, 0 },     { 237, 98 },    { 181, 181 },   { 98, 237 },    { 0, 256 },     { -98, 237 },   { -181, 181 },  { -237, 98 },
    { -256, 98 },   { -237, -98 },  { -181, -181 }, { -98, -237 },  { 0, -256 },    { 237, -237 },  { 181, -181 },  { 237, -98 },
};

void Game::drawStarfield() {

    int16_t *xs = this->gamePlayVariables.starX;
    int16_t *ys = this->gamePlayVariables.starY;

    for (uint8_t i = 0; i < MAX_STARS; i++) {

        if (!this->gamePlayVariables.starsInitialised) {
            xs[i] = (SCREEN_WIDTH / 2) << 8;
            ys[i] = (SCREEN_HEIGHT / 2) << 8;
        }

        // Kept from wrapping round: 128 << 8 is one more than an int16_t holds.

        const int32_t x = xs[i] + (offsets[i][0] * (i > MAX_STARS / 2 ? 2 : 1));
        const int32_t y = ys[i] + (offsets[i][1] * (i % 3 == 0 ? 2 : 1));
        const bool off = x < 0 || y < 0 || x >= (SCREEN_WIDTH << 8) || y >= (SCREEN_HEIGHT << 8);

        xs[i] = off ? (SCREEN_WIDTH / 2) << 8 : x;
        ys[i] = off ? (SCREEN_HEIGHT / 2) << 8 : y;

        gfx_pixel(xs[i] >> 8, ys[i] >> 8, Colour::LightGrey);

    }

    this->gamePlayVariables.starsInitialised = true;

}

void Game::drawLevelStart() {

    this->drawStarfield();

    const char *name = this->level.getName();
    const uint8_t width = text35Width(name) + 10 > 72 ? text35Width(name) + 10 : 72;
    const uint8_t x = (SCREEN_WIDTH - width) / 2;

    PD::fillRect(x, 55, width, 18, Colour::Black);
    gfx_hline(x + 1, 57, width - 2, Colour::Orange);
    gfx_hline(x + 1, 70, width - 2, Colour::Orange);
    PD::printCentred(61, name, Colour::LightGrey);

    if (PC::buttons.pressed(BTN_A)) this->state = GameState::PlayGame_InitLevel;

}

void Game::drawMaxLevelCompleted() {

    this->drawStarfield();

    PD::fillRect(19, 46, 90, 36, Colour::Black);
    gfx_hline(20, 47, 88, Colour::Orange);
    gfx_hline(20, 80, 88, Colour::Orange);
    PD::drawBitmap(23, 52, Images::Badge);
    PD::print(52, 56, "You completed", Colour::LightGrey);
    PD::print(52, 66, "all levels!", Colour::LightGrey);

    if (PC::buttons.pressed(BTN_A)) this->state = GameState::GameOver_Init;

}

void Game::gameoverScreen() {

    this->scrollingBackground();

    PD::drawBitmap(26, 44, Images::GameOver);
    PD::print(41, 71, "SCORE:", Colour::LightGrey);
    PD::printNumber(68, 71, this->player.getScore(), 5, Colour::LightGrey);

    if (PC::buttons.pressed(BTN_A) || PC::buttons.pressed(BTN_B)) {
        this->cookie->setLastScore(this->player.getScore());
        this->state = GameState::HighScore_Init;
    }

}
