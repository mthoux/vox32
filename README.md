# 📻 Vox32 – ESP32 Digital Walkie-Talkie

[![CI](https://img.shields.io/github/actions/workflow/status/mthoux/vox32/ci.yml?branch=main&style=flat-square&logo=githubactions&logoColor=white&label=CI)](https://github.com/mthoux/vox32/actions/workflows/ci.yml)
![ESP32](https://img.shields.io/badge/ESP32-Arduino-E7352C?style=flat-square&logo=espressif&logoColor=white)
![PlatformIO](https://img.shields.io/badge/PlatformIO-F5822A?style=flat-square&logo=platformio&logoColor=white)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus&logoColor=white)

**Vox32** (*vox*, "voice" in Latin, + ESP32) is a hobby project: a digital walkie-talkie built around an ESP32.

Hold the button and speak: your voice is sent over the radio and played on the other unit.

<img src="docs/images/prototype.jpg" alt="Breadboard prototype of one unit" width="300">

*One unit, breadboard prototype. A PCB will come once everything works.*

## Status

- ✅ Microphone capture
- ✅ Speaker playback
- ✅ Voice sent from one unit to the other
- 🚧 Audio quality: the sound crackles ([investigation](docs/ARCHITECTURE.md#crackling))
- 🔜 Audio compression (ADPCM), PCB

## Hardware

Per unit:

| Part | Model |
|---|---|
| Controller | ESP32 DevKit |
| Radio | NRF24L01 + 3.3 V adapter |
| Microphone | INMP441 (I2S) |
| Amplifier | MAX98357A (I2S) |
| Speaker | 8 Ω, 1 W, 20 mm |
| Push-to-talk button | GPIO 21 ↔ GND |
| LEDs | blue = receiving, green = transmitting |

### Wiring

| Module | Pin | ESP32 |
|---|---|---|
| **INMP441** | VDD | 3V3 |
| | GND, L/R | GND |
| | SCK | 33 |
| | WS | 25 |
| | SD | 32 |
| **MAX98357A** | VIN | 3V3 |
| | GND | GND |
| | LRC | 26 |
| | BCLK | 27 |
| | DIN | 22 |
| **NRF24 adapter** | VCC | 5V |
| | GND | GND |
| | CE | 4 |
| | CSN | 5 |
| | SCK | 18 |
| | MOSI | 23 |
| | MISO | 19 |
| **Button** | | 21 |
| **Blue LED** | (with resistor) | 16 |
| **Green LED** | (with resistor) | 17 |

All pins are defined in [`include/pins.hpp`](include/pins.hpp).

## How it works

The firmware is a state machine with three states:

- **Idle**: waits for the button or a radio packet.
- **Tx** (button held): reads the microphone (16 kHz, 16-bit) and sends the audio in 32-byte radio packets.
- **Rx** (packets arriving): plays each packet on the speaker, and goes back to Idle after 0.2 s of silence.

The hardware is hidden behind interfaces, so the logic can also run on a computer with fake devices (mocks).

👉 Details in [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

```
src/
├── main.cpp           creates the devices and runs the state machine
├── fsm/               state machine (Idle, Tx, Rx)
└── hal/
    ├── interfaces/    what each device can do
    ├── esp32/         real hardware
    └── mock/          fake hardware, for tests on a computer
lib/adpcm/             audio compression (not used yet)
test/                  unit tests (state machine, ADPCM), run on a computer
tools/                 upload fix for macOS
```

## Build and upload

With [PlatformIO](https://platformio.org/):

```bash
pio run -t upload
```

Flash the same firmware on both units.

> **macOS:** the built-in CP2102 USB driver refuses the usual way of setting the serial speed. [`tools/mac_serial.py`](tools/mac_serial.py) works around it: automatically for the upload, and for the serial monitor with:
>
> ```bash
> ~/.platformio/penv/bin/python tools/mac_serial.py
> ```

## Tests

The state machine and the ADPCM codec are tested on the computer, with fake hardware ([Unity](https://github.com/ThrowTheSwitch/Unity) framework). No board needed:

```bash
pio test -e native
```
