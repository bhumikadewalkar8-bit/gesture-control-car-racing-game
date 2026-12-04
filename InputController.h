#pragma once

#include <string>

// InputController is an ABSTRACT class (an "interface").
// It says WHAT the game needs from the player, not HOW it is read.
//   - KeyboardController reads the keyboard (works today)
//   - GestureController will read the hand from the webcam (Stage 6)
// The Game only knows about InputController, so we can swap one for the
// other without changing the game code. This is polymorphism.
class InputController
{
    public:
        virtual ~InputController() = default;

        // Called once per frame. A webcam controller will read a new camera frame here.
        virtual void update() {}

        // -1.0 = steer fully left, 0.0 = straight, +1.0 = steer fully right
        virtual float getSteering() const = 0;

        // true while the player wants the car to speed up
        virtual bool isAccelerating() const = 0;

        // true while the player wants to brake hard (the default answer is no)
        virtual bool isBraking() const { return false; }

        // short text for the screen, e.g. "Keyboard" or "Hand control: tracking"
        virtual std::string getStatus() const = 0;
};
