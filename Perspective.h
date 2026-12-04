#pragma once

#include <SFML/Graphics.hpp>

// The result of projecting one point of the flat game world onto the screen.
struct Projection
{
    sf::Vector2f position;   // where it appears on the screen
    float scale;             // how big it appears (1.0 = normal size, smaller = further away)
    bool visible;            // false while it is still beyond the horizon
};

// Perspective creates the fake-3D look.
// The game logic still works on a FLAT road (x across, y = distance).
// This class only converts those flat numbers into a 3D-looking picture:
//   - things far away are drawn higher on the screen and smaller
//   - things close to us are drawn lower and bigger
// So collision and gestures keep using the simple flat numbers.
class Perspective
{
    public:
        Perspective(float screenWidth, float screenHeight, float horizonY);

        // flat game position -> screen position and scale
        Projection project(float flatX, float flatY) const;

        // screen height (y) that a flat distance appears at
        float screenY(float flatY) const;

        // how big things look at a given screen height (0 at the horizon)
        float scaleAt(float screenY) const;

        float horizonY() const { return m_horizonY; }
        float centerX() const { return m_centerX; }

        // Flat-world measurements taken from background.png
        static constexpr float FAR_Y = -700.0f;         // furthest distance we draw
        static constexpr float NEAR_Y = 800.0f;         // nearest distance (bottom of screen)
        static constexpr float REFERENCE_Y = 620.0f;    // distance where things are drawn at normal size
        static constexpr float ROAD_CENTER = 535.0f;    // flat x of the middle of the road
        static constexpr float ROAD_HALF = 210.0f;      // half width of the asphalt (room for three lanes)
        static constexpr float SHOULDER_HALF = 232.0f;  // half width including the light edge
        static constexpr float ROAD_LEFT = ROAD_CENTER - ROAD_HALF;    // flat x of the left edge of the asphalt
        static constexpr float ROAD_RIGHT = ROAD_CENTER + ROAD_HALF;   // flat x of the right edge

        // three lanes of equal width: lane 0 = left, 1 = middle, 2 = right
        static constexpr int LANES = 3;
        static constexpr float LANE_WIDTH = (ROAD_RIGHT - ROAD_LEFT) / LANES;
        static constexpr float laneCenter(int lane) { return ROAD_LEFT + LANE_WIDTH * (static_cast<float>(lane) + 0.5f); }

    private:
        float m_height;
        float m_horizonY;
        float m_centerX;
        float m_referenceScreenY;
};
