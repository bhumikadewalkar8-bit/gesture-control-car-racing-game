#include "SnowScenery.h"

#include <algorithm>
#include <cmath>
#include <iostream>

#include "SceneryUtil.h"

using namespace sceneryutil;

namespace
{
    // One branch: a thin four-corner shape from point a to point b, thick at a and thinner at b.
    void addBranch(sf::VertexArray& array, sf::Vector2f a, sf::Vector2f b, float widthA, float widthB, sf::Color color)
    {
        const sf::Vector2f direction = b - a;
        const float length = std::hypot(direction.x, direction.y);
        if(length < 0.01f)
        {
            return;
        }
        const sf::Vector2f side(-direction.y / length, direction.x / length);   // sideways direction
        const sf::Vector2f a1 = a + side * (widthA / 2.0f);
        const sf::Vector2f a2 = a - side * (widthA / 2.0f);
        const sf::Vector2f b1 = b + side * (widthB / 2.0f);
        const sf::Vector2f b2 = b - side * (widthB / 2.0f);
        array.append(sf::Vertex{a1, color});
        array.append(sf::Vertex{a2, color});
        array.append(sf::Vertex{b1, color});
        array.append(sf::Vertex{a2, color});
        array.append(sf::Vertex{b2, color});
        array.append(sf::Vertex{b1, color});
    }

    // Grows a bare tree: a branch, and at its end two or three smaller branches, and so on.
    // (A function that calls itself is called "recursion".)
    // angle is measured from straight up, in radians: positive = leaning right.
    void growTree(sf::VertexArray& wood, sf::VertexArray& snow, std::mt19937& random,
                  sf::Vector2f base, float angle, float length, float width, int depth,
                  sf::Color woodColor, sf::Color snowColor)
    {
        const sf::Vector2f tip(base.x + std::sin(angle) * length, base.y - std::cos(angle) * length);
        addBranch(wood, base, tip, width, width * 0.72f, woodColor);

        // snow lies on top of the branch: a thinner, white strip shifted a little upwards
        const sf::Vector2f lift(0.0f, -width * 0.28f);
        addBranch(snow, base + lift, tip + lift, width * 0.95f, width * 0.7f, snowColor);

        if(depth <= 0)
        {
            return;
        }

        std::uniform_real_distribution<float> spread(0.32f, 0.72f);
        std::uniform_real_distribution<float> shrink(0.64f, 0.80f);
        std::uniform_real_distribution<float> jitter(-0.12f, 0.12f);
        const bool three = (depth > 1) && (random() % 3 != 0);

        const float firstSpread = spread(random);
        const float secondSpread = spread(random);
        auto child = [&](float childAngle)
        {
            // never let a branch point downwards
            childAngle = std::clamp(childAngle, -1.35f, 1.35f);
            growTree(wood, snow, random, tip, childAngle, length * shrink(random), width * 0.64f, depth - 1, woodColor, snowColor);
        };
        child(angle - firstSpread);
        child(angle + secondSpread);
        if(three)
        {
            child(angle + jitter(random));
        }
    }
}

SnowScenery::SnowScenery(const Perspective& view, float screenWidth, float screenHeight)
    : m_screenWidth(screenWidth), m_screenHeight(screenHeight)
{
    buildFarTrees(view, screenWidth);
    buildTreeTexture();

    // falling snow
    std::uniform_real_distribution<float> across(0.0f, screenWidth);
    std::uniform_real_distribution<float> down(0.0f, screenHeight);
    std::uniform_real_distribution<float> sizes(1.6f, 4.2f);
    std::uniform_real_distribution<float> phases(0.0f, 6.28f);
    for(int i = 0; i < 170; i++)
    {
        Flake flake;
        flake.x = across(m_random);
        flake.y = down(m_random);
        flake.size = sizes(m_random);
        flake.speed = 40.0f + flake.size * 22.0f;
        flake.phase = phases(m_random);
        m_flakes.push_back(flake);
    }
}

// Small bare trees standing on the horizon, far away in the fog.
void SnowScenery::buildFarTrees(const Perspective& view, float screenWidth)
{
    std::uniform_int_distribution<int> lengths(16, 40);
    std::uniform_real_distribution<float> lean(-0.12f, 0.12f);
    std::uniform_real_distribution<float> offset(-10.0f, 10.0f);

    const int count = 34;
    for(int i = 0; i < count; i++)
    {
        const float x = screenWidth * i / (count - 1) + offset(m_random);
        growTree(m_farWood, m_farSnow, m_random, sf::Vector2f(x, view.horizonY() + 3.0f), lean(m_random),
                 static_cast<float>(lengths(m_random)), 3.0f, 4, sf::Color(150, 158, 172), sf::Color(250, 251, 253));
    }
}

// Draws ONE big bare tree covered in snow into a picture. All trees beside the road
// use this picture. It is made at double size and drawn at half size, so the edges look smooth.
void SnowScenery::buildTreeTexture()
{
    const unsigned int pictureWidth = 400;
    const unsigned int pictureHeight = 600;
    const sf::Vector2f base(pictureWidth / 2.0f, pictureHeight - 18.0f);

    sf::VertexArray wood(sf::PrimitiveType::Triangles);
    sf::VertexArray snow(sf::PrimitiveType::Triangles);
    std::mt19937 random(4242);
    growTree(wood, snow, random, base, 0.04f, 150.0f, 28.0f, 6, sf::Color(112, 104, 112), sf::Color(251, 252, 254));

    sf::RenderTexture canvas(sf::Vector2u(pictureWidth, pictureHeight));
    canvas.clear(sf::Color::Transparent);

    // a mound of snow around the foot of the tree
    sf::CircleShape mound(60.0f, 48);
    mound.setOrigin(sf::Vector2f(60.0f, 60.0f));
    mound.setScale(sf::Vector2f(1.7f, 0.3f));
    mound.setPosition(sf::Vector2f(base.x, base.y + 6.0f));
    mound.setFillColor(sf::Color(246, 249, 253));
    canvas.draw(mound);

    canvas.draw(wood);
    canvas.draw(snow);
    canvas.display();

    m_treeTexture = canvas.getTexture();
    m_treeTexture.setSmooth(true);
}

void SnowScenery::update(float dt, float gameSpeed)
{
    m_time += dt;
    const float fall = 1.0f + gameSpeed / 900.0f;   // the snow seems to fall faster when you drive faster

    std::uniform_real_distribution<float> across(0.0f, m_screenWidth);
    for(Flake& flake : m_flakes)
    {
        flake.y += flake.speed * fall * dt;
        flake.x += std::sin(m_time * 0.8f + flake.phase) * 16.0f * dt;

        if(flake.y > m_screenHeight)
        {
            flake.y = -flake.size - static_cast<float>(m_random() % 40);
            flake.x = across(m_random);
        }
    }
}

void SnowScenery::drawBackdrop(sf::RenderTarget& target, const RoadView& road) const
{
    const Perspective& view = road.view;
    const float horizon = view.horizonY();
    const float width = road.width;
    const float height = road.height;

    const sf::Color fog(236, 239, 243);

    // grey winter sky, almost white near the horizon
    drawBand(target, sf::Vector2f(0, 0), sf::Vector2f(width, 0),
             sf::Vector2f(0, horizon), sf::Vector2f(width, horizon), sf::Color(172, 183, 198), fog);

    // tiny bare trees far away, then fog in front of them so they look pale
    target.draw(m_farWood);
    target.draw(m_farSnow);
    sf::Color fogClear = fog;
    fogClear.a = 0;
    sf::Color fogThick = fog;
    fogThick.a = 235;
    drawBand(target, sf::Vector2f(0, horizon - 90), sf::Vector2f(width, horizon - 90),
             sf::Vector2f(0, horizon + 4), sf::Vector2f(width, horizon + 4), fogClear, fogThick);

    // snow-covered ground
    drawBand(target, sf::Vector2f(0, horizon), sf::Vector2f(width, horizon),
             sf::Vector2f(0, height), sf::Vector2f(width, height), fog, sf::Color(212, 220, 232));

    // soft drifts: faint lines that roll towards you with the road
    sf::VertexArray drifts(sf::PrimitiveType::Lines);
    for(float flatY = Perspective::FAR_Y + 75.0f + road.scroll; flatY < Perspective::NEAR_Y + 100.0f; flatY += 150.0f)
    {
        const float y = view.screenY(flatY);
        if(y <= horizon + 1.0f || y >= height)
        {
            continue;
        }
        const float depth = (y - horizon) / (height - horizon);
        const sf::Color line(176, 188, 206, static_cast<std::uint8_t>(30 + 70 * depth));
        drifts.append(sf::Vertex{sf::Vector2f(0, y), line});
        drifts.append(sf::Vertex{sf::Vector2f(width, y), line});
    }
    target.draw(drifts);

    // dark wet asphalt with a soft shine in the middle
    drawRoadStrip(target, view, height, Perspective::ROAD_CENTER, Perspective::ROAD_HALF,
                  sf::Color(98, 105, 116), sf::Color(42, 46, 55));
    drawRoadStrip(target, view, height, Perspective::ROAD_CENTER, Perspective::LANE_WIDTH * 0.4f,
                  sf::Color(255, 255, 255, 0), sf::Color(255, 255, 255, 30));

    // snow banks along both edges, with a thin grey line where the snow meets the road
    for(const float edge : {Perspective::ROAD_LEFT, Perspective::ROAD_RIGHT})
    {
        const float side = (edge < Perspective::ROAD_CENTER) ? -1.0f : 1.0f;
        drawRoadStrip(target, view, height, edge + side * 24.0f, 26.0f, sf::Color(246, 248, 252), sf::Color(255, 255, 255));
        drawRoadStrip(target, view, height, edge + side * 2.0f, 2.5f, sf::Color(170, 180, 196), sf::Color(150, 160, 178));
    }

    // yellow lane lines, like the line in the photo
    drawLaneDashes(target, view, road.dashes, sf::Color(242, 198, 40));
}

void SnowScenery::drawOverlay(sf::RenderTarget& target, const RoadView& road) const
{
    (void)road;
    sf::VertexArray flakes(sf::PrimitiveType::Triangles);
    for(const Flake& flake : m_flakes)
    {
        addRect(flakes, flake.x, flake.y, flake.size, flake.size, sf::Color(228, 236, 247, 235));
    }
    target.draw(flakes);
}
