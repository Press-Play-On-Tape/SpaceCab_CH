#include "SpaceCab.h"

// ----------------------------------------------------------------------------
//  Is the nominated tile solid?
//
bool Game::isTileSolid(uint8_t tile) {

    switch (tile) {

        case BRICK:
        case PLAT1:
        case ROCKS:
        case METAL:
        case SAND1:
        case GATE1:
        case GATE2:
        case SHADE:
            return true;

        default:
            return false;

    }

}

// The cab is 17 pixels wide, so it always straddles 3 tiles ..

bool Game::isRowSolid(int16_t x, int16_t tileY) {

    for (uint8_t i = 0; i < 3; i++) {
        if (this->isTileSolid(this->level.getLevelData((x / TILE_SIZE) + i, tileY))) return true;
    }

    return false;

}

// .. and it is 8 tall, so it straddles 2 unless it is level with them.

bool Game::isColumnSolid(int16_t tileX, int16_t y) {

    if (this->isTileSolid(this->level.getLevelData(tileX, y / TILE_SIZE))) return true;

    return y % TILE_SIZE != 0 && this->isTileSolid(this->level.getLevelData(tileX, (y / TILE_SIZE) + 1));

}

bool Game::canMoveLeft() {

    const int16_t x = this->player.getX();

    return x % TILE_SIZE != 0 || !this->isColumnSolid((x / TILE_SIZE) - 1, this->player.getY());

}

bool Game::canMoveRight() {

    const int16_t right = this->player.getX() + PLAYER_WIDTH;

    return right % TILE_SIZE != TILE_SIZE - 1 || !this->isColumnSolid((right / TILE_SIZE) + 1, this->player.getY());

}

bool Game::canMoveUp() {

    const int16_t y = this->player.getY();

    if (y % TILE_SIZE != 0) return true;
    if (y == 0) return false;

    return !this->isRowSolid(this->player.getX(), (y / TILE_SIZE) - 1);

}

bool Game::canMoveDown() {

    const int16_t bottom = this->player.getY() + this->player.getHeight();

    if (bottom % TILE_SIZE != 0) return true;
    if (bottom >= this->level.getHeight()) return false;

    return !this->isRowSolid(this->player.getX(), bottom / TILE_SIZE);

}


// ----------------------------------------------------------------------------
//  Raise or lower the landing gear. Lowered just above the ground, it lifts
//  the cab to make room (in the original it went into the ground).
//
void Game::toggleLandingGear() {

    if (this->player.isLandingGearDown()) {
        this->player.setLandingGearDown(false);
        return;
    }

    const int16_t x = this->player.getX();
    const int16_t y = this->player.getY();
    const int16_t tileY = (y + PLAYER_HEIGHT + LANDING_GEAR_HEIGHT - 1) / TILE_SIZE;

    if (tileY > (y + PLAYER_HEIGHT - 1) / TILE_SIZE && this->isRowSolid(x, tileY)) {

        const int16_t lifted = (tileY * TILE_SIZE) - (PLAYER_HEIGHT + LANDING_GEAR_HEIGHT);
        if (lifted < 0 || this->isRowSolid(x, lifted / TILE_SIZE)) return;      // no room for it
        this->player.setY(lifted);

    }

    this->player.setLandingGearDown(true);

}


// ----------------------------------------------------------------------------
//  Keep the cab in the middle of the screen, as far as the level goes.
//
void Game::moveView() {

    const int16_t height = this->getViewHeight();

    this->level.xView = clampT<int16_t>(this->player.getX() - ((SCREEN_WIDTH - 12) / 2), 0, this->level.getWidth() - SCREEN_WIDTH);
    this->level.yView = clampT<int16_t>(this->player.getY() - ((height - 8) / 2), 0, this->level.getHeight() - height);

}


// ----------------------------------------------------------------------------
//  Move the cab ..
//
void Game::moveCab() {

    if (this->player.getStatus() != PlayerStatus::Active) return;

    const bool left = this->canMoveLeft();
    const bool right = this->canMoveRight();

    if (this->player.getYDelta() < 0) {

        if (this->canMoveUp()) {

            this->player.decRetractLandingGear();
            this->player.setJustLanded(false);
            this->player.moveY(this->level.getHeight() - this->player.getHeight());

        }
        else if (this->player.getY() == 0) {

            this->leaveLevel();
            return;

        }

    }
    else if (this->player.getYDelta() > 0) {

        if (this->canMoveDown()) {

            this->player.moveY(this->level.getHeight() - this->player.getHeight());

        }
        else {

            // Fallen too far?

            if (this->player.getFalling() > PLAYER_FALLING_MAX && !this->isTitle()) {
                this->player.setNextStatus(PlayerStatus::OutOfFuel_Max);
                return;
            }

            this->landed();

        }

        this->player.setRetractLandingGear(PLAYER_RETRACT_LANDING_GEAR);

    }

    if ((this->player.getXDelta() < 0 && left) || (this->player.getXDelta() > 0 && right)) {
        this->player.moveX(this->level.getWidth() - PLAYER_WIDTH);
    }

    this->moveView();

}


// ----------------------------------------------------------------------------
//  Out through the gate at the top.
//
void Game::leaveLevel() {

    if (this->testing) {
        this->state = GameState::Editor;
        return;
    }

    this->playSoundEffect(SoundEffect::Kaching);

    if (this->isTitle()) {
        this->state = GameState::PlayGame_InitGame;
        return;
    }

    this->player.setScore(this->player.getScore() + this->customer.getFare());
    this->player.setFaresCompleted(0);

    if (this->gamePlayVariables.levelNumber >= this->getNumberOfLevels()) {
        this->state = GameState::MaxLevelCompleted;
    }
    else {
        this->gamePlayVariables.levelNumber++;
        this->state = GameState::PlayGame_LevelIntroduction_Init;
    }

}


// ----------------------------------------------------------------------------
//  Down on something solid: has a customer been reached, or their stop?
//
void Game::landed() {

    this->player.setJustLanded(true);
    this->player.setXDelta(0);
    this->player.setYDelta(0);

    if (this->customer.getStatus() == CustomerStatus::Dead) return;

    const int16_t x = this->player.getX();
    const int16_t y = this->player.getY();


    // If we have landed within X pixels of a customer then pick up the fare ..

    if (!this->player.getPickingUpCustomer() && !this->player.isCarryingCustomer()) {

        const int16_t customerX = this->customer.getX();
        const int16_t customerFeet = this->customer.getY() + CUSTOMER_HEIGHT;
        const uint8_t range = this->isTitle() ? CUSTOMER_PICKUP_RANGE_TITLE : CUSTOMER_PICKUP_RANGE;

        if (x >= customerX - range - PLAYER_WIDTH && x <= customerX + CUSTOMER_WIDTH + range &&
            y + this->player.getHeight() >= customerFeet - 2 && y <= customerFeet + this->player.getHeight() + 2) {

            this->customer.setStatus(CustomerStatus::BoardingCab);
            this->customer.setXWalkingOffset(0);
            this->customer.setWalkingDirection(customerX + CUSTOMER_WIDTH_HALF < x + PLAYER_WIDTH_HALF ? Direction::Right : Direction::Left);
            this->player.setPickingUpCustomer(true);
            this->gamePlayVariables.gotoCounter = GOTO_COUNTER_MAX;

        }

    }


    // If we have landed within X pixels of a flag then drop off the fare ..

    else if (this->player.isCarryingCustomer() && this->customer.getDestinationPosition() != GO_TO_GATE) {

        const int16_t tileX = (x / TILE_SIZE) + 1;      // Move over one to account for 17 pixels
        const int16_t tileY = (y / TILE_SIZE) + 1;

        if (absT(this->customer.getXDestinationTile() - tileX) < 3 && this->customer.getYDestinationTile() == tileY) {

            this->player.setCarryingCustomer(false);
            this->player.setScore(this->player.getScore() + this->customer.getFare());
            this->player.incFaresCompleted();
            this->playSoundEffect(SoundEffect::Kaching);
            this->gamePlayVariables.dollarsCount = DOLLARS_COUNT_MAX;
            this->launchCustomer(RANDOM_START_POSITION, this->player.getFaresCompleted() >= this->level.getFaresRequired() ? GO_TO_GATE : RANDOM_END_POSITION);

        }

    }

}
