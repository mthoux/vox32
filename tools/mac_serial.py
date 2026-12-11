"""macOS's CP2102 driver refuses the usual way of setting the port speed.
Import this module to set it another way. Run it to start esptool with the fix."""
import fcntl
import os
import runpy
import struct
import sys
import termios

original = termios.tcsetattr


def tcsetattr(fd, when, attrs):
    try:
        original(fd, when, attrs)
    except termios.error:
        if attrs[5] != termios.B38400:  # pyserial's placeholder: it sets the real speed itself
            fcntl.ioctl(fd, 0x80085402, struct.pack("Q", attrs[5]))  # IOSSIOSPEED


termios.tcsetattr = tcsetattr

if __name__ == "__main__":
    esptool = os.environ["ESPTOOL"]
    sys.path.insert(0, os.path.dirname(esptool))
    runpy.run_path(esptool, run_name="__main__")
