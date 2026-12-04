#pragma once

#include "Assets.h"
#include "Scenery.h"
#include "Theme.h"

// The neon sunset: striped sun, city skyline, glowing road edges and a grid on the ground.
// Its colours come from assets/ui/theme.txt.
class NeonScenery : public Scenery
{
    public:
        // customSky: your own sky picture (assets/ui/sky.png) or nullptr
        NeonScenery(const Theme& theme, const Assets& assets, const Perspective& view,
                    float screenWidth, const sf::Sprite* customSky);

        std::string name() const override { return "Neon"; }
        void drawBackdrop(sf::RenderTarget& target, const RoadView& road) const override;

        const sf::Texture* roadsideTexture() const override;
        int roadsideCount() const override;
        bool roadsideUpright() const override;
        float roadsideScale() const override;
        int rockCount() const override;

    private:
        const Theme& m_theme;
        const Assets& m_assets;
        const sf::Sprite* m_customSky;

        // built once in the constructor
        sf::VertexArray m_stars{sf::PrimitiveType::Triangles};
        sf::VertexArray m_skyline{sf::PrimitiveType::Triangles};
        sf::VertexArray m_sun{sf::PrimitiveType::Triangles};

        static constexpr float GRID_SPACING = 150.0f;
};
