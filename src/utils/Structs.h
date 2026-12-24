#pragma once

#include "Constants.h"

struct Rect {

    int16_t x;
    int16_t y;
    uint8_t width;
    uint8_t height;

};

struct GamePlayVariables {

    int16_t starX[MAX_STARS];           // in 1/256 of a pixel
    int16_t starY[MAX_STARS];
    uint8_t levelNumber = 0;
    uint8_t thrusterFrame = 0;
    uint8_t backdrop = 0;
    uint8_t fareCount = 0;
    uint8_t dollarsCount = 0;
    uint8_t flashingCounter = 0;
    uint8_t gotoCounter = 0;
    uint8_t ouchCounter = 0;
    uint8_t soundCounter = 0;
    uint8_t doorRow = 0;                // the title's door: its lowest row still shut
    uint8_t doorCounter = 0;
    bool doorIsEditors = false;
    bool starsInitialised = false;
    bool paused = false;

    void reset() { *this = GamePlayVariables(); }

};

struct EditorVariables {

    uint8_t entryCursor = 0;
    uint8_t subMenuCursor = 0;
    uint8_t nameCursor = 0;
    uint8_t width = 0;                  // as chosen: the level is resized on NEXT
    uint8_t height = 0;
    uint8_t cursorX = 0;
    uint8_t cursorY = 0;
    uint8_t cursorTile = 0;
    uint8_t cursorTileOld = 0;
    uint8_t toolTop = 0;

    EditorMode mode = EditorMode::MainMenu;
    EditorMode prevMode = EditorMode::MainMenu;
    EditorError error = EditorError::Signs;

};
