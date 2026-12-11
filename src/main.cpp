#include <Arduino.h>
#include "pins.hpp"

// FSM & Core
#include "fsm/controller.hpp"
#include "fsm/states/state_idle.hpp"

// Hardware Abstraction Layer (ESP32)
#include "hal/esp32/esp32_panel.hpp"
#include "hal/esp32/esp32_radio.hpp"
#include "hal/esp32/esp32_micro.hpp"
#include "hal/esp32/esp32_speaker.hpp"

// 1. Instantiate HAL objects
Esp32Panel   espPanel(PIN_BTN, PIN_BLUE_LED, PIN_GREEN_LED);
Esp32Radio   espRadio(PIN_CE, PIN_SPI_CSN, PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI);
Esp32Micro   espMicro(PIN_I2S_SCK, PIN_WS, PIN_SD);
Esp32Speaker espSpeaker(PIN_BCLK, PIN_LRC, PIN_DIN);

// 2. Inject dependencies into Controller
Controller controller(espPanel, espRadio, espMicro, espSpeaker);

void setup() {
    Serial.setTxBufferSize(8192);
    Serial.begin(460800);
    delay(200);

    // Start the hardware: log only what fails
    if (!espPanel.init())   Serial.println("🔴 Panel init failed");
    if (!espRadio.init())   Serial.println("🔴 Radio init failed (NRF24 not answering?)");
    if (!espMicro.init())   Serial.println("🔴 Micro init failed");
    if (!espSpeaker.init()) Serial.println("🔴 Speaker init failed");

    // Startup visual confirmation flash
    espPanel.setRxLed(true);
    espPanel.setTxLed(true);
    delay(300);
    espPanel.setRxLed(false);
    espPanel.setTxLed(false);

    // Initialize FSM in IDLE state
    controller.init(StateIdle::getInstance());
}

void loop() {
    // Delta time calculation (dt)
    static uint32_t lastTimeMs = millis();
    uint32_t now = millis();

    float dt = (now - lastTimeMs) / 1000.0f;
    lastTimeMs = now;

    // Update FSM controller
    controller.update(dt);
}