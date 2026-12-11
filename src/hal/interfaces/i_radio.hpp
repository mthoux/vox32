#pragma once

#include "i_device.hpp"
#include <cstddef>
#include <cstdint>

/// @brief Radio: sends and receives packets of bytes.
class IRadio : public IDevice {
public:
    /// @brief true if a received packet is waiting.
    virtual bool available() = 0;

    /// @brief Reads one received packet (`len` bytes).
    virtual void receive(uint8_t* data, size_t len) = 0;

    /// @brief Sends `len` bytes. Returns false if the sending failed.
    virtual bool send(const uint8_t* data, size_t len) = 0;
};
