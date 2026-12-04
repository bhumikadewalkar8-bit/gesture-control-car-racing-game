#pragma once

#include "Car.h"

// A Coin IS-A Car in the sense that matters here: it has a picture, a position on the
// road and a collision box, so we inherit all of that from Car.
// What is new: it spins (6 pictures in one strip) and it can be collected.
class Coin : public Car
{
    public:
        static constexpr int FRAMES = 6;   // pictures in the strip
        static constexpr int SIZE = 40;    // width and height of one picture in pixels

        explicit Coin(const sf::Texture& strip);

        // put the coin on the road: centre of the coin at centerX, distance y
        void place(float centerX, float y);

        void animate(float dt);            // makes the coin spin
        void deactivate();                 // collected, or gone past us
        bool isActive() const;

    private:
        bool m_active = false;
        float m_spin = 0.0f;
};
