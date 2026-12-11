#pragma once

#include "i_device.hpp"
#include <cstddef>
#include <cstdint>

/// @brief Microphone: 16-bit mono samples at 16 kHz.
class IMicro : public IDevice {
public:
    /// @brief Starts capturing (button pressed).
    virtual void start() = 0;

    /// @brief Stops capturing (button released).
    virtual void stop() = 0;

    /// @brief Waits for up to `count` samples. Returns how many were read (0 if stopped).
    virtual size_t read(int16_t* samples, size_t count) = 0;
};
