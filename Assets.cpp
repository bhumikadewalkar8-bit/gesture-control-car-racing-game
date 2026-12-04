#include "Assets.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

// SFML 3 marks loading functions "nodiscard", so we always check the result.
template <typename T>
static void loadOrExit(T& asset, const std::string& path)
{
    if(!asset.loadFromFile(path))
    {
        std::cerr << "Could not load " << path
                  << " (run game.exe from the project folder)" << std::endl;
        std::exit(1);
    }
}

// Draws a strip of 6 coin pictures (a spinning coin), 40 x 40 pixels each, pixel by pixel.
// Every picture is an ellipse; its width changes from picture to picture, which looks like turning.
static void makeCoinSheet(sf::Texture& texture)
{
    const unsigned int size = 40;
    const int frames = 6;
    const float widths[frames] = {1.0f, 0.8f, 0.5f, 0.16f, 0.5f, 0.8f};

    sf::Image image(sf::Vector2u(size * frames, size), sf::Color::Transparent);
    for(int frame = 0; frame < frames; frame++)
    {
        const float centerX = frame * static_cast<float>(size) + size / 2.0f;
        const float centerY = size / 2.0f;
        const float radiusY = 18.0f;
        const float radiusX = std::max(radiusY * widths[frame], 2.5f);

        for(unsigned int y = 0; y < size; y++)
        {
            for(unsigned int x = 0; x < size; x++)
            {
                const float px = frame * static_cast<float>(size) + x + 0.5f;
                const float dx = (px - centerX) / radiusX;
                const float dy = (y + 0.5f - centerY) / radiusY;
                const float d = dx * dx + dy * dy;      // 0 in the middle, 1 at the edge

                if(d > 1.0f)
                {
                    continue;
                }
                sf::Color color(224, 138, 0);            // dark rim
                if(d <= 0.8f)
                {
                    color = sf::Color(255, 193, 7);      // gold
                }
                if(widths[frame] > 0.3f && d <= 0.38f)
                {
                    color = sf::Color(255, 226, 122);    // light middle
                }
                if(widths[frame] > 0.3f && std::abs(px - centerX) < 1.6f * widths[frame] && std::abs(y + 0.5f - centerY) <= 7.0f)
                {
                    color = sf::Color(224, 168, 0);      // the bar in the middle
                }
                image.setPixel(sf::Vector2u(frame * size + x, y), color);
            }
        }
    }
    if(!texture.loadFromImage(image))
    {
        std::cerr << "Could not make the coin picture" << std::endl;
        std::exit(1);
    }
}

// Makes a short "ding" (two chime notes) from sound waves, sample by sample.
static void makeCoinSound(sf::SoundBuffer& buffer)
{
    const unsigned int rate = 44100;
    std::vector<std::int16_t> samples;

    auto addNote = [&](float frequency, float seconds)
    {
        const int count = static_cast<int>(rate * seconds);
        for(int i = 0; i < count; i++)
        {
            const float t = static_cast<float>(i) / rate;
            const float envelope = std::exp(-t * 11.0f) * std::min(1.0f, t * 400.0f);   // starts fast, fades out
            const float wave = std::sin(6.2831853f * frequency * t)
                             + 0.35f * std::sin(6.2831853f * frequency * 2.0f * t);
            samples.push_back(static_cast<std::int16_t>(32767.0f * 0.55f * envelope * wave / 1.4f));
        }
    };
    addNote(987.77f, 0.07f);
    addNote(1318.5f, 0.32f);

    if(!buffer.loadFromSamples(samples.data(), samples.size(), 1, rate, {sf::SoundChannel::Mono}))
    {
        std::cerr << "Could not make the coin sound" << std::endl;
        std::exit(1);
    }
}

Assets::Assets()
{
    loadOrExit(road, "assets/imgs/background.png");
    loadOrExit(roadStripe, "assets/imgs/roadStripe.png");
    loadOrExit(rock, "assets/imgs/rock.png");
    // your own tree picture (assets/ui/tree.png) is used if it exists
    if(!tree.loadFromFile("assets/ui/tree.png"))
    {
        loadOrExit(tree, "assets/imgs/tree.png");
    }
    loadOrExit(speedometer, "assets/imgs/speedometer.png");

    // rear-view neon cars (car_0 is the player's car, the others are traffic)
    for(int i = 0; i < CAR_COUNT; i++)
    {
        loadOrExit(cars[i], "assets/neoncars/car_" + std::to_string(i) + ".png");
    }

    // The coin picture and the coin sound are made by the program itself when the files are missing,
    // so the game works even without assets/coins and assets/sounds/Coin.wav
    if(!coinSheet.loadFromFile("assets/coins/coin_sheet.png"))
    {
        makeCoinSheet(coinSheet);
    }
    if(!coinSound.loadFromFile("assets/sounds/Coin.wav"))
    {
        makeCoinSound(coinSound);
    }
    loadOrExit(crash, "assets/sounds/Crash.wav");
    loadOrExit(carRev, "assets/sounds/CarRev.wav");
    loadOrExit(carRevReverse, "assets/sounds/CarRevReverse.wav");
    loadOrExit(carIdle, "assets/sounds/CarIdle.wav");

    // SFML 3: fonts use openFromFile
    // Your own font (assets/ui/font.ttf) is used if it exists, otherwise the default one
    if(!font.openFromFile("assets/ui/font.ttf"))
    {
        if(!font.openFromFile("assets/fonts/Bungee-Regular.ttf"))
        {
            std::cerr << "Could not open assets/fonts/Bungee-Regular.ttf" << std::endl;
            std::exit(1);
        }
    }

    // optional UI pictures: loadFromFile returns false if the file does not exist
    hasSky = sky.loadFromFile("assets/ui/sky.png");
    hasPanel = panel.loadFromFile("assets/ui/panel.png");
    hasLogo = logo.loadFromFile("assets/ui/logo.png");
    hasGameOver = gameOver.loadFromFile("assets/ui/gameover.png");
}
