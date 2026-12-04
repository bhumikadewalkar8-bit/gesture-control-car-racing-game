#include "GestureController.h"
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <optional>

GestureController::GestureController(unsigned short port)
{
    // Not blocking: update() must never wait, the game has to keep running at 60 FPS
    m_socket.setBlocking(false);

    // Only accept messages from this same computer (localhost)
    if(m_socket.bind(port, sf::IpAddress::LocalHost) == sf::Socket::Status::Done)
    {
        m_ready = true;
    }
    else
    {
        std::cerr << "GestureController: could not open UDP port " << port
                  << " (is another game.exe already running?)" << std::endl;
    }
}

void GestureController::update()
{
    if(!m_ready)
    {
        return;
    }

    char buffer[128];
    std::size_t received = 0;
    std::optional<sf::IpAddress> sender;
    unsigned short senderPort = 0;

    // Several messages can be waiting; we read them all and keep the newest values
    while(m_socket.receive(buffer, sizeof(buffer) - 1, received, sender, senderPort) == sf::Socket::Status::Done)
    {
        buffer[received] = '\0';

        float steering = 0.0f;
        int accelerate = 0;
        int brake = 0;
        int hands = 0;
        if(std::sscanf(buffer, "%f %d %d %d", &steering, &accelerate, &brake, &hands) == 4)
        {
            m_steering = std::clamp(steering, -1.0f, 1.0f);
            m_accelerating = (accelerate != 0);
            m_braking = (brake != 0);
            m_hands = hands;
            m_everReceived = true;
            m_sinceLastMessage.restart();
        }
    }

    // SAFETY RULE: no news for a while (tracker closed, camera stuck) -> go straight and slow down
    if(m_sinceLastMessage.getElapsedTime().asSeconds() > TIMEOUT_SECONDS)
    {
        m_steering = 0.0f;
        m_accelerating = false;
        m_braking = false;
        m_hands = 0;
    }

    // no hand in the picture -> same safe behaviour
    if(m_hands == 0)
    {
        m_steering = 0.0f;
        m_accelerating = false;
        m_braking = false;
    }
}

float GestureController::getSteering() const
{
    return m_steering;
}

bool GestureController::isAccelerating() const
{
    return m_accelerating;
}

bool GestureController::isBraking() const
{
    return m_braking;
}

std::string GestureController::getStatus() const
{
    if(!m_ready)
    {
        return "Hand control: port error";
    }
    if(!m_everReceived)
    {
        return "Hand control: waiting for the hand tracker...";
    }
    if(m_hands == 0)
    {
        return "Hand control: no hand found";
    }
    if(m_hands == 1)
    {
        return "Hand control: show BOTH hands to steer";
    }
    return "Hand control: tracking";
}
