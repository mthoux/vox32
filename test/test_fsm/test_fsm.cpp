// State machine tests, on the computer, with fake hardware.
// Run with: pio test -e native

#include <unity.h>

#include "fsm/controller.hpp"
#include "fsm/states/state_idle.hpp"
#include "fsm/states/state_rx.hpp"
#include "fsm/states/state_tx.hpp"
#include "hal/mock/mock_micro.hpp"
#include "hal/mock/mock_panel.hpp"
#include "hal/mock/mock_radio.hpp"
#include "hal/mock/mock_speaker.hpp"

static constexpr float TICK = 0.001f; // 1 ms per loop

static MockPanel* panel;
static MockRadio* radio;
static MockMicro* micro;
static MockSpeaker* speaker;
static Controller* controller;

void setUp() {
    panel = new MockPanel();
    radio = new MockRadio();
    micro = new MockMicro();
    speaker = new MockSpeaker();
    controller = new Controller(*panel, *radio, *micro, *speaker);
    controller->init(StateIdle::getInstance());
}

void tearDown() {
    delete controller;
    delete speaker;
    delete micro;
    delete radio;
    delete panel;
}

static bool isIn(State& state) { return controller->getCurrentState() == &state; }

// --- Idle ---

void test_starts_idle_with_leds_off() {
    TEST_ASSERT_TRUE(isIn(StateIdle::getInstance()));
    TEST_ASSERT_FALSE(panel->rxLed);
    TEST_ASSERT_FALSE(panel->txLed);
}

void test_idle_stays_idle_without_events() {
    for (int i = 0; i < 100; i++) controller->update(TICK);
    TEST_ASSERT_TRUE(isIn(StateIdle::getInstance()));
}

void test_button_wins_over_incoming_packet() {
    panel->buttonPressed = true;
    radio->deliver();
    controller->update(TICK);
    TEST_ASSERT_TRUE(isIn(StateTx::getInstance()));
}

// --- Tx ---

void test_button_press_enters_tx() {
    panel->buttonPressed = true;
    controller->update(TICK);

    TEST_ASSERT_TRUE(isIn(StateTx::getInstance()));
    TEST_ASSERT_TRUE(panel->txLed);
    TEST_ASSERT_TRUE(micro->running);
}

void test_tx_sends_one_512_byte_block_per_loop() {
    panel->buttonPressed = true;
    controller->update(TICK); // Idle -> Tx
    controller->update(TICK);
    controller->update(TICK);

    TEST_ASSERT_EQUAL_UINT32(2 * 512, radio->bytesSent);
}

void test_button_release_goes_back_to_idle() {
    panel->buttonPressed = true;
    controller->update(TICK);
    panel->buttonPressed = false;
    controller->update(TICK);

    TEST_ASSERT_TRUE(isIn(StateIdle::getInstance()));
    TEST_ASSERT_FALSE(panel->txLed);
    TEST_ASSERT_FALSE(micro->running);
}

// --- Rx ---

void test_incoming_packet_enters_rx() {
    radio->deliver();
    controller->update(TICK);

    TEST_ASSERT_TRUE(isIn(StateRx::getInstance()));
    TEST_ASSERT_TRUE(panel->rxLed);
}

void test_rx_starts_with_64_ms_of_silence_then_plays_packets() {
    radio->deliver();
    controller->update(TICK); // Idle -> Rx: 1024 samples of silence
    TEST_ASSERT_EQUAL_UINT32(1024, speaker->samplesPlayed);

    controller->update(TICK); // plays the packet: 16 samples
    TEST_ASSERT_EQUAL_UINT32(1024 + 16, speaker->samplesPlayed);
}

void test_rx_keeps_listening_during_short_gaps() {
    radio->deliver();
    controller->update(TICK); // Idle -> Rx
    controller->update(TICK); // packet played

    for (int i = 0; i < 150; i++) controller->update(TICK); // 150 ms without packets
    TEST_ASSERT_TRUE(isIn(StateRx::getInstance()));
}

void test_rx_ends_after_200_ms_without_packets() {
    radio->deliver();
    controller->update(TICK); // Idle -> Rx
    controller->update(TICK); // packet played

    for (int i = 0; i < 250; i++) controller->update(TICK); // 250 ms without packets
    TEST_ASSERT_TRUE(isIn(StateIdle::getInstance()));
    TEST_ASSERT_FALSE(panel->rxLed);
    TEST_ASSERT_EQUAL_INT(1, speaker->stopCount);
}

void test_button_press_during_rx_switches_to_tx() {
    radio->deliver();
    controller->update(TICK); // Idle -> Rx
    panel->buttonPressed = true;
    controller->update(TICK);

    TEST_ASSERT_TRUE(isIn(StateTx::getInstance()));
    TEST_ASSERT_FALSE(panel->rxLed);
    TEST_ASSERT_TRUE(panel->txLed);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_starts_idle_with_leds_off);
    RUN_TEST(test_idle_stays_idle_without_events);
    RUN_TEST(test_button_wins_over_incoming_packet);
    RUN_TEST(test_button_press_enters_tx);
    RUN_TEST(test_tx_sends_one_512_byte_block_per_loop);
    RUN_TEST(test_button_release_goes_back_to_idle);
    RUN_TEST(test_incoming_packet_enters_rx);
    RUN_TEST(test_rx_starts_with_64_ms_of_silence_then_plays_packets);
    RUN_TEST(test_rx_keeps_listening_during_short_gaps);
    RUN_TEST(test_rx_ends_after_200_ms_without_packets);
    RUN_TEST(test_button_press_during_rx_switches_to_tx);
    return UNITY_END();
}
