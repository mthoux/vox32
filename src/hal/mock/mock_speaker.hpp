#pragma once

#include "hal/interfaces/i_speaker.hpp"
#include <iostream>

class MockSpeaker : public ISpeaker {
public:
    size_t totalSamplesPlayed = 0; // check it in tests

    bool init() override { return true; }

    void play(const int16_t* samples, size_t count) override {
        totalSamplesPlayed += count;
        std::cout << "[MOCK SPEAKER] playing " << count << " samples" << std::endl;
    }

    void stop() override { std::cout << "[MOCK SPEAKER] stopped" << std::endl; }
};
