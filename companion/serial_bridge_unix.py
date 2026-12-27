#!/usr/bin/env python3
"""
Zero-dependency USB Serial bridge for macOS & Linux (uses Python stdlib termios only).
Emits the exact same JSON line protocol as companion/serial_bridge.ps1.
"""
import glob
import json
import os
import select
import sys
import termios
import threading
import time
from collections import deque

PORT_ARG = sys.argv[1] if len(sys.argv) > 1 else "AUTO"
BAUD = int(sys.argv[2]) if len(sys.argv) > 2 else 115200

tx_queue = deque()
tx_lock = threading.Lock()
stdin_closed = False


def emit(obj):
    sys.stdout.write(json.dumps(obj, ensure_ascii=False) + "\n")
    sys.stdout.flush()


def stdin_reader():
    global stdin_closed
    try:
        for line in sys.stdin:
            s = line.strip()
            if s:
                with tx_lock:
                    tx_queue.append(s)
    except Exception:
        pass
    stdin_closed = True


def find_esp_port(preferred):
    if preferred and preferred != "AUTO":
        return preferred if os.path.exists(preferred) else None
    patterns = [
        "/dev/cu.wchusbserial*",
        "/dev/cu.usbserial*",
        "/dev/cu.SLAB_USBtoUART*",
        "/dev/cu.usbmodem*",
        "/dev/ttyUSB*",
        "/dev/ttyACM*",
    ]
    for pat in patterns:
        matches = sorted(glob.glob(pat))
        if matches:
            return matches[0]
    return None


def configure_port(fd):
    attrs = termios.tcgetattr(fd)
    # Raw mode, 8N1, no flow control, no HUPCL reset on close
    attrs[0] = 0
    attrs[1] = 0
    attrs[2] = (attrs[2] & ~(termios.PARENB | termios.CSTOPB | termios.CSIZE | termios.HUPCL)) | termios.CS8 | termios.CREAD | termios.CLOCAL
    attrs[3] = 0
    baud_const = getattr(termios, f"B{BAUD}", termios.B115200)
    attrs[4] = baud_const
    attrs[5] = baud_const
    attrs[6][termios.VMIN] = 0
    attrs[6][termios.VTIME] = 0
    termios.tcsetattr(fd, termios.TCSANOW, attrs)


def run_port(port_path):
    fd = os.open(port_path, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    try:
        configure_port(fd)
        emit({"bridge": "connected", "port": port_path})
        rx_buf = ""
        while not stdin_closed:
            # Flush outgoing lines to ESP32
            while True:
                out_line = None
                with tx_lock:
                    if tx_queue:
                        out_line = tx_queue.popleft()
                if out_line is None:
                    break
                os.write(fd, (out_line + "\n").encode("utf-8"))

            r, _, _ = select.select([fd], [], [], 0.02)
            if r:
                chunk = os.read(fd, 1024)
                if not chunk:
                    raise OSError("Device disconnected")
                rx_buf += chunk.decode("utf-8", errors="ignore")
                while "\n" in rx_buf:
                    line, rx_buf = rx_buf.split("\n", 1)
                    line = line.strip()
                    if line:
                        emit({"bridge": "rx", "line": line})
    finally:
        try:
            os.close(fd)
        except Exception:
            pass


if __name__ == "__main__":
    t = threading.Thread(target=stdin_reader, daemon=True)
    t.start()

    while not stdin_closed:
        target = find_esp_port(PORT_ARG)
        if not target:
            time.sleep(1.5)
            continue
        try:
            run_port(target)
        except Exception:
            emit({"bridge": "disconnected", "port": target})
            time.sleep(1.5)
