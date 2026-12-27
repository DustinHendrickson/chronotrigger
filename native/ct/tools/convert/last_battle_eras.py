"""last_battle_eras.py: what stands beside the pictures of other times that fade in over the last battle's place, for
windows that are wider than the original's screen."""

# The place shows five pictures of other times, pale and wavering, one after the other (scene_pictures). Beside each
# there are more things of its time, out of the places where they stand: place, layer (BOTH: the first over the second),
# x and y there, wide and high, where they come to, left of 0 or from 256 on, and the corners of what is cut out if not
# all. OWN is the picture itself. What comes first stays in front, and the picture in front of all.
BOTH, OWN = 0, None
ERAS = (
    (   # the kingdom of magic
        (0x195, 1, 96, 144, 64, 74, -112, 8),
        (0x1C2, 2, 32, 432, 64, 80, -206, 14),
        (0x144, 1, 108, 28, 172, 68, -206, 120),
        (0x1C2, 2, 142, 6, 104, 140, 340, 6, (
            (2, 0), (26, 0), (26, 34), (38, 26), (62, 42), (62, 56), (72, 56), (104, 70), (104, 140), (64, 119),
            (38, 102), (26, 84), (2, 84))),
        (0x199, 1, 97, 176, 64, 80, 300, 132),
    ),
    (   # the wizard's castle
        (0x0A9, 2, 96, 240, 32, 48, -58, 156), (0x0A9, 1, 160, 48, 48, 80, -132, 60),
        (0x0A9, 2, 740, 672, 32, 192, -196, -30), (0x0A9, 2, 128, 96, 16, 32, -176, 176),
        (0x0A9, 1, 40, 170, 64, 72, -46, 40),
        (0x0A9, 1, 840, 736, 32, 64, 322, 144),
        (0x0A9, 2, 788, 672, 36, 144, 290, -44), (0x0A9, 1, 716, 670, 84, 128, 378, 30),
    ),
    (   # the ruins
        (0x0D4, 1, 545, 872, 72, 74, -96, 76), (0x0D4, 1, 270, 778, 106, 92, -206, 118),
        (0x0D4, 1, 152, 572, 56, 68, -200, 20), (0x0D4, 1, 150, 0, 88, 56, -120, -4),
        (0x0D4, 1, 46, 875, 68, 54, -62, 186), (0x0D4, 1, 210, 120, 28, 26, -28, 160),
        (0x0D4, 1, 864, 112, 96, 48, 316, 88), (0x0D4, 1, 653, 782, 182, 122, 262, 142),
        (0x0D4, 1, 368, 6, 96, 92, 346, -34), (0x0D4, 1, 10, 188, 40, 92, 436, 62),
        (0x0D4, 1, 30, 360, 20, 24, 276, 74),
    ),
    (   # the fair
        (0x005, 1, 64, 384, 98, 92, -122, 96, ((0, 0), (96, 0), (96, 62), (36, 62), (36, 92), (0, 92))),
        (0x005, 1, 76, 496, 36, 82, -198, 50), (0x005, 1, 96, 334, 26, 28, -90, 30),
        (0x005, 1, 320, 352, 48, 34, -188, 180), (0x005, 1, 640, 512, 58, 58, 376, 24),
        (0x005, 1, 592, 328, 24, 80, 290, 26),
        (0x005, BOTH, 272, 424, 64, 80, 320, 124, (
            (33, 6), (40, 0), (52, 4), (46, 8), (54, 18), (58, 32), (60, 56), (62, 72), (56, 79), (50, 79), (46, 60),
            (18, 60), (14, 79), (8, 79), (2, 72), (4, 56), (6, 32), (10, 18), (20, 8))),
        (0x005, 1, 433, 448, 48, 50, 412, 146),
    ),
    (   # the first forest
        (0x11A, BOTH, 545, 284, 208, 132, -213, 100, (
            (2, 99), (12, 79), (48, 66), (52, 49), (115, 33), (122, 9), (162, 0), (195, 9), (206, 49), (195, 66),
            (168, 73), (148, 89), (148, 109), (95, 129), (78, 116), (55, 136), (8, 129))),
        (OWN, 1, 240, 120, 16, 136, -16, 120), (0x123, 1, 224, 0, 92, 43, -222, -4),
        (0x123, BOTH, 799, 610, 188, 128, -172, -30, (
            (0, 0), (188, 0), (188, 96), (160, 128), (52, 128), (50, 82), (30, 45), (0, 30))),
        (0x119, 1, 48, 176, 100, 80, 284, 152, ((14, 0), (100, 0), (100, 80), (0, 80), (0, 16), (14, 16))),
        (0x153, 1, 191, 176, 65, 48, 404, 180),
        (OWN, 1, 0, 120, 40, 136, 256, 120), (0x119, 1, 110, 48, 36, 72, 380, 104),
        (0x123, BOTH, 346, 16, 216, 156, 256, -34, (
            (0, 0), (120, 0), (216, 37), (216, 80), (160, 92), (136, 56), (112, 42), (94, 50), (82, 74), (88, 100),
            (84, 128), (54, 151), (0, 141))),
    ),
)
SHADES = 1, 1, 1, .85, .75              # how dark the picture has the things, beside the places they come from
FILLS = None, 0x842, None, None, None   # what is behind them
AROUND = 28                             # cells on each side
CELLS, DOTS = 32, 8
WIDE = CELLS + 2 * AROUND
FIRST_PALETTE, PALETTES_THERE = 2, 3
NEW_TILES = 1024 + 4096                 # SCENE_SIDE_TILES (last_battle_scene.c)


def inside(x, y, corners):
    within = False
    for (x1, y1), (x2, y2) in zip(corners, corners[1:] + corners[:1]):
        if (y1 > y) != (y2 > y) and x < (x2 - x1) * (y - y1) / (y2 - y1) + x1:
            within = not within
    return within


def shaded(colour, much):
    return sum(int((colour >> part & 31) * much + .5) << part for part in (0, 5, 10))


def laid(era, own, layer_of):
    """The colours beside a picture, None where nothing is. `own`: the picture's; `layer_of` gives those of a place's
    layer."""
    rows = [[FILLS[era]] * (WIDE * DOTS) for _ in range(CELLS * DOTS)]
    for place, layer, from_x, from_y, wide, high, to_x, to_y, *corners in reversed(ERAS[era]):
        if place is OWN:
            sheets, much = [own], 1
        else:
            sheets, much = [layer_of(place, n) for n in ((0, 1) if layer == BOTH else (layer - 1,))], SHADES[era]
        for y in range(max(0, -to_y), min(high, CELLS * DOTS - to_y)):
            for x in range(max(0, -AROUND * DOTS - to_x), min(wide, (CELLS + AROUND) * DOTS - to_x)):
                if corners and not inside(x + .5, y + .5, corners[0]):
                    continue
                for sheet in sheets:
                    if 0 <= from_y + y < len(sheet) and 0 <= from_x + x < len(sheet[0]):
                        colour = sheet[from_y + y][from_x + x]
                        if colour is not None:
                            rows[to_y + y][to_x + x + AROUND * DOTS] = shaded(colour, much)
                            break
    return rows


def far(one, other):
    red, green, blue = ((one >> part & 31) - (other >> part & 31) for part in (0, 5, 10))
    return 3 * red * red + 5 * green * green + 2 * blue * blue


def tile_of(dots, near):
    """A tile's dots in the one of the palettes that has the nearest colours, and which."""
    best = None
    for palette, table in enumerate(near):
        found = [(0, 0) if colour is None else table[colour] for colour in dots]
        cost = sum(one[0] for one in found)
        if best is None or cost < best[0]:
            best = cost, palette, bytes(one[1] for one in found)
    return best[1:]


class Nearest(dict):
    def __init__(self, colours):
        super().__init__()
        self.colours = colours

    def __missing__(self, colour):
        self[colour] = min((far(colour, own), n) for n, own in enumerate(self.colours) if n)
        return self[colour]


def wide_picture(era, cells, art, colours, layer_of):
    """The map of a picture with its sides, AROUND cells more on the left and on the right, and the new tiles. `cells`
    are the picture's own: tile, palette, priority, flipped across, flipped down; `colours` its three palettes."""
    def own_dot(x, y):
        tile, palette, _, across, down = cells[y // DOTS * CELLS + x // DOTS]
        dot = art[tile * 64 + (7 - y % 8 if down else y % 8) * 8 + (7 - x % 8 if across else x % 8)]
        return colours[palette - FIRST_PALETTE][dot] if dot else None

    own = [[own_dot(x, y) for x in range(CELLS * DOTS)] for y in range(CELLS * DOTS)]
    rows = laid(era, own, layer_of)
    near = [Nearest(palette) for palette in colours]
    front = max({cell[2] for cell in cells}, key=[cell[2] for cell in cells].count)
    tiles, wide = {}, []
    for row in range(CELLS):
        for column in range(-AROUND, CELLS + AROUND):
            left = (column + AROUND) * DOTS
            dots = [colour for line in rows[row * DOTS:row * DOTS + DOTS] for colour in line[left:left + DOTS]]
            there = [] if column not in range(CELLS) else \
                [colour for line in own[row * DOTS:row * DOTS + DOTS]
                 for colour in line[column * DOTS:column * DOTS + DOTS]]
            if any(colour is not None for colour in there) or column in range(CELLS) and not any(dots):
                wide.append(cells[row * CELLS + column])
                continue
            palette, tile = tile_of(dots, near)
            wide.append((NEW_TILES + tiles.setdefault(tile, len(tiles)), FIRST_PALETTE + palette, front, 0, 0))
    return wide, b''.join(tiles)
