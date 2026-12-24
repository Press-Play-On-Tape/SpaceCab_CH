#pragma once

#include "../utils/Constants.h"

struct Customer {

  private:

    uint8_t _frame = 0;
    uint8_t _fare = 0;
    uint8_t _startingPosition = 0;      // Used to ensure new customers are not launched in the same location as an old customer was dropped at.
    uint8_t _xTile = 0;
    uint8_t _yTile = 0;
    uint8_t _destinationPosition = 0;
    uint8_t _xDestinationTile = 0;
    uint8_t _yDestinationTile = 0;
    uint8_t _hailCounter = 0;
    CustomerStatus _status = CustomerStatus::Alive;
    Direction _walkingDirection = Direction::Left;
    int8_t _xWalkingOffset = 0;

  public:

    uint8_t getFrame() const                    { return _frame; }
    uint8_t getFare() const                     { return _fare; }
    int16_t getX() const                        { return _xTile * TILE_SIZE; }
    int16_t getY() const                        { return _yTile * TILE_SIZE; }
    uint8_t getXDestinationTile() const         { return _xDestinationTile; }
    uint8_t getYDestinationTile() const         { return _yDestinationTile; }
    uint8_t getStartingPosition() const         { return _startingPosition; }
    uint8_t getDestinationPosition() const      { return _destinationPosition; }
    CustomerStatus getStatus() const            { return _status; }
    Direction getWalkingDirection() const       { return _walkingDirection; }
    int8_t getXWalkingOffset() const            { return _xWalkingOffset; }
    uint8_t getHailCounter() const              { return _hailCounter; }

    void setFrame(uint8_t val)                  { _frame = val; }
    void setFare(uint8_t val)                   { _fare = val; }
    void setXTile(uint8_t val)                  { _xTile = val; }
    void setYTile(uint8_t val)                  { _yTile = val; }
    void setXDestinationTile(uint8_t val)       { _xDestinationTile = val; }
    void setYDestinationTile(uint8_t val)       { _yDestinationTile = val; }
    void setStartingPosition(uint8_t val)       { _startingPosition = val; }
    void setDestinationPosition(uint8_t val)    { _destinationPosition = val; }
    void setStatus(CustomerStatus val)          { _status = val; }
    void setWalkingDirection(Direction val)     { _walkingDirection = val; }
    void setXWalkingOffset(int8_t val)          { _xWalkingOffset = val; }
    void setHailCounter(uint8_t val)            { _hailCounter = val; }

    void incFrame()                             { _frame ^= 1; }
    void incXWalkingOffset()                    { _xWalkingOffset++; }
    void decXWalkingOffset()                    { _xWalkingOffset--; }
    void decFare()                              { if (_fare > FARE_MIN) --_fare; }
    void decHailCounter()                       { if (_hailCounter > 0) --_hailCounter; }

};
