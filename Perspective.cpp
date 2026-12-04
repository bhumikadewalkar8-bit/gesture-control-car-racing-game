#include "Perspective.h"

#include <algorithm>

Perspective::Perspective(float screenWidth, float screenHeight, float horizonY)
    : m_height(screenHeight),
      m_horizonY(horizonY),
      m_centerX(screenWidth / 2.0f),
      m_referenceScreenY(0.0f)
{
    m_referenceScreenY = screenY(REFERENCE_Y);
}

float Perspective::screenY(float flatY) const
{
    // p goes from 0 (far away, at the horizon) to 1 (nearest, bottom of the screen)
    float p = (flatY - FAR_Y) / (NEAR_Y - FAR_Y);
    p = std::max(p, 0.0f);

    // p * p makes distant things move slowly and near things move fast,
    // which is how real perspective feels
    return m_horizonY + (m_height - m_horizonY) * p * p;
}

float Perspective::scaleAt(float y) const
{
    return (y - m_horizonY) / (m_referenceScreenY - m_horizonY);
}

Projection Perspective::project(float flatX, float flatY) const
{
    Projection result;
    result.visible = (flatY > FAR_Y);

    const float y = screenY(flatY);
    result.scale = scaleAt(y);

    // sideways distances from the road centre shrink with distance
    // (this is what makes the road lines meet at the horizon)
    result.position = sf::Vector2f(m_centerX + (flatX - ROAD_CENTER) * result.scale, y);
    return result;
}
