#include "Player.h"

#include "Perspective.h"

Player::Player(const sf::Texture& texture)
    : Car(texture)   // build the Car part first
{
    reset();
}

void Player::setCarState(CarState state)
{
    m_CarState = state;
}

Player::CarState Player::getCarState() const
{
    return m_CarState;
}

void Player::steer(float direction)
{
    float x = getPosition().x + direction * STEER_SPEED;

    // make sure that the car can't leave the road (the car's own width is taken into account)
    const float carWidth = m_Sprite.getGlobalBounds().size.x;
    const float minX = Perspective::ROAD_LEFT;
    const float maxX = Perspective::ROAD_RIGHT - carWidth;
    if(x < minX) x = minX;
    if(x > maxX) x = maxX;

    setPosition(x, getPosition().y);

    // lean a little towards the steering direction, easing in and out smoothly
    m_tilt += (direction * MAX_TILT - m_tilt) * 0.15f;
}

float Player::getTilt() const
{
    return m_tilt;
}

void Player::reset()
{
    // centre of the road, with the wheels on FOOT_Y
    const sf::FloatRect b = m_Sprite.getGlobalBounds();
    setPosition(Perspective::ROAD_CENTER - b.size.x / 2.0f, FOOT_Y - b.size.y);
    m_CarState = STOPPED;
    m_tilt = 0.0f;
}

sf::FloatRect Player::getCollisionBounds() const
{
    const sf::FloatRect b = Car::getCollisionBounds();
    // a little smaller than the picture on every side, so a crash only counts when the cars really touch
    return sf::FloatRect(sf::Vector2f(b.position.x + 8, b.position.y + 14),
                         sf::Vector2f(b.size.x - 16, b.size.y - 20));
}
