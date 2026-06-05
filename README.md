# uHART83-jash — Unix Shell on Game Boy

A minimalist Unix-like shell running on a Game Boy (SM83 CPU), in colour.

- **jash** — a small shell with ~12 commands: `pwd`, `ls`, `cd`, `mkdir`,
  `rm`, `cat`, `whoami`, `date`, `uptime`, `df`, `motd`, `fortune`, `help`
- **Micro VFS** — in-RAM hierarchical filesystem: `/bin`, `/etc`, `/home`,
  `/root`, `/tmp`, with `/etc/motd`, `/etc/hostname`, `/etc/os-release`
- **40-column display** — a custom half-width text engine packs two 4px
  glyphs per 8×8 tile, doubling the stock 20-column console
- **Colour** — auto-detects Game Boy Color: 8 rainbow palettes, black paper
  with vivid ink (a Unix terminal look). Falls back to crisp grayscale on a
  classic DMG — the same ROM runs on both
- **On-screen keyboard** — D-pad + A/B/Start/Select drive a soft keyboard, so
  the shell reads typed lines with only the Game Boy's 8 buttons
- **Boot sequence** — APU jingle, splash title, then the shell

## Building

Requires the GBDK-2020 toolchain (`lcc` targeting SM83):

```
cd src
lcc -Wm-yc -Wm-yn"uHART83JASH" -o uhart83-jash.gb \
    main.c vfs.c jash.c tty.c sound.c splash.c colors.c text40.c font4x8.c
```

`-Wm-yc` marks the ROM as Game Boy Color compatible (also boots on DMG).

## Running

In an emulator (PyBoy shown; any GB/GBC emulator works):

```
./run.sh                 # opens PyBoy in CGB mode (needs: pip install pyboy pillow)
```

Or load `uhart83-jash.gb` in BGB / SameBoy / Mesen, or flash it to a
flashcart and run it on real Game Boy hardware.

## Controls

| Game Boy | Action                         |
|----------|--------------------------------|
| D-pad    | move the on-screen keyboard cursor |
| A        | type the selected character    |
| B        | backspace                      |
| Start    | run the typed command          |
| Select   | toggle letters / digits layer  |

## Layout

The 40×18 screen is split into two zones: command output scrolls in the
upper window (rows 0–11) while the on-screen keyboard stays pinned at the
bottom (rows 12–17).

## Source

| File              | Role                                            |
|-------------------|-------------------------------------------------|
| `main.c`          | boot + shell loop                               |
| `jash.c`          | command parser and built-ins                    |
| `vfs.c`           | in-RAM hierarchical filesystem                  |
| `text40.c/.h`     | 40-column half-width text engine                |
| `font4x8.c/.h`    | 4×8 half-width bitmap font (ASCII 0x20–0x7E)    |
| `tty.c`           | terminal output + on-screen keyboard            |
| `colors.c`        | palette selectors over text40                   |
| `splash.c`        | boot splash + jingle                            |
| `sound.c`         | APU beep (channel 1)                            |
| `hart83.h`        | shared types and subsystem contracts            |

`spike/` holds the standalone proofs used while bringing up the font and the
40-column engine.

## License

Unlicense — public domain.

---

**F E R M I ∞ H A R T** &lt;contact@fermihart.com&gt;
