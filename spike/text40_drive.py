import os
import sys
from pyboy import PyBoy

HERE = os.path.dirname(os.path.abspath(__file__))
rom = os.path.join(HERE, "text40_test.gb")
pb = PyBoy(rom, window="null", cgb=True)

# Run to the pre-scroll tableau (engine holds it ~60 vbl after filling 18 rows).
for _ in range(120):
    pb.tick()
pb.screen.image.save(os.path.join(HERE, "text40-proof.png"))
print("saved pre-scroll")

# Let the scroll burst run, then capture post-scroll.
for _ in range(180):
    pb.tick()
pb.screen.image.save(os.path.join(HERE, "text40-scroll.png"))
print("saved post-scroll")

pb.stop()
