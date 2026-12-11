#pragma once

#include "hal/interfaces/i_speaker.hpp"

/// @brief Fake speaker for tests: counts what it is asked to play.
class MockSpeaker : public ISpeaker {
public:
    size_t samplesPlayed = 0;
    int stopCount = 0;

    bool init() override { return true; }
    void play(const int16_t*, size_t count) override { samplesPlayed += count; }
    void stop() override { stopCount++; }
};
