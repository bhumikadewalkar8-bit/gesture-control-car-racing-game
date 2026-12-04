#pragma once

#include "InputController.h"

// Keyboard version of the controller: arrow keys steer, Space accelerates.
class KeyboardController : public InputController
{
    public:
        float getSteering() const override;
        bool isAccelerating() const override;
        bool isBraking() const override;
        std::string getStatus() const override;
};
