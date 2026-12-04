#pragma once

#include <SFML/Graphics.hpp>

#include <cstdint>
#include <vector>

#include "Perspective.h"

// Small drawing helpers shared by all sceneries.
namespace sceneryutil
{
    // A four-corner shape that fades from one colour (top) to another (bottom)
    inline void drawBand(sf::RenderTarget& target,
                         sf::Vector2f topLeft, sf::Vector2f topRight,
                         sf::Vector2f bottomLeft, sf::Vector2f bottomRight,
                         sf::Color topColor, sf::Color bottomColor)
    {
        sf::VertexArray quad(sf::PrimitiveType::TriangleStrip, 4);
        quad[0] = sf::Vertex{topLeft, topColor};
        quad[1] = sf::Vertex{bottomLeft, bottomColor};
        quad[2] = sf::Vertex{topRight, topColor};
        quad[3] = sf::Vertex{bottomRight, bottomColor};
        target.draw(quad);
    }

    // adds a filled rectangle (two triangles) to a vertex array
    inline void addRect(sf::VertexArray& array, float x, float y, float w, float h, sf::Color color)
    {
        const sf::Vector2f a(x, y), b(x + w, y), c(x, y + h), d(x + w, y + h);
        array.append(sf::Vertex{a, color});
        array.append(sf::Vertex{b, color});
        array.append(sf::Vertex{c, color});
        array.append(sf::Vertex{b, color});
        array.append(sf::Vertex{d, color});
        array.append(sf::Vertex{c, color});
    }

    // colour between a and b (t = 0 gives a, t = 1 gives b)
    inline sf::Color mix(sf::Color a, sf::Color b, float t)
    {
        auto channel = [t](std::uint8_t from, std::uint8_t to)
        {
            return static_cast<std::uint8_t>(from + (to - from) * t);
        };
        return sf::Color(channel(a.r, b.r), channel(a.g, b.g), channel(a.b, b.b));
    }

    // A strip lying on the road that runs from the horizon to the bottom of the screen.
    // centerFlat = flat x of the middle of the strip, halfFlat = half its width (flat units).
    inline void drawRoadStrip(sf::RenderTarget& target, const Perspective& view, float screenHeight,
                              float centerFlat, float halfFlat, sf::Color topColor, sf::Color bottomColor)
    {
        const float scaleBottom = view.scaleAt(screenHeight);
        const float bottomX = view.centerX() + (centerFlat - Perspective::ROAD_CENTER) * scaleBottom;
        const float half = halfFlat * scaleBottom;
        const sf::Vector2f vanishingPoint(view.centerX(), view.horizonY());
        drawBand(target, vanishingPoint, vanishingPoint,
                 sf::Vector2f(bottomX - half, screenHeight), sf::Vector2f(bottomX + half, screenHeight),
                 topColor, bottomColor);
    }

    // The dashed lines between the three lanes. Each dash is a flat rectangle on the ground,
    // projected corner by corner: far dashes are short and narrow, near dashes long and wide.
    inline void drawLaneDashes(sf::RenderTarget& target, const Perspective& view,
                               const std::vector<sf::Sprite>& dashes, sf::Color color)
    {
        const float dashWidth = 8.0f;
        const float dashLength = 70.0f;
        for(const sf::Sprite& dash : dashes)
        {
            const float y = dash.getPosition().y;
            for(int line = 1; line < Perspective::LANES; line++)
            {
                const float x = Perspective::ROAD_LEFT + Perspective::LANE_WIDTH * line - dashWidth / 2.0f;
                const Projection topLeft = view.project(x, y);
                const Projection topRight = view.project(x + dashWidth, y);
                const Projection bottomLeft = view.project(x, y + dashLength);
                const Projection bottomRight = view.project(x + dashWidth, y + dashLength);
                if(!bottomRight.visible)
                {
                    continue;   // the whole dash is still beyond the horizon
                }
                sf::VertexArray quad(sf::PrimitiveType::TriangleStrip, 4);
                quad[0] = sf::Vertex{topLeft.position, color};
                quad[1] = sf::Vertex{bottomLeft.position, color};
                quad[2] = sf::Vertex{topRight.position, color};
                quad[3] = sf::Vertex{bottomRight.position, color};
                target.draw(quad);
            }
        }
    }
}
