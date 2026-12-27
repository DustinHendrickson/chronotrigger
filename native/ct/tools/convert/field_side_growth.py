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
                if any(rows[layer][y][x] and rows[layer][y][x] // DOTS != LEAVES for x, y in places):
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
            pairs = [[ground(at, y) for at in (x - 1, x)] for y in range(top, foot)]
            for out, rock in ((-1, 1), (1, 0)):         # the grass is on the left, or on the right
                for start, end in runs([pair[rock] is False and pair[1 - rock] for pair in pairs], 2):
                    if end - start < 14:
                        continue
                    for y in range(start, end):
                        along = abs((y - start + .5) / (end - start) * 2 - 1)
                        deep = 1 + 9 * along ** 3 + 5 * (.5 + rough(91, y / 6, x, 2))
                        for far in range(round(deep)):
                            to = x - 1 - far if out > 0 else x + far
                            of = x + far % 7 if out > 0 else x - 1 - far % 7
                            if ground(of, top + y) and to // DOTS in columns:
                                new[to, top + y] = seen(side, (0, 1), of, top + y)[0]
    put(side, 1, new, look_class, 1)


def trees(side, look_class):
    """Crowns along each stretch of leaves that the edge cuts."""
    stamps = crowns(side)
    adds = side.maps.layouts[side.layout][20] & 1           # what lies in layer 2 is added to layer 1, unless in front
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
            layer = 1 if adds else max((0, 1), key=of.count)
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


GROWN = (((0x070, 0x08E, 0x08F, 0x090, 0x092, 0x093, 0x125, 0x126), trees), ((0x0F4, 0x104), cliffs))
