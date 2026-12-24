#include "SpaceCab.h"

// -----------------------------------------------------------------------------
//  The level editor.
//
//  The Pokitto's kept any number of levels on its SD card. CHGame's save has
//  room for one, of up to LevelRecord::SAVED_RUNS_MAX runs of tiles (the
//  game's own levels need 146 or fewer), so the list is the game's levels,
//  which can be played, or copied to start from, and the player's own. That
//  one is played after the others in a game.
// -----------------------------------------------------------------------------

// The letters of a name, in the order UP goes through them.
static const char LETTERS[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?'-.";
constexpr uint8_t LETTER_COUNT = sizeof(LETTERS) - 1;

void Game::editor_Init() {

    this->editorVariables = EditorVariables();
    audio::stopMusic();
    this->state = GameState::Editor;

}

void Game::editor() {

    this->testing = false;

    switch (this->editorVariables.mode) {

        case EditorMode::MainMenu:
            this->editor_MainMenu();
            break;

        case EditorMode::SubMenu:
            this->editor_SubMenu();
            break;

        case EditorMode::ConfirmDelete:

            this->editor_RenderMainMenu();
            this->editor_RenderDialog("Delete your level?", "A to delete", "B to cancel");

            if (PC::buttons.pressed(BTN_A)) {
                this->cookie->deleteLevel();
                this->editorVariables.mode = EditorMode::MainMenu;
            }
            else if (PC::buttons.pressed(BTN_B)) {
                this->editorVariables.mode = EditorMode::SubMenu;
            }

            break;

        case EditorMode::ConfirmReplace:

            this->editor_RenderLevel();
            this->editor_RenderDialog("Replace your level?", "A to replace it", "B to cancel");

            if (PC::buttons.pressed(BTN_A))         this->editor_Save();
            else if (PC::buttons.pressed(BTN_B))    this->editorVariables.mode = EditorMode::Toolbox;

            break;

        case EditorMode::Detail_LevelName ... EditorMode::Detail_OK:
            this->editor_Detail();
            break;

        case EditorMode::LevelDesign:
        case EditorMode::PlacePlayer:
            this->editor_Design();
            break;

        case EditorMode::Toolbox:
            this->editor_Toolbox();
            break;

        case EditorMode::ShowError:

            this->editor_RenderLevel();
            this->editor_RenderError();
            if (PC::buttons.pressed(BTN_A) || PC::buttons.pressed(BTN_B)) this->editorVariables.mode = EditorMode::Toolbox;

            break;

    }

}


// ----------------------------------------------------------------------------
//  The list of levels ..
//
void Game::editor_MainMenu() {

    EditorVariables &vars = this->editorVariables;

    this->editor_RenderMainMenu();

    if (PC::buttons.repeat(BTN_DOWN, EDITOR_REPEAT))    vars.entryCursor = vars.entryCursor == Levels::COUNT ? 0 : vars.entryCursor + 1;
    else if (PC::buttons.repeat(BTN_UP, EDITOR_REPEAT)) vars.entryCursor = vars.entryCursor == 0 ? Levels::COUNT : vars.entryCursor - 1;

    if (PC::buttons.pressed(BTN_B)) {
        this->state = GameState::TitleScreen_Init;
        return;
    }

    if (PC::buttons.pressed(BTN_A)) {

        if (this->editor_IsOwn(vars.entryCursor) && !this->cookie->hasLevel()) {

            this->level.clear(Levels::COUNT + 1, EDITOR_NEW_WIDTH, EDITOR_NEW_HEIGHT);
            this->editor_StartDesign();

        }
        else {

            vars.subMenuCursor = 0;
            vars.mode = EditorMode::SubMenu;

        }

    }

}


// ----------------------------------------------------------------------------
//  .. and what can be done with one: play, edit (or copy), delete.
//
void Game::editor_SubMenu() {

    EditorVariables &vars = this->editorVariables;
    const uint8_t last = this->editor_IsOwn(vars.entryCursor) ? 2 : 1;

    this->editor_RenderMainMenu();
    this->editor_RenderSubMenu();

    if (PC::buttons.repeat(BTN_DOWN, EDITOR_REPEAT) && vars.subMenuCursor < last)   vars.subMenuCursor++;
    else if (PC::buttons.repeat(BTN_UP, EDITOR_REPEAT) && vars.subMenuCursor > 0)   vars.subMenuCursor--;

    if (PC::buttons.pressed(BTN_B)) {
        vars.mode = EditorMode::MainMenu;
        return;
    }

    if (!PC::buttons.pressed(BTN_A)) return;

    switch (vars.subMenuCursor) {

        case 0: // Play
            this->gamePlayVariables.reset();
            this->gamePlayVariables.levelNumber = 1 + vars.entryCursor;
            this->initGame();
            this->testing = true;
            this->state = GameState::PlayGame_LevelIntroduction_Init;
            break;

        case 1: // Edit
            this->loadLevel(1 + vars.entryCursor);
            this->editor_StartDesign();
            break;

        default: // Delete
            vars.mode = EditorMode::ConfirmDelete;
            break;

    }

}

void Game::editor_StartDesign() {

    this->editorVariables.width = this->level.getWidthInTiles();
    this->editorVariables.height = this->level.getHeightInTiles();
    this->editorVariables.nameCursor = 0;
    this->editorVariables.cursorX = 0;
    this->editorVariables.cursorY = 0;
    this->editorVariables.cursorTile = 0;
    this->editorVariables.toolTop = 0;
    this->editorVariables.mode = EditorMode::Detail_LevelName;

}


// ----------------------------------------------------------------------------
//  The level's name and numbers. A goes on to the next, B back.
//
void Game::editor_Detail() {

    EditorVariables &vars = this->editorVariables;

    this->editor_RenderDetail();

    const bool up = PC::buttons.repeat(BTN_UP, EDITOR_REPEAT);
    const bool down = !up && PC::buttons.repeat(BTN_DOWN, EDITOR_REPEAT);

    if (PC::buttons.pressed(BTN_B)) {

        if (vars.mode == EditorMode::Detail_LevelName) {
            vars.mode = EditorMode::MainMenu;
        }
        else {
            vars.mode = static_cast<EditorMode>(static_cast<uint8_t>(vars.mode) - 1);
        }

        return;

    }

    if (PC::buttons.pressed(BTN_A)) {

        if (vars.mode != EditorMode::Detail_OK) {

            // It must have a name.
            if (vars.mode == EditorMode::Detail_GateInterval && !this->editor_HasName()) vars.mode = EditorMode::Detail_LevelName;
            else vars.mode = static_cast<EditorMode>(static_cast<uint8_t>(vars.mode) + 1);

        }
        else {

            if (vars.width != this->level.getWidthInTiles() || vars.height != this->level.getHeightInTiles()) {
                this->level.resize(vars.width, vars.height);
                vars.cursorX = 0;
                vars.cursorY = 0;
            }

            vars.mode = EditorMode::LevelDesign;

        }

        return;

    }

    switch (vars.mode) {

        case EditorMode::Detail_LevelName:
            {
                char *name = this->level.getName();

                if (PC::buttons.repeat(BTN_LEFT, EDITOR_REPEAT) && vars.nameCursor > 0)                         vars.nameCursor--;
                if (PC::buttons.repeat(BTN_RIGHT, EDITOR_REPEAT) && vars.nameCursor < LEVEL_NAME_LENGTH - 1)    vars.nameCursor++;

                if (up || down) {

                    uint8_t i = 0;
                    while (i < LETTER_COUNT && LETTERS[i] != name[vars.nameCursor]) i++;
                    if (i == LETTER_COUNT) i = 0;                           // past the end of the name: a space

                    i = up ? (i + 1) % LETTER_COUNT : (i + LETTER_COUNT - 1) % LETTER_COUNT;

                    for (uint8_t j = 0; j < vars.nameCursor; j++) {
                        if (name[j] == 0) name[j] = ' ';
                    }

                    name[vars.nameCursor] = LETTERS[i];

                }

            }
            break;

        // The width in twos: the tiles are kept two a byte.

        case EditorMode::Detail_Width:
            if (up && vars.width < LEVEL_WIDTH_MAX && (vars.width + 2) * vars.height <= LEVEL_TILES_MAX)    vars.width += 2;
            if (down && vars.width > LEVEL_WIDTH_MIN)                                                       vars.width -= 2;
            break;

        case EditorMode::Detail_Height:
            if (up && vars.height < LEVEL_HEIGHT_MAX && vars.width * (vars.height + 1) <= LEVEL_TILES_MAX)  vars.height++;
            if (down && vars.height > LEVEL_HEIGHT_MIN)                                                     vars.height--;
            break;

        case EditorMode::Detail_Fuel:
            if (up && this->level.getFuelMax() < 990)           this->level.setFuelMax(this->level.getFuelMax() + 10);
            if (down && this->level.getFuelMax() > 100)         this->level.setFuelMax(this->level.getFuelMax() - 10);
            break;

        case EditorMode::Detail_FaresRequired:
            if (up && this->level.getFaresRequired() < 20)      this->level.setFaresRequired(this->level.getFaresRequired() + 1);
            if (down && this->level.getFaresRequired() > 1)     this->level.setFaresRequired(this->level.getFaresRequired() - 1);
            break;

        case EditorMode::Detail_GateInterval:
            if (up && this->level.getGateInterval() < 800)      this->level.setGateInterval(this->level.getGateInterval() + 10);
            if (down && this->level.getGateInterval() > 50)     this->level.setGateInterval(this->level.getGateInterval() - 10);
            break;

        default: break;

    }

}

bool Game::editor_HasName() {

    const char *name = this->level.getName();
    while (*name == ' ') name++;
    return *name != 0;

}


// ----------------------------------------------------------------------------
//  The map: A paints (hold it and move to go on painting), START or SELECT
//  opens the toolbox. In PlacePlayer the arrows move the cab instead.
//
void Game::editor_Design() {

    EditorVariables &vars = this->editorVariables;
    const bool placing = vars.mode == EditorMode::PlacePlayer;
    const uint8_t maxX = this->level.getWidthInTiles() - (placing ? 3 : 1);
    const uint8_t maxY = this->level.getHeightInTiles() - (placing ? 2 : 1);

    this->editor_RenderLevel();

    if (PC::buttons.pressed(BTN_C)) {
        vars.prevMode = vars.mode;
        vars.cursorTileOld = vars.cursorTile;
        vars.mode = EditorMode::Toolbox;
        return;
    }

    if (PC::buttons.pressed(BTN_B)) {
        vars.mode = placing ? EditorMode::LevelDesign : EditorMode::Detail_OK;
        return;
    }

    bool moved = false;

    if (PC::buttons.repeat(BTN_UP, EDITOR_REPEAT) && vars.cursorY > 0)          { vars.cursorY--; moved = true; }
    if (PC::buttons.repeat(BTN_DOWN, EDITOR_REPEAT) && vars.cursorY < maxY)     { vars.cursorY++; moved = true; }
    if (PC::buttons.repeat(BTN_LEFT, EDITOR_REPEAT) && vars.cursorX > 0)        { vars.cursorX--; moved = true; }
    if (PC::buttons.repeat(BTN_RIGHT, EDITOR_REPEAT) && vars.cursorX < maxX)    { vars.cursorX++; moved = true; }

    if (placing) {

        // Its wheels on the bottom of the second tile down.
        if (moved) this->level.setCab(vars.cursorX * TILE_SIZE, (vars.cursorY * TILE_SIZE) + PLAYER_HEIGHT - LANDING_GEAR_HEIGHT);
        if (PC::buttons.pressed(BTN_A)) vars.mode = EditorMode::LevelDesign;

    }
    else if (PC::buttons.pressed(BTN_A) || (moved && PC::buttons.held(BTN_A))) {

        this->level.setTile(vars.cursorX, vars.cursorY, vars.cursorTile);

    }

}


// ----------------------------------------------------------------------------
//  The toolbox: the tile to paint with, the cab's place, and SAVE.
//
void Game::editor_Toolbox() {

    EditorVariables &vars = this->editorVariables;

    this->editor_RenderLevel();
    this->editor_RenderToolbox();

    if (PC::buttons.pressed(BTN_B)) {
        vars.cursorTile = vars.cursorTileOld;
        vars.mode = EditorMode::LevelDesign;
        return;
    }

    if (PC::buttons.pressed(BTN_A)) {

        switch (vars.cursorTile) {

            case EDITOR_TOOL_PLAYER:
                vars.cursorTile = vars.cursorTileOld;
                vars.cursorX = this->level.getCabX() / TILE_SIZE;
                vars.cursorY = this->level.getCabY() / TILE_SIZE;
                vars.mode = EditorMode::PlacePlayer;
                break;

            case EDITOR_TOOL_SAVE:

                if (this->editor_CheckErrors(vars.error)) {
                    vars.mode = EditorMode::ShowError;
                }
                else if (this->cookie->hasLevel() && !this->editor_IsOwn(vars.entryCursor)) {
                    vars.mode = EditorMode::ConfirmReplace;
                }
                else {
                    this->editor_Save();
                }

                break;

            default:
                vars.mode = EditorMode::LevelDesign;
                break;

        }

        return;

    }

    if (PC::buttons.pressed(BTN_LEFT) && vars.cursorTile == EDITOR_TOOL_SAVE)           vars.cursorTile--;
    else if (PC::buttons.pressed(BTN_RIGHT) && vars.cursorTile == EDITOR_TOOL_PLAYER)   vars.cursorTile++;
    else if (PC::buttons.repeat(BTN_DOWN, EDITOR_REPEAT))   vars.cursorTile = vars.cursorTile == EDITOR_TOOL_SAVE ? 0 : vars.cursorTile + 1;
    else if (PC::buttons.repeat(BTN_UP, EDITOR_REPEAT))     vars.cursorTile = vars.cursorTile == 0 ? EDITOR_TOOL_SAVE : vars.cursorTile - 1;

    vars.toolTop = clampT<int8_t>(vars.cursorTile - (EDITOR_TOOL_ROWS / 2), 0, 16 - EDITOR_TOOL_ROWS);

}

void Game::editor_Save() {

    EditorVariables &vars = this->editorVariables;

    vars.cursorTile = 0;


    // Trim the name: spaces at its end are nothing.

    char *name = this->level.getName();
    for (int8_t i = LEVEL_NAME_LENGTH - 1; i >= 0 && (name[i] == ' ' || name[i] == 0); i--) name[i] = 0;

    if (this->level.store(this->cookie->data.level)) {

        this->cookie->save();
        vars.entryCursor = Levels::COUNT;
        vars.subMenuCursor = 0;
        vars.mode = EditorMode::SubMenu;

    }
    else {

        vars.error = EditorError::TooDetailed;
        vars.mode = EditorMode::ShowError;

    }

}


// ----------------------------------------------------------------------------
//  Can the level be played? True if not, and why.
//
bool Game::editor_CheckErrors(EditorError &error) {

    uint8_t signs = 0;
    uint8_t exits = 0;
    uint16_t insideGates = 0;
    uint16_t levers = 0;
    uint16_t fuels = 0;
    bool noRoom = false;

    for (uint8_t y = 0; y < this->level.getHeightInTiles(); y++) {

        for (uint8_t x = 0; x < this->level.getWidthInTiles(); x++) {

            switch (this->level.getTile(x, y)) {

                case SIGN1:
                    if (signs < 255) signs++;
                    if (this->level.customerSide(x, y) == 0) noRoom = true;
                    break;

                case GATE1:
                    if (y > 0)                                          insideGates++;
                    else if (x == 0 || this->level.getTile(x - 1, 0) != GATE1) exits++;
                    break;

                case LEVE1:
                    levers++;
                    break;

                case FUEL1:
                    fuels++;
                    break;

                default: break;

            }

        }

    }

    if (signs < 2 || signs > STOPS_MAX)         error = EditorError::Signs;
    else if (exits == 0)                        error = EditorError::NoGate;
    else if (exits > 1)                         error = EditorError::MultipleGates;
    else if (insideGates > 0 && levers == 0)    error = EditorError::VerticalGate_NoLever;
    else if (insideGates == 0 && levers > 0)    error = EditorError::Lever_NoVerticalGate;
    else if (fuels > FUEL_TILES_MAX)            error = EditorError::TooManyFuelStops;
    else if (noRoom)                            error = EditorError::CustomerStartingPos;
    else return false;

    return true;

}
