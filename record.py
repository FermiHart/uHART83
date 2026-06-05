#!/usr/bin/env python3
"""uHART83-jash · record demo (40-col) to PNG frames.

Now that text40 uses dirty-row incremental refresh, the firmware no longer
stalls and SHORT button presses register cleanly — so simple open-loop driving
is reliable again. Records boot + a scripted command tour for ffmpeg.

F E R M I ∞ H A R T <contact@fermihart.com>
SPDX-License-Identifier: Unlicense
"""
import os
from pyboy import PyBoy

HERE = os.path.dirname(os.path.abspath(__file__))
ROM = os.path.join(HERE, "uhart83-jash.gb")
OUT = os.path.join(os.environ.get("TMPDIR", "/tmp"), "jash-frames")
os.makedirs(OUT, exist_ok=True)
for f in os.listdir(OUT):
    if f.endswith(".png"):
        os.remove(os.path.join(OUT, f))

KB = [["ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ ._-"],
      ["0123456789", "+-*/<>=()@", ":;,.?!_  &"]]

def loc(ch):
    u = ch.upper()
    for L in range(2):
        for r in range(3):
            c = KB[L][r].find(u)
            if c != -1:
                return (L, r, c)
    return None

class Rec:
    def __init__(self, pb):
        self.pb = pb; self.x = 0; self.y = 0; self.l = 0; self.n = 0; self.t = 0
    def snap(self):
        if self.t % 2 == 0:                 # ~30fps playback
            self.pb.screen.image.save(f"{OUT}/f{self.n:05d}.png")
            self.n += 1
        self.t += 1
    def idle(self, frames):
        for _ in range(frames):
            self.pb.tick(); self.snap()
    def tap(self, b, hold=4, gap=8):        # short press now reliable (dirty-row)
        self.pb.button_press(b)
        for _ in range(hold): self.pb.tick(); self.snap()
        self.pb.button_release(b)
        for _ in range(gap): self.pb.tick(); self.snap()
    def home(self):
        # reset cursor to (0,0): over-press left/up; firmware clamps at edges.
        for _ in range(9): self.tap("left")
        for _ in range(3): self.tap("up")
        self.idle(8)                         # let the grid settle after reset
        self.x = 0; self.y = 0
    def typ(self, ch, double_first=False):
        L, r, c = loc(ch)
        if self.l != L: self.tap("select"); self.l = L
        self.home()                          # absolute reset kills drift
        for _ in range(r): self.tap("down")
        for _ in range(c): self.tap("right")
        self.y = r; self.x = c
        self.tap("a")
    def line(self, s):
        # Generous settle so any pending scroll-refresh from the previous
        # command's output finishes before the fresh readline arms — otherwise
        # the first keypress lands while the firmware is mid-repaint and drops.
        self.idle(45)
        for ch in s: self.typ(ch)
        self.tap("start"); self.x = 0; self.y = 0; self.l = 0

def main():
    pb = PyBoy(ROM, window="null", cgb=True)
    rec = Rec(pb)
    rec.idle(260)                           # boot splash
    for cmd in ["help", "ls", "fortune", "date", "pwd", "whoami"]:
        rec.line(cmd)
        rec.idle(90)
    pb.stop()
    print(f"frames={rec.n}")

if __name__ == "__main__":
    main()
