#pragma once

/// @brief The walkie-talkie's front panel: the push-to-talk button and the two LEDs.
class IPanel {
public:
    virtual ~IPanel() = default;

    /// @brief true while the push-to-talk button is held.
    virtual bool isButtonPressed() = 0;

    /// @brief Reception LED (blue).
    virtual void setRxLed(bool on) = 0;

    /// @brief Transmission LED (green).
    virtual void setTxLed(bool on) = 0;
};
