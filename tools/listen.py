"""Saves a WAV in recordings/ each time the button is held. Ctrl+C to quit."""
import array
import os
import time
import wave

import mac_serial  # before serial
import serial

os.makedirs("recordings", exist_ok=True)
ser = serial.Serial("/dev/cu.usbserial-0001", 460800, timeout=0.5)
print("Hold the button and speak. Ctrl+C to quit.")

data = b""
while True:
    chunk = ser.read(ser.in_waiting or 1)
    data += chunk
    if chunk:
        continue

    # Nothing for 0.5 s: the button was released
    # (a few bytes may be missing from a block, and the last one is mixed with a log)
    blocks = [b[: min(len(b), 512) // 2 * 2] for b in data.split(b"\xA5\x5A")[1:-1]]
    data = b""
    if not blocks:
        continue

    samples = array.array("h", b"".join(blocks))
    mean = sum(samples) / len(samples)
    gain = 30000 / max(1, max(abs(s - mean) for s in samples))
    samples = array.array("h", (int((s - mean) * gain) for s in samples))

    path = time.strftime("recordings/%Y%m%d_%H%M%S.wav")
    with wave.open(path, "wb") as wav:
        wav.setparams((1, 2, 16000, 0, "NONE", ""))
        wav.writeframes(samples.tobytes())
    print("Saved", path)
