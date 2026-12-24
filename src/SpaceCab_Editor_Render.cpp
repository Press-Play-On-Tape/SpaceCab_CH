#include "SpaceCab.h"

//                                       0        1           2       3        4       5              6        7        8        9         10       11      12      13            14              15
static const char * const tileNames[16] = { "Empty", "Platform", "Edge", "Water", "Sign", "Gate (Exit)", "Metal", "Shade", "Rocks", "Bricks", "Grass", "Fuel", "Sand", "Spike (Up)", "Spike (Down)", "Lever" };

void Game::editor_RenderCheckers(int16_t x, uint8_t colour) {

    static const uint8_t grey[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, Colour::DarkGrey, 10, 11, 12, 13, 14, 15 };

    for (; x < SCREEN_WIDTH; x += 6) {
        sprite4(Images::Checkers_Small, x, 0, colour == Colour::Orange ? nullptr : grey);
    }

}

void Game::editor_GetName(uint8_t entry, char *name) {

    if (this->editor_IsOwn(entry) && !this->cookie->hasLevel()) {
        strcpy(name, "< New Level >");
        return;
    }

    const uint8_t *record = this->editor_IsOwn(entry) ? this->cookie->data.level : Levels::Records[1 + entry];
    memcpy(name, record + LevelRecord::NAME, LEVEL_NAME_LENGTH);
    name[LEVEL_NAME_LENGTH] = 0;

}

void Game::editor_RenderMainMenu() {

    const bool active = this->editorVariables.mode == EditorMode::MainMenu;
    const uint8_t entries = Levels::COUNT + 1;
    const uint8_t rows = entries < EDITOR_ENTRY_ROWS ? entries : EDITOR_ENTRY_ROWS;
    const uint8_t top = clampT<int16_t>(this->editorVariables.entryCursor - (rows / 2), 0, entries - rows);

    this->editor_RenderCheckers(0, active ? Colour::Orange : Colour::DarkGrey);

    for (uint8_t i = 0; i < rows; i++) {

        const uint8_t entry = top + i;
        const uint8_t y = EDITOR_ENTRY_TOP + (i * EDITOR_ENTRY_SPACING);
        const bool chosen = entry == this->editorVariables.entryCursor;

        char name[LEVEL_NAME_LENGTH + 1];
        this->editor_GetName(entry, name);

        if (chosen && active) PD::drawBitmap(2, y, Images::Editor_Cursor);
        PD::print(8, y, name, active ? (chosen ? Colour::White : Colour::LightGrey) : (chosen ? Colour::LightGrey : Colour::DarkGrey));

    }

}

void Game::editor_RenderSubMenu() {

    const bool own = this->editor_IsOwn(this->editorVariables.entryCursor);
    const char * const items[3] = { "Play Level", own ? "Edit Level" : "Edit a Copy", "Delete Level" };

    PD::fillRect(EDITOR_TOOL_LEFT, 0, SCREEN_WIDTH - EDITOR_TOOL_LEFT, SCREEN_HEIGHT, Colour::Black);
    for (uint8_t y = 0; y < SCREEN_HEIGHT; y += 8) PD::drawBitmap(EDITOR_TOOL_LEFT - 4, y, Images::Editor_Panel);
    this->editor_RenderCheckers(EDITOR_TOOL_LEFT + 4, Colour::Orange);

    for (uint8_t i = 0; i < (own ? 3 : 2); i++) {

        const uint8_t y = EDITOR_ENTRY_TOP + (i * EDITOR_ENTRY_SPACING);
        const bool chosen = i == this->editorVariables.subMenuCursor;

        if (chosen) PD::drawBitmap(EDITOR_TOOL_LEFT + 5, y, Images::Editor_Cursor);
        PD::print(EDITOR_TOOL_LEFT + 11, y, items[i], chosen ? Colour::White : Colour::LightGrey);

    }

}

// A box with the warning sign in it and up to three lines beside it.

void Game::editor_RenderDialog(const char *line1, const char *line2, const char *line3) {

    PD::fillRect(8, 44, 112, 36, Colour::Black);
    PD::drawRect(9, 45, 110, 34, Colour::DarkGrey);
    gfx_hline(9, 45, 110, Colour::LightGrey);
    gfx_vline(9, 45, 34, Colour::LightGrey);
    PD::drawBitmap(15, 54, Images::Alert);
    PD::print(35, 51, line1, Colour::White);
    PD::print(35, 60, line2, Colour::LightGrey);
    PD::print(35, 69, line3, Colour::LightGrey);

}

void Game::editor_RenderError() {

    const char *line1 = "";
    const char *line2 = "";

    switch (this->editorVariables.error) {

        case EditorError::Signs:                line1 = "A level must have";    line2 = "2 to 9 signs.";        break;
        case EditorError::NoGate:               line1 = "A level must have";    line2 = "an exit gate on top."; break;
        case EditorError::MultipleGates:        line1 = "A level must have";    line2 = "a single exit gate.";  break;
        case EditorError::VerticalGate_NoLever: line1 = "An inside gate";       line2 = "requires a lever.";    break;
        case EditorError::Lever_NoVerticalGate: line1 = "A lever exists";       line2 = "without a gate.";      break;
        case EditorError::TooManyFuelStops:     line1 = "The number of fuel";   line2 = "stops exceeds 30.";    break;
        case EditorError::CustomerStartingPos:  line1 = "No room by a sign";    line2 = "for its customer.";    break;
        case EditorError::TooDetailed:          line1 = "Too detailed to";      line2 = "save: simplify it.";   break;

    }

    this->editor_RenderDialog(line1, line2, "A to go back");

}

void Game::editor_RenderDetail() {

    struct Box { const char *label; uint8_t x, y; uint16_t value; };

    const EditorMode mode = this->editorVariables.mode;
    const Box boxes[5] = {
        { "Width:",  2,  44, this->editorVariables.width },
        { "Height:", 66, 44, this->editorVariables.height },
        { "Fuel:",   2,  60, this->level.getFuelMax() },
        { "Fares:",  66, 60, this->level.getFaresRequired() },
        { "Gate:",   2,  76, this->level.getGateInterval() },
    };

    this->editor_RenderCheckers(0, Colour::Orange);

    const bool naming = mode == EditorMode::Detail_LevelName;

    PD::print(2, 14, "Level Name:", Colour::LightGrey);
    PD::drawRect(2, 22, 124, 13, naming ? Colour::White : Colour::LightGrey);
    PD::print(6, 26, this->level.getName(), naming ? Colour::White : Colour::LightGrey);

    if (naming && PC::frameCount % 32 < 16) gfx_hline(6 + (this->editorVariables.nameCursor * 4), 32, 3, Colour::Orange);

    for (uint8_t i = 0; i < 5; i++) {

        const Box &box = boxes[i];
        const bool chosen = static_cast<uint8_t>(mode) == static_cast<uint8_t>(EditorMode::Detail_Width) + i;
        const uint8_t colour = chosen ? Colour::White : Colour::LightGrey;
        const uint8_t figures = box.value > 99 ? 3 : 2;

        PD::print(box.x, box.y + 3, box.label, Colour::LightGrey);
        PD::drawRect(box.x + 32, box.y, 26, 11, colour);
        PD::printNumber(box.x + 47 - (figures * 4), box.y + 3, box.value, figures, colour);
        PD::drawBitmap(box.x + 50, box.y + 2, chosen ? Images::Editor_UpDown_On : Images::Editor_UpDown);

    }

    const uint8_t next = mode == EditorMode::Detail_OK ? Colour::White : Colour::DarkGrey;

    PD::drawRect(98, 108, 26, 13, next);
    PD::print(104, 112, "Next", next);

}

// The map, 4 pixels a tile, following the cursor. While the cab is being
// placed the tiles are grey.

void Game::editor_RenderLevel() {

    const EditorVariables &vars = this->editorVariables;
    const int16_t width = this->level.getWidthInTiles() * 4;
    const int16_t height = this->level.getHeightInTiles() * 4;

    // The corner stays even: drawTileSmall() needs it.

    const int16_t left = width <= 124 ? 2 : clampT<int16_t>(62 - (vars.cursorX * 4), 126 - width, 2);
    const int16_t top = height <= 124 ? 2 : clampT<int16_t>(62 - (vars.cursorY * 4), 126 - height, 2);

    PD::clear(Colour::Navy);
    PD::drawRect(left - 1, top - 1, width + 2, height + 2, Colour::Plum);

    for (uint8_t y = 0; y < this->level.getHeightInTiles(); y++) {

        const int16_t tileY = top + (y * 4);
        if (tileY <= -4 || tileY >= SCREEN_HEIGHT) continue;

        for (uint8_t x = 0; x < this->level.getWidthInTiles(); x++) {

            const int16_t tileX = left + (x * 4);
            if (tileX <= -4 || tileX >= SCREEN_WIDTH) continue;

            PD::drawTileSmall(tileX, tileY, Images::Tiles_Small[this->level.getLevelData(x, y)]);

        }

    }

    const bool placing = vars.mode == EditorMode::PlacePlayer;
    const bool flash = PC::frameCount % 32 < 16;

    if (placing) {
        static const uint8_t grey[16] = { 0, 1, 2, 5, 5, 5, 6, 6, 5, 5, 6, 5, 5, 5, 6, 15 };
        remapRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, grey);
    }

    if (!placing || flash) {
        PD::drawBitmap(left + (this->level.getCabX() / 2), top + (this->level.getCabY() / 2), placing ? Images::Editor_Cab : Images::Editor_Cab_Grey);
    }

    if (vars.mode == EditorMode::LevelDesign && flash) {

        const int16_t x = left + (vars.cursorX * 4);
        const int16_t y = top + (vars.cursorY * 4);

        PD::drawTileSmall(x, y, Images::Tiles_Small[vars.cursorTile]);
        PD::drawRect(x - 1, y - 1, 6, 6, Colour::Orange);

    }

}

void Game::editor_RenderToolbox() {

    const EditorVariables &vars = this->editorVariables;

    PD::fillRect(EDITOR_TOOL_LEFT, 0, SCREEN_WIDTH - EDITOR_TOOL_LEFT, SCREEN_HEIGHT, Colour::Black);
    for (uint8_t y = 0; y < SCREEN_HEIGHT; y += 8) PD::drawBitmap(EDITOR_TOOL_LEFT - 4, y, Images::Editor_Panel);
    this->editor_RenderCheckers(EDITOR_TOOL_LEFT + 4, Colour::Orange);

    for (uint8_t i = 0; i < EDITOR_TOOL_ROWS; i++) {

        const uint8_t tile = vars.toolTop + i;
        const uint8_t y = EDITOR_ENTRY_TOP + (i * EDITOR_ENTRY_SPACING);
        const bool chosen = tile == vars.cursorTile;

        PD::drawTileSmall(EDITOR_TOOL_LEFT + 6, y, Images::Tiles_Small[tile]);
        if (chosen) PD::drawRect(EDITOR_TOOL_LEFT + 5, y - 1, 6, 6, Colour::Orange);
        PD::print(EDITOR_TOOL_LEFT + 14, y, tileNames[tile], chosen ? Colour::White : Colour::LightGrey);

    }

    const uint8_t player = vars.cursorTile == EDITOR_TOOL_PLAYER ? Colour::White : Colour::DarkGrey;
    const uint8_t save = vars.cursorTile == EDITOR_TOOL_SAVE ? Colour::White : Colour::DarkGrey;

    PD::drawRect(66, 113, 31, 13, player);
    PD::print(70, 117, "Player", player);
    PD::drawRect(100, 113, 24, 13, save);
    PD::print(105, 117, "Save", save);

}
