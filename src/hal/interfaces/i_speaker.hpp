#pragma once

#include "i_device.hpp"
#include <cstddef>
#include <cstdint>

/// @brief Speaker: 16-bit mono samples at 16 kHz.
class ISpeaker : public IDevice {
public:
    /// @brief Queues samples to be played.
    virtual void play(const int16_t* samples, size_t count) = 0;

    /// @brief Stops playing and drops what is queued.
    virtual void stop() = 0;
};
