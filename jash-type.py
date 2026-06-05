#!/usr/bin/env python3
"""uHart83-jash · interactive typing bridge.

A Game Boy has only 8 buttons, so the firmware uses an on-screen keyboard
(D-pad to move a cursor, A to type). Fighting that with arrow keys by hand is
painful. This driver lets you type commands on your Mac keyboard in the
terminal; it then drives the GB on-screen keyboard automatically (navigate +
A for each glyph, START to run) while the PyBoy window shows it live.

Hardware-honest: it uses the real on-screen-keyboard input path, exactly what
a player would do on a physical Game Boy — just automated.

Usage:
    python3 jash-type.py            # interactive: type commands, Enter to run
    echo "ls" | python3 jash-type.py --once   # one-shot

Controls inside the terminal:
    <type a command> + Enter   -> driver types it on the GB and runs it
    :q  or  Ctrl-D             -> quit

F E R M I ∞ H A R T <contact@fermihart.com>
SPDX-License-Identifier: Unlicense
"""
import sys
import threading
import queue
import time
from pyboy import PyBoy

ROM = "/Users/admin/Documents/Code/uHart83-jash/uhart83-jash.gb"

# On-screen keyboard layout — must match src/tty.c KB[][][].
KB = [
    ["ABCDEFGHIJ",
     "KLMNOPQRST",
     "UVWXYZ ._-"],
    ["0123456789",
     "+-*/<>=()@",
     ":;,.?!_  &"],
]
KB_COLS = 10
KB_ROWS = 3

def locate(ch):
    """Return (layer, row, col) for a character, or None if not typeable."""
    up = ch.upper()
    for layer in range(2):
        for r in range(KB_ROWS):
            c = KB[layer][r].find(up)
            if c != -1:
                return (layer, r, c)
    return None

class Driver:
    def __init__(self, pyboy):
        self.pb = pyboy
        self.cx = 0
        self.cy = 0
        self.layer = 0

    def tap(self, button, hold=4, gap=4):
        """Press and release a GB button, ticking frames so the firmware's
        rising-edge joypad detection registers exactly one press."""
        self.pb.button_press(button)
        for _ in range(hold):
            self.pb.tick()
        self.pb.button_release(button)
        for _ in range(gap):
            self.pb.tick()

    def set_layer(self, layer):
        if self.layer != layer:
            self.tap("select")          # SELECT toggles letters<->digits
            self.layer = layer

    def move_to(self, r, c):
        while self.cy < r:
            self.tap("down"); self.cy += 1
        while self.cy > r:
            self.tap("up");   self.cy -= 1
        while self.cx < c:
            self.tap("right"); self.cx += 1
        while self.cx > c:
            self.tap("left");  self.cx -= 1

    def type_char(self, ch):
        loc = locate(ch)
        if loc is None:
            return False
        layer, r, c = loc
        self.set_layer(layer)
        self.move_to(r, c)
        self.tap("a")                   # A = type selected glyph
        return True

    def type_line(self, line):
        for ch in line:
            self.type_char(ch)
        self.tap("start")               # START = run the command
        # reset cursor model: firmware redraws grid fresh next readline
        self.cx = 0; self.cy = 0; self.layer = 0


def reader(q):
    """Background thread: read lines from stdin so the PyBoy loop never blocks."""
    try:
        for line in sys.stdin:
            q.put(line.rstrip("\n"))
    except Exception:
        pass
    q.put(None)   # EOF sentinel


def main():
    once = "--once" in sys.argv
    pb = PyBoy(ROM, window="SDL2", scale=4, cgb=True)
    drv = Driver(pb)

    # Let the boot splash + shell prompt settle.
    for _ in range(700):
        pb.tick()

    q = queue.Queue()
    t = threading.Thread(target=reader, args=(q,), daemon=True)
    t.start()

    sys.stderr.write("\njash ready. Type a command on your Mac keyboard, Enter to run. :q to quit.\njash> ")
    sys.stderr.flush()

    running = True
    while running:
        # Drain any typed command.
        try:
            line = q.get_nowait()
            if line is None or line.strip() == ":q":
                running = False
            else:
                drv.type_line(line)
                sys.stderr.write("jash> ")
                sys.stderr.flush()
            if once:
                # give the GB time to render the result, then stop
                for _ in range(120):
                    pb.tick()
                running = False
        except queue.Empty:
            pass
        # Keep the emulator live and responsive.
        pb.tick()
        time.sleep(0.001)

    pb.stop()


if __name__ == "__main__":
    main()
