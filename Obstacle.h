#pragma once

#include "Car.h"

// Obstacle IS-A Car: the traffic car the player must avoid.
class Obstacle : public Car
{
    public:
        explicit Obstacle(const sf::Texture& texture);

        // put the obstacle at distance y (above the screen), in the middle of a lane (0, 1 or 2)
        void respawn(float y, int lane);

        // true once the obstacle has gone past the bottom of the screen
        bool isPastPlayer() const;
};
