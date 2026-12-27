"""field_side_more.py: the sides of some more places, instead of what field_side_patches.py has for them: the hangar
of the Epoch, a cave of sand, the scaffold and the mast of the Blackbird, and the shafts of the Black Omen. The lines
are made as in that table."""


import copy
import random


def laid(cells):
    """Cells, {(column, row): (layout, column, row)}, as the patches of a line of the table."""
    in_rows = sorted(cells.items(), key=lambda one: one[0][::-1])
    return '; '.join('%d,%d,%d,%d,%d,1,1' % (*of, *at) for at, of in in_rows)


# ---- the hangar ----

HANGAR, WIDE = 170, 18
# Its floor, plain: the columns and rows where the map has a tile of it. They fit in any order.
FLOOR = ((3, 6), (4, 6), (8, 6), (9, 6), (2, 8), (3, 8), (4, 8), (6, 8), (7, 8), (8, 8), (9, 8), (6, 5), (7, 5),
         (3, 9), (4, 9), (0, 13), (1, 13), (2, 13), (9, 13), (12, 13), (4, 7), (13, 7), (14, 7), (11, 8), (14, 13))


def hangar():
    """The slanting walls go on outward and down, one map tile lower in each column, until the picture ends. The two
    boxes in the floor at the edges get their other half, and a pipe lies there on either side."""
    cells = {}
    for far in range(1, WIDE + 1):
        for column, wall in ((-far, 0), (15 + far, 15)):
            for row in range(16):
                up = row - far
                if up < 1:
                    of = 0, 0
                elif up < 6:
                    of = wall, up
                else:
                    of = FLOOR[(column * 7 + row * 11 + column * row * 3 + row // 3) % len(FLOOR)]
                cells[column, row] = HANGAR, *of
    for column, row, *of in ((-1, 9, 15, 9), (-1, 10, 15, 10), (-1, 11, 15, 11), (-1, 12, 1, 6),
                             (16, 9, 0, 9), *((16, row, 0, 10) for row in range(10, 16)),
                             (-5, 12, 5, 3), (-5, 13, 5, 6), (-5, 14, 5, 14), (-5, 15, 5, 15),
                             (20, 11, 5, 3), (20, 12, 5, 6), (20, 13, 13, 9), (20, 14, 13, 8), (20, 15, 13, 12)):
        cells[column, row] = HANGAR, *of
    return laid(cells)


# ---- the scaffold under the Blackbird, and its mast ----

SCAFFOLD, WING = 50, 171
RIGHT_WING = 29, 30, 29, 30, 29, 30, 29, 30, *range(31, 41)     # the columns of the wide map that its edge goes on with


def scaffold():
    """The scaffold to its other end. From the wheels on there are the same bays as on the left: two columns that are
    open, three of wood, the ends of the beams. Each tile is from a row as far down in the three of a storey."""
    cells = {}
    for n, column in enumerate(RIGHT_WING):
        for row in range(5):
            if row < 2 or n > 6:
                cells[16 + n, row] = WING, column, 24 + row
    for column, *of in (16, 6, 2), (17, 5, 2), (18, 6, 2), (19, 5, 2), (20, 6, 2), \
            (16, 9, 3), (17, 10, 3), (18, 6, 3), (19, 7, 3), (20, 8, 3):
        cells[column, of[1]] = SCAFFOLD, *of
    for row in range(4, 32):
        near = row + 3 if row < 10 else row - 3
        if row < 19:
            bays = 9, 10, 6, 7, 8
        elif row < 22:
            bays = 11, 9, 10, 7, 8
        else:
            cells[16, row] = SCAFFOLD, 14, 4 + (row - 22) % 12
            bays = None, 8, 9, 10
            near = row - 3 if row > 24 else row + 3
        for n, column in enumerate(bays):
            if column is not None:
                cells[16 + n, row] = SCAFFOLD, column, near
    cells.update({(column - 4, row): (WING, column + 9, row + 24) for row in range(5) for column in range(-1, 4)})
    return laid(cells)


def turned(side, column, row, from_column, from_row):
    """A map tile of the place's first layer once more, left for right."""
    look = copy.copy(side.look(0, from_column, from_row))
    look.dots = [line[::-1] for line in look.dots]
    look.cells = [(*look.cells[n][:3], not look.cells[n][3], look.cells[n][4]) for n in (1, 0, 3, 2)]
    side.mended[0, column, row] = look


def beam_ends(side):
    """The ends of the beams on the right are those on the left. They stand out less the further down they are."""
    for column, row, *of in (21, 2, 4, 2), (22, 2, 3, 2), (21, 3, 5, 3), (22, 3, 4, 3):
        turned(side, column, row, *of)
    for row in range(4, 13):
        for far in range(3):
            turned(side, 21 + far, row, 5 - far, row)
    for row in range(13, 22):
        turned(side, 21, row, 5, row)
    for row in range(22, 32):
        turned(side, 20, row, 7, row)


# ---- the cave of sand ----

PIT, CAVE, NEXT_CAVE = 112, 43, 22                              # this one, and those whose sand goes on beside it
SAND = {*range(295, 299), *range(311, 315)}
ROCK_TOP, ROCK_FOOT, ROCK_END = 176, 240, 27                    # rows of dots, and how far the rock goes on
ROCK_FROM = 117, 95                                             # its other half in that cave: column, how much lower


def sand(side):
    """Sand with its ripples as the two caves next door have it. Where those have walls it lies plain."""
    for column in side.beside():
        there, from_column = CAVE, column - side.first + 25
        if column > side.last:
            there, from_column = NEXT_CAVE, column - side.last + 5
        for row in range(side.top, side.top + side.rows):
            source = there, from_column, row + 8
            if side.number(0, source) or side.number(1, source) not in SAND:
                source = PIT, column % 16, 14 + row % 2 if row % 16 else 0
                if side.number(0, source):
                    source = PIT, column % 8 + 5, source[2]
            side.cells[column, row] = source


def rock(side):
    """The rock at the edge gets its other half: that of a rock next door which goes on best with it, as high as this
    one and rounded off, with the dark ragged top that this one has."""
    def dot(layout, x, y):
        return side.look_of(0, (layout, x // 16, y // 16)).dots[y % 16][x % 16]

    from_x, lower = ROCK_FROM
    dots = {}
    for n in range(ROCK_END):
        like = 255 - n % 15
        ragged = next(y for y in range(ROCK_TOP, ROCK_FOOT) if dot(PIT, like, y))
        top = ragged + round(20 * (n / ROCK_END) ** 3)
        for y in range(top, ROCK_FOOT):
            deep = y - top
            own = dot(CAVE, from_x + n, y + lower)
            dots[n, y] = dot(PIT, like, ragged + deep) if own and deep < 5 else own
    for column in range((ROCK_END + 15) // 16):
        for row in range(ROCK_TOP // 16, ROCK_FOOT // 16):
            look = copy.copy(side.look_of(0, (PIT, 15, row)))
            look.dots = [[dots.get((column * 16 + x, row * 16 + y), 0) for x in range(16)] for y in range(16)]
            look.cells = [(None, 0, cell[2], 0, 0) for cell in look.cells]
            side.mended[0, side.last + 1 + column, row] = look


def cave(side):
    sand(side)
    rock(side)


# ---- the shafts of the Black Omen ----

SHAFT, TALL_SHAFT = 180, 181
STOREY = 4                                                      # rows of map tiles
# What the wall is built of: for each of the four rows, the layout, the first column and the row.
BAY = (SHAFT, 4, 19), (SHAFT, 4, 20), (SHAFT, 4, 21), (SHAFT, 4, 22)
OTHER_BAY = (SHAFT, 4, 23), (SHAFT, 4, 24), (SHAFT, 4, 25), (SHAFT, 4, 26)
TURNED_BAY = (SHAFT, 9, 19), (SHAFT, 9, 20), (SHAFT, 9, 21), (SHAFT, 9, 22)
PIPE = (SHAFT, 8, 19), (SHAFT, 8, 20), (SHAFT, 8, 21), (SHAFT, 8, 22)
MASK = (TALL_SHAFT, 7, 9), (TALL_SHAFT, 7, 10), (SHAFT, 9, 20), (SHAFT, 6, 2)
WIDTHS = {BAY: 2, OTHER_BAY: 2, TURNED_BAY: 2, PIPE: 1, MASK: 2}


def storey(chance, above, mask):
    """One storey of the wall from the corner on: its parts with their columns. No part stands under one like it, and
    no more than two pipes stand side by side."""
    while True:
        parts, at = [], 0
        while at < WIDE:
            part = chance.choice((BAY, BAY, OTHER_BAY, TURNED_BAY, TURNED_BAY, PIPE, PIPE))
            if mask is not None and at in (mask, mask + 1) and MASK not in [one for one, _ in parts]:
                part = MASK
            parts.append((part, at))
            at += WIDTHS[part]
        same = sum(one in above for one in parts)
        names = [part for part, _ in parts]
        in_line = any(names[n] == names[n + 1] == names[n + 2] for n in range(len(names) - 2))
        if at == WIDE and same < 2 and not in_line and 2 < names.count(PIPE) < 7:
            return parts


def shaft(rows, first, seed):
    """Beside the slanting walls the shaft's wall faces us again, storey over storey, each with its bays, pipes and here
    and there a mask in an order of its own. `first`: the row where a storey begins."""
    cells = {}
    for edge, way in ((-WIDE, 0), (16, 1)):
        chance = random.Random(seed + way)
        above = ()
        for n in range(rows // STOREY):
            above = storey(chance, above, chance.randrange(1, 13) if n % 3 == way else None)
            for part, at in above:
                for down, (layout, column, row) in enumerate(part):
                    for across in range(WIDTHS[part]):
                        cells[edge + at + across, (first + n * STOREY + down) % rows] = layout, column + across, row
    return laid(cells)


SIDES = (
    ((0x16F,), '2', 0, 15, 0, 16, WIDE, None, hangar()),
    ((0x16F,), '3', 0, 15, 0, 16, WIDE, (HANGAR, 0, 0), ''),
    ((0x16F,), '3', 16, 31, 0, 16, WIDE, (HANGAR, 16, 0), ''),
    ((0x09F,), '123', 16, 31, 1, 14, WIDE, (PIT, 0, 0), ''),
    ((0x16A,), '1', 0, 15, 0, 32, WIDE, (SCAFFOLD, 0, 3), scaffold()),
    ((0x16D,), '1', 0, 15, 32, 16, WIDE, (WING, 3, 6), '171,16,32,16,32,6,16'),
    ((0x063, 0x19B, 0x1A1, 0x1A2), '12', 0, 15, 0, 48, WIDE, None, shaft(48, 1, 7)),
    ((0x064, 0x1A0), '1', 0, 15, 0, 32, WIDE, (SHAFT, 11, 25), ''),
    ((0x064, 0x1A0), '2', 0, 15, 0, 32, WIDE, None, shaft(32, 3, 21)),
    ((0x065,), '1', 0, 15, 0, 32, WIDE, (184, 11, 25), ''),
    ((0x065,), '2', 0, 15, 0, 32, WIDE, None, shaft(32, 3, 41)),
)
AS_LAID = 0x09F, 0x16A, 0x16D, 0x063, 0x064, 0x065
FINISHED = ((0x09F,), cave), ((0x16A,), beam_ends)
