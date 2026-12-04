#pragma once

#include <SFML/Graphics.hpp>

#include <string>
#include <vector>

#include "Perspective.h"

// What a scenery needs to know about the road when it draws itself.
struct RoadView
{
    const Perspective& view;                    // converts flat road positions to the 3D-looking picture
    float width;                                // screen size
    float height;
    float scroll;                               // how far the ground has rolled (for lines that move)
    const std::vector<sf::Sprite>& dashes;      // the lane dashes (only their distance is used)
};

// Scenery is an ABSTRACT class: it says WHAT a scenery must be able to do, not HOW.
// NeonScenery and SnowScenery are children. The Game only talks to a Scenery pointer,
// so pressing C just switches which child object is used (polymorphism).
class Scenery
{
    public:
        virtual ~Scenery() = default;

        virtual std::string name() const = 0;

        // called every frame (snow falls, for example)
        virtual void update(float dt, float gameSpeed) { (void)dt; (void)gameSpeed; }

        // sky, far away things, ground, road and road markings
        virtual void drawBackdrop(sf::RenderTarget& target, const RoadView& road) const = 0;

        // drawn in front of everything else (falling snow)
        virtual void drawOverlay(sf::RenderTarget& target, const RoadView& road) const
        {
            (void)target; (void)road;
        }

        // objects beside the road (trees) and rocks
        virtual const sf::Texture* roadsideTexture() const { return nullptr; }
        virtual int roadsideCount() const { return 0; }
        virtual bool roadsideUpright() const { return true; }
        virtual float roadsideScale() const { return 1.0f; }
        virtual int rockCount() const { return 0; }
};
