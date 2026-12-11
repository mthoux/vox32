#pragma once

#include "hal/interfaces/i_radio.hpp"
#include <cstring>

/// @brief Fake radio for tests: queue one packet with `deliver()`, read what was sent.
class MockRadio : public IRadio {
public:
    uint8_t packet[32] = {0};
    bool packetWaiting = false;
    size_t bytesSent = 0;

    bool init() override { return true; }
    bool available() override { return packetWaiting; }

    void receive(uint8_t* data, size_t len) override {
        std::memcpy(data, packet, len < sizeof(packet) ? len : sizeof(packet));
        packetWaiting = false;
    }

    bool send(const uint8_t*, size_t len) override {
        bytesSent += len;
        return true;
    }

    /// Pretends a 32-byte packet just arrived.
    void deliver() { packetWaiting = true; }
};
