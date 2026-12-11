"""Lets PlatformIO upload on macOS.

macOS's built-in driver for the CP2102 USB chip rejects the standard command for
setting the serial speed ("termios.error: Invalid argument"). macOS has its own
command for it (IOSSIOSPEED), which works.

platformio.ini loads this file as an extra script: the upload then runs this file
instead of esptool. When run, it applies the fix, then starts esptool.
"""

if __name__ == "__main__":
    # Started by the upload: fix the speed command, then run esptool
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

    esptool = os.environ["ESPTOOL"]
    sys.path.insert(0, os.path.dirname(esptool))
    sys.argv[0] = esptool
    runpy.run_path(esptool, run_name="__main__")
else:
    # Loaded by PlatformIO (extra_scripts): upload through this file
    Import("env")
    env["ENV"]["ESPTOOL"] = env.subst("$UPLOADER")
    env.Replace(UPLOADER=env.subst("$PROJECT_DIR/tools/mac_upload.py"))
