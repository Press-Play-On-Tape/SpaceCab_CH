// Plays Space Cab on this computer (not the board), in four parts (run.sh):
//
//   title    the splash, the title, its sound setting, a customer run over,
//            and both ledges (SCORES and EDITOR)
//   fly      level 1 flown for real, by the buttons alone, until its fares are
//            done and the cab is out of the gate; then every life lost, and a
//            high score entered (it is put on the fuel's platform to
//            refuel once, and after that its tank is topped up)
//   levels   every level: each customer picked up and set down at every sign
//            (the cab is put above it, then comes down by itself), and out of
//            the gate
//   editor   a level made, saved, reloaded, played, copied over and deleted
//
// It stops on undefined behaviour, or a check that fails.
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include "CHGame.h"
#define private public                     // the harness looks at the game's state
#include "src/SpaceCab.h"
#undef private

HostChGame chgame;
uint8_t gfx_fb[GFX_FB_STRIDE * GFX_H];
int audio::sfxCount = 0, audio::melodies = 0, audio::blips = 0; bool audio::music_ = false, audio::on_ = true;
int save::stores = 0; uint8_t save::data[save::MAX_DATA]; bool save::have = false;
const uint16_t *pal::current = nullptr;
uint32_t micros() { static uint32_t t = 12345; return t += 25013; }

Game game;
GameCookie cookie;

// --- the framebuffer --------------------------------------------------------------

void gfx_pixel(int x, int y, uint8_t c) {
    if (c > 15) { fprintf(stderr, "bad colour %d\n", c); abort(); }
    if (c == 15) { fprintf(stderr, "drew the clear colour (15) at %d, %d\n", x, y); abort(); }
    if (x < 0 || y < 0 || x >= GFX_W || y >= GFX_H) return;
    uint8_t &b = gfx_fb[y * GFX_FB_STRIDE + x / 2];
    b = (x & 1) ? (b & 0x0F) | (c << 4) : (b & 0xF0) | c;
}
static uint8_t px(int x, int y) { uint8_t b = gfx_fb[y * GFX_FB_STRIDE + x / 2]; return (x & 1) ? b >> 4 : b & 15; }
void remapRect(int x, int y, int w, int h, const uint8_t *remap) {
    for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++)
        if (i >= 0 && j >= 0 && i < GFX_W && j < GFX_H) gfx_pixel(i, j, remap[px(i, j)]);
}
void gfx_clear(uint8_t c) { memset(gfx_fb, c | (c << 4), sizeof gfx_fb); }
void gfx_hline(int x, int y, int w, uint8_t c) { for (int i = 0; i < w; i++) gfx_pixel(x + i, y, c); }
void gfx_vline(int x, int y, int h, uint8_t c) { for (int i = 0; i < h; i++) gfx_pixel(x, y + i, c); }
void gfx_fillRect(int x, int y, int w, int h, uint8_t c) { for (int j = 0; j < h; j++) gfx_hline(x, y + j, w, c); }
void sprite4(const uint8_t *spr, int x, int y, const uint8_t *remap, int, uint8_t flip) {
    if (!spr) { fprintf(stderr, "drew a null sprite at %d, %d\n", x, y); abort(); }
    int w = spr[0], h = spr[1]; const uint8_t *p = spr + 2;
    for (int r = 0; r < h; r++) {
        int runs = *p++, col = 0;
        for (int k = 0; k < runs; k++) {
            uint8_t b = *p++; int len = (b >> 4) + 1, c = b & 15;
            if (c != 15) for (int i = 0; i < len; i++) {
                int xx = (flip & SPR_FLIP_H) ? x + w - 1 - (col + i) : x + col + i;
                gfx_pixel(xx, y + r, remap ? remap[c] : c);
            }
            col += len;
        }
        if (col > w) { fprintf(stderr, "sprite row %d is %d wide, not %d\n", r, col, w); abort(); }
    }
}

// CHGame's 3 x 5 font (Draw.cpp).
static const uint8_t F35[][3] = {
    {0x00,0x17,0x00},{0x03,0x00,0x03},{0x1F,0x0A,0x1F},{0x12,0x1F,0x09},{0x19,0x04,0x13},{0x0A,0x15,0x1A},{0x00,0x03,0x00},{0x00,0x0E,0x11},
    {0x11,0x0E,0x00},{0x0A,0x04,0x0A},{0x04,0x0E,0x04},{0x20,0x10,0x00},{0x04,0x04,0x04},{0x00,0x10,0x00},{0x18,0x06,0x01},{0x1F,0x11,0x1F},
    {0x12,0x1F,0x10},{0x1D,0x15,0x17},{0x11,0x15,0x1F},{0x07,0x04,0x1F},{0x17,0x15,0x1D},{0x1F,0x15,0x1D},{0x01,0x01,0x1F},{0x1F,0x15,0x1F},
    {0x17,0x15,0x1F},{0x0A,0x00,0x00},{0x20,0x1A,0x00},{0x04,0x0A,0x11},{0x0A,0x0A,0x0A},{0x11,0x0A,0x04},{0x02,0x29,0x06},{0x00,0x00,0x00},
    {0x1F,0x05,0x1F},{0x1F,0x15,0x1B},{0x1F,0x11,0x11},{0x1F,0x11,0x0E},{0x1F,0x15,0x11},{0x1F,0x05,0x01},{0x1F,0x11,0x1D},{0x1F,0x04,0x1F},
    {0x00,0x1F,0x00},{0x10,0x10,0x1F},{0x1F,0x04,0x1B},{0x1F,0x10,0x10},{0x1F,0x06,0x1F},{0x1F,0x01,0x1F},{0x1F,0x11,0x1F},{0x1F,0x05,0x07},
    {0x1F,0x31,0x1F},{0x1F,0x05,0x1B},{0x17,0x15,0x1D},{0x01,0x1F,0x01},{0x1F,0x10,0x1F},{0x0F,0x10,0x0F},{0x1F,0x0C,0x1F},{0x1B,0x04,0x1B},
    {0x07,0x1C,0x07},{0x19,0x15,0x13},
};
int text35(int x, int y, const char *s, uint8_t c) {
    int x0 = x;
    for (; *s; s++) {
        char ch = *s;
        if (ch >= 'a' && ch <= 'z') ch -= 32;
        if (ch >= '!' && ch <= 'Z')
            for (int i = 0; i < 3; i++) for (int r = 0; r < 6; r++) if (F35[ch - '!'][i] >> r & 1) gfx_pixel(x + i, y + r, c);
        x += 4;
    }
    return x - x0;
}
const uint8_t *glyph35(char ch) { return ch >= '!' && ch <= 'Z' ? F35[ch - '!'] : nullptr; }
int text35Width(const char *s) { int w = strlen(s) * 4; return w ? w - 1 : 0; }

static void shot(const std::string &name) {
    std::string path = "shots/" + name + ".ppm";
    FILE *f = fopen(path.c_str(), "wb"); fprintf(f, "P6 128 128 255\n");
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) {
        uint16_t c = pal::current[px(x, y)];
        uint8_t rgb[3] = { (uint8_t)((c >> 8 & 15) * 17), (uint8_t)((c >> 4 & 15) * 17), (uint8_t)((c & 15) * 17) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    printf("  frame %6u  %s\n", chgame.frameCount, name.c_str());
}

// --- driving the game ---------------------------------------------------------------

#define CHECK(x) do { if (!(x)) { shot("FAILED"); printf("line %d: %s  (frame %u, state %d, level %d, cab %d, %d)\n", __LINE__, #x, chgame.frameCount, (int)game.state, game.level.getNumber(), game.player.getX(), game.player.getY()); exit(1); } } while (0)

static void step(uint8_t buttons = 0) {
    chgame.now = buttons; chgame.frameCount++;
    cookie.flush();
    game.loop();
    if (game.state == GameState::PlayGame || game.state == GameState::TitleScreen) {
        CHECK(game.player.getX() >= 0 && game.player.getX() <= game.level.getWidth() - PLAYER_WIDTH);
        CHECK(game.player.getY() >= 0 && game.player.getY() + game.player.getHeight() <= game.level.getHeight());
    }
}
static void wait(int n) { while (n-- > 0) step(); }
static void tap(uint8_t b) { step(b); step(); }
static void start() {
    save::have = false;
    pal::init(Palettes::Splash);
    cookie.load(); game.setup(&cookie);
    wait(30);
}
static bool active() { return game.player.getStatus() == PlayerStatus::Active; }

// The buttons that bring the cab's speeds towards these (1/8 pixels a frame).
static uint8_t steer(int vx, int vy) {
    Player &p = game.player; uint8_t b = 0;
    if (p.getYDelta() > vy) b |= A_BUTTON;
    if (p.getXDelta() < vx) b |= RIGHT_BUTTON;
    if (p.getXDelta() > vx) b |= LEFT_BUTTON;
    return b;
}
// Flies up to a height, along, and down to land with its left edge about x.
static void flyTo(int x, int cruiseY) {
    Player &p = game.player;
    int t = 0;
    while (p.getY() > cruiseY) { step(steer(0, -4)); CHECK(active() && ++t < 2000); }
    while (abs(p.getX() - x) > 2) {
        int d = x - p.getX(), v = abs(d) > 70 ? 8 : abs(d) > 24 ? 4 : 1;
        step(steer(d > 0 ? v : -v, p.getY() > cruiseY ? -1 : 1)); CHECK(active() && ++t < 6000);
    }
    while (p.getXDelta() != 0) { step(steer(0, 0)); CHECK(active() && ++t < 7000); }
    if (!p.isLandingGearDown()) { step(steer(0, 1) | B_BUTTON); }
    while (!p.hasJustLanded()) { step(steer(0, 2)); CHECK(active() && ++t < 9000); }
}
static void board() {
    int t = 0;
    while (!game.player.isCarryingCustomer()) { step(); CHECK(active() && ++t < 900); }
}
static void drop(int x, int y) {               // the harness's shortcut: the cab, still, just above a place
    Player &p = game.player;
    p.setX(x); p.setY(y); p.setXDelta(0); p.setYDelta(0); p.setLandingGearDown(true); p.setJustLanded(false);
    int t = 0;
    while (!p.hasJustLanded()) { step(); CHECK(active() && ++t < 300); }
}

// --- the parts ----------------------------------------------------------------------

static void toTitle() {
    start(); tap(A_BUTTON); step(); CHECK(game.state == GameState::TitleScreen);
}
static void titleCustomer() {
    int t = 0;
    while (!game.player.hasJustLanded() || game.player.getY() < 100) { step(); CHECK(++t < 900); }
    flyTo(game.customer.getX() + (game.customer.getStartingPosition() ? -21 : 10), 95);
    CHECK(game.player.getPickingUpCustomer()); wait(20);
}

static void title() {
    start(); shot("01_Splash"); wait(24); shot("01_Splash_2");
    tap(A_BUTTON); step(); CHECK(game.state == GameState::TitleScreen && memcmp(pal::current, Palettes::Game, sizeof Palettes::Game) == 0);
    shot("02_Title"); CHECK(audio::music_);
    wait(130); shot("02_Title_Landed");
    for (int i = 1; i <= 4; i++) { tap(START_BUTTON); CHECK((int)cookie.data.sound == i % 4); shot("03_Sound_" + std::to_string(i % 4)); }

    // Run the customer over: another comes.
    int before = game.customer.getStartingPosition();
    while (game.player.getY() > 100) step(steer(0, -2));
    game.player.setX(game.customer.getX() - 5); int t = 0;
    while (game.customer.getStatus() != CustomerStatus::Dead) { step(); CHECK(++t < 600); }
    wait(10); shot("04_Ouch"); wait(130);
    CHECK(game.customer.getStatus() == CustomerStatus::Alive && game.customer.getStartingPosition() != before);

    titleCustomer(); shot("05_To_Gate"); board();
    flyTo(6, 50); shot("06_Scores_Ledge");
    t = 0; while (game.state != GameState::HighScore) { step(); if (t == 60) shot("07_Door"); CHECK(++t < 400); }
    wait(5); shot("08_HighScores"); tap(A_BUTTON); step(); CHECK(game.state == GameState::TitleScreen);

    titleCustomer(); board(); flyTo(230, 50);
    t = 0; while (game.state != GameState::Editor) { step(); CHECK(++t < 400); }
    wait(3); shot("09_Editor_List");
    tap(B_BUTTON); step(); CHECK(game.state == GameState::TitleScreen);

    titleCustomer(); board();
    t = 0; while (game.player.getX() < 112 || game.player.getX() > 118) { int d = 115 - game.player.getX(); step(steer(d > 0 ? 2 : -2, game.player.getY() > 60 ? -2 : 1)); CHECK(++t < 3000); }
    while (game.state == GameState::TitleScreen) { step(steer(0, -4)); CHECK(++t < 5000); }
    CHECK(game.state == GameState::PlayGame_InitGame || game.state == GameState::PlayGame_LevelIntroduction);
    wait(50); shot("10_Level_Intro"); CHECK(!audio::music_);
}

static void fly() {
    toTitle();
    game.state = GameState::PlayGame_InitGame; wait(40); CHECK(game.state == GameState::PlayGame_LevelIntroduction);
    tap(A_BUTTON); step(); CHECK(game.state == GameState::PlayGame_FlashingCar); shot("20_Level_1");
    tap(A_BUTTON); CHECK(game.state == GameState::PlayGame);

    bool refuelled = false;
    for (int fare = 0; fare <= game.level.getFaresRequired(); fare++) {
        Customer &c = game.customer;
        if (game.player.getFuel() < 110 && !refuelled) {
            refuelled = true;      // refuel (put on the pump's platform: it is under another)
            int x = game.player.getX(), y = game.player.getY(), fuel = game.player.getFuel();
            drop(17 * 8, 60); wait(100); CHECK(game.player.getFuel() > fuel + 15); shot("29_Fuel_" + std::to_string(fare)); wait(200);
            printf("  fuel %d to %d\n", fuel, game.player.getFuel());
            drop(x, y - 2);
        }
        if (game.player.getFuel() < 110) game.player.fuel = 150;     // the pump holds only 40 to 80, and the autopilot is wasteful
        CHECK((c.getDestinationPosition() == GO_TO_GATE) == (fare == game.level.getFaresRequired()));
        wait(45);
        int side = game.level.getSignX(c.getStartingPosition()) * 8 > c.getX() ? 12 : -22;     // away from the sign
        int x = c.getX() + (side < 0 ? 12 : -22);
        if (x + 17 > game.level.getWidth() || x < 0) x = c.getX() + side;
        flyTo(x, 14); CHECK(game.player.getPickingUpCustomer());
        wait(20); if (fare < 2) shot("21_Going_To_" + std::to_string(fare)); board();
        if (fare == 0) { tap(START_BUTTON); int y = game.player.getY(); wait(60); CHECK(game.player.getY() == y); shot("22_Pause"); tap(START_BUTTON); }
        if (fare == game.level.getFaresRequired()) break;
        int score = game.player.getScore();
        int sx = c.getXDestinationTile() * 8, w = game.level.getWidth();
        while (game.player.getY() > 14) step(steer(0, -4));
        if (fare == 0) { int t = 0; while (t++ < 60 && game.gamePlayVariables.flashingCounter != 5) step(steer(0, 0)); shot("23_Arrow"); }
        flyTo(sx < 40 ? sx + 4 : sx > w - 40 ? sx - 14 : sx + 4, 14);
        wait(8); if (fare == 0) shot("24_Paid"); CHECK(game.player.getScore() > score && game.player.getFaresCompleted() == fare + 1);
        printf("  fare %d delivered, frame %u, fuel %d, score %d\n", fare + 1, chgame.frameCount, game.player.getFuel(), game.player.getScore());
    }

    int t = 0;
    while (abs(game.player.getX() - 123) > 2) { int d = 123 - game.player.getX(); step(steer(d > 0 ? 2 : -2, game.player.getY() > 14 ? -4 : 1)); CHECK(active() && ++t < 4000); }
    shot("25_Exit_Open");
    while (game.state == GameState::PlayGame) { step(steer(0, -2)); CHECK(++t < 6000); }
    step(); CHECK(game.gamePlayVariables.levelNumber == 2);

    // Now lose every life: thrust up into nothing, and fall.
    tap(A_BUTTON); step();
    while (game.state != GameState::GameOver) {
        CHECK(game.gamePlayVariables.levelNumber == 2);
        if (game.state == GameState::PlayGame_FlashingCar) { tap(A_BUTTON); while (active() && game.player.getY() > 12) step(A_BUTTON); }
        if (!active() && game.player.getNumberOfLives() == 5) { static int n; if (++n % 7 == 3) shot("26_Crash_" + std::to_string(n)); }
        step(); CHECK(chgame.frameCount < 400000);
    }
    wait(5); shot("27_GameOver");
    int stores = save::stores;
    game.player.setScore(45); tap(A_BUTTON); wait(3); CHECK(cookie.lastScoreIndex == 1);
    tap(DOWN_BUTTON); CHECK(cookie.data.initials[1][0] == 'Z'); tap(RIGHT_BUTTON); tap(UP_BUTTON); CHECK(cookie.data.initials[1][1] == 'B');
    while (chgame.frameCount % 48 > 20) step(); shot("28_New_HighScore");
    tap(A_BUTTON); step(); CHECK(save::stores > stores && cookie.data.score[1] == 45);
    GameCookie again; again.load(); CHECK(again.data.score[1] == 45 && again.data.initials[1][0] == 'Z');
    tap(A_BUTTON); step(); CHECK(game.state == GameState::TitleScreen);
}

// Where the cab can come down near a tile, or -1.
static int landingX(int tileX, int tileY, int from, int to, bool avoid, int customerX) {
    for (int x = from; x <= to; x++) {
        if (x < 0 || x + 17 > game.level.getWidth()) continue;
        if (avoid && x + 18 > customerX && x < customerX + 8) continue;
        bool ok = game.isRowSolid(x, tileY + 1);
        for (int ty = tileY - 1; ty <= tileY; ty++) for (int i = 0; i < 3; i++) {
            int tile = game.level.getLevelData(x / 8 + i, ty);
            if (game.isTileSolid(tile) || tile == SPIKU || tile == SPIKD) ok = false;
        }
        if (ok) return x;
    }
    return -1;
}

static void levels() {
    toTitle();
    for (int n = 1; n <= Levels::COUNT; n++) {
        game.initGame(); game.gamePlayVariables.levelNumber = n; game.state = GameState::PlayGame_LevelIntroduction_Init;
        wait(3); tap(A_BUTTON); step(); CHECK(game.state == GameState::PlayGame_FlashingCar);
        char name[40]; snprintf(name, sizeof name, "30_Level_%02d", n); shot(name);
        tap(A_BUTTON); CHECK(active());
        game.level.openInternalGate();
        int trips = 0, stops = game.level.getNumberOfStops();
        for (int s = 0; s < stops; s++) for (int e = 0; e < stops; e++) {
            if (s == e) continue;
            Customer &c = game.customer;
            game.player.reset(game.level);
            game.player.setFaresCompleted(0);
            c.setStartingPosition(CUSTOMER_NO_STARTING_POS); c.setDestinationPosition(CUSTOMER_NO_STARTING_POS);
            if (stops == 2) c.setStartingPosition(s ^ 1);
            game.launchCustomer(s, e);
            int x = landingX(0, game.level.getSignY(s), c.getX() - 32, c.getX() + 22, true, c.getX());
            CHECK(x >= 0); drop(x, game.level.getSignY(s) * 8 - 8); CHECK(game.player.getPickingUpCustomer()); board();
            CHECK(c.getDestinationPosition() == e);
            int sx = game.level.getSignX(e);
            x = landingX(0, game.level.getSignY(e), (sx - 3) * 8, (sx + 2) * 8, false, 0);
            CHECK(x >= 0); drop(x, game.level.getSignY(e) * 8 - 8); CHECK(game.player.getFaresCompleted() == 1); trips++;
        }
        // The gate: shut until a customer who wants it is aboard, then out.
        game.player.setFaresCompleted(game.level.getFaresRequired());
        game.launchCustomer(RANDOM_START_POSITION, GO_TO_GATE);
        int gate = 0; while (game.level.getTile(gate, 0) != GATE1) gate++;
        CHECK(game.level.getLevelData(gate, 0) == GATE1);
        int x = landingX(0, game.customer.getY() / 8, game.customer.getX() - 32, game.customer.getX() + 22, true, game.customer.getX());
        drop(x, game.customer.getY() - 8); board(); CHECK(game.level.getLevelData(gate, 0) == EMPTY);
        game.player.setX(gate * 8 + 3); game.player.setY(9); game.player.setXDelta(0);
        int t = 0; while (game.state == GameState::PlayGame) { step(steer(0, -4)); CHECK(++t < 300); }
        CHECK(game.state == (n == Levels::COUNT ? GameState::MaxLevelCompleted : GameState::PlayGame_LevelIntroduction_Init));
        printf("  level %2d %-26s %2d trips and out\n", n, game.level.getName(), trips);
    }
    wait(60); shot("31_All_Levels"); tap(A_BUTTON); step(); CHECK(game.state == GameState::GameOver);
}

static void paint(int x, int y, int tile) {    // with the buttons: move there and press A
    EditorVariables &v = game.editorVariables;
    if (v.cursorTile != tile) {
        tap(SELECT_BUTTON); CHECK(v.mode == EditorMode::Toolbox);
        while (v.cursorTile != tile) tap(DOWN_BUTTON);
        if (tile == LEVE1) shot("46_Toolbox"); tap(A_BUTTON);
    }
    while (v.cursorX < x) tap(RIGHT_BUTTON); while (v.cursorX > x) tap(LEFT_BUTTON);
    while (v.cursorY < y) tap(DOWN_BUTTON);  while (v.cursorY > y) tap(UP_BUTTON);
    tap(A_BUTTON); CHECK(game.level.getTile(x, y) == tile);
}
static void toolSave() {
    tap(SELECT_BUTTON); while (game.editorVariables.cursorTile != EDITOR_TOOL_SAVE) tap(UP_BUTTON); tap(A_BUTTON);
}

static void editor() {
    toTitle(); EditorVariables &v = game.editorVariables;
    game.state = GameState::Editor_Init; wait(2);
    tap(UP_BUTTON); CHECK(v.entryCursor == Levels::COUNT); shot("40_List_New");

    // A new level: its name, 2 wider and 1 taller.
    tap(A_BUTTON); CHECK(v.mode == EditorMode::Detail_LevelName);
    for (int i = 0; i < 6; i++) tap(A_BUTTON); CHECK(v.mode == EditorMode::Detail_LevelName);        // no name yet
    tap(UP_BUTTON); tap(RIGHT_BUTTON); tap(RIGHT_BUTTON); tap(DOWN_BUTTON); CHECK(std::string(game.level.getName()) == "A .");
    while (chgame.frameCount % 32 > 10) step(); shot("41_Detail");
    tap(A_BUTTON); tap(UP_BUTTON); tap(A_BUTTON); tap(UP_BUTTON); shot("42_Detail_Height");
    for (int i = 0; i < 5; i++) tap(A_BUTTON); CHECK(v.mode == EditorMode::LevelDesign);
    CHECK(game.level.getWidthInTiles() == 26 && game.level.getHeightInTiles() == 16);

    toolSave(); CHECK(v.mode == EditorMode::ShowError && v.error == EditorError::Signs); step(); shot("43_Error"); tap(A_BUTTON); tap(B_BUTTON);
    for (int x = 0; x < 26; x++) paint(x, 15, ROCKS);
    for (int x = 0; x < 26; x++) if (x < 10 || x > 13) paint(x, 0, METAL);
    for (int x = 10; x < 14; x++) paint(x, 0, GATE1);
    paint(4, 14, SIGN1); paint(20, 14, SIGN1); paint(24, 14, LEVE1);
    toolSave(); CHECK(v.error == EditorError::Lever_NoVerticalGate); tap(A_BUTTON); tap(B_BUTTON);
    paint(24, 14, EMPTY);

    tap(SELECT_BUTTON); while (v.cursorTile != EDITOR_TOOL_PLAYER) tap(UP_BUTTON); tap(A_BUTTON); CHECK(v.mode == EditorMode::PlacePlayer);
    while (v.cursorX < 11) tap(RIGHT_BUTTON); while (v.cursorY < 13) tap(DOWN_BUTTON);
    while (chgame.frameCount % 32 > 10) step(); shot("44_Place_Cab"); tap(A_BUTTON);
    while (chgame.frameCount % 32 > 10) step(); shot("45_Design");
    toolSave(); CHECK(v.mode == EditorMode::SubMenu); step(); CHECK(cookie.hasLevel()); shot("47_Saved");

    // What was saved is what was drawn.
    uint8_t tiles[LEVEL_TILES_MAX]; int n = 0;
    for (int y = 0; y < 16; y++) for (int x = 0; x < 26; x++) tiles[n++] = game.level.getTile(x, y);
    GameCookie again; again.load(); static Level loaded; loaded.load(13, again.data.level); n = 0;
    for (int y = 0; y < 16; y++) for (int x = 0; x < 26; x++) CHECK(loaded.getTile(x, y) == tiles[n++]);
    CHECK(loaded.getCabX() == 88 && loaded.getCabY() == 109 && std::string(loaded.getName()) == "A ." && loaded.getNumberOfStops() == 2);

    // Play it, and come back.
    tap(A_BUTTON); step(); tap(A_BUTTON); step(); CHECK(game.state == GameState::PlayGame_FlashingCar && game.testing); shot("48_Playing_Own");
    tap(A_BUTTON); wait(30); tap(START_BUTTON); step(); CHECK(game.state == GameState::Editor && v.mode == EditorMode::SubMenu);
    CHECK(game.getNumberOfLevels() == Levels::COUNT + 1);

    // Every one of the game's levels can be copied, and comes out the same.
    for (int k = 1; k <= Levels::COUNT; k++) {
        static Level a, b; static uint8_t record[LevelRecord::SAVED_SIZE];
        a.load(k, Levels::Records[k]); CHECK(a.store(record)); b.load(k, record);
        for (int y = 0; y < a.getHeightInTiles(); y++) for (int x = 0; x < a.getWidthInTiles(); x++) CHECK(a.getTile(x, y) == b.getTile(x, y));
        EditorError error; game.level.load(k, Levels::Records[k]);
        if (game.editor_CheckErrors(error)) printf("  level %d: the editor would refuse it, error %d\n", k, (int)error);
    }
    tap(B_BUTTON); tap(DOWN_BUTTON); CHECK(v.entryCursor == 0); tap(A_BUTTON); shot("49_SubMenu"); tap(DOWN_BUTTON); tap(A_BUTTON);
    for (int i = 0; i < 7; i++) tap(A_BUTTON); CHECK(v.mode == EditorMode::LevelDesign);
    for (int i = 0; i < 20; i++) tap(RIGHT_BUTTON); while (chgame.frameCount % 32 > 10) step(); shot("50_Copy_Scrolled");
    toolSave(); CHECK(v.mode == EditorMode::ConfirmReplace); step(); shot("51_Replace"); tap(B_BUTTON); CHECK(v.mode == EditorMode::Toolbox);
    CHECK(cookie.data.level[LevelRecord::WIDTH] == 26);
    tap(A_BUTTON); tap(A_BUTTON); CHECK(v.mode == EditorMode::SubMenu && cookie.data.level[LevelRecord::WIDTH] == 34);

    // Too detailed to save: the one saved is left alone.
    game.level.load(1, Levels::Records[1]);
    static uint8_t was[LevelRecord::SAVED_SIZE]; memcpy(was, cookie.data.level, sizeof was);
    for (int y = 1; y < 14; y++) for (int x = 0; x < 34; x += 2) game.level.setTile(x, y, METAL);
    CHECK(!game.level.store(cookie.data.level) && memcmp(was, cookie.data.level, sizeof was) == 0);

    // Resizing keeps what is still inside, both ways.
    game.level.load(6, Levels::Records[6]); static Level same; same.load(6, Levels::Records[6]);
    game.level.resize(50, 20); game.level.resize(20, 24); 
    for (int y = 0; y < 24; y++) for (int x = 0; x < 20; x++) CHECK(game.level.getTile(x, y) == (y < 15 ? same.getTile(x, y) : EMPTY));

    tap(DOWN_BUTTON); tap(DOWN_BUTTON); tap(A_BUTTON); CHECK(v.mode == EditorMode::ConfirmDelete); step(); shot("52_Delete");
    tap(A_BUTTON); step(); CHECK(!cookie.hasLevel() && game.getNumberOfLevels() == Levels::COUNT);
}

int main(int argc, char **argv) {
    std::string part = argc > 1 ? argv[1] : "title";
    if (part == "title") title(); else if (part == "fly") fly(); else if (part == "levels") levels(); else if (part == "editor") editor();
    else { printf("no such part\n"); return 1; }
    printf("  %u frames, %d effects, %d saves\n", chgame.frameCount, audio::sfxCount, save::stores);
}
