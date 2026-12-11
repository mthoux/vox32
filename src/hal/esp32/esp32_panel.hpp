#pragma once

#include "hal/interfaces/i_panel.hpp"
#include <Arduino.h>

/// @brief Push-to-talk button (to GND) and two LEDs, on GPIOs.
class Esp32Panel : public IPanel {
private:
    uint8_t buttonPin, rxLedPin, txLedPin;

public:
    Esp32Panel(uint8_t button, uint8_t rxLed, uint8_t txLed)
        : buttonPin(button), rxLedPin(rxLed), txLedPin(txLed) {}

    bool init() override {
        pinMode(buttonPin, INPUT_PULLUP); // the button connects the pin to GND
        pinMode(rxLedPin, OUTPUT);
        pinMode(txLedPin, OUTPUT);
        setRxLed(false);
        setTxLed(false);
        return true;
    }

    bool isButtonPressed() override { return digitalRead(buttonPin) == LOW; }

    void setRxLed(bool on) override { digitalWrite(rxLedPin, on ? HIGH : LOW); }

    void setTxLed(bool on) override { digitalWrite(txLedPin, on ? HIGH : LOW); }
};
