#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

// Assets loads every image, sound and font ONE time, at the start.
// Other classes (Game, Player, Obstacle) only borrow them.
// If a file is missing, the constructor prints which one and stops the program.
class Assets
{
    public:
        Assets();

        sf::Texture road;
        sf::Texture roadStripe;
        sf::Texture rock;
        sf::Texture tree;
        sf::Texture speedometer;
        sf::Texture coinSheet;        // 6 pictures of a spinning coin in one strip
        static constexpr int CAR_COUNT = 8;   // assets/neoncars/car_0.png ... car_7.png
        sf::Texture cars[CAR_COUNT];          // cars[0] is the player's car

        sf::SoundBuffer crash;
        sf::SoundBuffer carRev;
        sf::SoundBuffer carRevReverse;
        sf::SoundBuffer carIdle;
        sf::SoundBuffer coinSound;

        sf::Font font;

        // OPTIONAL pictures designed by you, stored in assets/ui/.
        // If a file is missing, the game simply uses its built-in look.
        bool hasSky = false;
        bool hasPanel = false;
        bool hasLogo = false;
        bool hasGameOver = false;
        sf::Texture sky;        // assets/ui/sky.png       (1086 x 250)
        sf::Texture panel;      // assets/ui/panel.png     (about 260 x 110)
        sf::Texture logo;       // assets/ui/logo.png      (about 600 x 120)
        sf::Texture gameOver;   // assets/ui/gameover.png  (about 600 x 300)
};
