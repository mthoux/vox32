"""PlatformIO script: upload through mac_serial.py."""
Import("env")

env["ENV"]["ESPTOOL"] = env.subst("$UPLOADER")
env.Replace(UPLOADER=env.subst("$PROJECT_DIR/tools/mac_serial.py"))
