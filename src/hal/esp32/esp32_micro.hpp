#pragma once

#include "hal/interfaces/i_micro.hpp"
#include <Arduino.h>
#include <driver/i2s.h>

/// @brief INMP441 microphone: 16-bit mono PCM at 16 kHz.
class Esp32Micro : public IMicro {
private:
    int sckPin, wsPin, sdPin;
    bool running = false;
    int32_t raw[512];

public:
    Esp32Micro(int sck, int ws, int sd) : sckPin(sck), wsPin(ws), sdPin(sd) {}

    void init() {
        i2s_config_t config = {};
        config.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX);
        config.sample_rate = 32000;
        config.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
        config.channel_format = I2S_CHANNEL_FMT_ONLY_RIGHT; // L/R on GND, but the ESP32 swaps left and right
        config.communication_format = I2S_COMM_FORMAT_STAND_I2S;
        config.dma_buf_count = 8;
        config.dma_buf_len = 256;

        i2s_pin_config_t pins = {I2S_PIN_NO_CHANGE, sckPin, wsPin, I2S_PIN_NO_CHANGE, sdPin};

        i2s_driver_install(I2S_NUM_0, &config, 0, nullptr);
        i2s_set_pin(I2S_NUM_0, &pins);
    }

    bool start() override { return running = true; }

    void stop() override {
        running = false;
        Serial.flush();
    }

    bool available() override { return running; }

    /// Reads 256 samples (512 bytes), and copies them to the PC (see tools/listen.py).
    size_t read(uint8_t* buffer, size_t maxLen) override {
        if (!running || maxLen < 512) return 0;

        size_t got;
        i2s_read(I2S_NUM_0, raw, sizeof(raw), &got, portMAX_DELAY);

        int16_t* samples = (int16_t*)buffer;
        for (int i = 0; i < 256; i++) samples[i] = raw[2 * i] >> 16; // 1 sample out of 2: 32 -> 16 kHz

        Serial.write("\xA5\x5A");
        Serial.write(buffer, 512);
        return 512;
    }
};
