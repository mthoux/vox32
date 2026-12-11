#include "state_rx.hpp"
#include "state_tx.hpp"
#include "state_idle.hpp"
#include "../controller.hpp"
#include <iostream>

void StateRx::enter(Controller& controller) {
    silence = 0;
    duration = 0;
    packets = 0;
    controller.getPanel().setRxLed(true);

    // Start with 64 ms of silence, so the sound has no gap when a packet is late
    static const int16_t quiet[1024] = {0};
    controller.getSpeaker().play(quiet, 1024);
}

void StateRx::update(Controller& controller, float dt) {
    duration += dt;

    if(controller.getPanel().isButtonPressed()) {
        controller.changeState(StateTx::getInstance());
        return;
    }

    IRadio& radio = controller.getRadio();

    if (radio.available()) {

        int16_t samples[16]; // one 32-byte packet
        radio.receive((uint8_t*)samples, sizeof(samples));
        controller.getSpeaker().play(samples, 16);
        silence = 0;
        packets++;

    } else {
        silence += dt;
        if (silence > 0.2f) controller.changeState(StateIdle::getInstance());
    }
}

void StateRx::exit(Controller& controller) {
    float talk = duration - silence; // without the silence at the end
    std::cout << "RX: " << packets << " packets in " << talk << " s ("
              << (talk > 0 ? packets / talk : 0) << "/s)" << std::endl;

    controller.getSpeaker().stop();
    controller.getPanel().setRxLed(false);
}