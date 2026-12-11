#include "state_tx.hpp"
#include "state_idle.hpp"
#include "../controller.hpp"
#include <vector>

// Speaker test: what was said is played back when the button is released
static std::vector<uint8_t> recording;
constexpr std::size_t MAX_RECORDING = 80000; // 2.5 s

void StateTx::enter(Controller& controller) {
    recording.clear();
    recording.reserve(MAX_RECORDING);

    controller.getOutput().setTxLed(true);
    controller.getMicro().start();
}

void StateTx::update(Controller& controller, float dt) {

    if(!controller.getInput().isButtonPressed()) {
        controller.changeState(StateIdle::getInstance());
        return;
    }

    // Read audio samples from the microphone
    constexpr std::size_t BUFFER_SIZE = 512;
    std::vector<uint8_t> buffer(BUFFER_SIZE);

    // Read actual recorded data from the microphone
    std::size_t bytesRead = controller.getMicro().read(buffer.data(), BUFFER_SIZE);

    if (recording.size() + bytesRead <= MAX_RECORDING) {
        recording.insert(recording.end(), buffer.begin(), buffer.begin() + bytesRead);
    }

    if (bytesRead > 0) {
        // Compress data via ADPCM
        // std::vector<uint8_t> buffer = compressAudio(buffer, bytesRead);

        // Send compressed data via the radio module
        controller.getRadio().send(buffer.data(), buffer.size());
    }
}

void StateTx::exit(Controller& controller) {
    // send_tail_tone(); // Short end beep
    controller.getMicro().stop();
    controller.getOutput().setTxLed(false);

    controller.getSpeaker().play((const int16_t*)recording.data(), recording.size() / 2);
}