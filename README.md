# uHart83-jash — Unix Shell on Game Boy

A minimalist Unix-like shell running on a Game Boy (SM83 CPU), featuring:

- **jash:** 12-command shell (pwd, ls, cd, mkdir, rm, cat, whoami, date, uptime, df, motd, fortune)
- **Micro VFS:** In-RAM filesystem with hierarchical directories (/bin, /etc, /home, /root, /tmp)
- **Boot sequence:** Jingle + splash + shell prompt
- **Interactive:** On-screen keyboard for command entry

## Waves

**Wave 1:** Boot + shell + 12 commands + VFS hierarchy ✓ COMPLETE

## Building

Requires GBDK-2020 v4.5.0:

```bash
cd src
lcc -o uhart83-jash.gb main.c vfs.c jash.c tty.c sound.c splash.c
```

## Testing

PyBoy headless (macOS):

```bash
python3 << 'EOF'
from pyboy import PyBoy
pb = PyBoy("uhart83-jash.gb", window="null")
for _ in range(150): pb.tick()
pb.screen.image.save("boot.png")
pb.stop()
EOF
```

Or run on real hardware (Game Boy + cartridge adapter).

## Commands

- `pwd` — print working directory
- `ls` — list files
- `cd [dir]` — change directory
- `mkdir [name]` — create directory
- `rm [name]` — delete file
- `cat [name]` — read file
- `whoami` — show user (root)
- `date` — show date
- `uptime` — show uptime in seconds
- `df` — disk free
- `motd` — message of the day
- `fortune` — random inspirational phrase
- `help` — show this list

## License

Unlicense

---

**F E R M I ∞ H A R T** <contact@fermihart.com>
