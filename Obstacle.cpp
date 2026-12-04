#include "Obstacle.h"

#include <cstdlib>

#include "Perspective.h"

Obstacle::Obstacle(const sf::Texture& texture)
    : Car(texture)
{
    respawn(-2000.0f, 1);
}

void Obstacle::respawn(float y, int lane)
{
    // the middle of the car goes to the middle of the lane
    const float width = m_Sprite.getGlobalBounds().size.x;
    setPosition(Perspective::laneCenter(lane) - width / 2.0f, y);
}

bool Obstacle::isPastPlayer() const
{
    return getPosition().y > 800;
}
