"""field_side_growth.py: what the edge of a map cuts off comes to its own end beside it (field_sides.py).

The original's maps stop in the middle of a tree or a cliff where its screen stopped, and there is no map tile that ends
one just there. So the trees of the mountains go on past the edge, of whole crowns that stand alone somewhere in the
mountains, one over the other as leaves are, and a cliff under snow runs out to a point.
"""
from .field_side_noise import dot_number, rough

DOTS = 16
GRASS, LEAVES, ROCK = 2, 3, 6                   # their palettes in all these places
DRY = (GRASS, LEAVES, ROCK)
ROCKS = {ROCK * 16 + n for n in (1, 2, 3, 4, 5, 9, 10, 14, 15)}
PAST = 3                                    # so many tiles past the edge a thing may be cut as well
CROWN = 106, 176, 304, 64, 48               # layout, dots, wide, high: the one crown that is all there


def dot_at(side, layer, x, y):
    return side.look(layer, x // DOTS, y // DOTS).dots[y % DOTS][x % DOTS]


def crowns(side):
    """The dots of the leaves alone, in rows: the whole crown, and two narrower ones of its tiles. Its upper half ends
    one tile sooner on the right than its lower one."""
    layout, left, top, wide, high = CROWN
    whole = [[0] * wide for _ in range(high)]
    for y in range(high):
        for x in range(wide):
            for layer in (0, 1):
                look = side.look_of(layer, (layout, (left + x) // DOTS, (top + y) // DOTS))
                dot = look.dots[(top + y) % DOTS][(left + x) % DOTS]
                if dot // DOTS == LEAVES:
                    whole[y][x] = dot
    end = [row[32:48] for row in whole[:16]]
    for y in range(16, high):
        under = [dot if y < 24 and end[y - 8][x] else 0 for x, dot in enumerate(whole[y][32:48])]
        end.append([dot or below for dot, below in zip(whole[y][48:], under)])
    return [row[:16] + last for row, last in zip(whole, end)], [row[:32] + last for row, last in zip(whole, end)], whole


def edges(side, most):
    """The last dot before each place where something may be cut, and which way is out."""
    for past in range(most + 1):
        yield True, (side.first - past) * DOTS, -1
        yield False, (side.last + past) * DOTS + DOTS - 1, 1


def runs(marks, joined):
    """First and past last of each run of marks, over gaps of `joined`."""
    found = []
    for at, mark in enumerate(marks):
        if mark and found and at - found[-1][1] <= joined:
            found[-1][1] = at + 1
        elif mark:
            found.append([at, at + 1])
    return found


def seen(side, layers, x, y):
    """The dot that is in front there, and the layer it is of."""
    quarter = y % DOTS // 8 * 2 + x % DOTS // 8
    looks = [(layer, side.look(layer, x // DOTS, y // DOTS)) for layer in layers]
    there = [(look.cells[quarter][2], layer, look.dots[y % DOTS][x % DOTS]) for layer, look in looks]
    for high in (True, False):
        for front, layer, dot in there:
            if dot and bool(front) == high:
                return dot, layer
    return 0, layers[0]


def nearest(side, dot, palette):
    def apart(n):
        return sum(abs((side.colours[n] >> part & 31) - (side.colours[dot] >> part & 31)) for part in (0, 5, 10))
    return min(range(palette * DOTS + 1, palette * DOTS + DOTS), key=apart)


def put(side, layer, new, look_class, front=None, palette=None):
    """New dots over what a layer has beside the place; what they hide in part is all in the other layer."""
    tiles = {}
    for (x, y), dot in new.items():
        if not side.first <= x // DOTS <= side.last and side.top <= y // DOTS < side.top + side.rows:
            tiles.setdefault((x // DOTS, y // DOTS), {})[x % DOTS, y % DOTS] = dot
    other = 1 - layer
    stays = None if side.place in RUBBLE else LEAVES      # leaves stand in front already
    for (column, row), dots in tiles.items():
        if (column, row) not in side.cells:
            continue
        looks = {n: side.look(n, column, row) for n in (0, 1)}
        rows = {n: [line[:] for line in looks[n].dots] for n in (0, 1)}
        cells = {n: list(looks[n].cells) for n in (0, 1)}
        for quarter in range(4):
            top, left = quarter // 2 * 8, quarter % 2 * 8
            places = [(x, y) for y in range(top, top + 8) for x in range(left, left + 8)]
            if not any(place in dots for place in places):
                continue
            if front is not None:
                if any(rows[layer][y][x] and rows[layer][y][x] // DOTS != stays for x, y in places):
                    for x, y in places:
                        rows[other][y][x] = seen(side, (0, 1), column * DOTS + x, row * DOTS + y)[0]
                        rows[layer][y][x] = 0
                    side.one_palette(rows[other], places)
                cells[other][quarter] = (None, 0, 0, 0, 0)
                cells[layer][quarter] = (None, 0, front, 0, 0)
            else:
                for x, y in places:
                    rows[layer][y][x] = seen(side, (0, 1), column * DOTS + x, row * DOTS + y)[0]
                    rows[other][y][x] = 0
                cells[layer][quarter] = cells[other][quarter] = (None, 0, 0, 0, 0)
            for x, y in places:
                rows[layer][y][x] = dots.get((x, y)) or rows[layer][y][x]
            if palette is not None:
                for x, y in places:
                    if rows[layer][y][x] and rows[layer][y][x] // DOTS != palette:
                        rows[layer][y][x] = nearest(side, rows[layer][y][x], palette)
            side.one_palette(rows[layer], places)
        for n in (0, 1):
            side.mended[n, column, row] = look_class(rows[n], cells[n])


def nothing_shines_through(side, look_class):
    """Where layer 2 is added to layer 1, as falling water is, none of it is under dry land that was laid beside."""
    for column, row in side.cells:
        looks = [side.look(layer, column, row) for layer in (0, 1)]
        rows = [line[:] for line in looks[1].dots]
        for y in range(DOTS):
            for x in range(DOTS):
                if looks[0].dots[y][x] // DOTS in DRY and not looks[1].cells[y // 8 * 2 + x // 8][2]:
                    rows[y][x] = 0
        if rows != looks[1].dots:
            side.mended[1, column, row] = look_class(rows, [(None, 0, cell[2], 0, 0) for cell in looks[1].cells])


def worn(side, look_class):
    """Where a face of rock beside the place stops upright at the grass, the grass goes up it in a round, rough line."""
    top, foot = side.top * DOTS, (side.top + side.rows) * DOTS
    columns = sorted({column for column, _ in side.cells})
    new = {}

    def ground(x, y):
        """Whether it is grass there; None if it is neither that nor rock, which have one palette in part."""
        dot = seen(side, (0, 1), x, y)[0]
        _, green, blue = (side.colours[dot] >> part & 31 for part in (0, 5, 10))
        return None if dot // DOTS not in (GRASS, ROCK) else blue * 2.4 < green

    for column in columns:
        if column - 1 not in columns:
            continue
        for x in range(column * DOTS, column * DOTS + DOTS, 8):
            grass = []
            pairs = [[ground(at, y) for at in (x - 1, x)] for y in range(top, foot)]
            for out, rock in ((-1, 1), (1, 0)):         # the grass is on the left, or on the right
                for start, end in runs([pair[rock] is False and pair[1 - rock] for pair in pairs], 2):
                    if end - start < 14:
                        continue
                    beside = [seen(side, (0, 1), x - rock, top + y)[0] for y in range(start, end)]
                    if sum(not side.colours[dot] >> 10 & 31 for dot in beside) * 6 > end - start:
                        continue                                # its shadow: upright in the original
                    for y in range(start, end):
                        along = abs((y - start + .5) / (end - start) * 2 - 1)
                        deep = 1 + 9 * along ** 3 + 5 * (.5 + rough(91, y / 6, x, 2))
                        near = [x + far if out > 0 else x - 1 - far for far in range(7)]
                        grass = [seen(side, (0, 1), of, top + y)[0] for of in near if ground(of, top + y)] or grass
                        for far in range(round(deep) if grass else 0):
                            to = x - 1 - far if out > 0 else x + far
                            if to // DOTS in columns:
                                new[to, top + y] = grass[far % len(grass)]
    put(side, 1, new, look_class, 1)


def bare(side, look_class):
    """A plain brown that the foot of the cliffs has where the original always covers it: beside the place grass stands
    there."""
    new = {}
    for column, row in side.cells:
        if any(BARE in line for layer in (0, 1) for line in side.look(layer, column, row).dots):
            for y in range(row * DOTS, row * DOTS + DOTS):
                for x in range(column * DOTS, column * DOTS + DOTS):
                    if seen(side, (0, 1), x, y)[0] == BARE:
                        new[x, y] = GRASSES[int((dot_number(113, x, y) + 1) * 4.99)]
    put(side, 1, new, look_class, 1)


def trees(side, look_class):
    """Crowns along each stretch of leaves that the edge cuts."""
    stamps = crowns(side)
    adds = side.maps.layouts[side.layout][20] & 1           # what lies in layer 2 is added to layer 1, unless in front
    shaded = side.maps.layouts[side.layout][20] & 2         # the shade falls on layer 2 alone
    if adds:
        nothing_shines_through(side, look_class)
    worn(side, look_class)
    top, foot = side.top * DOTS, (side.top + side.rows) * DOTS
    for on_left, edge, out in edges(side, PAST):
        dots = [seen(side, (0, 1), edge, y) for y in range(top, foot)]
        leaves = [dot // DOTS == LEAVES for dot, _ in dots]
        beyond = [seen(side, (0, 1), edge + out, y)[0] // DOTS == LEAVES for y in range(top, foot)]
        for start, end in runs(leaves, 7):
            if end - start < 7 or sum(beyond[start:end]) > .8 * (end - start):
                continue
            of = [layer for (_, layer), leaf in zip(dots[start:end], leaves[start:end]) if leaf]
            layer = 1 if adds else 0 if shaded else max((0, 1), key=of.count)
            marks = [side.look(layer, edge // DOTS, y // DOTS).cells[y % DOTS // 8 * 2 + edge % DOTS // 8][2]
                     for y in range(top + start, top + end)]
            new = {}
            # A few dots go on as leaves do, so that no crown stands apart from the edge.
            for y in range(start, end):
                deep = 3 + round(3 * rough(31 + on_left, y / 5, 0, 2))
                for far in range(1, max(2, deep) + 1):
                    if leaves[y]:
                        dot = seen(side, (0, 1), edge - out * (far + 7), top + y)[0]
                        new[edge + out * far, top + y] = dot if dot // DOTS == LEAVES else dots[y][0]
            at, number = start - 4, 0
            while at < end - 8:
                kind = (number * 2 + start) % 3 if end - start > 40 else (number + start) % 2    # never the widest
                stamp = stamps[kind]
                high, wide = len(stamp), len(stamp[0])
                y = min(at, end + 7 - high) if end - start > high - 10 else (start + end - high) // 2
                over = round(wide * .5 + (4 + wide * .2) * rough(47 + on_left, (top + at) / 23, number, 2))
                for down in range(high):
                    for across in range(wide):
                        dot = stamp[down][across]
                        if dot:
                            x = edge - over + across if out > 0 else edge + over - wide + 1 + across
                            new[x, top + y + down] = dot
                at += 11 + round(4 * dot_number(53 + on_left, number, start))
                number += 1
            put(side, layer, new, look_class, 1 if layer else max(set(marks), key=marks.count))


def cliffs(side, look_class):
    """A face of rock that is cut goes on as it leaned and gets lower till it ends."""
    top, foot = side.top * DOTS, (side.top + side.rows) * DOTS
    for on_left, edge, out in edges(side, 0):

        def rocks(x):
            return [seen(side, (0, 1), x, y)[0] in ROCKS for y in range(top, foot)]

        here, before, beyond = rocks(edge), runs(rocks(edge - out * 9), 3), rocks(edge + out)
        for start, end in runs(here, 3):
            high = end - start
            if high < 12 or sum(beyond[start:end]) > .75 * high:
                continue
            near = [run for run in before if run[0] < end + 5 and run[1] > start - 5]
            was = min(near, key=lambda run: abs(run[0] + run[1] - start - end)) if near else (start, end)
            lean = max(.35, min(1.4, (start - was[0]) / 9))
            far_most = round(max(9, min(30, high * .5)))
            new = {}
            for far in range(1, far_most + 1):
                # The fringe of the snow above hangs down in tips; below, the rock goes back to where it was cut.
                up = start + lean * far + (3 * abs(rough(73, far / 2.3, start, 2)) + (far * 5 + start) % 4)
                down = end - .012 * far * far * high / 16 - 2 * rough(79, far / 5, start, 2)
                for y in range(max(0, round(up)), min(foot - top, round(down))):
                    back = far - 1 - (far - 1) % DOTS + DOTS        # the rock's own dots, a tile or two further in
                    dot = seen(side, (0, 1), edge + out * (far - back), top + y)[0]
                    row, inward = y, 1 if y < (start + end) / 2 else -1
                    while dot not in ROCKS and start - 40 < row < end + 40:
                        row += inward
                        dot = seen(side, (0, 1), edge + out * (far - back), top + row + far * 3 % 5 * inward)[0]
                    dot = dot if dot in ROCKS else ROCK * DOTS + 5
                    new[edge + out * far, top + y] = dot
            put(side, 0, new, look_class, palette=ROCK)


def banks(side, look_class):
    """The grass on a stream's bank, which the original has with black corners: its dots alone are laid in
    layer 1 and the bed of the stream goes on under them."""
    def bright(dot):
        return [side.colours[dot] >> part & 31 for part in (0, 5, 10)]

    def grass(dot):
        red, green, blue = bright(dot)
        return green >= red * .9 and blue * 2.4 < green and red + green > 14

    def quarter(column, row):
        """The dots of 8 by 8 of layer 2, by the quarter's own column and row."""
        look = side.look(1, column // 2, row // 2)
        return [look.dots[row % 2 * 8 + y][column % 2 * 8 + x] for y in range(8) for x in range(8)]

    found, beds = [], []
    for column, row in sorted(side.cells):
        corners = side.number(1, side.source(column, row)) in BANKS
        for n in range(4):
            place = column * 2 + n % 2, row * 2 + n // 2
            dots = quarter(*place)
            black = sum(sum(bright(dot)) < 8 for dot in dots)
            if corners and black and any(map(grass, dots)):
                found.append((place, dots))
            elif 0 not in dots and black < 20 and len({dot // DOTS for dot in dots}) == 1 \
                    and max(sum(bright(dot)) for dot in dots) < 50 and not any(map(grass, dots)):
                beds.append(place)
    new = {}
    for (column, row), dots in found:
        near = sorted(beds, key=lambda bed: (bed[0] - column) ** 2 + 2 * (bed[1] - row) ** 2)[:4]
        if not near or abs(near[0][0] - column) + abs(near[0][1] - row) > 6:
            continue
        bed = quarter(*near[(column * 7 + row * 5) % len(near)])
        at = column // 2, row // 2
        rows = [new.setdefault((n, *at), [line[:] for line in side.look(n, *at).dots]) for n in (0, 1)]
        for y in range(8):
            for x in range(8):
                to_x, to_y = column % 2 * 8 + x, row % 2 * 8 + y
                if grass(dots[y * 8 + x]):
                    rows[0][to_y][to_x] = rows[0][to_y][to_x] or dots[y * 8 + x]
                rows[1][to_y][to_x] = bed[y * 8 + x]
        for each in rows:
            side.one_palette(each, [(column % 2 * 8 + x, row % 2 * 8 + y) for y in range(8) for x in range(8)])
    for (layer, column, row), rows in new.items():
        cells = side.look(layer, column, row).cells
        side.mended[layer, column, row] = look_class(rows, [(None, 0, cell[2], 0, 0) for cell in cells])


def ragged(side, look_class):
    """Where the colours jump at the edge, or a tile or more past it, as they do nowhere near it, what is
    inside goes on past it to a round, rough end."""
    top, foot = side.top * DOTS, (side.top + side.rows) * DOTS

    def bright(x, y):
        dot = seen(side, (0, 1), x, y)[0]
        return [side.colours[dot] >> part & 31 for part in (0, 5, 10)] if dot else [0, 0, 0]

    past, by_hue = RAGGED[side.place]
    further = [(out < 0, column * DOTS, out) for column, out in STRAIGHT.get(side.place, ())]
    for on_left, edge, out in [*edges(side, past), *further]:
        jump, near, means = [], [], []
        for y in range(top, foot):
            row = [bright(edge + out * far, y) for far in range(-5, 7)]
            means.append([[sum(part) for part in zip(*half)] for half in (row[:6], row[6:])])
            apart = [sum(abs(a - b) for a, b in zip(one, other)) for one, other in zip(row, row[2:])]
            jump.append((apart[4] + apart[5]) / 2)              # over the edge
            near.append((sum(apart[:3]) + sum(apart[7:])) / 6)
        marks = []
        for y in range(foot - top):
            if (side.place, (top + y) // DOTS) in ALONE:
                marks.append(False)
                continue
            rows = range(max(0, y - 3), min(foot - top, y + 4))
            sums = [[sum(part) for part in zip(*(means[n][half] for n in rows))] for half in (0, 1)]
            other = sum(abs(a - b) for a, b in zip(*sums)) / len(rows) / 6     # how unlike the two sides are
            jumps, usual = sum(jump[n] for n in rows), sum(near[n] for n in rows)
            if by_hue:              # bluish rubble on a brown floor, both dark
                inner, outer = ((red - blue) / (red + green + blue + 1) for red, green, blue in sums)
                marks.append(abs(inner - outer) > .15)
            else:
                marks.append(jumps > 1.5 * usual + 4 * len(rows) or other > 11 and jumps > .9 * usual)
        new = {}
        for start, end in runs(marks, 5):
            high = end - start
            if high < 9:
                continue
            most = min(13, 4 + high * .3)
            for y in range(start, end):
                along = (y - start + .5) / high * 2 - 1
                deep = most * (1 - along * along) ** .5 + 5 * rough(97 + on_left, y / 5, start, 3)
                for far in range(1, round(deep) + 1):
                    dot = seen(side, (0, 1), edge - out * ((-far) % 14), top + y)[0]
                    if dot:
                        new[edge + out * far, top + y] = dot
        put(side, 1, new, look_class, 1)


def shade(side, look_class):
    """The shade of the trees is layer 3: a lit spot in it, or a dark one, that the edge cuts comes to a round end."""
    top, foot = side.top * DOTS, (side.top + side.rows) * DOTS
    rows = {}
    for on_left, edge, out in edges(side, 0):
        inner, outer = ([dot_at(side, 2, x, y) for y in range(top, foot)] for x in (edge, edge + out))
        for start, end in runs([one % 4 != other % 4 for one, other in zip(inner, outer)], 2):
            high = end - start
            if high < 4:
                continue
            most = min(44, 5 + high * .45)
            for y in range(start, end):
                along = (y - start + .5) / high * 2 - 1
                deep = most * (1 - along * along) ** .5 * (.8 + .5 * rough(103 + on_left, y / 13, start, 2))
                for far in range(1, round(deep + 2 * rough(107, y / 2, start, 1)) + 1):
                    x = edge + out * far
                    at = x // DOTS, (top + y) // DOTS
                    if at not in rows:
                        rows[at] = [line[:] for line in side.look(2, *at).dots]
                    rows[at][(top + y) % DOTS][x % DOTS] = inner[y]
    for (column, row), dots in rows.items():
        cells = side.look(2, column, row).cells
        side.mended[2, column, row] = look_class(dots, [(None, 0, cell[2], 0, 0) for cell in cells])


# How many tiles past the edge that is looked for, and whether the hue tells the two sides apart.
ALONE = ((0x093, 9),)                # rows with a thing of its own at the edge, a chest, that is not gone on with
STRAIGHT = {0x0DF: ((52, -1),)}      # rock that begins upright further out: the column, and which way it goes on
RUBBLE = (0x0DF,)                    # here the palette of the leaves is the floor's
RAGGED = {0x090: (0, False), 0x093: (0, False), 0x0DF: (3, True)}
BARE, GRASSES = 106, (103, 104, 103, 104, 103, 102, 103, 104, 103, 104)
BANKS = 259, 275, 290, 291, 306             # the tiles with such corners
# Places, a layer that the sides have to have, and what is done to them.
GROWN = (
    ((0x070, 0x092, 0x0A3, 0x150, 0x160, 0x161, 0x1B3), 0, banks),
    ((0x125, 0x126), 0, bare),
    ((0x070, 0x08E, 0x08F, 0x090, 0x092, 0x093, 0x125, 0x126), 0, trees),
    ((0x0F4, 0x104), 0, cliffs),
    (tuple(RAGGED), 0, ragged),
    ((0x093, 0x125, 0x126), 2, shade))
