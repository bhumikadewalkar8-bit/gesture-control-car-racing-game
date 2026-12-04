#pragma once

#include <SFML/Graphics.hpp>
#include <string>

// Theme holds the colours of the scenery (sky, grass, road, road line).
// They are read from a small text file (assets/ui/theme.txt), so you can
// change the look of the game WITHOUT touching the code or rebuilding.
// If the file (or a line in it) is missing, the default colour is used.
class Theme
{
    public:
        explicit Theme(const std::string& path = "assets/ui/theme.txt");

        // "far" colours are at the horizon, "near" colours at the bottom of the screen;
        // the game fades smoothly from one to the other.
        // sky: three colours fading from the top of the screen to the horizon
        sf::Color skyTop{26, 11, 61};
        sf::Color skyMiddle{155, 42, 143};
        sf::Color skyBottom{255, 122, 89};
        sf::Color sunTop{255, 179, 71};       // the striped sun
        sf::Color sunBottom{255, 95, 143};
        sf::Color skyline{36, 12, 79};        // the city buildings on the horizon

        // ground (called grass in the file) and road
        sf::Color grassFar{60, 16, 110};
        sf::Color grassNear{14, 5, 36};
        sf::Color gridColor{177, 60, 255};    // the grid lines on the ground
        sf::Color roadFar{34, 19, 72};
        sf::Color roadNear{22, 12, 48};
        sf::Color leftEdge{0, 240, 255};      // glowing left edge of the road
        sf::Color rightEdge{255, 47, 208};    // glowing right edge of the road
        sf::Color stripe{255, 255, 255};      // the dashes in the middle of the road

        // Trees: the picture is assets/ui/tree.png (or the original assets/imgs/tree.png)
        int treeCount = 0;          // how many trees (0 = no trees at all)
        int rockCount = 2;          // how many rocks (0 = no rocks)
        bool treeUpright = false;   // false: top-down picture (turned randomly). true: normal upright tree
        float treeScale = 1.0f;     // size multiplier (the file uses percent: 100 = 1.0)
};
