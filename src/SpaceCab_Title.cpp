#include "SpaceCab.h"

// ----------------------------------------------------------------------------
//  The title is a level of its own (levels/00_Title.txt). Pick up the
//  customer, then leave by the gate to play, or land on the ledge with
//  SCORES or EDITOR on it. START or SELECT changes the sound.
//
void Game::titleScreen_Init() {

    this->gamePlayVariables.reset();
    this->testing = false;
    this->loadLevel(0);
    this->player.reset(this->level);
    this->player.setFaresCompleted(0);
    this->customer.setStartingPosition(0);
    this->launchCustomer(RANDOM_START_POSITION, GO_TO_GATE);
    this->moveView();
    this->gamePlayVariables.soundCounter = SOUND_COUNTER_MAX;
    this->state = GameState::TitleScreen;
    this->playTheme();

}

void Game::titleScreen() {

    if (this->gamePlayVariables.gotoCounter != 0) this->gamePlayVariables.gotoCounter--;
    if (this->gamePlayVariables.soundCounter != 0) this->gamePlayVariables.soundCounter--;

    if (this->gamePlayVariables.ouchCounter != 0) {

        this->gamePlayVariables.ouchCounter--;
        if (this->gamePlayVariables.ouchCounter == 0) this->launchCustomer(RANDOM_START_POSITION, GO_TO_GATE);

    }

    if (PC::buttons.pressed(BTN_C)) this->nextSoundSetting();

    this->drawTitle();
    this->handleInput();
    this->playerDisplay();
    this->customerDisplay();
    this->checkCollisionWithCustomer();
    this->drawGoto();
    this->drawOuch();

    if (this->gamePlayVariables.soundCounter != 0) {
        PD::drawBitmap(SCREEN_WIDTH - 32, 12, Images::Sounds[static_cast<uint8_t>(this->cookie->data.sound)]);
    }


    // Come down over the ground, or a ledge, and the landing gear lowers itself ..

    const bool scores = this->player.getX() <= TITLE_SCORES_LAND_X;
    const bool editor = this->player.getX() >= TITLE_EDITOR_LAND_X;

    if (this->player.getYDelta() > 0 && this->player.getY() >= (scores || editor ? TITLE_DOOR_TOP - 9 : TITLE_DOOR_TOP + 4)) {
        if (!this->player.isLandingGearDown()) this->toggleLandingGear();
    }


    // Landed on a ledge, with the customer aboard?

    if ((scores || editor) && this->player.isCarryingCustomer() && this->player.hasJustLanded() &&
        this->player.getY() >= TITLE_DOOR_TOP - 1 && this->player.getY() <= TITLE_DOOR_TOP + 2) {

        this->gamePlayVariables.doorIsEditors = editor;
        this->gamePlayVariables.doorRow = TITLE_DOOR_BOTTOM;
        this->gamePlayVariables.doorCounter = 0;
        this->state = GameState::TitleScreen_Door;

    }

}


// ----------------------------------------------------------------------------
//  The door rolls up, a row at a time.
//
void Game::titleScreen_Door() {

    if (this->gamePlayVariables.doorCounter == 0) {
        this->playNote(500 + ((TITLE_DOOR_BOTTOM - this->gamePlayVariables.doorRow) * 90), 60);
    }

    this->gamePlayVariables.doorCounter++;

    if (this->gamePlayVariables.doorCounter == TITLE_DOOR_FRAMES) {

        this->gamePlayVariables.doorCounter = 0;
        this->gamePlayVariables.doorRow--;

        if (this->gamePlayVariables.doorRow < TITLE_DOOR_TOP) {

            if (this->gamePlayVariables.doorIsEditors) {
                this->state = GameState::Editor_Init;
            }
            else {
                this->cookie->setLastScore(0);
                this->state = GameState::HighScore_Init;
            }

        }

    }

    this->drawTitle();
    this->playerDisplay();

}

void Game::drawTitle() {

    this->drawLevel();

    const int16_t x = -this->level.xView;
    const bool door = this->state == GameState::TitleScreen_Door;

    PD::drawBitmap(TITLE_LOGO_X + x, TITLE_LOGO_Y, Images::Title_Logo);
    PD::drawBitmap(TITLE_SCORES_X + x, TITLE_BOOTH_Y, Images::Title_Scores);
    PD::drawBitmap(TITLE_EDITOR_X + x, TITLE_BOOTH_Y, Images::Title_Editor);

    for (uint8_t y = TITLE_DOOR_TOP; y <= TITLE_DOOR_BOTTOM; y++) {

        const uint8_t colour = y % 2 == 0 ? Colour::DarkGrey : Colour::LightGrey;
        const bool open = door && y > this->gamePlayVariables.doorRow;

        if (!open || this->gamePlayVariables.doorIsEditors)     gfx_hline(TITLE_SCORES_X + 5 + x, y, 21, colour);
        if (!open || !this->gamePlayVariables.doorIsEditors)    gfx_hline(TITLE_EDITOR_X + 5 + x, y, 21, colour);

    }

}
