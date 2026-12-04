#include "NeonScenery.h"

#include <algorithm>
#include <cmath>
#include <random>

#include "SceneryUtil.h"

using namespace sceneryutil;

// Builds the parts that never change: stars, city skyline and the striped sun.
// They are stored as vertex arrays, so drawing them each frame costs only three draw calls.
NeonScenery::NeonScenery(const Theme& theme, const Assets& assets, const Perspective& view,
                         float screenWidth, const sf::Sprite* customSky)
    : m_theme(theme), m_assets(assets), m_customSky(customSky)
{
    std::mt19937 random(12345);   // fixed seed: the skyline looks the same every time
    auto number = [&random](int from, int to)
    {
        return std::uniform_int_distribution<int>(from, to)(random);
    };

    const float horizon = view.horizonY();
    const float cx = view.centerX();

    // stars
    for(int i = 0; i < 80; i++)
    {
        const float size = (number(0, 2) == 0) ? 3.0f : 2.0f;
        addRect(m_stars, static_cast<float>(number(0, static_cast<int>(screenWidth))), static_cast<float>(number(4, 170)), size, size,
                sf::Color(255, 255, 255, static_cast<std::uint8_t>(number(120, 230))));
    }

    // city skyline: buildings on both sides, with a gap in the middle for the sun
    const sf::Color windowColors[3] = {sf::Color(0, 240, 255, 220), sf::Color(255, 47, 208, 220), sf::Color(255, 225, 77, 220)};
    auto addBuildings = [&](float xStart, float xEnd)
    {
        float x = xStart;
        while(x < xEnd)
        {
            const float width = static_cast<float>(number(38, 70));
            const float height = static_cast<float>(number(50, 150));
            addRect(m_skyline, x, horizon - height, width, height, m_theme.skyline);

            for(float wy = horizon - height + 8.0f; wy < horizon - 10.0f; wy += 16.0f)
            {
                for(float wx = x + 6.0f; wx < x + width - 8.0f; wx += 14.0f)
                {
                    if(number(0, 99) < 32)
                    {
                        addRect(m_skyline, wx, wy, 5.0f, 7.0f, windowColors[number(0, 2)]);
                    }
                }
            }
            x += width + static_cast<float>(number(2, 8));
        }
    };
    addBuildings(0.0f, cx - 230.0f);
    addBuildings(cx + 230.0f, screenWidth);

    // the sun: horizontal slices with a colour fade from top to bottom.
    // Some slices in the lower half are left out, which makes the retro stripes.
    const float radius = 70.0f;
    const float sunY = horizon - 50.0f;
    const int slices = 56;
    const float cuts[4][2] = {{6, 9}, {17, 21}, {28, 33}, {38, 44}};   // in units where the radius is 60

    for(int i = 0; i < slices; i++)
    {
        const float y0 = sunY - radius + 2.0f * radius * i / slices;
        const float y1 = sunY - radius + 2.0f * radius * (i + 1) / slices;

        const float relative = ((y0 + y1) / 2.0f - sunY) / radius * 60.0f;
        bool stripe = false;
        for(const auto& cut : cuts)
        {
            if(relative >= cut[0] && relative <= cut[1])
            {
                stripe = true;
            }
        }
        if(stripe)
        {
            continue;
        }

        const float w0 = std::sqrt(std::max(0.0f, radius * radius - (y0 - sunY) * (y0 - sunY)));
        const float w1 = std::sqrt(std::max(0.0f, radius * radius - (y1 - sunY) * (y1 - sunY)));
        const sf::Color c0 = mix(m_theme.sunTop, m_theme.sunBottom, (y0 - (sunY - radius)) / (2.0f * radius));
        const sf::Color c1 = mix(m_theme.sunTop, m_theme.sunBottom, (y1 - (sunY - radius)) / (2.0f * radius));

        m_sun.append(sf::Vertex{sf::Vector2f(cx - w0, y0), c0});
        m_sun.append(sf::Vertex{sf::Vector2f(cx + w0, y0), c0});
        m_sun.append(sf::Vertex{sf::Vector2f(cx - w1, y1), c1});
        m_sun.append(sf::Vertex{sf::Vector2f(cx + w0, y0), c0});
        m_sun.append(sf::Vertex{sf::Vector2f(cx + w1, y1), c1});
        m_sun.append(sf::Vertex{sf::Vector2f(cx - w1, y1), c1});
    }
}

void NeonScenery::drawBackdrop(sf::RenderTarget& target, const RoadView& road) const
{
    const Perspective& view = road.view;
    const float horizon = view.horizonY();
    const float cx = view.centerX();
    const float width = road.width;
    const float height = road.height;

    // sky: your own picture if you made one, otherwise the neon sunset
    if(m_customSky != nullptr)
    {
        target.draw(*m_customSky);
    }
    else
    {
        const float middle = horizon * 0.55f;
        drawBand(target, sf::Vector2f(0, 0), sf::Vector2f(width, 0),
                 sf::Vector2f(0, middle), sf::Vector2f(width, middle), m_theme.skyTop, m_theme.skyMiddle);
        drawBand(target, sf::Vector2f(0, middle), sf::Vector2f(width, middle),
                 sf::Vector2f(0, horizon), sf::Vector2f(width, horizon), m_theme.skyMiddle, m_theme.skyBottom);

        target.draw(m_stars);
        target.draw(m_sun);
        target.draw(m_skyline);
    }

    // ground
    drawBand(target, sf::Vector2f(0, horizon), sf::Vector2f(width, horizon),
             sf::Vector2f(0, height), sf::Vector2f(width, height), m_theme.grassFar, m_theme.grassNear);

    // glowing line on the horizon
    drawBand(target, sf::Vector2f(0, horizon - 1), sf::Vector2f(width, horizon - 1),
             sf::Vector2f(0, horizon + 2), sf::Vector2f(width, horizon + 2), m_theme.leftEdge, m_theme.leftEdge);

    const float scaleBottom = view.scaleAt(height);

    // grid on the ground: lines that run to the horizon, and lines that roll towards you
    sf::VertexArray grid(sf::PrimitiveType::Lines);
    sf::Color faint = m_theme.gridColor;
    faint.a = 0;                      // invisible at the horizon...
    sf::Color strong = m_theme.gridColor;
    strong.a = 120;                   // ...and clearer near the bottom
    for(float flatX = -1600.0f; flatX <= 2700.0f; flatX += 140.0f)
    {
        const float bottomX = cx + (flatX - Perspective::ROAD_CENTER) * scaleBottom;
        grid.append(sf::Vertex{sf::Vector2f(cx, horizon), faint});
        grid.append(sf::Vertex{sf::Vector2f(bottomX, height), strong});
    }
    for(float flatY = Perspective::FAR_Y + GRID_SPACING / 2.0f + road.scroll; flatY < Perspective::NEAR_Y + 100.0f; flatY += GRID_SPACING)
    {
        const float y = view.screenY(flatY);
        if(y <= horizon + 1.0f || y >= height)
        {
            continue;
        }
        grid.append(sf::Vertex{sf::Vector2f(0, y), strong});
        grid.append(sf::Vertex{sf::Vector2f(width, y), strong});
    }
    target.draw(grid);

    // asphalt
    drawRoadStrip(target, view, height, Perspective::ROAD_CENTER, Perspective::ROAD_HALF, m_theme.roadFar, m_theme.roadNear);

    // glowing road edges: a wide see-through strip under a bright thin strip looks like a glow
    sf::Color leftGlow = m_theme.leftEdge;
    leftGlow.a = 60;
    sf::Color rightGlow = m_theme.rightEdge;
    rightGlow.a = 60;
    drawRoadStrip(target, view, height, Perspective::ROAD_LEFT, 13.0f, leftGlow, leftGlow);
    drawRoadStrip(target, view, height, Perspective::ROAD_LEFT, 3.5f, m_theme.leftEdge, m_theme.leftEdge);
    drawRoadStrip(target, view, height, Perspective::ROAD_RIGHT, 13.0f, rightGlow, rightGlow);
    drawRoadStrip(target, view, height, Perspective::ROAD_RIGHT, 3.5f, m_theme.rightEdge, m_theme.rightEdge);

    drawLaneDashes(target, view, road.dashes, m_theme.stripe);
}

// Trees and rocks are optional here: the numbers come from theme.txt (0 = none)
const sf::Texture* NeonScenery::roadsideTexture() const
{
    return (m_theme.treeCount > 0) ? &m_assets.tree : nullptr;
}

int NeonScenery::roadsideCount() const
{
    return m_theme.treeCount;
}

bool NeonScenery::roadsideUpright() const
{
    return m_theme.treeUpright;
}

float NeonScenery::roadsideScale() const
{
    return m_theme.treeScale;
}

int NeonScenery::rockCount() const
{
    return m_theme.rockCount;
}
