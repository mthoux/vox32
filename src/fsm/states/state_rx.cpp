#include "state_rx.hpp"
#include "state_tx.hpp"
#include "state_idle.hpp"
#include "../controller.hpp"

void StateRx::enter(Controller& controller) {
    silence = 0;
    controller.getOutput().setRxLed(true);

    // Start with 64 ms of silence, so the sound has no gap when a packet is late
    static const int16_t quiet[1024] = {0};
    controller.getSpeaker().play(quiet, 1024);
}

void StateRx::update(Controller& controller, float dt) {

    if(controller.getInput().isButtonPressed()) {
        controller.changeState(StateTx::getInstance());
        return;
    }

    IRadio& radio = controller.getRadio();

    if (radio.available()) {

        int16_t samples[16]; // one 32-byte packet
        radio.receive((uint8_t*)samples, sizeof(samples));
        controller.getSpeaker().play(samples, 16);
        silence = 0;

    } else {
        silence += dt;
        if (silence > 0.2f) controller.changeState(StateIdle::getInstance());
    }
}

void StateRx::exit(Controller& controller) {
    controller.getSpeaker().stop();
    controller.getOutput().setRxLed(false);
}