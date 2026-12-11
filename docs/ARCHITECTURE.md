# Architecture

How the Vox32 firmware works, from power-on to the sound coming out of the other unit.

For the hardware and the wiring, see the [README](../README.md).

## Overview

Both units run **the same firmware**. Each one can talk or listen, but not both at once: like a real walkie-talkie, people take turns.

```
 Unit A (button held)                          Unit B
 ┌────────────────────────┐   2.4 GHz radio   ┌────────────────────────┐
 │ Mic → ESP32 → NRF24    │ ────────────────▶ │ NRF24 → ESP32 → Amp    │ → Speaker
 └────────────────────────┘                   └────────────────────────┘
```

## Startup: `main.cpp`

Before `setup()`, each device is created as an object, then handed to the `Controller`:

```cpp
Esp32Micro   espMicro(PIN_I2S_SCK, PIN_WS, PIN_SD);
Esp32Speaker espSpeaker(PIN_BCLK, PIN_LRC, PIN_DIN);
...
Controller controller(espPanel, espRadio, espMicro, espSpeaker);
```

The `Controller` only knows the devices through their interfaces (`IPanel`, `IMicro`, `IRadio`...): it does not know they are ESP32 hardware. This is dependency injection (see [Hardware abstraction](#hardware-abstraction-hal)).

`setup()` runs once:

1. Opens the serial port (debug messages).
2. Flashes both LEDs: "I'm starting".
3. Starts the radio. If it does not answer, `setReady(false)` disables it so it never blocks.
4. Starts the microphone and the speaker.
5. Puts the state machine in **Idle**.

`loop()` runs forever: it computes the time since the last loop (`dt`) and calls `controller.update(dt)`.

## The state machine

At any time, the unit is in **exactly one state**. On every loop, the controller calls the active state's `update()`.

```
                 button pressed
       ┌─────────────────────────────▶ ┌──────┐
       │                               │  TX  │ green LED
    ┌──────┐ ◀──────────────────────── └──────┘
    │ IDLE │      button released          ▲
    └──────┘                               │ button pressed
       │  radio packet received            │
       └─────────────────────────────▶ ┌──────┐
         ◀──────────────────────────── │  RX  │ blue LED
           0.2 s without packets       └──────┘
```

Each state has three functions:

| Function | Called | Used to |
|---|---|---|
| `enter()` | once, when entering | turn on an LED, start the mic... |
| `update()` | in a loop, while active | do the work, decide when to change state |
| `exit()` | once, when leaving | clean up: stop, turn off |

`Controller::changeState()` calls the old state's `exit()`, then the new state's `enter()`.

Each state is a singleton (`getInstance()`): only one instance exists.

The code is in [`src/fsm/`](../src/fsm).

## Talking: the TX state

[`state_tx.cpp`](../src/fsm/states/state_tx.cpp)

**`enter()`** turns on the green LED and calls `micro.start()`.

**`update()`**, on every loop:

### 1. Read the microphone

[`Esp32Micro::read()`](../src/hal/esp32/esp32_micro.hpp)

The INMP441 talks **I2S**, a protocol made for audio. The ESP32 has a dedicated I2S peripheral that receives the sound **in the background** (DMA) into 8 small buffers, even while the program does something else.

`read()` takes 512 samples captured at 32 kHz, then:

- keeps **one sample out of two**: 32 kHz → **16 kHz**, enough for a voice;
- converts each sample from 32 to **16 bits** (`>> 16`).

Result: **256 samples = 512 bytes = 16 ms of sound**. `i2s_read()` waits until those 16 ms are captured: this sets the pace of the TX loop.

> The mic's L/R pin is on GND (left channel), but the ESP32 driver swaps left and right: that is why the code reads `I2S_CHANNEL_FMT_ONLY_RIGHT`.

### 2. Send it over the radio

[`Esp32Radio::send()`](../src/hal/esp32/esp32_radio.hpp)

An NRF24 packet holds **32 bytes at most**, so the 512 bytes are split into **16 packets**, sent one after the other: **1000 packets per second**.

The radio runs **without acknowledgement** (`setAutoAck(false)`): packets are sent and never checked. A lost packet is lost. This is on purpose: in live audio, a packet that arrives late is useless.

Both units use the same radio address (`"00001"`), so each one hears what the other sends.

**`exit()`**, when the button is released: stops the mic, turns off the green LED.

## Listening: the RX state

[`state_rx.cpp`](../src/fsm/states/state_rx.cpp)

In **Idle**, the unit keeps asking the radio "did you receive something?". As soon as a packet arrives, it switches to **RX**.

**`enter()`** turns on the blue LED and sends **64 ms of silence** to the speaker. This gives the playback a head start: if a packet arrives a little late, the speaker still has something to play instead of a gap.

**`update()`**, on every loop:

- **A packet is there:** read its 32 bytes (16 samples) and give them to the speaker.
- **Nothing is there:** count the time. After **0.2 s without packets**, the other person has stopped talking: back to Idle.

### The speaker

[`Esp32Speaker`](../src/hal/esp32/esp32_speaker.hpp)

It uses the ESP32's **second I2S peripheral** (the first one is the mic). `play()`:

- multiplies the sound by **8** (`VOLUME`), because the mic is quiet;
- sends the same sample to the left and right channels;
- lets the I2S peripheral play it in the background, at exactly 16 000 samples per second.

**`exit()`** clears the speaker and turns off the blue LED.

## Hardware abstraction (HAL)

[`src/hal/`](../src/hal)

| Folder | Content |
|---|---|
| `interfaces/` | **what** a device can do. An `IMicro` can `start()`, `stop()` and `read()`; the `IPanel` is the button and the two LEDs. |
| `esp32/` | **how** the real hardware does it. |
| `mock/` | **fake** devices, that print what they would do. |

The state machine only sees the interfaces. So it can run **on a computer** with the fake devices, to test the logic without a board: that is the `native` environment in `platformio.ini`.

## Numbers

| | |
|---|---|
| Sample rate | 16 kHz, 16-bit, mono |
| Audio data | 32 KB/s |
| Audio block | 256 samples = 512 bytes = 16 ms |
| Radio packet | 32 bytes = 16 samples = 1 ms of sound |
| Radio packets | 1000 per second |
| Playback head start | 64 ms |
| End of reception | 0.2 s without packets |

## Known limits

- **Crackling.** 1000 packets per second with no retransmission: each lost packet makes a small click, and the receiver joins the pieces without knowing one is missing.
- **No compression.** Raw sound is 32 KB/s. With ADPCM ([`lib/adpcm`](../lib/adpcm)) it would be 4 times fewer packets, so fewer losses.
- **One address.** If both people press at the same time, they jam each other.
- **Logs.** `std::cout` in the controller writes to the serial port on every state change. It is slow (around a millisecond) and can be enough to miss a packet when entering RX.
