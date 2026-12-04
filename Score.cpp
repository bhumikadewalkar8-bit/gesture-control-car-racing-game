#include "Score.h"

void Score::add(int points)
{
    m_points += points;
}

void Score::reset()
{
    m_points = 0;
    m_coins = 0;
}

void Score::addCoin()
{
    m_coins++;
}

int Score::coins() const
{
    return m_coins;
}

int Score::get() const
{
    return m_points;
}

int Score::level() const
{
    return 1 + m_points / POINTS_PER_LEVEL;
}
