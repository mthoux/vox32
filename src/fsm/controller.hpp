#pragma once

#include <cstdint>

#include "hal/interfaces/i_panel.hpp"
#include "hal/interfaces/i_radio.hpp"
#include "hal/interfaces/i_micro.hpp"
#include "hal/interfaces/i_speaker.hpp"

#include "state.hpp"
#include "pins.hpp"

class Controller {
private:
    State* currentState = nullptr;
    float time_elapsed = 0;

    IPanel& panel;
    IRadio& radio;
    IMicro& micro;
    ISpeaker& speaker;

public:
    Controller(IPanel& panelDevice, IRadio& radioDevice, IMicro& microDevice, ISpeaker& speakerDevice) : 
        panel(panelDevice), radio(radioDevice), micro(microDevice), speaker(speakerDevice) {}

    /**
     * @brief Initialize the controller with the starting state (e.g., StateIdle)
     */
    void init(State& initialState);

    /**
     * @brief To be called in a loop within main (while(true))
     */
    void update(float dt);

    /**
     * @brief Perform the transition to a new state
     */
    void changeState(State& newState);

    /**
     * @brief Get the current state (useful for debugging/logs)
     */
    State* getCurrentState() const { return currentState; }

    IPanel&   getPanel()  { return panel;  }
    IRadio&   getRadio()  { return radio;  }
    IMicro&   getMicro()  { return micro;  }
    ISpeaker& getSpeaker() { return speaker; }
};