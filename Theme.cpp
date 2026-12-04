#include "Theme.h"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

namespace
{
    // removes spaces, tabs and line endings around a word
    std::string trim(const std::string& text)
    {
        const std::string spaces = " \t\r\n";
        const std::size_t first = text.find_first_not_of(spaces);
        if(first == std::string::npos)
        {
            return "";
        }
        const std::size_t last = text.find_last_not_of(spaces);
        return text.substr(first, last - first + 1);
    }

    std::uint8_t toByte(int value)
    {
        return static_cast<std::uint8_t>(std::clamp(value, 0, 255));
    }
}

Theme::Theme(const std::string& path)
{
    std::ifstream file(path);
    if(!file)
    {
        return;   // no theme file: keep the default colours
    }

    // Each line looks like:   grassNear = 34 177 76     (red green blue, 0-255)
    // Everything after a # is a comment.
    std::string line;
    while(std::getline(file, line))
    {
        const std::size_t hash = line.find('#');
        if(hash != std::string::npos)
        {
            line.erase(hash);
        }

        const std::size_t equals = line.find('=');
        if(equals == std::string::npos)
        {
            continue;
        }

        const std::string name = trim(line.substr(0, equals));
        std::istringstream values(line.substr(equals + 1));
        std::vector<int> numbers;
        int number = 0;
        while(values >> number)
        {
            numbers.push_back(number);
        }

        // settings that need ONE number
        if(name == "treeUpright" || name == "treeScale" || name == "treeCount" || name == "rockCount")
        {
            if(numbers.empty())
            {
                std::cerr << "theme.txt: '" << name << "' needs a number" << std::endl;
                continue;
            }
            if(name == "treeUpright")
            {
                treeUpright = (numbers[0] != 0);
            }
            else if(name == "treeCount")
            {
                treeCount = std::clamp(numbers[0], 0, 60);
            }
            else if(name == "rockCount")
            {
                rockCount = std::clamp(numbers[0], 0, 10);
            }
            else
            {
                treeScale = std::clamp(numbers[0], 10, 400) / 100.0f;   // percent -> multiplier
            }
            continue;
        }

        // everything else is a colour and needs THREE numbers
        if(numbers.size() < 3)
        {
            std::cerr << "theme.txt: could not read the 3 numbers for '" << name << "'" << std::endl;
            continue;
        }

        const sf::Color color(toByte(numbers[0]), toByte(numbers[1]), toByte(numbers[2]));

        if(name == "skyTop") skyTop = color;
        else if(name == "skyMiddle") skyMiddle = color;
        else if(name == "skyBottom") skyBottom = color;
        else if(name == "sunTop") sunTop = color;
        else if(name == "sunBottom") sunBottom = color;
        else if(name == "skyline") skyline = color;
        else if(name == "gridColor") gridColor = color;
        else if(name == "leftEdge") leftEdge = color;
        else if(name == "rightEdge") rightEdge = color;
        else if(name == "grassFar") grassFar = color;
        else if(name == "grassNear") grassNear = color;
        else if(name == "roadFar") roadFar = color;
        else if(name == "roadNear") roadNear = color;
        else if(name == "edgeFar" || name == "edgeNear") { /* old names, not used any more */ }
        else if(name == "stripe") stripe = color;
        else std::cerr << "theme.txt: unknown name '" << name << "'" << std::endl;
    }
}
