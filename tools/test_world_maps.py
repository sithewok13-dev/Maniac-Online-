#!/usr/bin/env python3
"""tools/world_maps.py and tools/world_cast.py import (from 0573: 0501 used
world_maps.HAND_ROOMS before it was made, so neither module loaded), and the
hand-placed rooms are all kept: none lost to a later assignment. Needs no
game data and no build/foreign/."""
import importlib
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))


def main():
    world_maps = importlib.import_module('world_maps')
    rooms = world_maps.HAND_ROOMS
    expected = {('ft', 46), ('dig', 88), ('loom', 65), ('dig', 27), ('dig', 105), ('dig', 73)}
    missing = expected - rooms
    if missing:
        raise SystemExit(f'FAIL: hand-placed rooms lost: {sorted(missing)}')
    importlib.import_module('world_cast')
    print(f'PASS: world_maps and world_cast import; {len(rooms)} hand-placed rooms, the 6 expected among them')


if __name__ == '__main__':
    main()
