#pragma once

#include <stdint.h>

// The level's part of the screen, with the HUD's strip under it. A level 15
// tiles tall (all but one of them) fits it exactly.
#define SCREEN_WIDTH        128
#define SCREEN_HEIGHT       128
#define HUD_HEIGHT          8
#define VIEW_HEIGHT         (SCREEN_HEIGHT - HUD_HEIGHT)

#define LEVEL_NAME_LENGTH   25              // as scripts/make_levels.py
#define MAX_STARS           32
#define NO_SCORE            255


// ----------------------------------------------------------------------------
//  Tiles

constexpr uint8_t EMPTY = 0;
constexpr uint8_t PLAT1 = 1;
constexpr uint8_t EDGE1 = 2;
constexpr uint8_t WATER = 3;
constexpr uint8_t SIGN1 = 4;
constexpr uint8_t GATE1 = 5;
constexpr uint8_t METAL = 6;
constexpr uint8_t SHADE = 7;
constexpr uint8_t ROCKS = 8;
constexpr uint8_t BRICK = 9;
constexpr uint8_t GRASS = 10;
constexpr uint8_t FUEL1 = 11;
constexpr uint8_t SAND1 = 12;
constexpr uint8_t SPIKU = 13;
constexpr uint8_t SPIKD = 14;
constexpr uint8_t LEVE1 = 15;
constexpr uint8_t GATE2 = 16;               // an inside gate drawn upright (not in the level's data)
constexpr uint8_t LEVE2 = 17;               // the lever pulled (nor is this)

constexpr uint8_t TILE_COUNT = 18;
constexpr uint8_t TILE_SIZE = 8;

// Images::Tiles goes on with these (TILES in scripts/make_art.py).
constexpr uint8_t TILE_WATER_ALT = 18;
constexpr uint8_t TILE_FUEL = 19;           // four, empty to full
constexpr uint8_t TILE_STARS = 23;          // four


// ----------------------------------------------------------------------------
//  Limits (as scripts/make_levels.py)

constexpr uint8_t LEVEL_WIDTH_MIN = 16;
constexpr uint8_t LEVEL_WIDTH_MAX = 60;
constexpr uint8_t LEVEL_HEIGHT_MIN = 15;
constexpr uint8_t LEVEL_HEIGHT_MAX = 60;
constexpr uint16_t LEVEL_TILES_MAX = 1200;  // width x height
constexpr uint8_t STOPS_MAX = 9;
constexpr uint8_t FUEL_TILES_MAX = 30;


// ----------------------------------------------------------------------------
//  Play

constexpr uint8_t PLAYER_WIDTH = 17;
constexpr uint8_t PLAYER_WIDTH_HALF = PLAYER_WIDTH / 2;
constexpr uint8_t PLAYER_HEIGHT = 8;
constexpr uint8_t LANDING_GEAR_HEIGHT = 3;

constexpr uint8_t CUSTOMER_WIDTH = 7;
constexpr uint8_t CUSTOMER_WIDTH_HALF = CUSTOMER_WIDTH / 2;
constexpr uint8_t CUSTOMER_HEIGHT = 8;

constexpr uint8_t DOLLARS_COUNT_MULT = 8;
constexpr uint8_t DOLLARS_COUNT_MAX = (DOLLARS_COUNT_MULT * 5) - 1;

constexpr uint8_t FLASH_MAX                    = 40;
constexpr uint8_t RANDOM_START_POSITION        = 255;
constexpr uint8_t RANDOM_END_POSITION          = 255;
constexpr uint8_t GO_TO_GATE                   = 254;

constexpr uint16_t PLAYER_FUEL_MIN_BLINK       = 20;
constexpr uint8_t PLAYER_NUMBER_OF_LIVES_MAX   = 5;
constexpr uint8_t PLAYER_RETRACT_LANDING_GEAR  = 20;
constexpr uint8_t PLAYER_FALLING_MAX           = 8;     // land after falling longer than this, and crash

constexpr uint8_t FARE_X_FRAMES                = 15;
constexpr uint8_t FARE_COUNT                   = 10;
constexpr uint8_t FARE_MIN                     = 10;
constexpr uint8_t FARE_MAX                     = 30;

constexpr uint8_t CUSTOMER_NO_STARTING_POS     = 255;
constexpr uint8_t CUSTOMER_PICKUP_RANGE        = 16;
constexpr uint8_t CUSTOMER_PICKUP_RANGE_TITLE  = 8;

constexpr uint8_t GOTO_COUNTER_MAX             = 120;
constexpr uint8_t OUCH_COUNTER_MAX             = 120;
constexpr uint8_t SOUND_COUNTER_MAX            = 120;   // the title's sound icon shows this long

constexpr uint8_t FUEL_BURN_RATE_MIN           = 24;    // Bigger numbers burn slower ..
constexpr uint8_t FUEL_BURN_RATE_DIV           = 64;    // When divided by yDelta gives burn rate ..
constexpr uint8_t FUEL_MIN                     = 40;
constexpr uint8_t FUEL_MAX                     = 80;


// ----------------------------------------------------------------------------
//  The title screen, in its level's pixels

constexpr uint8_t TITLE_LOGO_X                 = 92;
constexpr uint8_t TITLE_LOGO_Y                 = 34;
constexpr uint8_t TITLE_BOOTH_Y                = 66;    // SCORES, on the left, and EDITOR
constexpr uint8_t TITLE_SCORES_X               = 0;
constexpr uint8_t TITLE_EDITOR_X               = 225;
constexpr uint8_t TITLE_DOOR_TOP               = 77;
constexpr uint8_t TITLE_DOOR_BOTTOM            = 87;
constexpr uint8_t TITLE_DOOR_FRAMES            = 10;    // to roll it up a row
constexpr uint8_t TITLE_SCORES_LAND_X          = 28;    // the cab is on SCORES' ledge up to here ..
constexpr uint8_t TITLE_EDITOR_LAND_X          = 214;   // .. and on EDITOR's from here


// ----------------------------------------------------------------------------
//  The level editor

constexpr uint8_t EDITOR_ENTRY_TOP             = 10;
constexpr uint8_t EDITOR_ENTRY_SPACING         = 9;
constexpr uint8_t EDITOR_ENTRY_ROWS            = 13;    // as many as fit
constexpr uint8_t EDITOR_TOOL_LEFT             = 62;
constexpr uint8_t EDITOR_TOOL_ROWS             = 11;
constexpr uint8_t EDITOR_TOOL_PLAYER           = 16;    // after the 16 tiles
constexpr uint8_t EDITOR_TOOL_SAVE             = 17;
constexpr uint8_t EDITOR_REPEAT                = 6;
constexpr uint8_t EDITOR_NEW_WIDTH             = 24;
constexpr uint8_t EDITOR_NEW_HEIGHT            = 15;


enum class EditorError : uint8_t {

  Signs,
  NoGate,
  MultipleGates,
  VerticalGate_NoLever,
  Lever_NoVerticalGate,
  TooManyFuelStops,
  CustomerStartingPos,
  TooDetailed,

};

enum class EditorMode : uint8_t {

  MainMenu,
  SubMenu,
  ConfirmDelete,
  ConfirmReplace,
  Detail_LevelName,
  Detail_Width,
  Detail_Height,
  Detail_Fuel,
  Detail_FaresRequired,
  Detail_GateInterval,
  Detail_OK,
  LevelDesign,
  PlacePlayer,
  Toolbox,
  ShowError,

};

enum class GameState : uint8_t {

  SplashScreen_Init,
  SplashScreen,
  TitleScreen_Init,
  TitleScreen,
  TitleScreen_Door,             // SCORES' or EDITOR's door rolling up
  PlayGame_InitGame,
  PlayGame_LevelIntroduction_Init,
  PlayGame_LevelIntroduction,
  PlayGame_InitLevel,
  PlayGame_FlashingCar,
  PlayGame,
  MaxLevelCompleted,
  GameOver_Init,
  GameOver,
  HighScore_Init,
  HighScore,
  Editor_Init,
  Editor

};

enum class SoundSetting : uint8_t { Both, Music, SFX, None, Count };

// In the order of Sounds::EFFECTS (src/sounds/Sounds.h).
enum class SoundEffect : uint8_t {

  Ouch,
  Kaching,
  Explosion,
  Hail,
  ToGate,
  GoTo,                         // nine, for signs 1 to 9
  Count = GoTo + 9

};

enum class PlayerStatus : uint8_t {

  Active,
  Inactive,
  OutOfFuel_End,
  OutOfFuel_Min,
  OutOfFuel_Blank_01,
  OutOfFuel_Blank_02,
  OutOfFuel_Blank_03,
  OutOfFuel_Blank_04,
  OutOfFuel_Blank_05,
  OutOfFuel_Blank_06,
  OutOfFuel_Blank_07,
  OutOfFuel_Blank_08,
  OutOfFuel_Blank_09,
  OutOfFuel_Blank_10,
  OutOfFuel_Blank_11,
  OutOfFuel_Blank_12,
  OutOfFuel_Blank_13,
  OutOfFuel_Blank_14,
  OutOfFuel_Blank_15,
  OutOfFuel_Blank_16,
  OutOfFuel_Blank_17,
  OutOfFuel_Blank_18,
  OutOfFuel_Blank_19,
  OutOfFuel_Blank_20,
  OutOfFuel_Img1_Start,
  OutOfFuel_Img1_1,
  OutOfFuel_Img1_2,
  OutOfFuel_Img1_3,
  OutOfFuel_Img1_4,
  OutOfFuel_Img1_5,
  OutOfFuel_Img1_End,
  OutOfFuel_Img2_Start,
  OutOfFuel_Img2_1,
  OutOfFuel_Img2_2,
  OutOfFuel_Img2_3,
  OutOfFuel_Img2_4,
  OutOfFuel_Img2_5,
  OutOfFuel_Img2_End,
  OutOfFuel_Img3_Start,
  OutOfFuel_Img3_1,
  OutOfFuel_Img3_2,
  OutOfFuel_Img3_3,
  OutOfFuel_Img3_4,
  OutOfFuel_Img3_5,
  OutOfFuel_Img3_End,
  OutOfFuel_Img4_Start,
  OutOfFuel_Img4_1,
  OutOfFuel_Img4_2,
  OutOfFuel_Img4_3,
  OutOfFuel_Img4_4,
  OutOfFuel_Img4_5,
  OutOfFuel_Img4_End,
  OutOfFuel_Max = OutOfFuel_Img4_End,
  OutOfFuel_MaxMinusOne = OutOfFuel_Img4_5

};

enum class Direction : uint8_t {

  Up,
  UpRight,
  Right,
  DownRight,
  Down,
  DownLeft,
  Left,
  UpLeft

};

enum class CustomerStatus : uint8_t {

  Dead,
  Alive,
  BoardingCab

};

inline PlayerStatus operator--( PlayerStatus & c ) {
 
  c = static_cast<PlayerStatus>( static_cast<uint16_t>(c) - 1 );
  return c;

}

inline PlayerStatus operator--( PlayerStatus & c, int ) {

  PlayerStatus result = c;
  --c;
  return result;

}
