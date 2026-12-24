#!/usr/bin/env python3
"""Interactive QEMU test: sends keystrokes to the RubookOS shell and checks output."""
import os
import pty
import signal
import socket
import subprocess
import sys
import tempfile
import time

ISO = sys.argv[1] if len(sys.argv) > 1 else "build/rubookos-0.2.0.iso"
QEMU = os.environ.get("QEMU_SYSTEM_X86_64", "qemu-system-x86_64")

if not os.path.isfile(ISO):
    sys.exit(f"ISO not found: {ISO} (run 'make iso' first)")

serial_fd, serial_log = tempfile.mkstemp(prefix="rubookos-serial-")
os.close(serial_fd)

s = socket.socket()
s.bind(("127.0.0.1", 0))
monitor_port = s.getsockname()[1]
s.close()

pid, tty_fd = pty.fork()
if pid == 0:
    os.environ["TERM"] = "xterm"
    os.execvp(QEMU, [
        QEMU, "-m", "128M", "-cdrom", ISO,
        "-display", "curses",
        "-serial", "file:" + serial_log,
        "-no-reboot", "-monitor", f"tcp:127.0.0.1:{monitor_port},server,nowait",
    ])


def read_serial():
    try:
        with open(serial_log, "r", errors="replace") as f:
            return f.read()
    except OSError:
        return ""


def die(message):
    print("FAIL:", message)
    print("--- serial log ---")
    print(read_serial())
    sys.exit(1)


def monitor_cmd(sock, cmd):
    sock.sendall((cmd + "\n").encode())
    time.sleep(0.15)
    try:
        while sock.recv(8192):
            pass
    except socket.timeout:
        pass


exited = False
try:
    # Wait until the shell prompt is up (after the boot chime finishes).
    deadline = time.time() + 40
    while time.time() < deadline:
        log = read_serial()
        if "RubookOS kernel initialization complete" in log and "rubook:/$" in log:
            break
        time.sleep(0.2)
    else:
        die("kernel did not reach the shell prompt")

    mon = None
    for _ in range(40):
        try:
            mon = socket.create_connection(("127.0.0.1", monitor_port), timeout=2)
            break
        except OSError:
            time.sleep(0.1)
    if mon is None:
        die("could not connect to QEMU monitor")
    mon.settimeout(0.15)

    sequence = (list("help") + ["ret",
                                *list("version"), "ret",
                                *list("echo"), "spc", "shift-r", "u", "b", "y",
                                "spc", "a", "n", "d", "spc", "shift-b", "o",
                                "o", "k", "ret",
                                *list("beep"), "ret",
                                *list("tone"), "spc", "6", "6", "0", "spc",
                                "8", "0", "ret",
                                *list("uptime"), "ret",
                                *list("shutdown"), "ret"])
    for key in sequence:
        monitor_cmd(mon, "sendkey " + key)

    exited = False
    deadline = time.time() + 14
    expected = [
        "shell> help", "Commands:", "play a tone: tone <hz> <ms>",
        "shell> version", "RubookOS 0.2.0",
        "shell> echo Ruby and Book", "Ruby and Book",
        "shell> beep", "shell> tone 660 80",
        "shell> uptime", "uptime: ", "seconds (100 Hz PIT)",
        "shell> shutdown", "Shutdown requested.",
    ]
    while time.time() < deadline:
        log = read_serial()
        if not exited:
            try:
                reaped, _ = os.waitpid(pid, os.WNOHANG)
                if reaped:
                    exited = True
            except ChildProcessError:
                exited = True
        if all(line in log for line in expected) and (
            "It is now safe to power off" in log or exited
        ):
            break
        time.sleep(0.2)
    else:
        die("shell commands did not produce expected output")

    if "Triple fault" in log or "KERNEL EXCEPTION" in log:
        die("kernel reported an exception during shell test")

    print("PASS: keyboard input, shell commands, and shutdown work.")
finally:
    if not exited:
        try:
            os.kill(pid, signal.SIGKILL)
        except ProcessLookupError:
            pass
        try:
            os.waitpid(pid, 0)
        except ChildProcessError:
            pass
    os.close(tty_fd)
    if os.path.exists(serial_log):
        os.unlink(serial_log)
