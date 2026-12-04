#pragma once

#include <SFML/Graphics.hpp>

// Car is the BASE class for everything on the road that looks like a car.
// Player and Obstacle both INHERIT from it, so the shared code
// (position, drawing, collision box) is written only once.
class Car
{
    public:
        // The texture (image) is owned by the Assets class; Car only uses it.
        explicit Car(const sf::Texture& texture);
        virtual ~Car() = default;

        void setTexture(const sf::Texture& texture);
        void setPosition(float x, float y);
        sf::Vector2f getPosition() const;
        void move(float dx, float dy);
        void draw(sf::RenderTarget& target) const;
        const sf::Sprite& getSprite() const;   // read-only access, used by the 3D drawing code

        // "virtual" lets a child class (like Player) change how the collision box is made
        virtual sf::FloatRect getCollisionBounds() const;

    protected:
        sf::Sprite m_Sprite;   // protected: child classes can use it directly
};
