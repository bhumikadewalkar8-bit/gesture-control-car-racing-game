#pragma once

// Score keeps track of how many cars the player has passed.
// It also works out the difficulty LEVEL: every 5 points the level goes up by one.
class Score
{
    public:
        void add(int points = 1);
        void reset();
        void addCoin();       // one coin collected in this game
        int coins() const;    // coins of this game only (starts at 0 each game)
        int get() const;
        int level() const;   // 1 at the start, +1 every POINTS_PER_LEVEL points

    private:
        static constexpr int POINTS_PER_LEVEL = 5;

        int m_points = 0;
        int m_coins = 0;
};
