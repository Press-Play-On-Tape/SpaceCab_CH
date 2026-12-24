#pragma once

#include "../utils/Constants.h"
#include "Level.h"

struct Player {

    private:

        // The top left of the cab in the level, in 1/8 of a pixel: the speeds
        // (xDelta, yDelta) are 1/8 of a pixel a frame, up to 8.
        int16_t x8 = 0;
        int16_t y8 = 0;
        int8_t xDelta = 0;
        int8_t yDelta = 0;
        uint8_t frame = 0;                                          // 0 facing right, 1 left
        uint8_t retractLandgingGear = 0;                            // Counter when moving up.
        uint16_t fuel = 0;
        uint16_t score = 0;
        uint8_t numberOfLives = 0;
        PlayerStatus status = PlayerStatus::Active;
        PlayerStatus nextStatus = PlayerStatus::Active;
        uint8_t faresCompleted = 0;
        bool carryingCustomer = false;
        bool landingGearDown = false;
        bool justLanded = true;
        bool pickingUpCustomer = false;
        bool fuelling = false;
        uint8_t falling = 0;

    public:

        int16_t getX() const                                    { return this->x8 >> 3; }
        int16_t getY() const                                    { return this->y8 >> 3; }
        int8_t getXDelta() const                                { return this->xDelta; }
        int8_t getYDelta() const                                { return this->yDelta; }
        uint8_t getFrame() const                                { return this->frame; }
        uint8_t getNumberOfLives() const                        { return this->numberOfLives; }
        uint16_t getFuel() const                                { return this->fuel; }
        uint16_t getScore() const                               { return this->score; }
        bool isCarryingCustomer() const                         { return this->carryingCustomer; }
        bool isLandingGearDown() const                          { return this->landingGearDown; }
        bool hasJustLanded() const                              { return this->justLanded; }
        bool getPickingUpCustomer() const                       { return this->pickingUpCustomer; }
        bool isFuelling() const                                 { return this->fuelling; }
        PlayerStatus getStatus() const                          { return this->status; }
        PlayerStatus getNextStatus() const                      { return this->nextStatus; }
        uint8_t getFaresCompleted() const                       { return this->faresCompleted; }
        uint8_t getFalling() const                              { return this->falling; }
        uint8_t getHeight() const                               { return this->landingGearDown ? PLAYER_HEIGHT + LANDING_GEAR_HEIGHT : PLAYER_HEIGHT; }

        void setX(int16_t val)                                  { this->x8 = val << 3; }
        void setY(int16_t val)                                  { this->y8 = val << 3; }
        void setXDelta(int8_t val)                              { this->xDelta = val; }
        void setYDelta(int8_t val)                              { this->yDelta = val; if (val == 0) this->falling = 0; }
        void setFrame(uint8_t val)                              { this->frame = val; }
        void setNumberOfLives(uint8_t val)                      { this->numberOfLives = val; }
        void setScore(uint16_t val)                             { this->score = val; }
        void setCarryingCustomer(bool val)                      { this->carryingCustomer = val; }
        void setLandingGearDown(bool val)                       { this->landingGearDown = val; }
        void setJustLanded(bool val)                            { this->justLanded = val; }
        void setPickingUpCustomer(bool val)                     { this->pickingUpCustomer = val; }
        void setFuelling(bool val)                              { this->fuelling = val; }
        void setStatus(PlayerStatus val)                        { this->status = val; }
        void setNextStatus(PlayerStatus val)                    { this->nextStatus = val; }
        void setRetractLandingGear(uint8_t val)                 { this->retractLandgingGear = val; }
        void setFaresCompleted(uint8_t val)                     { this->faresCompleted = val; }

        void incFaresCompleted()                                { this->faresCompleted++; }
        void incFuel()                                          { this->fuel++; }
        void decFuel()                                          { if (this->fuel > 0) this->fuel--; }
        void decNumberOfLives()                                 { this->numberOfLives--; }
        void decStatus()                                        { this->status--; }

        // A frame's movement, stopping at the level's edges.
        void moveX(int16_t max) {

            this->x8 += this->xDelta;
            if (this->x8 < 0) this->x8 = 0;
            if (this->x8 > max << 3) this->x8 = max << 3;

        }

        void moveY(int16_t max) {

            this->y8 += this->yDelta;
            if (this->y8 < 0) this->y8 = 0;
            if (this->y8 > max << 3) this->y8 = max << 3;

        }

        void decRetractLandingGear() { 

            if (this->retractLandgingGear > 0) {

                this->retractLandgingGear--;

                if (this->retractLandgingGear == 0) {

                    this->landingGearDown = false;

                }

            }

        }

        void incXDelta() {

            switch (this->xDelta) {

                case -8 ... -2:
                    this->xDelta = this->xDelta / 2;
                    break;
                    
                case -1:
                    this->xDelta = 0;
                    break;
                    
                case 0:
                    this->xDelta = 1;
                    break;

                case 1 ... 4:
                    this->xDelta = this->xDelta * 2;
                    break;

            }

        }

        void decXDelta() {

            switch (this->xDelta) {

                case -4 ... -1:
                    this->xDelta = this->xDelta * 2;
                    break;

                case 0:
                    this->xDelta = -1;
                    break;

                case 1:
                    this->xDelta = 0;
                    break;

                case 2 ... 8:
                    this->xDelta = this->xDelta / 2;
                    break;
                    
            }

        }

        void incYDelta() {
            
            switch (this->yDelta) {

                case -8 ... -2:
                    this->yDelta = this->yDelta / 2;
                    break;
                    
                case -1:
                    this->yDelta = 0;
                    break;
                    
                case 0:
                    this->yDelta = 1;
                    break;

                case 1 ... 4:
                    this->yDelta = this->yDelta * 2;
                    break;

            }

            if (this->falling < 255) this->falling++;

        }

        void decYDelta() {

            switch (this->yDelta) {

                case -4 ... -1:
                    this->yDelta = this->yDelta * 2;
                    break;

                case 0:
                    this->yDelta = -1;
                    break;

                case 1:
                    this->yDelta = 0;
                    break;

                case 2 ... 8:
                    this->yDelta = this->yDelta / 2;
                    break;
                    
            }

            this->falling = 0;

        }

        void reset(const Level &level) {

            this->xDelta = 0;
            this->yDelta = 0;
            this->falling = 0;
            this->frame = 0;
            this->retractLandgingGear = 0;
            this->carryingCustomer = false;
            this->landingGearDown = true;
            this->justLanded = true;
            this->pickingUpCustomer = false;
            this->fuelling = false;
            this->fuel = level.getFuelMax();
            this->setX(level.getCabX());
            this->setY(level.getCabY());
            this->status = PlayerStatus::Active;
            this->nextStatus = PlayerStatus::Active;

        }

};
