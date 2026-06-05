#!/bin/bash
# uHART83-jash — launch in PyBoy emulator (GUI window, Game Boy Color mode).
#
# Controls:
#   Arrow keys  = D-pad (move keyboard cursor)
#   A button    = 'a' key   (type selected glyph)
#   B button    = 's' key   (backspace)
#   START       = Enter/Return (run command)
#   SELECT      = Backspace key (toggle letter/digit layer)
#
# Requires PyBoy:  pip install pyboy pillow
#
# F E R M I ∞ H A R T <contact@fermihart.com>
# SPDX-License-Identifier: Unlicense
set -e

HERE="$(cd "$(dirname "$0")" && pwd)"
ROM="$HERE/uhart83-jash.gb"
PY="${PYBOY_PYTHON:-python3}"

if [ ! -f "$ROM" ]; then
    echo "ROM not found: $ROM" >&2
    exit 1
fi

echo "Booting uHART83-jash in Game Boy Color mode..."
echo "  Arrows=D-pad  A=type  S=backspace  Enter=run  Backspace=layer toggle"
exec "$PY" -m pyboy --cgb -w SDL2 -s 4 "$ROM"
