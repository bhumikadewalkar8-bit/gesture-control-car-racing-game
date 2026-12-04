#include "KeyboardController.h"

#include <SFML/Window.hpp>

float KeyboardController::getSteering() const
{
    if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
    {
        return -1.0f;
    }
    else if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
    {
        return 1.0f;
    }
    return 0.0f;
}

bool KeyboardController::isAccelerating() const
{
    return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);
}

bool KeyboardController::isBraking() const
{
    return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down);
}

std::string KeyboardController::getStatus() const
{
    return "Keyboard control";
}
