#pragma once

#include <cstdint>

// Radio NRF24L01 (SPI)
constexpr uint8_t PIN_RADIO_CE   = 4;
constexpr uint8_t PIN_RADIO_CSN  = 5;
constexpr uint8_t PIN_SPI_SCK    = 18;
constexpr uint8_t PIN_SPI_MISO   = 19;
constexpr uint8_t PIN_SPI_MOSI   = 23;

// Microphone INMP441 (I2S)
constexpr uint8_t PIN_MIC_SCK    = 33;
constexpr uint8_t PIN_MIC_WS     = 25;
constexpr uint8_t PIN_MIC_SD     = 32;

// Amplifier MAX98357A (I2S)
constexpr uint8_t PIN_AMP_BCLK   = 27;
constexpr uint8_t PIN_AMP_LRC    = 26;
constexpr uint8_t PIN_AMP_DIN    = 22;

// Panel
constexpr uint8_t PIN_BUTTON     = 21;
constexpr uint8_t PIN_BLUE_LED   = 16; // RX
constexpr uint8_t PIN_GREEN_LED  = 17; // TX
