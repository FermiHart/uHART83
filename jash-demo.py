#!/usr/bin/env python3
"""uHart83-jash · live auto-demo in a visible window.

Opens the PyBoy GUI (Game Boy Color, 4x) and drives the on-screen keyboard to
type a scripted sequence of shell commands, pausing between each so you can
watch the rainbow Unix terminal run them live. No stdin required — survives in
a background process.

F E R M I ∞ H A R T <contact@fermihart.com>
SPDX-License-Identifier: Unlicense
"""
import time
from pyboy import PyBoy

ROM = "/Users/admin/Documents/Code/uHart83-jash/uhart83-jash.gb"

KB = [
    ["ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ ._-"],
    ["0123456789", "+-*/<>=()@", ":;,.?!_  &"],
]
KB_ROWS = 3

def locate(ch):
    up = ch.upper()
    for layer in range(2):
        for r in range(KB_ROWS):
            c = KB[layer][r].find(up)
            if c != -1:
                return (layer, r, c)
    return None

class Driver:
    def __init__(self, pb):
        self.pb = pb; self.cx = 0; self.cy = 0; self.layer = 0
    def tap(self, b, hold=4, gap=4):
        self.pb.button_press(b)
        for _ in range(hold): self.pb.tick()
        self.pb.button_release(b)
        for _ in range(gap): self.pb.tick()
    def set_layer(self, layer):
        if self.layer != layer:
            self.tap("select"); self.layer = layer
    def move_to(self, r, c):
        while self.cy < r: self.tap("down");  self.cy += 1
        while self.cy > r: self.tap("up");    self.cy -= 1
        while self.cx < c: self.tap("right"); self.cx += 1
        while self.cx > c: self.tap("left");  self.cx -= 1
    def type_char(self, ch):
        loc = locate(ch)
        if loc is None: return
        layer, r, c = loc
        self.set_layer(layer); self.move_to(r, c); self.tap("a")
    def type_line(self, line):
        for ch in line: self.type_char(ch)
        self.tap("start")
        self.cx = 0; self.cy = 0; self.layer = 0

def idle(pb, frames):
    for _ in range(frames):
        pb.tick(); time.sleep(0.002)

def main():
    pb = PyBoy(ROM, window="SDL2", scale=4, cgb=True)
    drv = Driver(pb)
    idle(pb, 700)                       # boot splash + shell

    demo = ["help", "ls", "pwd", "whoami", "motd", "fortune", "uptime", "df", "date"]
    while True:                         # loop forever so the window stays up
        for cmd in demo:
            drv.type_line(cmd)
            idle(pb, 180)               # ~3s to read each result

if __name__ == "__main__":
    main()
