import sys
from pyboy import PyBoy

rom = "/Users/admin/Documents/Code/uHart83-jash/spike/text40_test.gb"
pb = PyBoy(rom, window="null", cgb=True)

# Run to the pre-scroll tableau (engine holds it ~60 vbl after filling 18 rows).
for _ in range(120):
    pb.tick()
pb.screen.image.save("/Users/admin/Documents/Code/uHart83-jash/spike/text40-proof.png")
print("saved pre-scroll")

# Let the scroll burst run, then capture post-scroll.
for _ in range(180):
    pb.tick()
pb.screen.image.save("/Users/admin/Documents/Code/uHart83-jash/spike/text40-scroll.png")
print("saved post-scroll")

pb.stop()
