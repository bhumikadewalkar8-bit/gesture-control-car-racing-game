#include "Wallet.h"

#include <fstream>

Wallet::Wallet(const std::string& path)
    : m_path(path)
{
    std::ifstream file(m_path);
    int saved = 0;
    if(file >> saved && saved > 0)
    {
        m_total = saved;
    }
}

void Wallet::add(int amount)
{
    m_total += amount;
    save();
}

int Wallet::total() const
{
    return m_total;
}

void Wallet::save() const
{
    std::ofstream file(m_path);
    file << m_total << std::endl;
}
