#pragma once

/// @brief Base of every hardware interface.
class IDevice {
public:
    virtual ~IDevice() = default;

    /// @brief Starts the hardware. Returns false if it does not answer.
    virtual bool init() = 0;
};
