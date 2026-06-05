import sys
from pyboy import PyBoy

rom = "/Users/admin/Documents/Code/uHart83-jash/spike/font_demo.gb"
out = "/Users/admin/Documents/Code/uHart83-jash/spike/spike-40col.png"

pb = PyBoy(rom, window="null", cgb=True)
for _ in range(120):
    pb.tick()
pb.screen.image.save(out)
print("saved", out)
pb.stop()
