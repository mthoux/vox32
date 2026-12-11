#pragma once

#include "hal/interfaces/i_micro.hpp"

/// @brief Fake microphone for tests: returns a ramp while running.
class MockMicro : public IMicro {
public:
    bool running = false;

    bool init() override { return true; }
    void start() override { running = true; }
    void stop() override { running = false; }

    size_t read(int16_t* samples, size_t count) override {
        if (!running) return 0;
        for (size_t i = 0; i < count; i++) samples[i] = (int16_t)i;
        return count;
    }
};
