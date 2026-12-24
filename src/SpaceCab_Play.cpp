#include "SpaceCab.h"

void Game::initGame() {

    this->player.setNumberOfLives(PLAYER_NUMBER_OF_LIVES_MAX);
    this->player.setScore(0);
    this->player.setFaresCompleted(0);

}

// The levels in levels/*.txt, then the player's own if there is one.

uint8_t Game::getNumberOfLevels() {

    return Levels::COUNT + (this->cookie->hasLevel() ? 1 : 0);

}

void Game::loadLevel(uint8_t number) {

    this->level.load(number, number <= Levels::COUNT ? Levels::Records[number] : this->cookie->data.level);

}

void Game::initLevel() {

    this->gamePlayVariables.thrusterFrame = 0;
    this->gamePlayVariables.gotoCounter = 0;
    this->gamePlayVariables.ouchCounter = 0;
    this->gamePlayVariables.dollarsCount = 0;
    this->gamePlayVariables.paused = false;

    this->loadLevel(this->gamePlayVariables.levelNumber);
    this->player.reset(this->level);
    this->customer.setStartingPosition(CUSTOMER_NO_STARTING_POS);
    this->customer.setDestinationPosition(CUSTOMER_NO_STARTING_POS);


    // A life lost with the fares all done: the next customer still wants the gate.

    this->launchCustomer(RANDOM_START_POSITION, this->player.getFaresCompleted() >= this->level.getFaresRequired() ? GO_TO_GATE : RANDOM_END_POSITION);
    this->moveView();

}


//------------------------------------------------------------------------------

void Game::handleInput() {


    // You cannot move while loading a customer, or before the level starts ..

    if (this->player.getPickingUpCustomer() || this->state == GameState::PlayGame_FlashingCar) return;

    if (PC::buttons.pressed(BTN_B) && this->player.getFuel() != 0) {

        this->toggleLandingGear();
        return;

    }

    if (PC::frameCount % 4 != 0) return;

    if (!this->player.hasJustLanded()) {

        if (PC::buttons.held(BTN_LEFT)) {
            this->player.decXDelta();
            this->player.setFrame(1);
        }
        else if (PC::buttons.held(BTN_RIGHT)) {
            this->player.incXDelta();
            this->player.setFrame(0);
        }

    }

    const bool thrusting = PC::buttons.held(BTN_A) && this->player.getFuel() > 0;

    if (thrusting) {

        PD::drawBitmap(this->player.getX() - this->level.xView, this->player.getY() - this->level.yView + 8,
                       Images::Thruster[this->player.getFrame()][this->gamePlayVariables.thrusterFrame]);

        if (PC::frameCount % 5 == 0) this->gamePlayVariables.thrusterFrame ^= 1;

        this->player.decYDelta();

    }


    // If the A Button is not being pressed, then we should start falling ..

    if (PC::frameCount % 8 == 0 && !thrusting && this->canMoveDown()) this->player.incYDelta();


    // If the player is not pressing the left or right button then start slowing down ..

    if (PC::frameCount % 16 == 0 && !PC::buttons.held(BTN_LEFT) && !PC::buttons.held(BTN_RIGHT)) {

        if (this->player.getXDelta() > 0)       this->player.decXDelta();
        else if (this->player.getXDelta() < 0)  this->player.incXDelta();

    }

}


//------------------------------------------------------------------------------
//    Launch a new customer.
//
//    Valid launching positions are derived from the level design.
//------------------------------------------------------------------------------

void Game::launchCustomer(uint8_t startPosition, uint8_t endPosition) {

    const uint8_t stops = this->level.getNumberOfStops();

    uint8_t start = startPosition;
    uint8_t end = endPosition;

    if (stops == 2) {

        // Only the other one. (Customers for the gate go to the gate: the
        // original sent them to a sign on a level with two.)

        start = this->customer.getStartingPosition() == 0 ? 1 : 0;
        if (end == RANDOM_END_POSITION) end = start ^ 1;

    }
    else {

        // Ensure new customer is not placed in the location the last customer was dropped at ..

        if (start == RANDOM_START_POSITION) {
            do {
                start = rnd(0, stops);
            } while (start == this->customer.getStartingPosition() || start == this->customer.getDestinationPosition());
        }


        // Make sure the starting point and destination are different!

        if (end == RANDOM_END_POSITION) {
            do {
                end = rnd(0, stops);
            } while (end == start);
        }

    }

    this->customer.setXTile(this->level.getCustomerX(start));
    this->customer.setYTile(this->level.getSignY(start));
    this->customer.setStartingPosition(start);
    this->customer.setDestinationPosition(end);

    if (end != GO_TO_GATE) {
        this->customer.setXDestinationTile(this->level.getSignX(end));
        this->customer.setYDestinationTile(this->level.getSignY(end));
    }

    this->customer.setFrame(0);
    this->customer.setXWalkingOffset(0);
    this->customer.setStatus(CustomerStatus::Alive);
    this->customer.setFare(rnd(FARE_MIN, FARE_MAX));
    this->customer.setHailCounter(40);

}


//------------------------------------------------------------------------------
//    Has the player collided with the customer ?
//------------------------------------------------------------------------------

void Game::checkCollisionWithCustomer() {

    if (this->player.isCarryingCustomer() || this->customer.getStatus() == CustomerStatus::Dead) return;

    const int16_t dx = this->customer.getX() - this->player.getX();
    const int16_t dy = this->customer.getY() - this->player.getY();

    if (dx < PLAYER_WIDTH && dx > -CUSTOMER_WIDTH && dy < this->player.getHeight() && dy > -CUSTOMER_HEIGHT) {

        this->gamePlayVariables.ouchCounter = OUCH_COUNTER_MAX;
        this->gamePlayVariables.gotoCounter = 0;
        this->customer.setStatus(CustomerStatus::Dead);
        this->player.setPickingUpCustomer(false);
        this->playSoundEffect(SoundEffect::Ouch, this->maleOrFemale == 0 ? 5 : 0);

    }

}


//------------------------------------------------------------------------------
//    Handle collisions with level elements ..
//------------------------------------------------------------------------------

void Game::checkCollisionWithLevelElements() {

    this->player.setFuelling(false);

    const uint8_t tileX = this->player.getX() / TILE_SIZE;
    const uint8_t tileY = this->player.getY() / TILE_SIZE;

    uint32_t tested = 0;                        // each kind of tile once

    for (uint8_t y = tileY; y <= tileY + (tileY != 0 ? 1 : 0); y++) {

        for (uint8_t x = tileX; x < tileX + 3; x++) {

            const uint8_t tile = this->level.getLevelData(x, y);

            if ((tested & (1UL << tile)) == 0) {
                this->testLevelElement(x, y, tile);
                tested |= 1UL << tile;
            }

        }

    }

}

void Game::testLevelElement(uint8_t x, uint8_t y, uint8_t tile) {

    switch (tile) {

        case FUEL1:

            this->player.setFuelling(true);

            if (PC::frameCount % 4 == 0) {

                Fuel &fuel = this->level.getFuel(x, y);

                if (fuel.fuelLeft > 0 && this->player.getFuel() < this->level.getFuelMax()) {

                    this->playNote(600 + (this->player.getFuel() * 6), 40);
                    this->player.incFuel();
                    fuel.decFuel();

                }

            }

            break;

        case LEVE1:
            this->playNote(1200, 60);
            this->level.openInternalGate();
            break;

        case SPIKU:
        case SPIKD:
            this->player.setStatus(PlayerStatus::OutOfFuel_Max);
            break;

    }


    // Going down? Too fast, or without the landing gear, and it's a crash ..

    if (this->player.getYDelta() > 0 && this->isTileSolid(tile) && (this->player.getYDelta() > 4 || !this->player.isLandingGearDown())) {
        this->player.setStatus(PlayerStatus::OutOfFuel_Max);
    }

}


void Game::updateStatus() {


    // Burn fuel ..

    if (!this->player.isFuelling() && this->player.getStatus() == PlayerStatus::Active) {


        // If we are thrusting (yDelta < 0) then burn fuel proportionally to the speed.    Otherwise burn slowly ..

        if ((this->player.getYDelta() < 0 && PC::frameCount % (FUEL_BURN_RATE_DIV / -this->player.getYDelta()) == 0) || PC::frameCount % FUEL_BURN_RATE_MIN == 0) {

            this->player.decFuel();

            if (this->player.getFuel() == 0) this->player.setLandingGearDown(false);

        }

    }


    // Update player status ..

    switch (this->player.getStatus()) {

        case PlayerStatus::OutOfFuel_Max:
            this->playSoundEffect(SoundEffect::Explosion);
            this->player.decStatus();
            break;

        case PlayerStatus::OutOfFuel_Min ... PlayerStatus::OutOfFuel_MaxMinusOne:
            this->player.decStatus();
            break;

        case PlayerStatus::OutOfFuel_End:
            this->player.setStatus(PlayerStatus::Inactive);
            this->player.decNumberOfLives();

            if (this->player.getNumberOfLives() > 0) {
                this->state = GameState::PlayGame_InitLevel;
                this->nextState = GameState::PlayGame_FlashingCar;
            }
            else {
                this->state = this->testing ? GameState::Editor : GameState::GameOver_Init;
            }

            break;

        default:    break;

    }


    // Decrease fare ..

    if (PC::frameCount % FARE_X_FRAMES == 0) {

        this->gamePlayVariables.fareCount++;

        if (this->gamePlayVariables.fareCount > FARE_COUNT) {
            this->gamePlayVariables.fareCount = 0;
            this->customer.decFare();
        }

    }

}


//------------------------------------------------------------------------------
//    Play the game!
//------------------------------------------------------------------------------

void Game::inGame() {

    const bool paused = this->gamePlayVariables.paused;

    if (!paused) {


        // Thruster noise, under any other sound ..

        if (this->player.getYDelta() < 0 && this->player.getStatus() == PlayerStatus::Active && !audio::playing()) {
            this->playNote(rnd(140, 220) - (this->player.getYDelta() * 20), rnd(20, 40), true);
        }

        this->gamePlayVariables.flashingCounter = (this->gamePlayVariables.flashingCounter + 1) % FLASH_MAX;

        if (this->gamePlayVariables.gotoCounter != 0) this->gamePlayVariables.gotoCounter--;

        if (this->gamePlayVariables.ouchCounter != 0) {

            this->gamePlayVariables.ouchCounter--;

            if (this->gamePlayVariables.ouchCounter == 0) {
                this->launchCustomer(RANDOM_START_POSITION, this->player.getFaresCompleted() >= this->level.getFaresRequired() ? GO_TO_GATE : RANDOM_END_POSITION);
            }

        }

        this->level.decInternalGateCounter();
        this->customer.decHailCounter();

        if (this->customer.getHailCounter() == 1) {
            this->maleOrFemale = rnd(0, 2);
            this->playSoundEffect(SoundEffect::Hail, this->maleOrFemale == 0 ? 5 : 0);
        }

    }


    // Render level, player and customers ..

    this->drawLevel();

    if (!paused && this->player.getStatus() == PlayerStatus::Active) {

        if (this->player.getNextStatus() != PlayerStatus::OutOfFuel_Max) {

            this->handleInput();
            this->checkCollisionWithCustomer();

            if (this->state == GameState::PlayGame) this->checkCollisionWithLevelElements();

        }
        else {

            this->player.setStatus(this->player.getNextStatus());
            this->player.setNextStatus(PlayerStatus::Active);

        }

    }

    if (this->state != GameState::PlayGame_FlashingCar || this->gamePlayVariables.flashingCounter < (FLASH_MAX / 2)) {
        this->playerDisplay();
    }

    this->drawDollars();
    this->customerDisplay();
    this->drawArrow();
    this->drawHUD();
    this->drawGoto();
    this->drawOuch();

    if (paused) {
        PD::drawBitmap(20, 52, Images::Pause);
    }
    else if (this->state == GameState::PlayGame_FlashingCar) {
        if (PC::buttons.pressed(BTN_A)) this->state = GameState::PlayGame;
    }
    else {
        this->updateStatus();
    }

    if (PC::buttons.pressed(BTN_C)) {

        if (this->testing) {
            this->state = GameState::Editor;
        }
        else {
            this->gamePlayVariables.paused = !paused;
        }

    }

}
