"""field_side_leaves.py: leaves that the original's screen cuts off, beside some places (field_side_rooms.py): the clearing
with the camp fire (1B4) and the hedge round the inventors' stand at the fair (008, 055). And the meadows beside the
way up the mountain (125, 126), and the forest of Guardia (02A, 02B, 08C).
"""
from .field_side_growth import DOTS, crowns, edges, put, runs, seen
from .field_side_noise import dot_number, rough

RIMS = (186, 206, 68, 106), (56, 84, 78, 130)    # where the original has such rims, for the right and the left side
RIM, DARK = 15, 113
OWN_ENDS = 72                               # above this row its own bushes meet


def thicket(side):
    """The clearing with the camp fire is closed on both sides by bushes in the dark, of which only the rims are lit: in
    uneven arcs, with the leaves that the rims of its own bushes have."""
    rows = {row for column, row in side.cells if column == side.last + 1}      # the lowest ones have nothing laid
    top, foot = min(rows) * DOTS, (max(rows) + 1) * DOTS
    new = {}

    def light(x, y):
        dot = seen(side, (0, 1), x, y)[0]
        return sum(side.colours[dot] >> part & 31 for part in (0, 5, 10)) if dot else 0

    def leafy(x, y):
        red, green, blue = (side.colours[seen(side, (0, 1), x, y)[0]] >> part & 31 for part in (0, 5, 10))
        return green > red and green >= blue and red + green + blue > 9

    for on_left, edge, out in edges(side, 0):
        first, last, rim_top, rim_foot = RIMS[on_left]
        rims = []
        for y in range(rim_top, rim_foot):
            across = range(first, last) if out > 0 else range(last - 1, first - 1, -1)
            begins = next((x for x in across if leafy(x, y)), None)
            if begins is not None:
                rims.append([seen(side, (0, 1), begins + out * far, y)[0] for far in range(RIM)])
        ground = [any(light(edge - out * back, y) > 6 and not leafy(edge - out * back, y) for back in range(4))
                  for y in range(top, foot)]
        for x in range(1, side.columns * DOTS + 1):
            new.update({(edge + out * x, y): DARK for y in range(OWN_ENDS, foot)})
        for start, end in runs(ground, 12):
            if end - start < 24:
                continue
            y, arc = start - 3, 0
            while y < end + 3:
                high = 28 + round(11 * dot_number(61 + on_left, arc, 1))
                deep = 10 + 4 * dot_number(67 + on_left, arc, 2)
                begin = round((len(rims) - 1) * abs(dot_number(71 + on_left, arc, 3)))
                for row in range(min(high, end + 3 - y)):
                    along = (row + .5) / high * 2 - 1
                    to_end = min(y + row - start + 3, end + 2 - y - row)
                    far = 1 + min(to_end // 2, 2 + round(deep * along * along + 2 * rough(73 + on_left, (y + row) / 3, 0, 2)))
                    rim = rims[(begin + row) % len(rims)]
                    for more in range(1, min(RIM, 4 + to_end * 2)):
                        new[edge + out * (far + more - 1), top + y + row] = rim[more]
                    for back in range(1, far):
                        new[edge + out * back, top + y + row] = seen(side, (0, 1), edge - out * (back + 5), top + y + row)[0]
                y, arc = y + high, arc + 1
    put(side, 1, new, type(side.look(0, side.first, side.top)), 1)


# Columns past the last one, the first dot down and the last, and how far the crowns stand out.
CROWNS = (2, 0, 112, 9), (3, 128, 168, 4)
LOOSE = (2, 2), (2, 3), (3, 8), (3, 9)          # dark pieces that belong to nothing


def hedge(side):
    """The right end of the hedge, that stood upright as if cut with a knife, is round like its left one."""
    leaves = 5                                  # their palette
    layout, x, y = side.cells[side.last + 2, 1]
    for column, row in LOOSE:
        side.cells[side.last + column, row] = layout, x, y + row % 2
        for layer in side.layers:
            side.mended.pop((layer, side.last + column, row), None)
    new, arc = {}, 0
    for column, y, foot, most in CROWNS:
        edge = (side.last + column) * DOTS
        while y < foot:
            high = min(22 + round(7 * dot_number(81, arc, 1)), foot - y)
            deep = most + 3 * dot_number(83, arc, 2)
            from_x = edge - 17 - round(5 * dot_number(89, arc, 1))
            for row in range(high):
                along = (row + .5) / high * 2 - 1
                far = 1 + round(deep * (1 - along * along) ** .5 + 1.5 * rough(87, (y + row) / 2, 0, 2))
                for out in range(far):
                    dot = seen(side, (0, 1), from_x + out, y + row)[0]
                    if dot // DOTS == leaves:
                        new[edge + out, y + row] = dot
            y, arc = y + high, arc + 1
    put(side, 1, new, type(side.look(0, side.first, side.top)), 1)


# The one crown of the Guardia forest that is whole: layout, first column and row of dots, wide, high; and where it is laid
# over leaves or trunks that the edge cuts.
CROWN = 81, 192, 544, 112, 74
CUTS = {0x02A: ((-92, 190),), 0x02B: ((205, 570), (176, 614), (-95, 338), (-235, 268))}


def boughs(side):
    """Where the edge of the forest's paths cuts a tree straight down, a whole crown hides the cut from outside."""
    layout, left, top, wide, high = CROWN
    new = {}
    for to_x, to_y in CUTS[side.place]:
        for y in range(high):
            for x in range(wide):
                look = side.look_of(0, (layout, (left + x) // DOTS, (top + y) // DOTS))
                dot = look.dots[(top + y) % DOTS][(left + x) % DOTS]
                if dot and y < high - 6 + 5 * rough(141, x / 5, 0, 2):         # a lower tree begins there
                    new[to_x + x, to_y + y] = dot
    put(side, 0, new, type(side.look(0, side.first, side.top)), 1)


GRASS = {(0, 0): 12, (1, 0): 13, (0, 1): 28, (1, 1): 29}    # the tiles of plain grass, by column and row in twos
WHOLE = 3500                                    # dots of a cliff that is all there; what is less is a torn piece
# Groves: how far from the edge their middle is, a negative one on the left, and how far down.
GROVES = {0x125: ((-112, 236), (-176, 500), (104, 566), (150, 690), (60, 770), (-96, 830)),
          0x126: ((130, 118), (84, 330), (160, 420), (110, 560), (-150, 300), (-120, 640), (-60, 850), (150, 760))}


def meadows(side):
    """Beside the way up the mountain only cliffs stand that are whole. Lines of rock and dark pieces that lead nowhere
    go, with the shade that they throw, and here and there are trees."""
    whole = type(side.look(0, side.first, side.top))
    tiles = {side.number(1, source): source for source in side.cells.values() if side.number(0, source) == 0}
    grass = {at: side.look_of(1, tiles[number]).dots for at, number in GRASS.items()}
    plain = {dot for look in grass.values() for line in look for dot in line}

    def plain_dot(x, y):
        return grass[x // DOTS % 2, y // DOTS % 2][y % DOTS][x % DOTS]

    def is_ground(dot):
        _, green, blue = (side.colours[dot] >> part & 31 for part in (0, 5, 10))
        return dot // DOTS in (2, 6) and blue * 2.4 < green

    things = {}
    inside = range(side.first * DOTS - 8, side.last * DOTS + DOTS + 8)
    for column, row in side.cells:
        for y in range(row * DOTS, row * DOTS + DOTS):
            for x in range(column * DOTS, column * DOTS + DOTS):
                dot = seen(side, (0, 1), x, y)[0]
                if dot not in plain:
                    things[x, y] = is_ground(dot)
    left, new = set(things), {}
    near = [(x, y) for x in range(-3, 4) for y in range(-3, 4)]
    while left:
        reach = [left.pop()]
        thing = list(reach)
        while reach:
            x, y = reach.pop()
            for right, down in near:
                at = x + right, y + down
                if at in left:
                    left.discard(at)
                    thing.append(at)
                    reach.append(at)
        rock = sum(not things[at] for at in thing)
        if rock and rock < WHOLE and not any(x in inside for x, _ in thing):
            new.update({at: plain_dot(*at) for at in thing})
    put(side, 1, new, whole, 1)
    new, stamps = {}, crowns(side)
    for number, (out, middle) in enumerate(GROVES[side.place]):
        trees = 2 + number % 3
        for tree in range(trees):
            stamp = stamps[(number + tree) % len(stamps)]
            left_x = (side.first * DOTS if out < 0 else side.last * DOTS + DOTS) + out - len(stamp[0]) // 2 \
                + round(26 * dot_number(131, number, tree))
            top = middle + (tree * 2 - trees) * 12 + round(5 * dot_number(137, number, tree))
            for down, line in enumerate(stamp):
                for across, dot in enumerate(line):
                    if dot:
                        new[left_x + across, top + down] = dot
    put(side, 1, new, whole, 1)
