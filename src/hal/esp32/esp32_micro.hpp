#pragma once

#include "hal/interfaces/i_micro.hpp"
#include <Arduino.h>
#include <driver/i2s.h>

/// @brief INMP441 I2S microphone, on I2S_NUM_0.
class Esp32Micro : public IMicro {
private:
    static constexpr size_t MAX_SAMPLES = 256;

    uint8_t sckPin, wsPin, sdPin;
    bool running = false;
    int32_t raw[MAX_SAMPLES * 2];

public:
    Esp32Micro(uint8_t sck, uint8_t ws, uint8_t sd) : sckPin(sck), wsPin(ws), sdPin(sd) {}

    bool init() override {
        i2s_config_t config = {};
        config.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX);
        config.sample_rate = 32000;
        config.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
        config.channel_format = I2S_CHANNEL_FMT_ONLY_RIGHT; // L/R on GND, but the ESP32 swaps left and right
        config.communication_format = I2S_COMM_FORMAT_STAND_I2S;
        config.dma_buf_count = 8;
        config.dma_buf_len = 256;

        i2s_pin_config_t pins = {I2S_PIN_NO_CHANGE, sckPin, wsPin, I2S_PIN_NO_CHANGE, sdPin};

        return i2s_driver_install(I2S_NUM_0, &config, 0, nullptr) == ESP_OK
            && i2s_set_pin(I2S_NUM_0, &pins) == ESP_OK;
    }

    void start() override { running = true; }

    void stop() override { running = false; }

    size_t read(int16_t* samples, size_t count) override {
        if (!running) return 0;
        count = min(count, MAX_SAMPLES);

        size_t got;
        i2s_read(I2S_NUM_0, raw, count * 2 * sizeof(int32_t), &got, portMAX_DELAY);

        // 1 sample out of 2: 32 -> 16 kHz, and 32 -> 16 bits
        for (size_t i = 0; i < count; i++) samples[i] = raw[2 * i] >> 16;
        return count;
    }
};
