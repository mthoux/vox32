#pragma once

#include "hal/interfaces/i_speaker.hpp"
#include <Arduino.h>
#include <driver/i2s.h>

/// @brief MAX98357A amplifier: plays 16-bit mono PCM at 16 kHz.
class Esp32Speaker : public ISpeaker {
private:
    static constexpr int VOLUME = 8; // the mic is quiet

    int bclkPin, lrcPin, dinPin;

public:
    Esp32Speaker(int bclk, int lrc, int din) : bclkPin(bclk), lrcPin(lrc), dinPin(din) {}

    bool init() override {
        i2s_config_t config = {};
        config.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
        config.sample_rate = 16000;
        config.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
        config.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
        config.communication_format = I2S_COMM_FORMAT_STAND_I2S;
        config.dma_buf_count = 8;
        config.dma_buf_len = 256;
        config.tx_desc_auto_clear = true; // silence when there is nothing to play

        i2s_pin_config_t pins = {I2S_PIN_NO_CHANGE, bclkPin, lrcPin, dinPin, I2S_PIN_NO_CHANGE};

        // I2S_NUM_0 is the microphone
        return i2s_driver_install(I2S_NUM_1, &config, 0, nullptr) == ESP_OK
            && i2s_set_pin(I2S_NUM_1, &pins) == ESP_OK;
    }

    /// Blocks until everything is played.
    bool play(const int16_t* samples, size_t count) override {
        for (size_t i = 0; i < count; i++) {
            int16_t s = constrain(samples[i] * VOLUME, -32768, 32767);
            int16_t stereo[2] = {s, s};
            size_t written;
            i2s_write(I2S_NUM_1, stereo, sizeof(stereo), &written, portMAX_DELAY);
        }
        return true;
    }

    void stop() override { i2s_zero_dma_buffer(I2S_NUM_1); }
    void setMute(bool mute) override {}
    bool isBusy() override { return false; }
};
