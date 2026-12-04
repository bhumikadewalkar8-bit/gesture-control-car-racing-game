#include "Coin.h"

#include <cstdlib>

Coin::Coin(const sf::Texture& strip)
    : Car(strip)
{
    // start every coin at a different point of the spin, so they do not all turn in step
    m_spin = static_cast<float>(std::rand() % FRAMES);
    animate(0.0f);
}

void Coin::place(float centerX, float y)
{
    setPosition(centerX - SIZE / 2.0f, y);
    m_active = true;
}

void Coin::animate(float dt)
{
    m_spin += dt * 9.0f;                              // about 9 pictures per second
    const int frame = static_cast<int>(m_spin) % FRAMES;
    // show only one picture of the strip
    m_Sprite.setTextureRect(sf::IntRect(sf::Vector2i(frame * SIZE, 0), sf::Vector2i(SIZE, SIZE)));
}

void Coin::deactivate()
{
    m_active = false;
}

bool Coin::isActive() const
{
    return m_active;
}
