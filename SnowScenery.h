#pragma once

#include <random>
#include <vector>

#include "Scenery.h"

// A quiet winter road: foggy sky, bare trees covered in snow, a dark wet road
// with snow banks beside it, and snow falling over everything.
// There are no pictures to load: the trees are drawn by the program itself.
class SnowScenery : public Scenery
{
    public:
        SnowScenery(const Perspective& view, float screenWidth, float screenHeight);

        std::string name() const override { return "Snow"; }
        void update(float dt, float gameSpeed) override;
        void drawBackdrop(sf::RenderTarget& target, const RoadView& road) const override;
        void drawOverlay(sf::RenderTarget& target, const RoadView& road) const override;

        const sf::Texture* roadsideTexture() const override { return &m_treeTexture; }
        int roadsideCount() const override { return 14; }
        float roadsideScale() const override { return 0.5f; }   // the tree picture is drawn twice as big, for smooth edges

    private:
        struct Flake
        {
            float x, y;
            float speed;    // pixels per second
            float size;     // bigger flakes fall faster, which looks closer
            float phase;    // makes the sideways drift different for every flake
        };

        void buildFarTrees(const Perspective& view, float screenWidth);
        void buildTreeTexture();

        float m_screenWidth;
        float m_screenHeight;
        float m_time = 0.0f;
        std::mt19937 m_random{2024};
        std::vector<Flake> m_flakes;
        sf::VertexArray m_farWood{sf::PrimitiveType::Triangles};    // tiny bare trees on the horizon
        sf::VertexArray m_farSnow{sf::PrimitiveType::Triangles};
        sf::Texture m_treeTexture;                                  // the big snowy trees beside the road
};
