#pragma once

#include "hal/interfaces/i_panel.hpp"
#include <Arduino.h>

class Esp32Panel : public IPanel {
private:
    uint8_t buttonPin, rxLedPin, txLedPin;

public:
    Esp32Panel(uint8_t button, uint8_t rxLed, uint8_t txLed)
        : buttonPin(button), rxLedPin(rxLed), txLedPin(txLed) {}

    void init() {
        pinMode(buttonPin, INPUT_PULLUP); // the button connects the pin to GND
        pinMode(rxLedPin, OUTPUT);
        pinMode(txLedPin, OUTPUT);
        setRxLed(false);
        setTxLed(false);
    }

    bool isButtonPressed() override { return digitalRead(buttonPin) == LOW; }

    void setRxLed(bool on) override { digitalWrite(rxLedPin, on ? HIGH : LOW); }

    void setTxLed(bool on) override { digitalWrite(txLedPin, on ? HIGH : LOW); }
};
