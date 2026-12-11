#pragma once

#include "../state.hpp"

class StateRx : public State {
public:
    static StateRx& getInstance() {
        static StateRx instance;
        return instance;
    }

    const char* getName() const override { return "Rx"; }

    void enter(Controller& controller) override;
    void update(Controller& controller, float dt) override;
    void exit(Controller& controller) override;

private:
    StateRx() = default;

    float silence = 0;  // seconds since the last packet
    float duration = 0; // seconds since entering RX
    int packets = 0;    // packets received, to measure losses (1000/s expected)
};