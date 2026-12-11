#pragma once

#include "hal/interfaces/i_radio.hpp"
#include <SPI.h>
#include <RF24.h>

/// @brief NRF24L01 radio, on the SPI bus.
class Esp32Radio : public IRadio {
private:
    RF24 rf24;
    uint8_t sckPin, misoPin, mosiPin;
    bool ready = false; // false if the module did not answer: nothing is sent or received

public:
    Esp32Radio(uint8_t ce, uint8_t csn, uint8_t sck, uint8_t miso, uint8_t mosi)
        : rf24(ce, csn), sckPin(sck), misoPin(miso), mosiPin(mosi) {}

    bool init() override {
        SPI.begin(sckPin, misoPin, mosiPin);

        ready = rf24.begin();
        if (!ready) return false;

        rf24.setPALevel(RF24_PA_LOW);
        rf24.setAutoAck(false); // live audio: a late packet is useless, never resend
        rf24.setRetries(0, 0);
        // rf24.setChannel(2);           // 2402 MHz, below Wi-Fi channel 1
        // rf24.setDataRate(RF24_2MBPS); // packets spend half as long in the air

        // Both units use the same address, so each one hears the other
        const uint8_t address[6] = "00001";
        rf24.openWritingPipe(address);
        rf24.openReadingPipe(1, address);
        rf24.startListening();
        return true;
    }

    bool available() override {
        return ready && rf24.available();
    }

    void receive(uint8_t* data, size_t len) override { rf24.read(data, len); }

    /// Splits the data into 32-byte packets, then goes back to listening.
    bool send(const uint8_t* data, size_t len) override {
        if (!ready) return false;
        rf24.stopListening();
        bool success = true;
        for (size_t i = 0; i < len; i += 32) { // an NRF24 packet is 32 bytes max
            if (!rf24.write(data + i, min(len - i, (size_t)32))) success = false;
        }
        rf24.startListening();
        return success;
    }
};
