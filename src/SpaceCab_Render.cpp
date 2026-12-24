#include "SpaceCab.h"

// The HUD's figures, in its boxes (art/HUD.png).
namespace HUD {
    constexpr uint8_t Y = VIEW_HEIGHT + 2;
    constexpr uint8_t Score = 14;
    constexpr uint8_t Fuel = 51;
    constexpr uint8_t Lives = 87;
    constexpr uint8_t Fare = 106;
    constexpr uint8_t Light = 121;
}

void Game::drawLevel() {

    const bool alt = PC::frameCount % 64 >= 32;
    const int16_t firstX = this->level.xView / TILE_SIZE;
    const int16_t firstY = this->level.yView / TILE_SIZE;
    const int16_t lastX = (this->level.xView + SCREEN_WIDTH - 1) / TILE_SIZE;
    const int16_t lastY = (this->level.yView + this->getViewHeight() - 1) / TILE_SIZE;

    for (int16_t y = firstY; y <= lastY; y++) {

        for (int16_t x = firstX; x <= lastX; x++) {

            const int16_t bitmapX = (x * TILE_SIZE) - this->level.xView;
            const int16_t bitmapY = (y * TILE_SIZE) - this->level.yView;

            uint8_t tile = this->level.getLevelData(x, y);

            switch (tile) {

                case EMPTY:
                    {
                        // Some of the sky has a star in it, that twinkles.

                        const uint8_t frame = ((y * this->level.getHeightInTiles()) + x + 3) % 27;

                        if (frame % 8 != 0 || PC::frameCount % 4 == static_cast<uint32_t>((y * this->level.getHeightInTiles()) + x) % 4) continue;
                        tile = TILE_STARS + (frame >> 3);
                    }
                    break;

                case SIGN1:
                    {
                        uint8_t number = 0;

                        for (uint8_t i = 0; i < this->level.getNumberOfStops(); i++) {
                            if (this->level.getSignX(i) == x && this->level.getSignY(i) == y) number = i + 1;
                        }

                        // The title shows only its customer's sign.

                        if (!this->isTitle()) {
                            this->drawSign(bitmapX, bitmapY, this->gamePlayVariables.flashingCounter < (FLASH_MAX / 2) ? number : 0);
                            continue;
                        }

                        if (number == this->customer.getStartingPosition() + 1) {
                            this->drawSign(bitmapX, bitmapY, number);
                            continue;
                        }

                        tile = EDGE1;
                    }
                    break;

                case FUEL1:
                    tile = TILE_FUEL + this->level.getFuel(x, y).getFuelLeftPerCent();
                    break;

                case WATER:
                    if (alt) tile = TILE_WATER_ALT;
                    break;

                default: break;

            }

            PD::drawTile(bitmapX, bitmapY, Images::Tiles[tile]);

        }

    }

}

// A sign's number is on a card that sticks up 2 pixels into the tile above.

void Game::drawSign(int16_t x, int16_t y, uint8_t number) {

    PD::drawTile(x, y, Images::Tiles[SIGN1]);
    PD::fillRect(x + 2, y - 2, 5, 7, Colour::White);

    if (number != 0) PD::print(x + 3, y - 1, static_cast<char>('0' + number), Colour::Black);

}

void Game::drawHUD() {

    PD::drawBitmap(0, VIEW_HEIGHT, Images::HUD);


    // Draw G Forces ..

    switch (this->player.getFalling()) {

        case 0:
            break;

        case 1 ... 2:
            PD::drawBitmap(HUD::Light, HUD::Y, Images::HUD_Fall_1);
            break;

        case 3 ... 5:
            PD::drawBitmap(HUD::Light, HUD::Y, Images::HUD_Fall_2);
            break;

        case 6 ... 12:
            PD::drawBitmap(HUD::Light, HUD::Y, Images::HUD_Fall_3);
            break;

        default:
            if (PC::frameCount % 24 < 12) PD::drawBitmap(HUD::Light, HUD::Y, Images::HUD_Fall_3);
            break;

    }

    PD::printNumber(HUD::Score, HUD::Y, this->player.getScore(), 5, Colour::Yellow);

    if (this->player.getFuel() == 0 || this->player.getFuel() >= PLAYER_FUEL_MIN_BLINK || this->gamePlayVariables.flashingCounter >= (FLASH_MAX / 2)) {
        PD::printNumber(HUD::Fuel, HUD::Y, this->player.getFuel(), 3, Colour::Yellow);
    }

    PD::printNumber(HUD::Lives, HUD::Y, this->player.getNumberOfLives(), 1, Colour::Yellow);
    PD::printNumber(HUD::Fare, HUD::Y, this->customer.getFare(), 2, Colour::Yellow);

}

// Two rows of checkers, sliding opposite ways, along the top and bottom.

void Game::scrollingBackground() {

    if (PC::frameCount % 4 == 0) this->gamePlayVariables.backdrop = (this->gamePlayVariables.backdrop + 1) % 10;

    for (int16_t x = -10; x < SCREEN_WIDTH + 10; x += 10) {

        PD::drawBitmap(x - this->gamePlayVariables.backdrop, 1, Images::Checkers_Large);
        PD::drawBitmap(x + this->gamePlayVariables.backdrop, SCREEN_HEIGHT - 11, Images::Checkers_Large);

    }

}

void Game::playerDisplay() {

    const uint8_t *image = nullptr;
    const uint8_t frame = this->player.getFrame();
    int8_t offset = -5;

    switch (this->player.getStatus()) {

        case PlayerStatus::OutOfFuel_Img1_Start ... PlayerStatus::OutOfFuel_Img1_End:
            image = Images::Explode[0][frame];
            break;

        case PlayerStatus::OutOfFuel_Img2_Start ... PlayerStatus::OutOfFuel_Img2_End:
            image = Images::Explode[1][frame];
            break;

        case PlayerStatus::OutOfFuel_Img3_Start ... PlayerStatus::OutOfFuel_Img3_End:
            image = Images::Explode[2][frame];
            break;

        case PlayerStatus::OutOfFuel_Img4_Start ... PlayerStatus::OutOfFuel_Img4_End:
            image = Images::Explode[3][frame];
            break;

        case PlayerStatus::Active:
            image = this->player.isLandingGearDown() ? Images::Cab_Gear[frame] : Images::Cab[frame];
            offset = 0;
            break;

        default: return;

    }

    PD::drawBitmap(this->player.getX() - this->level.xView + offset, this->player.getY() - this->level.yView + offset, image);

}


void Game::customerDisplay() {

    if (this->player.isCarryingCustomer()) return;

    const int16_t x = this->getCustomerXDisplay();
    const int16_t y = this->getCustomerYDisplay();
    const uint8_t frame = this->customer.getFrame();
    const bool paused = this->gamePlayVariables.paused;

    switch (this->customer.getStatus()) {

        case CustomerStatus::Dead:
            PD::drawBitmap(x + this->customer.getXWalkingOffset(), y, Images::Customer_Flat);
            break;

        case CustomerStatus::Alive:
            PD::drawBitmap(x, y, Images::Customer_Wave[frame]);
            if (PC::frameCount % 15 == 0 && !paused) this->customer.incFrame();
            break;

        case CustomerStatus::BoardingCab:
            {
                const bool left = this->customer.getWalkingDirection() == Direction::Left;
                const int8_t walked = this->customer.getXWalkingOffset();

                PD::drawBitmap(x + walked, y, left ? Images::Customer_Left[frame] : Images::Customer_Right[frame]);

                if (PC::frameCount % 8 != 0 || paused) return;

                if (this->customer.getX() + CUSTOMER_WIDTH_HALF + walked != this->player.getX() + PLAYER_WIDTH_HALF) {

                    this->customer.incFrame();
                    if (left)   this->customer.decXWalkingOffset();
                    else        this->customer.incXWalkingOffset();

                }
                else {

                    this->player.setCarryingCustomer(true);
                    this->player.setPickingUpCustomer(false);
                    if (this->player.getFaresCompleted() >= this->level.getFaresRequired()) this->level.openExit();

                }
            }
            break;

    }

}


// ----------------------------------------------------------------------------
//  An arrow at the edge of the screen, to the customer or their stop, if it
//  is off the screen. It flashes, with the sign's number.
//
void Game::drawArrow() {

    if (this->state != GameState::PlayGame || this->gamePlayVariables.flashingCounter >= (FLASH_MAX / 2)) return;

    const bool carrying = this->player.isCarryingCustomer();
    const uint8_t stop = carrying ? this->customer.getDestinationPosition() : this->customer.getStartingPosition();

    if (stop == GO_TO_GATE) return;

    const int16_t x = (carrying ? this->customer.getXDestinationTile() * TILE_SIZE : this->customer.getX()) - this->level.xView;
    const int16_t y = (carrying ? this->customer.getYDestinationTile() * TILE_SIZE : this->customer.getY()) - this->level.yView;

    if (x > -CUSTOMER_WIDTH && x < SCREEN_WIDTH && y > -CUSTOMER_HEIGHT && y < VIEW_HEIGHT) return;

    const bool above = y < 0;
    const bool below = y >= VIEW_HEIGHT - 8;

    Direction direction;
    int16_t arrowX;
    int16_t arrowY = above ? 0 : (below ? VIEW_HEIGHT - 12 : clampT<int16_t>(y - 4, 0, VIEW_HEIGHT - 9));
    uint8_t textX = 3;
    uint8_t textY = above ? 5 : 2;

    if (x < 0) {

        direction = above ? Direction::UpLeft : (below ? Direction::DownLeft : Direction::Left);
        arrowX = 0;
        textX = above || below ? 6 : 8;

    }
    else if (x >= SCREEN_WIDTH) {

        direction = above ? Direction::UpRight : (below ? Direction::DownRight : Direction::Right);
        arrowX = SCREEN_WIDTH - (above || below ? 12 : 14);

    }
    else {

        direction = above ? Direction::Up : Direction::Down;
        arrowX = clampT<int16_t>(x, 0, SCREEN_WIDTH - 10);
        arrowY = above ? 0 : VIEW_HEIGHT - 14;
        textY = above ? 7 : 2;

    }

    PD::drawBitmap(arrowX, arrowY, Images::Arrows[static_cast<uint8_t>(direction)]);
    PD::print(arrowX + textX, arrowY + textY, static_cast<char>('1' + stop), Colour::Orange);

}


void Game::drawDollars() {

    if (this->gamePlayVariables.dollarsCount == 0) return;

    const uint8_t i = (DOLLARS_COUNT_MAX - this->gamePlayVariables.dollarsCount) / DOLLARS_COUNT_MULT;

    PD::drawBitmap(this->player.getX() - this->level.xView - 5, this->player.getY() - this->level.yView - 10, Images::Dollars[i]);
    if (!this->gamePlayVariables.paused) this->gamePlayVariables.dollarsCount--;

}


// What the customer says as they get in: where to go. The Pokitto said it
// aloud; here it is as many blips as the sign's number.

void Game::drawGoto() {

    if (this->gamePlayVariables.gotoCounter == 0) return;

    const bool toGate = this->customer.getDestinationPosition() == GO_TO_GATE;

    if (this->gamePlayVariables.gotoCounter == GOTO_COUNTER_MAX - 1 && !this->gamePlayVariables.paused) {

        this->playSoundEffect(toGate ? SoundEffect::ToGate : static_cast<SoundEffect>(static_cast<uint8_t>(SoundEffect::GoTo) + this->customer.getDestinationPosition()),
                              this->maleOrFemale == 0 ? 5 : 0);

    }

    // Kept on the screen: a customer at its edge can still be read.

    const int16_t x = clampT<int16_t>(this->getCustomerXDisplay() + this->customer.getXWalkingOffset() + 1, 0, SCREEN_WIDTH - 36);
    const int16_t y = clampT<int16_t>(this->getCustomerYDisplay() - 11, 0, SCREEN_HEIGHT - 14);

    if (toGate) {
        PD::drawBitmap(x, y, Images::Hail_ToGate);
    }
    else {
        PD::drawBitmap(x, y, Images::Hail_GoTo);
        PD::drawBitmap(x + 24, y + 5, Images::Hail_Numbers[this->customer.getDestinationPosition()]);
    }

}

void Game::drawOuch() {

    if (this->gamePlayVariables.ouchCounter == 0) return;

    PD::drawBitmap(this->getCustomerXDisplay() + this->customer.getXWalkingOffset() + 1, this->getCustomerYDisplay() - 11, Images::Hail_Ouch);

}
