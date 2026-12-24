#include "SpaceCab.h"
#include "sounds/Sounds.h"

void Game::setup(GameCookie *cookie) {

    this->cookie = cookie;
    audio::begin(Sounds::EFFECTS, sizeof(Sounds::EFFECTS) / sizeof(Sounds::EFFECTS[0]), cookie->data.sound != SoundSetting::None);

}

void Game::loop() {

    PD::clear();
    PC::buttons.pollButtons();

    switch (this->state) {

        case GameState::SplashScreen_Init:
            this->state = GameState::SplashScreen;
            [[fallthrough]];

        case GameState::SplashScreen:
            this->splashScreen();
            break;

        case GameState::TitleScreen_Init:
            this->titleScreen_Init();
            [[fallthrough]];

        case GameState::TitleScreen:
            this->titleScreen();
            break;

        case GameState::TitleScreen_Door:
            this->titleScreen_Door();
            break;

        case GameState::PlayGame_InitGame:
            this->gamePlayVariables.levelNumber = 1;
            this->initGame();
            [[fallthrough]];

        case GameState::PlayGame_LevelIntroduction_Init:
            audio::stopMusic();
            this->loadLevel(this->gamePlayVariables.levelNumber);
            this->state = GameState::PlayGame_LevelIntroduction;
            [[fallthrough]];

        case GameState::PlayGame_LevelIntroduction:
            this->drawLevelStart();
            this->nextState = GameState::PlayGame_FlashingCar;
            break;

        case GameState::PlayGame_InitLevel:
            this->initLevel();
            this->state = this->nextState;
            [[fallthrough]];

        case GameState::PlayGame_FlashingCar:
        case GameState::PlayGame:
            this->inGame();
            break;

        case GameState::MaxLevelCompleted:
            this->drawMaxLevelCompleted();
            break;

        case GameState::GameOver_Init:
            this->state = GameState::GameOver;
            [[fallthrough]];

        case GameState::GameOver:
            this->gameoverScreen();
            break;

        case GameState::HighScore_Init:
            this->highScore_Init();
            [[fallthrough]];

        case GameState::HighScore:
            this->highScore();
            break;

        case GameState::Editor_Init:
            this->editor_Init();
            [[fallthrough]];

        case GameState::Editor:
            this->editor();
            break;

    }

    if (this->state == GameState::TitleScreen || (this->state == GameState::PlayGame && !this->gamePlayVariables.paused)) {
        this->moveCab();
    }

}
