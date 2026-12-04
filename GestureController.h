#pragma once

#include <SFML/Network.hpp>
#include <SFML/System.hpp>

#include <string>

#include "InputController.h"

// GestureController IS-A InputController, just like KeyboardController.
// It does not read the camera itself. A small Python program (MediaPipe) finds
// the hand and sends the result to this computer on UDP port 5005, for example
//        "-0.350 1 0 2"   = steering -0.35, accelerate yes, brake no, 2 hands visible
// This class only listens for those messages. The Game never knows the difference.
class GestureController : public InputController
{
    public:
        explicit GestureController(unsigned short port = 5005);

        void update() override;              // reads all messages that arrived since last frame
        float getSteering() const override;
        bool isAccelerating() const override;
        bool isBraking() const override;
        std::string getStatus() const override;

    private:
        sf::UdpSocket m_socket;
        bool m_ready = false;                // false if the port could not be opened
        bool m_everReceived = false;
        int m_hands = 0;                     // how many hands the tracker sees
        bool m_braking = false;
        float m_steering = 0.0f;
        bool m_accelerating = false;
        sf::Clock m_sinceLastMessage;

        // if nothing arrives for this long, we assume the tracker or the hand is gone
        static constexpr float TIMEOUT_SECONDS = 0.5f;
};
