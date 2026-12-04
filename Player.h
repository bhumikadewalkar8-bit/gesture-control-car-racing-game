#pragma once

#include "Car.h"

// Player IS-A Car (inheritance). It adds what only the player's car has:
// a state (accelerating / slowing / stopped) and steering inside the road.
class Player : public Car
{
    public:
        enum CarState{ACCELERATE, DECELERATE, STOPPED};

        explicit Player(const sf::Texture& texture);

        void setCarState(CarState state);
        CarState getCarState() const;

        // direction: -1 = left, 0 = straight, +1 = right
        void steer(float direction);

        // put the car back at the start position
        void reset();

        // how much the car is leaning, in degrees (used only for the 3D look)
        float getTilt() const;

        // OVERRIDE: the player's collision box is a bit smaller than the picture,
        // so a collision feels fair
        sf::FloatRect getCollisionBounds() const override;

    private:
        CarState m_CarState = STOPPED;
        float m_tilt = 0.0f;

        // where the car's wheels touch the road when it starts (the distance at which cars are drawn at normal size)
        static constexpr float FOOT_Y = 620.0f;
        static constexpr float STEER_SPEED = 1.5f;  // pixels per frame
        static constexpr float MAX_TILT = 5.0f;     // degrees
};
