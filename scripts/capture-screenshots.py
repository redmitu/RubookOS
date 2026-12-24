#!/usr/bin/env python3
"""Capture authentic VGA screenshots of RubookOS using QEMU's screendump."""
import os
import socket
import subprocess
import sys
import time

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ISO = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "build", "rubookos-0.1.5.iso")
OUT = os.path.join(ROOT, "assets", "screenshots")
os.makedirs(OUT, exist_ok=True)

if not os.path.isfile(ISO):
    sys.exit(f"ISO not found: {ISO} (run 'make iso' first)")

s = socket.socket()
s.bind(("127.0.0.1", 0))
port = s.getsockname()[1]
s.close()

serial_log = os.path.join(OUT, ".capture-serial.log")
open(serial_log, "w").close()
proc = subprocess.Popen([
    "qemu-system-i386", "-m", "128M", "-cdrom", ISO,
    "-display", "none", "-serial", "file:" + serial_log,
    "-no-reboot", "-monitor", f"tcp:127.0.0.1:{port},server,nowait",
], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def mon(cmd):
    conn = socket.create_connection(("127.0.0.1", port), timeout=3)
    conn.settimeout(0.25)
    conn.sendall((cmd + "\n").encode())
    time.sleep(0.35)
    try:
        while conn.recv(8192):
            pass
    except socket.timeout:
        pass
    conn.close()


def screendump(name):
    ppm = os.path.join(OUT, ".capture-" + name + ".ppm")
    mon("screendump " + ppm)
    for _ in range(25):
        if os.path.isfile(ppm) and os.path.getsize(ppm) > 1000:
            break
        time.sleep(0.1)
    img = Image.open(ppm).convert("RGB")
    img = img.resize((img.width * 2, img.height * 2), Image.Resampling.NEAREST)
    img.save(os.path.join(OUT, name + ".png"), optimize=True)
    os.unlink(ppm)
    print("saved assets/screenshots/" + name + ".png", img.size)


def type_keys(keys):
    for key in keys:
        mon("sendkey " + key)


try:
    deadline = time.time() + 40
    while time.time() < deadline:
        if "rubook:/$" in open(serial_log, errors="replace").read():
            break
        time.sleep(0.2)
    time.sleep(0.3)
    screendump("boot")

    type_keys(list("help") + ["ret",
                              *list("version"), "ret",
                              *list("echo"), "spc", "shift-r", "u", "b", "y",
                              "spc", "a", "n", "d", "spc", "shift-b", "o",
                              "o", "k", "ret",
                              *list("beep"), "ret",
                              *list("uptime"), "ret"])
    screendump("shell")

    type_keys(list("tone") + ["spc", "6", "6", "0", "spc", "8", "0", "ret",
                              *list("play"), "ret"])
    screendump("tones")
finally:
    proc.terminate()
    try:
        proc.wait(timeout=5)
    except subprocess.TimeoutExpired:
        proc.kill()
    if os.path.exists(serial_log):
        os.unlink(serial_log)
