#pragma once

#include "hal/interfaces/i_panel.hpp"
#include <iostream>

class MockPanel : public IPanel {
public:
    bool buttonState = false; // set it in tests to "press" the button
    bool rxLedState = false;
    bool txLedState = false;

    bool init() override { return true; }

    bool isButtonPressed() override { return buttonState; }

    void setRxLed(bool on) override {
        if (rxLedState != on) std::cout << "[MOCK PANEL] RX LED (blue): " << (on ? "ON" : "OFF") << std::endl;
        rxLedState = on;
    }

    void setTxLed(bool on) override {
        if (txLedState != on) std::cout << "[MOCK PANEL] TX LED (green): " << (on ? "ON" : "OFF") << std::endl;
        txLedState = on;
    }
};
