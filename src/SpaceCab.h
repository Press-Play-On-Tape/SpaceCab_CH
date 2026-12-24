#pragma once

#include "platform/CHGamePlatform.h"
#include "utils/Constants.h"
#include "utils/Palettes.h"
#include "utils/Structs.h"
#include "utils/Utils.h"
#include "utils/GameCookie.h"
#include "entities/Level.h"
#include "entities/Player.h"
#include "entities/Customer.h"
#include "images/Images.h"
#include "levels/Levels.h"

class Game {

    private:

        GamePlayVariables gamePlayVariables;
        EditorVariables editorVariables;

        GameState state = GameState::SplashScreen_Init;
        GameState nextState = GameState::SplashScreen_Init;
        bool testing = false;                   // playing a level from the editor: it goes back there

        Player player;
        Customer customer;
        Level level;

        GameCookie *cookie;

        uint8_t cursor = 0;
        uint8_t maleOrFemale = 0;

    public:

        void setup(GameCookie *cookie);
        void loop();

    private:

        // SpaceCab_SplashScreen.cpp
        void splashScreen();

        // SpaceCab_Title.cpp
        void titleScreen_Init();
        void titleScreen();
        void titleScreen_Door();
        void drawTitle();

        // SpaceCab_Play.cpp
        void initGame();
        void initLevel();
        void loadLevel(uint8_t number);
        uint8_t getNumberOfLevels();
        void handleInput();
        void launchCustomer(uint8_t startPosition, uint8_t endPosition);
        void checkCollisionWithCustomer();
        void checkCollisionWithLevelElements();
        void testLevelElement(uint8_t x, uint8_t y, uint8_t tile);
        void updateStatus();
        void inGame();

        // SpaceCab_Movements.cpp
        bool isTileSolid(uint8_t tile);
        bool isRowSolid(int16_t x, int16_t tileY);
        bool isColumnSolid(int16_t tileX, int16_t y);
        bool canMoveLeft();
        bool canMoveRight();
        bool canMoveUp();
        bool canMoveDown();
        void toggleLandingGear();
        void moveCab();
        void moveView();
        void leaveLevel();
        void landed();

        // SpaceCab_Render.cpp
        bool isTitle()                          { return this->level.getNumber() == 0; }
        int16_t getViewHeight()                 { return this->isTitle() ? SCREEN_HEIGHT : VIEW_HEIGHT; }
        int16_t getCustomerXDisplay()           { return this->customer.getX() - this->level.xView; }
        int16_t getCustomerYDisplay()           { return this->customer.getY() - this->level.yView; }
        void drawLevel();
        void drawSign(int16_t x, int16_t y, uint8_t number);
        void drawHUD();
        void scrollingBackground();
        void playerDisplay();
        void customerDisplay();
        void drawArrow();
        void drawDollars();
        void drawGoto();
        void drawOuch();

        // SpaceCab_Transitions.cpp
        void drawStarfield();
        void drawLevelStart();
        void drawMaxLevelCompleted();
        void gameoverScreen();

        // SpaceCab_HighScore.cpp
        void highScore_Init();
        void highScore();

        // SpaceCab_Sound.cpp
        void playSoundEffect(SoundEffect effect, uint8_t semitones = 0);
        void playNote(uint16_t hz, uint16_t ms, bool soft = false);
        void playTheme();
        void nextSoundSetting();

        // SpaceCab_Editor.cpp, SpaceCab_Editor_Render.cpp
        void editor_Init();
        void editor();
        void editor_MainMenu();
        void editor_SubMenu();
        void editor_Detail();
        void editor_Design();
        void editor_Toolbox();
        void editor_StartDesign();
        void editor_Save();
        bool editor_IsOwn(uint8_t entry)        { return entry >= Levels::COUNT; }
        void editor_GetName(uint8_t entry, char *name);
        bool editor_CheckErrors(EditorError &error);
        bool editor_HasName();
        void editor_RenderCheckers(int16_t x, uint8_t colour);
        void editor_RenderMainMenu();
        void editor_RenderSubMenu();
        void editor_RenderDialog(const char *line1, const char *line2, const char *line3);
        void editor_RenderDetail();
        void editor_RenderLevel();
        void editor_RenderToolbox();
        void editor_RenderError();

};
