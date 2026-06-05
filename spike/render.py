import sys
from pyboy import PyBoy
from PIL import Image

rom = sys.argv[1]
out = sys.argv[2]
pb = PyBoy(rom, window="null", cgb=True)
for _ in range(60):
    pb.tick()
img = pb.screen.image.convert("RGB")
img.save(out)
big = img.resize((img.width * 6, img.height * 6), Image.NEAREST)
big.save(out.replace(".png", "-6x.png"))
pb.stop()
print("saved", out)
