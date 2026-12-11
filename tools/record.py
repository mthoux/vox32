#!/usr/bin/env python3
"""Record audio from the ESP32 mic (streamed live over serial) and save it as a WAV file.

Usage (PlatformIO's Python already has pyserial):
    ~/.platformio/penv/bin/python tools/record.py [output.wav] [--seconds 10] [--port /dev/cu.usbserial-0001]

Close the PlatformIO serial monitor first: only one program can use the port.
"""
import argparse
import array
import errno
import fcntl
import struct
import sys
import termios
import time
import wave

import serial

parser = argparse.ArgumentParser()
parser.add_argument("output", nargs="?", default="recording.wav")
parser.add_argument("--port", default="/dev/cu.usbserial-0001")
parser.add_argument("--seconds", type=int, default=5)
parser.add_argument("--baud", type=int, default=460800)
args = parser.parse_args()

# macOS's built-in CP2102 driver can reject tcsetattr() with EINVAL, whatever the
# settings. The port is already raw 8N1, so only the speed has to be set, and
# the macOS-specific IOSSIOSPEED call works for that.
IOSSIOSPEED = 0x80085402
_tcsetattr = termios.tcsetattr


def tcsetattr_or_speed(fd, when, attrs):
    try:
        _tcsetattr(fd, when, attrs)
    except termios.error as e:
        if sys.platform != "darwin" or e.args[0] != errno.EINVAL:
            raise
        fcntl.ioctl(fd, IOSSIOSPEED, struct.pack("Q", args.baud))


termios.tcsetattr = tcsetattr_or_speed

ser = serial.Serial()
ser.port = args.port
ser.baudrate = args.baud
ser.timeout = 1
ser.write_timeout = 2  # don't hang forever if the USB adapter is stuck
# Try not to reset the board when opening the port
ser.dtr = False
ser.rts = False
print(f"Connecting to {args.port} at {args.baud} baud...")
ser.open()
time.sleep(0.5)

# Ask for a recording; retry in case the board was rebooting
header = None
for attempt in range(5):
    ser.reset_input_buffer()
    try:
        ser.write(f"r{args.seconds}\n".encode())
    except serial.SerialTimeoutException:
        sys.exit("The USB serial adapter is not responding: unplug the ESP32, plug it back in, and retry.")
    deadline = time.time() + 3
    while time.time() < deadline:
        line = ser.readline().decode(errors="ignore").strip()
        if "RECORDING" in line:
            print(line[line.index("RECORDING"):], "-> speak now!")
        elif "ERROR" in line:
            sys.exit(f"ESP32 says: {line}")
        elif "START" in line:
            header = line[line.index("START"):]
            break
    if header:
        break
    time.sleep(1)

if not header:
    sys.exit("No answer from the ESP32. Is the monitor closed and the new firmware uploaded?")

_, rate, count = header.split()
rate, count = int(rate), int(count)
print("Recording...")

# Read the stream until the END marker (or timeout)
END = b"\nEND\n"
data = bytearray()
ser.timeout = 0.5
deadline = time.time() + count / rate + 10
while time.time() < deadline and not data.endswith(END):
    data += ser.read(4096)
ser.close()
if data.endswith(END):
    data = data[: -len(END)]


def parse_packets(buf, expected):
    """Packets are: A5 5A <n uint16 LE> <n int16 LE>.
    On corrupted/lost bytes, skip forward to the next valid packet and fill
    the gap with silence so the timing stays right. The total silence added
    is `expected` minus the samples actually received, split between gaps."""
    SYNC = b"\xA5\x5A"
    chunks = []  # list of array("h") or ("gap", bytes_skipped)
    i = 0
    skipped_from = None
    while i + 4 <= len(buf):
        if buf[i : i + 2] == SYNC:
            n = buf[i + 2] | (buf[i + 3] << 8)
            end = i + 4 + 2 * n
            # Valid if the size is sane and the next packet (or the end) follows
            if 0 < n <= 1024 and end <= len(buf) and (end == len(buf) or buf[end : end + 2] == SYNC):
                if skipped_from is not None:
                    chunks.append(("gap", i - skipped_from))
                    skipped_from = None
                chunk = array.array("h")
                chunk.frombytes(bytes(buf[i + 4 : end]))
                if sys.byteorder != "little":
                    chunk.byteswap()
                chunks.append(chunk)
                i = end
                continue
        if skipped_from is None:
            skipped_from = i
        i += 1
    if skipped_from is not None:
        chunks.append(("gap", len(buf) - skipped_from))

    gaps = [c[1] for c in chunks if isinstance(c, tuple)]
    received = sum(len(c) for c in chunks if not isinstance(c, tuple))
    missing = max(0, expected - received)
    total_gap = sum(gaps) or 1

    samples = array.array("h")
    for c in chunks:
        if isinstance(c, tuple):
            samples.extend([0] * round(missing * c[1] / total_gap))
        else:
            samples.extend(c)
    lost = len(samples) - received
    return samples, lost


samples, lost = parse_packets(data, count)
if not samples:
    sys.exit("No audio received.")
if lost:
    print(f"Warning: {lost} samples lost on the serial line ({lost / rate * 1000:.0f} ms), replaced by silence")
elif len(samples) < count:
    print(f"Warning: got {len(samples)} of {count} samples (stream cut short)")

# Remove the mic's DC offset and normalize the volume to 90% of full scale
mean = sum(samples) / len(samples)
centered = [s - mean for s in samples]
peak = max(abs(s) for s in centered) or 1
gain = 0.9 * 32767 / peak
out = array.array("h", (int(max(-32768, min(32767, s * gain))) for s in centered))
if sys.byteorder != "little":
    out.byteswap()

with wave.open(args.output, "wb") as wav:
    wav.setnchannels(1)
    wav.setsampwidth(2)
    wav.setframerate(rate)
    wav.writeframes(out.tobytes())

print(f"Saved {args.output} ({len(samples) / rate:.1f} s, gain x{gain:.1f})")
