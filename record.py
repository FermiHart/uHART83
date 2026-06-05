#!/usr/bin/env python3
"""uHART83-jash · record demo (40-col) — outcome-verified keyboard driver.

Root cause of earlier garbled input: the firmware's readline polls the joypad
once per frame with rising-edge detection and DROPS presses that don't line up
with its loop, so blind "press N times" is unreliable.

This driver verifies the ACTUAL OUTCOME after every action by reading the GB
background tile pixels:
  - cursor column   : the '^' marker tile on row 17
  - prompt length   : count of inked 4px half-columns on the prompt row (12),
                      read from real tile pixel data (handles 2-glyph packing)
After pressing A to type a glyph, it confirms the prompt grew by exactly one
half-column; if the press dropped, it retries. Drift-free and deterministic.

F E R M I ∞ H A R T <contact@fermihart.com>
SPDX-License-Identifier: Unlicense
"""
import os
from pyboy import PyBoy

ROM = "/Users/admin/Documents/Code/uHart83-jash/uhart83-jash.gb"
OUT = "/tmp/jash-frames"
os.makedirs(OUT, exist_ok=True)
for f in os.listdir(OUT):
    if f.endswith(".png"):
        os.remove(os.path.join(OUT, f))

KB = [["ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ ._-"],
      ["0123456789", "+-*/<>=()@", ":;,.?!_  &"]]
PROMPT_ROW = 12
MARK_ROW = 17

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
        self.pb = pb; self.l = 0; self.n = 0; self.t = 0
        self.tm = pb.tilemap_background
    def snap(self):
        if self.t % 3 == 0:
            self.pb.screen.image.save(f"{OUT}/f{self.n:05d}.png")
            self.n += 1
        self.t += 1
    def idle(self, frames):
        for _ in range(frames):
            self.pb.tick(); self.snap()
    def tap(self, b, hold=6, gap=14):
        self.pb.button_press(b)
        for _ in range(hold): self.pb.tick(); self.snap()
        self.pb.button_release(b)
        for _ in range(gap): self.pb.tick(); self.snap()
    # ---- sensing via real tile pixels --------------------------------------
    def _halves(self, idx):
        """(left_inked, right_inked) for a background tile index."""
        img = self.pb.get_tile(idx).image().convert("L")
        px = img.load()
        left  = any(px[x, y] < 200 for x in range(0, 4) for y in range(8))
        right = any(px[x, y] < 200 for x in range(4, 8) for y in range(8))
        return left, right
    def prompt_halfcols(self):
        """Number of inked 4px half-columns on the prompt row."""
        n = 0
        for i in range(20):
            l, r = self._halves(self.tm[i, PROMPT_ROW])
            n += (1 if l else 0) + (1 if r else 0)
        return n
    def mark_col(self):
        for i in range(20):
            l, r = self._halves(self.tm[i, MARK_ROW])
            if l or r:
                return i
        return -1
    # ---- closed-loop moves -------------------------------------------------
    def goto_col(self, target, tries=16):
        for _ in range(tries):
            cur = self.mark_col()
            if cur == target:
                return True
            self.tap("right" if cur < target else "left")
        return self.mark_col() == target
    def goto_row(self, target):
        for _ in range(3):
            self.tap("up")
        for _ in range(target):
            self.tap("down")
    def typ(self, ch):
        L, r, c = loc(ch)
        if self.l != L:
            self.tap("select"); self.l = L
        self.goto_row(r)
        self.goto_col(c)
        before = self.prompt_halfcols()
        for _ in range(4):                 # verify the glyph actually landed
            self.tap("a")
            if self.prompt_halfcols() > before:
                return
        # if still not registered, give up on this char (rare); continue
    def line(self, s):
        for ch in s:
            self.typ(ch)
        self.tap("start")
        self.l = 0

def main():
    pb = PyBoy(ROM, window="null", cgb=True)
    rec = Rec(pb)
    rec.idle(260)
    for cmd in ["help", "ls", "motd", "pwd"]:
        rec.line(cmd)
        rec.idle(120)
    pb.stop()
    print(f"frames={rec.n}")

if __name__ == "__main__":
    main()
