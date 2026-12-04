#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Assets.h"
#include "Coin.h"
#include "InputController.h"
#include "Obstacle.h"
#include "Perspective.h"
#include "Player.h"
#include "Scenery.h"
#include "Score.h"
#include "Theme.h"
#include "Wallet.h"

// Game is the "manager" class. It owns the window and all the other objects
// (Player, Obstacle, Score, controller) and runs the main loop:
//     input -> update -> draw
// The game LOGIC works on a flat road. Perspective turns it into a fake-3D picture.
class Game
{
    public:
        Game();
        void run();

        // A Game must never be copied: its sprites point to textures stored inside the same Game
        Game(const Game&) = delete;
        Game& operator=(const Game&) = delete;

    private:
        enum class GameState {START, RUNNING, PAUSED, OVER};

        void processEvents();   // window events: close, Enter key
        void handleInput();     // reads the InputController (keyboard now, hand later)
        void update(float dt);  // moves everything, score, collision
        void render();          // draws everything

        void updateScenery(float dt);
        void updateTraffic(float dt);
        void checkCollision();
        void checkCoins();
        void respawnCoinRow(int row);
        bool coinNear(int lane, float y, float margin) const;
        bool carNear(int lane, float fromY, float toY) const;
        void spawnNpc(Obstacle& npc);
        float highestNpcY(const Obstacle* ignore) const;
        float difficultyFactor() const;
        void resetGame();
        void showMessage(const std::string& text, const std::string& hint, float y);
        void toggleController();   // G key: keyboard <-> hand

        // fake-3D drawing
        void drawBackdrop();      // sky, ground, road: the current scenery draws all of it
        void drawOverlay();       // in front of everything (falling snow)
        void nextScenery();       // C key: switch to the next scenery
        void applyScenery();      // (re)creates the trees and rocks that belong to the current scenery
        void drawBillboards();    // trees, rocks and cars, far ones first
        void drawBillboard(const sf::Sprite& sprite, sf::Vector2f anchor,
                           float tiltDegrees, float shadowHalfWidth, float squash);
        void drawHud();           // score, level, speedometer, messages

        // NOTE: the ORDER of these members matters. They are created from top to
        // bottom, and the sprites need the assets to exist first.
        sf::VideoMode m_vm;
        sf::RenderWindow m_window;
        Assets m_assets;
        Perspective m_view;
        Theme m_theme;       // scenery colours, read from assets/ui/theme.txt

        float m_gridOffset = 0.0f;            // makes the ground lines move with the road

        // optional pictures designed by you (empty if the file does not exist)
        std::optional<sf::Sprite> m_skySprite;
        std::optional<sf::Sprite> m_panelSprite;
        std::optional<sf::Sprite> m_logoSprite;
        std::optional<sf::Sprite> m_gameOverSprite;

        // The sceneries (neon, snow, ...). m_sceneryIndex says which one is shown.
        // The Game only talks to the Scenery base class: that is polymorphism.
        std::vector<std::unique_ptr<Scenery>> m_sceneries;
        std::size_t m_sceneryIndex = 0;

        std::vector<sf::Sprite> m_stripes;   // dashes of the lane lines
        std::vector<sf::Sprite> m_rocks;
        std::vector<sf::Sprite> m_trees;

        Player m_player;

        // several traffic cars; only the first m_activeNpcs are in play (more as the level rises)
        std::vector<Obstacle> m_npcs;
        int m_activeNpcs = 1;

        Score m_score;
        Wallet m_wallet;                // total coins, saved in coins_total.txt
        std::vector<Coin> m_coins;      // COIN_ROWS rows of COINS_PER_ROW coins, used again and again

        sf::Sprite m_speedometer;
        sf::ConvexShape m_needle;

        sf::Music m_introMusic;
        sf::Sound m_crashSound;
        sf::Sound m_revSound;
        sf::Sound m_revReverseSound;
        sf::Sound m_idleSound;
        sf::Sound m_coinSound;

        sf::Text m_message;
        sf::Text m_scoreText;
        sf::Text m_levelText;
        sf::Text m_hint;
        sf::Text m_controlText;   // shows which controller is active
        sf::Text m_coinText;      // coins of this game
        sf::Text m_totalText;     // total coins ever collected
        sf::Text m_popupText;     // the "+1" that flies up when a coin is collected
        sf::Sprite m_coinIcon;
        float m_popupTime = 0.0f;

        // A pointer to the BASE class: it can hold a KeyboardController now
        // and a GestureController later.
        std::unique_ptr<InputController> m_input;

        bool m_handControl = false;
        GameState m_state = GameState::START;
        float m_gameSpeed = 0.0f;
        sf::Clock m_clock;

        static constexpr float MAX_GAME_SPEED = 1100.0f;
        static constexpr float BRAKE_STRENGTH = 2.4f;   // speed lost per frame while braking
        static constexpr int NUMBER_OF_STRIPES = 10;   // 10 dashes x 150 = the whole visible distance
        static constexpr float STRIPE_SPACING = 150.0f;
        static constexpr float GRID_SPACING = 150.0f;
        static constexpr int MAX_NPCS = 4;           // most traffic cars at once
        static constexpr float NPC_GAP = 700.0f;     // vertical gap between traffic cars
        static constexpr int COIN_ROWS = 2;
        static constexpr int COINS_PER_ROW = 5;
        static constexpr float COIN_SPACING = 70.0f;  // distance between two coins of a row
        static constexpr float POPUP_SECONDS = 0.6f;
};
