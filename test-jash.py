from pyboy import PyBoy
pb = PyBoy("uhart83-jash.gb", window="null")
def tick(n):
    for _ in range(n): pb.tick()

print("[*] Boot...")
tick(120)
pb.screen.image.save("test-jash-boot.png")
print("[✓] test-jash-boot.png")

tick(300)
pb.screen.image.save("test-jash-shell.png")
print("[✓] test-jash-shell.png")

pb.stop()
