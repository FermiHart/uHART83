import os
import sys
from pyboy import PyBoy

HERE = os.path.dirname(os.path.abspath(__file__))
rom = os.path.join(HERE, "font_demo.gb")
out = os.path.join(HERE, "spike-40col.png")

pb = PyBoy(rom, window="null", cgb=True)
for _ in range(120):
    pb.tick()
pb.screen.image.save(out)
print("saved", out)
pb.stop()
