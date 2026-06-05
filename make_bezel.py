#!/usr/bin/env python3
"""Generate a Game Boy Color bezel PNG with a transparent LCD cutout.

The video is composited INTO the LCD window by ffmpeg. This draws a stylised
GBC body (teal/purple translucent plastic vibe), screen bezel, d-pad, A/B
buttons, start/select, and speaker grille — all with Pillow primitives so it
needs no external assets.

LCD cutout geometry is printed so the compositor knows where to place video.

F E R M I ∞ H A R T <contact@fermihart.com>
SPDX-License-Identifier: Unlicense
"""
from PIL import Image, ImageDraw
import json
import os

# Canvas — portrait, room for body around a 640x576 screen.
W, H = 900, 1500
img = Image.new("RGBA", (W, H), (0, 0, 0, 0))
d = ImageDraw.Draw(img)

def rr(box, r, fill, outline=None, width=0):
    d.rounded_rectangle(box, radius=r, fill=fill, outline=outline, width=width)

# ── Body shell (Game Boy Color berry/teal) ─────────────────────────────────
BODY = (88, 196, 192, 255)         # teal
BODY_D = (60, 150, 148, 255)       # shade
rr([30, 30, W-30, H-30], 70, BODY, outline=BODY_D, width=6)
# bottom curve accent (GBC has a rounded bottom-right)
rr([30, H-360, W-30, H-30], 150, BODY)

# ── Screen bezel (dark grey, GBC style) ────────────────────────────────────
BEZEL = (45, 45, 52, 255)
bz = [70, 120, W-70, 820]
rr(bz, 36, BEZEL)
# little branding line above screen
d.text((W//2 - 120, 140), "GAME BOY  COLOR", fill=(180, 180, 190, 255))

# ── LCD cutout (transparent so video shows through) ────────────────────────
# 640x576 (4:3.6) centered in the bezel viewport.
lcd_w, lcd_h = 640, 576
lcd_x = (W - lcd_w) // 2
lcd_y = 200
# punch transparency
for yy in range(lcd_y, lcd_y + lcd_h):
    for xx in range(lcd_x, lcd_x + lcd_w):
        img.putpixel((xx, yy), (0, 0, 0, 0))
# thin inner screen border
d.rectangle([lcd_x-4, lcd_y-4, lcd_x+lcd_w+4, lcd_y+lcd_h+4],
            outline=(20, 20, 24, 255), width=4)

# "POWER" led + label near bezel
d.ellipse([100, 470, 120, 490], fill=(255, 60, 60, 255))
d.text((96, 495), "POWER", fill=(150, 150, 160, 255))

# ── Logo under screen ──────────────────────────────────────────────────────
d.text((W//2 - 130, 860), "uHart83-jash", fill=(40, 40, 60, 255))

# ── D-pad (left) ───────────────────────────────────────────────────────────
DARK = (40, 40, 48, 255)
dp_cx, dp_cy, arm = 230, 1080, 46
rr([dp_cx-arm, dp_cy-arm*3//2, dp_cx+arm, dp_cy+arm*3//2], 14, DARK)  # vertical
rr([dp_cx-arm*3//2, dp_cy-arm, dp_cx+arm*3//2, dp_cy+arm], 14, DARK)  # horizontal

# ── A / B buttons (right, diagonal like real GB) ───────────────────────────
BTN = (140, 30, 90, 255)           # magenta buttons
d.ellipse([640, 1110, 720, 1190], fill=BTN)   # B
d.text((672, 1195), "B", fill=(40,40,60,255))
d.ellipse([740, 1050, 820, 1130], fill=BTN)   # A
d.text((772, 1135), "A", fill=(40,40,60,255))

# ── Start / Select (center, slanted pills) ─────────────────────────────────
PILL = (70, 70, 80, 255)
rr([360, 1280, 470, 1306], 13, PILL)
d.text((375, 1312), "SELECT", fill=(60,60,75,255))
rr([500, 1280, 610, 1306], 13, PILL)
d.text((525, 1312), "START", fill=(60,60,75,255))

# ── Speaker grille (bottom-right dots) ─────────────────────────────────────
for i in range(6):
    for j in range(4):
        x = 640 + i*26
        y = 1360 + j*26
        d.ellipse([x, y, x+12, y+12], fill=(55,150,148,255))

img.save(os.path.join(os.path.dirname(os.path.abspath(__file__)), "assets", "gbc-bezel.png"))

geom = {"canvas": [W, H], "lcd": [lcd_x, lcd_y, lcd_w, lcd_h]}
print(json.dumps(geom))
