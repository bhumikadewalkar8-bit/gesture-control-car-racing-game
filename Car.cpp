#include "Car.h"

Car::Car(const sf::Texture& texture)
    : m_Sprite(texture)
{
}

void Car::setTexture(const sf::Texture& texture)
{
    // true = also reset the visible rectangle to the new texture's size
    m_Sprite.setTexture(texture, true);
}

void Car::setPosition(float x, float y)
{
    m_Sprite.setPosition(sf::Vector2f(x, y));
}

sf::Vector2f Car::getPosition() const
{
    return m_Sprite.getPosition();
}

void Car::move(float dx, float dy)
{
    m_Sprite.move(sf::Vector2f(dx, dy));
}

void Car::draw(sf::RenderTarget& target) const
{
    target.draw(m_Sprite);
}

const sf::Sprite& Car::getSprite() const
{
    return m_Sprite;
}

sf::FloatRect Car::getCollisionBounds() const
{
    return m_Sprite.getGlobalBounds();
}
