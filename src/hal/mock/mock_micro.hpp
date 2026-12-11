#pragma once

#include "hal/interfaces/i_micro.hpp"
#include <iostream>

class MockMicro : public IMicro {
private:
    bool running = false;
    int16_t counter = 0;

public:
    bool init() override { return true; }

    void start() override {
        running = true;
        std::cout << "[MOCK MICRO] started" << std::endl;
    }

    void stop() override {
        running = false;
        std::cout << "[MOCK MICRO] stopped" << std::endl;
    }

    /// Fills the buffer with a ramp, as fake sound.
    size_t read(int16_t* samples, size_t count) override {
        if (!running) return 0;
        for (size_t i = 0; i < count; i++) samples[i] = counter++;
        return count;
    }
};
