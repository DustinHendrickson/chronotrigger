"""btlgfx_figures.py: numbers that the figures of a battle go by (src/data/btlgfx_figures_tables.h). Their tiles, poses
and animations are in field_figures.py."""
import struct

from . import pack as packing

packing.share('state_looks', 'state_marks', 'state_mark_frames', 'glow_colours', 'state_figure_colours',
              'pointer_colours',
              'mark_colours', 'number_colours', 'panel_colours', 'hop_ways', 'number_bounces', 'fallen_pictures',
              'path_turns', 'path_looks', 'enemy_moves', 'strikes_from_near', 'speed_steps', 'walk_pauses',
              'shake_frames',
              'shake_layers', 'dissolve_fade', 'dissolve_steps', 'flash_times', 'flash_steps')

STATE_LOOKS, STATE_MARKS, TURNS, GLOWS, MOVES = 16, 8, 32, 14, 26


def build(rom, pack):
    # ---- states ----
    rows = rom.u8(rom.ver(0xCCF77F, 0xCCF79A), STATE_LOOKS * 4)
    pack.raw('state_looks', bytes(rows), 4)
    marks = []
    for x, y, tile, attributes in zip(*[iter(rom.u8(rom.ver(0xCCF6D4, 0xCCF6EF), STATE_MARKS * 16))] * 4):
        marks.append(struct.pack('<2bHBB', x - 256 if x > 127 else x, y - 256 if y > 127 else y, tile
                                 | (attributes & 1) << 8,
                                 attributes >> 1 & 1, 0))
    pack.raw('state_marks', b''.join(marks), 4 * 6)
    pack.numbers('state_mark_frames', 'u8', rom.u8(rom.ver(0xCCF5FD, 0xCCF618), 7))
    places = rom.u16(rom.ver(0xCCF754, 0xCCF76F), GLOWS)
    pack.raw('glow_colours', b''.join(rom.bytes(0xCE0100 + place, 62 * 2) for place in places), 62 * 2)
    pack.numbers('state_figure_colours', 'u16', rom.u16(rom.ver(0xCCF77B, 0xCCF796), 2))

    # ---- colours ----
    pack.numbers('pointer_colours', 'u16', rom.u16(0xD15980, 62))
    pack.raw('mark_colours', rom.bytes(0xD138F2, 6) + rom.bytes(0xD138FA, 6), 6)
    pack.raw('number_colours', rom.bytes(0xD14D80, 16), 8)
    pack.numbers('panel_colours', 'u16', rom.u16(0xFF9E0A, 3))

    # ---- moves ----
    across, down = (rom.u8(rom.ver(*places), TURNS * 8) for places in ((0xCCF494, 0xCCF4AF), (0xCCF594, 0xCCF5AF)))
    pack.raw('hop_ways', bytes(step for pair in zip(across, down) for step in pair), 16)
    pack.raw('number_bounces', rom.bytes(0xD15E10, 56) + rom.bytes(0xD15E49, 56), 56)
    pack.raw('fallen_pictures', rom.bytes(0xD15F42, 28), 4)
    ways, facings = (rom.u8(rom.ver(*places), TURNS) for places in ((0xCCF414, 0xCCF42F), (0xCCF434, 0xCCF44F)))
    pack.raw('path_turns', bytes(value for pair in zip(ways, facings) for value in pair), 2)
    squares, corners = (rom.s8(rom.ver(*places), TURNS) for places in ((0xCCF454, 0xCCF46F), (0xCCF474, 0xCCF48F)))
    pack.records('path_looks', '6b', [(*squares[n * 8:n * 8 + 3], *corners[n * 8:n * 8 + 3]) for n in range(4)])
    kinds, routines = (rom.u8(rom.ver(*places), MOVES) for places in ((0xCCFB91, 0xCCFBB4), (0xCCFBAB, 0xCCFBCE)))
    pack.raw('enemy_moves', bytes(value for pair in zip(kinds, routines) for value in pair), 2)
    pack.numbers('strikes_from_near', 'u8', rom.u8(rom.ver(0xCCF63C, 0xCCF657), 7))
    dots, delays = (rom.u8(rom.ver(*places), 8) for places in ((0xCCF4BC, 0xCCF4D7), (0xCCF5BC, 0xCCF5D7)))
    pack.raw('speed_steps', bytes(value for pair in zip(dots, delays) for value in pair), 2)
    pack.raw('walk_pauses', rom.bytes(rom.ver(0xCCF544, 0xCCF55F), 16), 4)

    # ---- the screen's shakes and flashes, and how an enemy vanishes ----
    pack.raw('shake_frames', rom.bytes(0xD1F69C, 16), 8)
    pack.raw('shake_layers', rom.bytes(0xD1F6AC, 8), 4)
    pack.raw('dissolve_fade', rom.bytes(rom.ver(0xCEEFE1, 0xCEEFA5), 9), 9)
    pack.numbers('dissolve_steps', 'u8', rom.u8(rom.ver(0xCEEFEA, 0xCEEFAE), 8))
    pack.raw('flash_times', rom.bytes(rom.ver(0xCEF126, 0xCEF0EA), 32), 4)
    pack.raw('flash_steps', rom.bytes(rom.ver(0xCEF146, 0xCEF10A), 16), 2)

    # ---- what differs between the versions ----
    pack.raw('special_enemies', rom.bytes(0xE1DE00, 40), 4)
    pack.numbers('enemy_names_hidden', 'u8', rom.u8(0xE1DE80, 251))
