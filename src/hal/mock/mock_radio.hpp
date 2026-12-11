#pragma once

#include "hal/interfaces/i_radio.hpp"
#include <iostream>
#include <cstring>

class MockRadio : public IRadio {
public:
    uint8_t packet[32] = {0};
    bool packetWaiting = false;

    bool init() override { return true; }

    bool available() override { return packetWaiting; }

    void receive(uint8_t* data, size_t len) override {
        std::memcpy(data, packet, len < sizeof(packet) ? len : sizeof(packet));
        packetWaiting = false;
    }

    bool send(const uint8_t* data, size_t len) override {
        std::cout << "[MOCK RADIO] sending " << len << " bytes" << std::endl;
        return true;
    }

    /// For tests: pretends a packet was received.
    void simulateIncomingPacket(const char* message) {
        std::strncpy((char*)packet, message, sizeof(packet));
        packetWaiting = true;
    }
};
