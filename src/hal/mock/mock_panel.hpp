#pragma once

#include "hal/interfaces/i_panel.hpp"

/// @brief Fake panel for tests: press the button by setting `buttonPressed`, read the LEDs.
class MockPanel : public IPanel {
public:
    bool buttonPressed = false;
    bool rxLed = false;
    bool txLed = false;

    bool init() override { return true; }
    bool isButtonPressed() override { return buttonPressed; }
    void setRxLed(bool on) override { rxLed = on; }
    void setTxLed(bool on) override { txLed = on; }
};
