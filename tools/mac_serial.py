"""Lets PlatformIO upload and monitor on macOS.

macOS's built-in driver for the CP2102 USB chip rejects the standard command for
setting the serial speed ("termios.error: Invalid argument"). macOS has its own
command for it (IOSSIOSPEED), which works.

- Upload: platformio.ini loads this file as an extra script, so the upload runs
  this file instead of esptool. It applies the fix, then starts esptool.
- Monitor: run `~/.platformio/penv/bin/python tools/mac_serial.py`. It applies the
  fix, then starts `pio device monitor`.
"""

if __name__ == "__main__":
    # Fix the speed command, then run esptool (upload) or the monitor
    # (imports stay here: PlatformIO shares this file's names with its own build script)
    import fcntl
    import os
    import runpy
    import struct
    import sys
    import termios

    standard = termios.tcsetattr

    def tcsetattr(fd, when, attrs):
        try:
            standard(fd, when, attrs)
        except termios.error:
            if attrs[5] != termios.B38400:  # pyserial's placeholder: it sets the real speed itself
                fcntl.ioctl(fd, 0x80085402, struct.pack("Q", attrs[5]))  # IOSSIOSPEED

    termios.tcsetattr = tcsetattr

    if "ESPTOOL" in os.environ:  # started by the upload
        esptool = os.environ["ESPTOOL"]
        sys.path.insert(0, os.path.dirname(esptool))
        sys.argv[0] = esptool
        runpy.run_path(esptool, run_name="__main__")
    else:  # started by hand
        from platformio.__main__ import main
        sys.argv = ["pio", "device", "monitor"] + sys.argv[1:]
        sys.exit(main())
else:
    # Loaded by PlatformIO (extra_scripts): upload through this file
    Import("env")
    env["ENV"]["ESPTOOL"] = env.subst("$UPLOADER")
    env.Replace(UPLOADER=env.subst("$PROJECT_DIR/tools/mac_serial.py"))
