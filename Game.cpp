#include "Game.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <random>
#include <ctime>
#include <iostream>
#include <optional>

#include "GestureController.h"
#include "KeyboardController.h"
#include "NeonScenery.h"
#include "SnowScenery.h"

namespace
{
    constexpr float SCREEN_W = 1086.0f;
    constexpr float SCREEN_H = 679.0f;
    constexpr float HORIZON_Y = 250.0f;        // screen height where the road meets the sky
    constexpr float VERTICAL_SQUASH = 0.85f;   // flattens top-down pictures a little, like a tilted camera

    const std::string START_HINT = "Enter: start   Space: gas   Down: brake   Arrows: steer   G: hand control";

    // bottom-centre of a sprite = the spot where a car touches the road
    sf::Vector2f footOf(const sf::Sprite& sprite)
    {
        const sf::FloatRect b = sprite.getGlobalBounds();
        return sf::Vector2f(b.position.x + b.size.x / 2.0f, b.position.y + b.size.y);
    }

    // Where trees and rocks stand beside the road. Even numbers: left side, odd numbers: right side.
    void placeTree(sf::Sprite& tree, int index, float y)
    {
        const float x = (index % 2 == 0) ? static_cast<float>(60 + rand() % 140)
                                         : static_cast<float>(880 + rand() % 130);
        tree.setPosition(sf::Vector2f(x, y));
    }

    void placeRock(sf::Sprite& rock, int index, float y)
    {
        const float x = (index % 2 == 0) ? static_cast<float>(20 + rand() % 200)
                                         : static_cast<float>(790 + rand() % 210);
        rock.setPosition(sf::Vector2f(x, y));
    }

    // which lane (0, 1 or 2) a picture is in, judged by its middle
    int laneOf(const sf::Sprite& sprite)
    {
        const sf::FloatRect b = sprite.getGlobalBounds();
        const float middle = b.position.x + b.size.x / 2.0f;
        const int lane = static_cast<int>((middle - Perspective::ROAD_LEFT) / Perspective::LANE_WIDTH);
        return std::clamp(lane, 0, Perspective::LANES - 1);
    }

    // Puts a text exactly in the middle of the given point
    void centerText(sf::Text& text, const std::string& value, float x, float y)
    {
        text.setString(value);
        const sf::FloatRect b = text.getLocalBounds();
        text.setOrigin(sf::Vector2f(b.position.x + b.size.x / 2.0f,
                                    b.position.y + b.size.y / 2.0f));
        text.setPosition(sf::Vector2f(x, y));
    }

    void centerSprite(sf::Sprite& sprite, float x, float y)
    {
        const sf::FloatRect b = sprite.getLocalBounds();
        sprite.setOrigin(sf::Vector2f(b.size.x / 2.0f, b.size.y / 2.0f));
        sprite.setPosition(sf::Vector2f(x, y));
    }
}

Game::Game()
    : m_vm(sf::Vector2u(1086, 679)),
      m_window(m_vm, "Highway Racer", sf::Style::Titlebar),
      m_assets(),
      m_view(SCREEN_W, SCREEN_H, HORIZON_Y),
      m_player(m_assets.cars[0]),
      m_speedometer(m_assets.speedometer),
      m_needle(3),
      m_crashSound(m_assets.crash),
      m_revSound(m_assets.carRev),
      m_revReverseSound(m_assets.carRevReverse),
      m_idleSound(m_assets.carIdle),
      m_coinSound(m_assets.coinSound),
      m_message(m_assets.font, "Highway Racer", 50),
      m_scoreText(m_assets.font, "", 30),
      m_levelText(m_assets.font, "", 30),
      m_hint(m_assets.font, "", 22),
      m_controlText(m_assets.font, "", 22),
      m_coinText(m_assets.font, "", 30),
      m_totalText(m_assets.font, "", 22),
      m_popupText(m_assets.font, "+1", 34),
      m_coinIcon(m_assets.coinSheet),
      m_input(std::make_unique<KeyboardController>())
{
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    // The movement code is "per frame", so we fix the speed at 60 frames per second
    m_window.setFramerateLimit(60);

    // optional pictures that you designed (assets/ui/)
    if(m_assets.hasSky)
    {
        m_skySprite.emplace(m_assets.sky);
        const sf::Vector2u size = m_assets.sky.getSize();
        m_skySprite->setScale(sf::Vector2f(SCREEN_W / size.x, (HORIZON_Y + 2.0f) / size.y));
    }
    if(m_assets.hasPanel)
    {
        m_panelSprite.emplace(m_assets.panel);
        m_panelSprite->setPosition(sf::Vector2f(10, 10));
    }
    if(m_assets.hasLogo)
    {
        m_logoSprite.emplace(m_assets.logo);
        centerSprite(*m_logoSprite, SCREEN_W / 2.0f, 200.0f);
    }
    if(m_assets.hasGameOver)
    {
        m_gameOverSprite.emplace(m_assets.gameOver);
        centerSprite(*m_gameOverSprite, SCREEN_W / 2.0f, 250.0f);
    }

    // road stripes: they cover the whole visible distance, evenly spaced
    for(int i = 0; i < NUMBER_OF_STRIPES; i++)
    {
        m_stripes.emplace_back(m_assets.roadStripe);
        m_stripes[i].setPosition(sf::Vector2f(525, Perspective::FAR_Y + i * STRIPE_SPACING));
    }

    // the sceneries: press C to switch between them. Add a new child class here to add a new scenery.
    const sf::Sprite* customSky = m_skySprite ? &*m_skySprite : nullptr;
    m_sceneries.push_back(std::make_unique<NeonScenery>(m_theme, m_assets, m_view, SCREEN_W, customSky));
    m_sceneries.push_back(std::make_unique<SnowScenery>(m_view, SCREEN_W, SCREEN_H));
    applyScenery();

    // traffic cars: we create all of them, but only the first one starts in play
    for(int i = 0; i < MAX_NPCS; i++)
    {
        m_npcs.emplace_back(m_assets.cars[1 + i]);
    }
    spawnNpc(m_npcs[0]);

    // coins: two rows of five. respawnCoinRow() puts a row on the road
    for(int i = 0; i < COIN_ROWS * COINS_PER_ROW; i++)
    {
        m_coins.emplace_back(m_assets.coinSheet);
    }
    for(int row = 0; row < COIN_ROWS; row++)
    {
        respawnCoinRow(row);
    }

    // speedometer HUD
    m_speedometer.setPosition(sf::Vector2f(840, 520));

    // a triangle that represents the speedometer needle
    m_needle.setPoint(0, sf::Vector2f(0, 10));
    m_needle.setPoint(1, sf::Vector2f(5, 80));
    m_needle.setPoint(2, sf::Vector2f(-5, 80));
    m_needle.setPosition(sf::Vector2f(915, 593));
    m_needle.setFillColor(sf::Color::Red);
    const sf::FloatRect needleBounds = m_needle.getLocalBounds();
    m_needle.setOrigin(sf::Vector2f(needleBounds.position.x + needleBounds.size.x - 5,
                                    needleBounds.position.y + needleBounds.size.y - 5));
    m_needle.setRotation(sf::degrees(225));

    // sounds
    if(!m_introMusic.openFromFile("assets/sounds/Intro.wav"))
    {
        std::cerr << "Could not open assets/sounds/Intro.wav" << std::endl;
        std::exit(1);
    }
    m_introMusic.setLooping(true);
    m_introMusic.play();
    m_idleSound.setLooping(true);

    // texts (a little further right when your own score panel is used)
    m_message.setFillColor(sf::Color::White);
    m_hint.setFillColor(sf::Color::White);
    m_controlText.setFillColor(sf::Color::White);
    m_controlText.setPosition(sf::Vector2f(20, 600));

    // coin counter, top right: a coin picture, the coins of this game and the total
    m_coinIcon.setTextureRect(sf::IntRect(sf::Vector2i(0, 0), sf::Vector2i(Coin::SIZE, Coin::SIZE)));
    m_coinIcon.setPosition(sf::Vector2f(SCREEN_W - 285.0f, 16.0f));
    m_coinText.setFillColor(sf::Color(255, 225, 77));
    m_coinText.setPosition(sf::Vector2f(SCREEN_W - 235.0f, 18.0f));
    m_totalText.setFillColor(sf::Color(255, 255, 255, 200));
    m_totalText.setPosition(sf::Vector2f(SCREEN_W - 235.0f, 58.0f));

    // a dark outline makes the text easy to read on snow as well as on the neon sky
    for(sf::Text* text : {&m_message, &m_hint, &m_scoreText, &m_levelText, &m_controlText, &m_coinText, &m_totalText, &m_popupText})
    {
        text->setOutlineColor(sf::Color(13, 6, 32, 230));
        text->setOutlineThickness(2.5f);
    }
    showMessage("Highway Racer", START_HINT, 220.0f);
    m_scoreText.setFillColor(sf::Color::White);
    m_levelText.setFillColor(sf::Color::White);
    if(m_assets.hasPanel)
    {
        m_scoreText.setPosition(sf::Vector2f(35, 22));
        m_levelText.setPosition(sf::Vector2f(35, 60));
    }
    else
    {
        m_scoreText.setPosition(sf::Vector2f(20, 20));
        m_levelText.setPosition(sf::Vector2f(20, 60));
    }
}

void Game::run()
{
    while(m_window.isOpen())
    {
        processEvents();
        m_input->update();      // a webcam controller reads a new frame here
        handleInput();

        if(!m_window.isOpen())
        {
            break;
        }

        const float dt = m_clock.restart().asSeconds();
        update(dt);
        render();
    }
}

/*****************************
*   Window events
******************************/
void Game::processEvents()
{
    // SFML 3: pollEvent returns an optional event (empty when there are no more events)
    while(const std::optional event = m_window.pollEvent())
    {
        if(event->is<sf::Event::Closed>())
        {
            m_window.close();
        }
        else if(const auto* keyPressed = event->getIf<sf::Event::KeyPressed>())
        {
            if(keyPressed->code == sf::Keyboard::Key::Enter)
            {
                if(m_state == GameState::START || m_state == GameState::PAUSED)
                {
                    m_state = GameState::RUNNING;
                    if(m_revSound.getStatus() == sf::SoundSource::Status::Paused)
                    {
                        m_revSound.play();
                    }
                    else if(m_revReverseSound.getStatus() == sf::SoundSource::Status::Paused)
                    {
                        m_revReverseSound.play();
                    }
                    m_introMusic.stop();
                }
                else if(m_state == GameState::RUNNING)
                {
                    m_state = GameState::PAUSED;
                    showMessage("Paused", "Press Enter to continue", 220.0f);
                    if(m_revSound.getStatus() == sf::SoundSource::Status::Playing)
                    {
                        m_revSound.pause();
                    }
                    else if(m_revReverseSound.getStatus() == sf::SoundSource::Status::Playing)
                    {
                        m_revReverseSound.pause();
                    }
                }
                else if(m_state == GameState::OVER)
                {
                    resetGame();
                }
            }
            else if(keyPressed->code == sf::Keyboard::Key::G)
            {
                toggleController();
            }
            else if(keyPressed->code == sf::Keyboard::Key::C)
            {
                nextScenery();
            }
        }
    }
}

/*****************************
*   Player input (through the InputController)
******************************/
void Game::handleInput()
{
    if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape))
    {
        m_window.close();
        return;
    }

    const bool running = (m_state == GameState::RUNNING);
    const bool braking = m_input->isBraking();
    const bool accelerate = m_input->isAccelerating() && !braking;   // braking always wins

    if(running && accelerate)
    {
        if(m_player.getCarState() != Player::CarState::ACCELERATE)
        {
            m_player.setCarState(Player::CarState::ACCELERATE);
            if(m_revReverseSound.getStatus() == sf::SoundSource::Status::Playing)
            {
                m_revReverseSound.stop();
            }
            else if(m_idleSound.getStatus() == sf::SoundSource::Status::Playing)
            {
                m_idleSound.stop();
            }

            if(m_gameSpeed > 50)
            {
                m_revSound.setPlayingOffset(sf::seconds(10));
            }
            else
            {
                m_revSound.setPlayingOffset(sf::seconds(0));
            }

            m_revSound.play();
        }

        // loop the car rev sound when it gets to a certain time
        if(int(m_revSound.getPlayingOffset().asSeconds()) == 30)
        {
            m_revSound.setPlayingOffset(sf::seconds(20));
        }

        if(m_gameSpeed < MAX_GAME_SPEED)
        {
            m_gameSpeed += 0.55f;
        }
    }
    else if(running && !accelerate)
    {
        if(m_player.getCarState() == Player::CarState::ACCELERATE)
        {
            m_player.setCarState(Player::CarState::DECELERATE);
            if(m_revSound.getStatus() == sf::SoundSource::Status::Playing)
            {
                m_revSound.stop();
            }
            m_revReverseSound.play();
        }

        if(m_gameSpeed > 0.0f)
        {
            // letting go slows the car down gently, braking slows it down much faster
            m_gameSpeed -= braking ? BRAKE_STRENGTH : 0.38f;
            m_gameSpeed = std::max(m_gameSpeed, 0.0f);
        }
    }

    if(m_gameSpeed <= 0.0f)
    {
        m_player.setCarState(Player::CarState::STOPPED);
        if(m_revReverseSound.getStatus() == sf::SoundSource::Status::Playing)
        {
            m_revReverseSound.stop();
        }

        if(m_idleSound.getStatus() == sf::SoundSource::Status::Stopped)
        {
            m_idleSound.play();
        }
    }

    // steer the car: the controller tells us left/right, the Player moves itself.
    // When the game is not running we steer "straight", so the car levels out.
    m_player.steer(running ? m_input->getSteering() : 0.0f);
}

/*****************************
*   Update the scene
******************************/
void Game::update(float dt)
{
    m_sceneries[m_sceneryIndex]->update(dt, m_gameSpeed);

    m_scoreText.setString("Score: " + std::to_string(m_score.get()));
    m_levelText.setString("Level: " + std::to_string(m_score.level()));
    m_coinText.setString("Coins: " + std::to_string(m_score.coins()));
    m_totalText.setString("Total: " + std::to_string(m_wallet.total()));
    m_popupTime = std::max(0.0f, m_popupTime - dt);

    if(m_state == GameState::RUNNING)
    {
        updateScenery(dt);
        updateTraffic(dt);
        checkCollision();
        if(m_state == GameState::RUNNING)
        {
            checkCoins();   // (not after a crash)
        }
    }
}

// Everything on the ground moves towards us at the SAME speed (gameSpeed),
// otherwise the road, trees and cars would seem to slide against each other.
void Game::updateScenery(float dt)
{
    const float step = m_gameSpeed * dt;
    m_gridOffset = std::fmod(m_gridOffset + step, GRID_SPACING);   // the ground grid rolls with the road

    // road stripes: when one passes the camera, move it back to the far end
    const float roadLength = NUMBER_OF_STRIPES * STRIPE_SPACING;
    for(int i = 0; i < NUMBER_OF_STRIPES; i++)
    {
        m_stripes[i].move(sf::Vector2f(0.0f, step));

        if(m_stripes[i].getPosition().y > Perspective::NEAR_Y)
        {
            m_stripes[i].move(sf::Vector2f(0.0f, -roadLength));
        }
    }

    // rocks: after passing us they come back from far away, on a new random spot
    for(std::size_t i = 0; i < m_rocks.size(); i++)
    {
        m_rocks[i].move(sf::Vector2f(0.0f, step));

        if(m_rocks[i].getPosition().y > 900)
        {
            placeRock(m_rocks[i], static_cast<int>(i), static_cast<float>(Perspective::FAR_Y - (rand() % 400)));
        }
    }

    // trees: same idea (tall trees are visible for longer, so they are moved back later)
    for(std::size_t i = 0; i < m_trees.size(); i++)
    {
        m_trees[i].move(sf::Vector2f(0.0f, step));

        if(m_trees[i].getPosition().y > 1450)
        {
            placeTree(m_trees[i], static_cast<int>(i), static_cast<float>(Perspective::FAR_Y - (rand() % 300)));
        }
    }
}

void Game::updateTraffic(float dt)
{
    // DIFFICULTY: a higher level brings more traffic cars into play
    const int wanted = std::min(m_score.level(), MAX_NPCS);
    while(m_activeNpcs < wanted)
    {
        spawnNpc(m_npcs[m_activeNpcs]);
        m_activeNpcs++;
    }

    // SFML 3: getRotation() returns an Angle, so we read it with asDegrees()
    const float needleAngle = m_needle.getRotation().asDegrees();

    // The traffic cars and the coins always move together, so a coin never ends up under a car.
    if(m_player.getCarState() == Player::CarState::ACCELERATE)
    {
        // DIFFICULTY: traffic also comes faster as the level rises
        const float step = m_gameSpeed * difficultyFactor() * dt;
        for(int i = 0; i < m_activeNpcs; i++)
        {
            m_npcs[i].move(0.0f, step);
        }
        for(Coin& coin : m_coins)
        {
            if(coin.isActive())
            {
                coin.move(0.0f, step);
            }
        }

        // move the speedometer needle up
        if((needleAngle >= 0 && needleAngle <= 120) ||
           (needleAngle <= 360 && needleAngle >= 190))
        {
            m_needle.setRotation(sf::degrees(needleAngle + (10 * dt)));
        }
    }
    else if(m_player.getCarState() == Player::CarState::DECELERATE)
    {
        for(int i = 0; i < m_activeNpcs; i++)
        {
            if(m_npcs[i].getPosition().y > -1000)
            {
                m_npcs[i].move(0.0f, -800.0f * dt);
            }
        }
        for(Coin& coin : m_coins)
        {
            if(coin.isActive() && coin.getPosition().y > -1000)
            {
                coin.move(0.0f, -800.0f * dt);
            }
        }

        // move the needle the opposite way
        if((needleAngle >= 0 && needleAngle <= 121) ||
           (needleAngle <= 360 && needleAngle >= 225))
        {
            m_needle.setRotation(sf::degrees(needleAngle - (47 * dt)));
        }
    }

    // if we passed a traffic car, send it back to the top and give a point
    for(int i = 0; i < m_activeNpcs; i++)
    {
        if(m_npcs[i].isPastPlayer())
        {
            spawnNpc(m_npcs[i]);
            m_score.add();
        }
    }

    // coins: spin them, drop the ones we drove past, and start a new row when a whole row is gone
    for(Coin& coin : m_coins)
    {
        coin.animate(dt);
        if(coin.isActive() && coin.getPosition().y > 850.0f)
        {
            coin.deactivate();
        }
    }
    for(int row = 0; row < COIN_ROWS; row++)
    {
        bool rowFinished = true;
        for(int k = 0; k < COINS_PER_ROW; k++)
        {
            if(m_coins[row * COINS_PER_ROW + k].isActive())
            {
                rowFinished = false;
            }
        }
        if(rowFinished)
        {
            respawnCoinRow(row);
        }
    }
}

// Touching a coin collects it: it counts for this game and for the saved total.
void Game::checkCoins()
{
    const sf::FloatRect playerBox = m_player.getCollisionBounds();
    for(Coin& coin : m_coins)
    {
        if(coin.isActive() && coin.getCollisionBounds().findIntersection(playerBox).has_value())
        {
            coin.deactivate();
            m_score.addCoin();
            m_wallet.add(1);          // also saves coins_total.txt
            m_coinSound.play();
            m_popupTime = POPUP_SECONDS;
        }
    }
}

// is there a coin in this lane, within "margin" of distance y?
bool Game::coinNear(int lane, float y, float margin) const
{
    for(const Coin& coin : m_coins)
    {
        if(coin.isActive() && laneOf(coin.getSprite()) == lane && std::abs(coin.getPosition().y - y) < margin)
        {
            return true;
        }
    }
    return false;
}

// is there a traffic car in this lane between the distances fromY and toY?
bool Game::carNear(int lane, float fromY, float toY) const
{
    for(int i = 0; i < m_activeNpcs; i++)
    {
        const float y = m_npcs[i].getPosition().y;
        if(laneOf(m_npcs[i].getSprite()) == lane && y >= fromY && y <= toY)
        {
            return true;
        }
    }
    return false;
}

// Puts a row of coins in ONE lane, far up the road, in a lane where no car is driving there.
void Game::respawnCoinRow(int row)
{
    // start above everything that is in play: the cars and the coins of the other row
    float highest = 0.0f;
    for(int i = 0; i < m_activeNpcs; i++)
    {
        highest = std::min(highest, m_npcs[i].getPosition().y);
    }
    for(int other = 0; other < COIN_ROWS; other++)
    {
        for(int k = 0; k < COINS_PER_ROW; k++)
        {
            const Coin& coin = m_coins[other * COINS_PER_ROW + k];
            if(other != row && coin.isActive())
            {
                highest = std::min(highest, coin.getPosition().y);
            }
        }
    }
    float y = std::min(-1700.0f, highest - 350.0f);

    const float rowLength = (COINS_PER_ROW - 1) * COIN_SPACING;
    int lane = 1;
    for(int attempt = 0; attempt < 10; attempt++, y -= 300.0f)
    {
        std::vector<int> freeLanes;
        for(int l = 0; l < Perspective::LANES; l++)
        {
            if(!carNear(l, y - 170.0f, y + rowLength + 170.0f))
            {
                freeLanes.push_back(l);
            }
        }
        if(!freeLanes.empty())
        {
            lane = freeLanes[static_cast<std::size_t>(rand()) % freeLanes.size()];
            break;
        }
    }

    for(int k = 0; k < COINS_PER_ROW; k++)
    {
        m_coins[row * COINS_PER_ROW + k].place(Perspective::laneCenter(lane), y + k * COIN_SPACING);
    }
}

void Game::checkCollision()
{
    for(int i = 0; i < m_activeNpcs; i++)
    {
        // findIntersection returns an "optional": it has a value only if the boxes overlap
        if(m_npcs[i].getCollisionBounds().findIntersection(m_player.getCollisionBounds()).has_value())
        {
            m_crashSound.play();
            if(m_revSound.getStatus() == sf::SoundSource::Status::Playing)
            {
                m_revSound.stop();
            }
            m_state = GameState::OVER;
            showMessage("Game Over!", "Score: " + std::to_string(m_score.get()) + "     Press Enter to restart", 220.0f);
            return;
        }
    }
}

// y of the highest traffic car that is in play (ignoring the one we are about to move)
float Game::highestNpcY(const Obstacle* ignore) const
{
    float top = 1000.0f;
    for(int i = 0; i < m_activeNpcs; i++)
    {
        if(&m_npcs[i] != ignore)
        {
            top = std::min(top, m_npcs[i].getPosition().y);
        }
    }
    return top;
}

// 1.0 at level 1, +0.1 per level, never more than 1.6
float Game::difficultyFactor() const
{
    return std::min(1.0f + 0.1f * (m_score.level() - 1), 1.6f);
}

// Gives a traffic car a new picture and puts it above the screen, in the middle of a lane.
// A car never starts in a lane where coins are coming.
void Game::spawnNpc(Obstacle& npc)
{
    // pick any picture except cars[0], which is the player's car
    npc.setTexture(m_assets.cars[1 + rand() % (Assets::CAR_COUNT - 1)]);

    // the highest car that is in play (ignoring this one)
    float topY = 1000.0f;
    bool hasTop = false;
    for(int i = 0; i < m_activeNpcs; i++)
    {
        if(&m_npcs[i] != &npc && m_npcs[i].getPosition().y < topY)
        {
            topY = m_npcs[i].getPosition().y;
            hasTop = true;
        }
    }

    // From level 3, sometimes a second car appears next to the highest car (a pair).
    // A pair uses two lanes, so one lane is always free: never three cars in a row.
    if(hasTop && m_score.level() >= 3 && topY < -1200.0f && rand() % 100 < 40)
    {
        int carsInRow = 0;
        bool used[Perspective::LANES] = {false, false, false};
        for(int i = 0; i < m_activeNpcs; i++)
        {
            if(&m_npcs[i] != &npc && std::abs(m_npcs[i].getPosition().y - topY) < 60.0f)
            {
                carsInRow++;
                used[laneOf(m_npcs[i].getSprite())] = true;
            }
        }
        if(carsInRow == 1)
        {
            const int start = rand() % Perspective::LANES;
            for(int k = 0; k < Perspective::LANES; k++)
            {
                const int lane = (start + k) % Perspective::LANES;
                if(!used[lane] && !coinNear(lane, topY, 170.0f))
                {
                    npc.respawn(topY, lane);
                    return;
                }
            }
        }
    }

    // normal case: one car, above all the others
    float y = std::min(-2000.0f, topY - NPC_GAP);
    for(int attempt = 0; attempt < 10; attempt++, y -= 250.0f)
    {
        std::vector<int> freeLanes;
        for(int lane = 0; lane < Perspective::LANES; lane++)
        {
            if(!coinNear(lane, y, 170.0f))
            {
                freeLanes.push_back(lane);
            }
        }
        if(!freeLanes.empty())
        {
            npc.respawn(y, freeLanes[static_cast<std::size_t>(rand()) % freeLanes.size()]);
            return;
        }
    }
    npc.respawn(y, 1);
}

void Game::resetGame()
{
    m_player.reset();
    m_activeNpcs = 1;
    for(int i = 0; i < MAX_NPCS; i++)
    {
        m_npcs[i].respawn(-2000.0f, 1);
    }
    spawnNpc(m_npcs[0]);
    for(Coin& coin : m_coins)
    {
        coin.deactivate();
    }
    for(int row = 0; row < COIN_ROWS; row++)
    {
        respawnCoinRow(row);
    }
    m_popupTime = 0.0f;
    m_gameSpeed = 0.0f;
    m_needle.setRotation(sf::degrees(225));
    m_score.reset();
    m_introMusic.play();
    m_state = GameState::START;
    showMessage("Highway Racer", START_HINT, 220.0f);
}

// Switches between the two controllers while the game runs.
// The old controller is deleted and a new one is created; the Game itself does not change.
void Game::toggleController()
{
    m_handControl = !m_handControl;
    if(m_handControl)
    {
        m_input = std::make_unique<GestureController>();
    }
    else
    {
        m_input = std::make_unique<KeyboardController>();
    }
}

// Puts a title and a small hint line under it, both centered
void Game::showMessage(const std::string& text, const std::string& hint, float y)
{
    centerText(m_message, text, SCREEN_W / 2.0f, y);
    centerText(m_hint, hint, SCREEN_W / 2.0f, y + 70.0f);
}

/*****************************
*   Draw the scene (fake 3D)
******************************/
void Game::render()
{
    m_window.clear();

    drawBackdrop();
    drawBillboards();
    drawOverlay();
    drawHud();

    m_window.display();
}

// The current scenery draws the sky, the ground and the road (and its markings).
void Game::drawBackdrop()
{
    const RoadView road{m_view, SCREEN_W, SCREEN_H, m_gridOffset, m_stripes};
    m_sceneries[m_sceneryIndex]->drawBackdrop(m_window, road);
}

// Things in front of everything else, for example falling snow.
void Game::drawOverlay()
{
    const RoadView road{m_view, SCREEN_W, SCREEN_H, m_gridOffset, m_stripes};
    m_sceneries[m_sceneryIndex]->drawOverlay(m_window, road);
}

// C key: the next scenery. The Game does not know what each one looks like.
void Game::nextScenery()
{
    m_sceneryIndex = (m_sceneryIndex + 1) % m_sceneries.size();
    applyScenery();
}

// Every scenery decides which trees and rocks stand beside the road.
// Here we make the sprites for them (and forget the ones of the old scenery).
void Game::applyScenery()
{
    const Scenery& scenery = *m_sceneries[m_sceneryIndex];

    m_rocks.clear();
    for(int i = 0; i < scenery.rockCount(); i++)
    {
        m_rocks.emplace_back(m_assets.rock);
        placeRock(m_rocks.back(), i, static_cast<float>((rand() % 700) - 700));
    }

    m_trees.clear();
    const sf::Texture* texture = scenery.roadsideTexture();
    if(texture != nullptr)
    {
        const sf::Vector2u size = texture->getSize();
        const float w = static_cast<float>(size.x);
        const float h = static_cast<float>(size.y);
        for(int i = 0; i < scenery.roadsideCount(); i++)
        {
            m_trees.emplace_back(*texture);
            sf::Sprite& tree = m_trees.back();

            // The picture decides the pivot point:
            //  - upright tree: its "feet" (bottom-centre), never turned
            //  - top-down picture: the centre, and it is turned randomly so trees look different
            if(scenery.roadsideUpright())
            {
                tree.setOrigin(sf::Vector2f(w / 2.0f, h));
            }
            else
            {
                tree.setOrigin(sf::Vector2f(w / 2.0f, h / 2.0f));
                tree.setRotation(sf::degrees(static_cast<float>((rand() % 360) + 1)));
            }
            tree.setScale(sf::Vector2f(scenery.roadsideScale(), scenery.roadsideScale()));
            placeTree(tree, i, static_cast<float>((rand() % 1400) - 700));
        }
    }
}

// Trees, rocks and cars are drawn as "billboards": ordinary pictures that are
// moved and scaled according to their distance. Far ones are drawn first,
// so near ones correctly cover them.
void Game::drawBillboards()
{
    struct Item
    {
        const sf::Sprite* sprite;
        sf::Vector2f anchor;     // flat position that is placed on the ground
        float tilt;
        float shadowHalfWidth;
        float squash;            // 1.0 = normal height, less = flattened
    };

    std::vector<Item> items;

    for(const sf::Sprite& tree : m_trees)
    {
        // upright trees get a shadow and are not flattened; top-down trees are flattened a little
        const float treeShadow = m_theme.treeUpright ? tree.getGlobalBounds().size.x * 0.35f : 0.0f;
        const float treeSquash = m_theme.treeUpright ? 1.0f : VERTICAL_SQUASH;
        items.push_back({&tree, tree.getPosition(), 0.0f, treeShadow, treeSquash});
    }
    for(const sf::Sprite& rock : m_rocks)
    {
        items.push_back({&rock, footOf(rock), 0.0f, rock.getGlobalBounds().size.x * 0.5f, VERTICAL_SQUASH});
    }
    for(int i = 0; i < m_activeNpcs; i++)
    {
        const sf::Sprite& car = m_npcs[i].getSprite();
        items.push_back({&car, footOf(car), 0.0f, car.getGlobalBounds().size.x * 0.6f, 1.0f});
    }
    for(const Coin& coin : m_coins)
    {
        if(coin.isActive())
        {
            const sf::Sprite& sprite = coin.getSprite();
            items.push_back({&sprite, footOf(sprite), 0.0f, 14.0f, 1.0f});
        }
    }
    const sf::Sprite& playerCar = m_player.getSprite();
    items.push_back({&playerCar, footOf(playerCar), m_player.getTilt(),
                     playerCar.getGlobalBounds().size.x * 0.6f, 1.0f});

    std::sort(items.begin(), items.end(),
              [](const Item& a, const Item& b) { return a.anchor.y < b.anchor.y; });

    for(const Item& item : items)
    {
        drawBillboard(*item.sprite, item.anchor, item.tilt, item.shadowHalfWidth, item.squash);
    }
}

void Game::drawBillboard(const sf::Sprite& sprite, sf::Vector2f anchor,
                         float tiltDegrees, float shadowHalfWidth, float squash)
{
    const Projection pr = m_view.project(anchor.x, anchor.y);
    if(!pr.visible || pr.scale < 0.02f)
    {
        return;
    }

    // soft shadow on the road under the object
    if(shadowHalfWidth > 0.0f)
    {
        sf::CircleShape shadow(1.0f, 24);
        shadow.setOrigin(sf::Vector2f(1.0f, 1.0f));
        shadow.setScale(sf::Vector2f(shadowHalfWidth * pr.scale, 12.0f * pr.scale));
        shadow.setPosition(sf::Vector2f(pr.position.x, pr.position.y + 4.0f * pr.scale));
        shadow.setFillColor(sf::Color(0, 0, 0, 90));
        m_window.draw(shadow);
    }

    // The sprite is still positioned in the flat world. This transform
    // 1) moves the anchor to the origin, 2) scales it (smaller when far away),
    // 3) tilts it, 4) moves it to its place on the screen.
    sf::Transform transform;
    transform.translate(pr.position);
    transform.rotate(sf::degrees(tiltDegrees));
    transform.scale(sf::Vector2f(pr.scale, pr.scale * squash));
    transform.translate(-anchor);

    sf::RenderStates states;
    states.transform = transform;
    m_window.draw(sprite, states);
}

void Game::drawHud()
{
    m_controlText.setString(m_input->getStatus() + "   (G: switch)\nScenery: " + m_sceneries[m_sceneryIndex]->name() + "   (C: change)");
    m_window.draw(m_controlText);

    m_window.draw(m_speedometer);
    m_window.draw(m_needle);

    if(m_panelSprite)
    {
        m_window.draw(*m_panelSprite);
    }
    m_window.draw(m_scoreText);
    m_window.draw(m_levelText);

    m_window.draw(m_coinIcon);
    m_window.draw(m_coinText);
    m_window.draw(m_totalText);

    // the "+1" rises above the car and fades out
    if(m_popupTime > 0.0f)
    {
        const sf::Sprite& carSprite = m_player.getSprite();
        const sf::Vector2f foot = footOf(carSprite);
        const Projection p = m_view.project(foot.x, foot.y);
        const float fade = m_popupTime / POPUP_SECONDS;
        m_popupText.setFillColor(sf::Color(255, 225, 77, static_cast<std::uint8_t>(255.0f * fade)));
        centerText(m_popupText, "+1", p.position.x, p.position.y - 110.0f - (1.0f - fade) * 40.0f);
        m_window.draw(m_popupText);
    }

    if(m_state == GameState::START || m_state == GameState::PAUSED || m_state == GameState::OVER)
    {
        if(m_state == GameState::OVER && m_gameOverSprite)
        {
            m_window.draw(*m_gameOverSprite);
        }

        if(m_state == GameState::START && m_logoSprite)
        {
            m_window.draw(*m_logoSprite);
        }
        else
        {
            m_window.draw(m_message);
        }
        m_window.draw(m_hint);
    }
}
