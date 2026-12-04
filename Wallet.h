#pragma once

#include <string>

// The Wallet remembers the TOTAL number of coins you ever collected.
// It is saved in a small text file, so the total is still there the next time you play.
// (The coins of the current game are counted separately, in Score, and start at 0 each game.)
class Wallet
{
    public:
        explicit Wallet(const std::string& path = "coins_total.txt");

        void add(int amount);      // adds coins and saves the file straight away
        int total() const;

    private:
        void save() const;

        std::string m_path;
        int m_total = 0;
};
