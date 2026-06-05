#!/usr/bin/env python3
"""uHart83-jash · record demo to PNG frames for video encoding.

Drives the on-screen keyboard through a scripted command sequence and saves
every emulator frame as a numbered PNG. ffmpeg then encodes these to MP4.

F E R M I ∞ H A R T <contact@fermihart.com>
SPDX-License-Identifier: Unlicense
"""
import os
from pyboy import PyBoy

ROM = "/Users/admin/Documents/Code/uHart83-jash/uhart83-jash.gb"
OUT = "/tmp/jash-frames"
os.makedirs(OUT, exist_ok=True)
# clean old frames
for f in os.listdir(OUT):
    if f.endswith(".png"):
        os.remove(os.path.join(OUT, f))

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

class Recorder:
    def __init__(self, pb):
        self.pb = pb; self.cx = 0; self.cy = 0; self.layer = 0; self.n = 0
    def snap(self):
        self.pb.screen.image.save(f"{OUT}/f{self.n:05d}.png")
        self.n += 1
    def tick_rec(self, frames):
        for _ in range(frames):
            self.pb.tick(); self.snap()
    def tap(self, b, hold=3, gap=3):
        self.pb.button_press(b)
        for _ in range(hold): self.pb.tick(); self.snap()
        self.pb.button_release(b)
        for _ in range(gap): self.pb.tick(); self.snap()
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

def main():
    pb = PyBoy(ROM, window="null", cgb=True)
    rec = Recorder(pb)
    rec.tick_rec(260)                 # boot splash (record the jingle/title)

    demo = ["help", "ls", "motd", "fortune"]
    for cmd in demo:
        rec.type_line(cmd)
        rec.tick_rec(150)             # ~2.5s hold to read result
    pb.stop()
    print(f"frames={rec.n}")

if __name__ == "__main__":
    main()
