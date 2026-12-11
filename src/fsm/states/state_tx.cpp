#include "state_tx.hpp"
#include "state_idle.hpp"
#include "../controller.hpp"

void StateTx::enter(Controller& controller) {
    controller.getPanel().setTxLed(true);
    controller.getMicro().start();
}

void StateTx::update(Controller& controller, float dt) {

    if(!controller.getPanel().isButtonPressed()) {
        controller.changeState(StateIdle::getInstance());
        return;
    }

    // 16 ms of sound, sent in 16 radio packets
    int16_t samples[256];
    size_t count = controller.getMicro().read(samples, 256);
    if (count > 0) controller.getRadio().send((uint8_t*)samples, count * sizeof(int16_t));
}

void StateTx::exit(Controller& controller) {
    // send_tail_tone(); // Short end beep
    controller.getMicro().stop();
    controller.getPanel().setTxLed(false);
}