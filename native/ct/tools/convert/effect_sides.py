"""effect_sides.py: what the pictures of a screen effect have beside the 256 dots that the original's screen showed
(src/btlgfx/effect_tile_maps.c lays them out).

Each is put together anew from the effect's own art, so that nothing in a wide window is seen twice: nets and bolts of
lightning from the strands that the effects' pictures are drawn with, and what leaves the picture goes on; discs, lumps
and bubbles as whole things, each with a time and a place of its own.

An effect gets for each of its pictures one picture for the quarter on the left and one or more for those on the right.
"""
import random
import struct

SIDE = 16                       # cells of a picture, across and down
EMPTY = (0xEE, 0, 0, 0, 0)      # tile, palette, priority, turned across, turned down
CELL = struct.Struct('<H4B')


def unpacked(data):
    """The pictures of an effect, each a list of rows of cells."""
    found = [cell if cell[0] != EMPTY[0] else EMPTY for cell in CELL.iter_unpack(data)]
    rows = [found[at:at + SIDE] for at in range(0, len(found), SIDE)]
    return [rows[at:at + SIDE] for at in range(0, len(rows), SIDE)]


def packed(picture):
    return b''.join(CELL.pack(*cell) for row in picture for cell in row)


def art(tile, across=0, down=0):
    return tile, 6, 1, across, down


class Plane:
    """Cells beside and in a picture: the picture has columns 0 to 15, what is composed goes on both sides of it."""

    def __init__(self, picture, first, end):
        self.first, self.end = first, end
        self.cells = {(x, y): cell for y, row in enumerate(picture) for x, cell in enumerate(row) if cell != EMPTY}

    def beside(self, x):
        return self.first <= x < 0 or SIDE <= x < self.end

    def quarters(self):
        """The pictures of the quarters but the first, from the left."""
        return [[[self.cells.get((left + x, y), EMPTY) for x in range(SIDE)] for y in range(SIDE)]
                for left in range(self.first, self.end, SIDE) if left != 0]


# ---- things that are whole: discs, lumps and bubbles ----

def round_thing(quadrant):
    """A thing that is the same on all four sides, from the tiles of its upper left quarter."""
    half = len(quadrant)
    out = {}
    for y, row in enumerate(quadrant):
        for x, tile in enumerate(row):
            if tile:
                for across in (0, 1):
                    for down in (0, 1):
                        out[-1 - (half - 1 - x) if not across else half - 1 - x,
                            -1 - (half - 1 - y) if not down else half - 1 - y] = art(tile, across, down)
    return out


def square(tiles):
    return {(x - 1, y - 1): art(*tiles[y][x]) for y in range(2) for x in range(2)}


# Where a thing's middle lies is a corner of cells; cells are counted from there.
DISCS = [round_thing(quadrant) for quadrant in (
    ((0, 0, 0x0A, 0x0C, 0x0E), (0, 0x28, 0x2A, 0x24, 0x24), (0x46, 0x48, 0x24, 0x24, 0x24),
     (0x66, 0x24, 0x24, 0x24, 0x24), (0x68, 0x24, 0x24, 0x24, 0x24)),
    ((0, 0x02, 0x04, 0x06), (0x20, 0x22, 0x24, 0x24), (0x40, 0x24, 0x24, 0x24), (0x60, 0x24, 0x24, 0x24)),
    ((0x4A, 0x2C, 0x2E), (0x6A, 0x24, 0x24), (0x6C, 0x24, 0x24)),
    ((0x42, 0x44), (0x62, 0x24)), ((0x64,),), ((0x26,),), ((0xAC,),))]
LUMPS = [round_thing(((0xAA,),)), square((((0x60,), (0x60, 1)), ((0x80,), (0x60, 1, 1))))] + [
    square((((tile,), (tile + 2 if tile != 0x6E else 0xA0,)), ((tile + 0x20,), (tile + 0x22 if tile != 0x6E else 0xC0,))))
    for tile in (0x62, 0x66, 0x6A, 0x6E, 0xA2, 0xA6)]


def put(plane, thing, x, y):
    """Only beside the picture: what is in it is there."""
    for (dx, dy), cell in thing.items():
        if plane.beside(x + dx) and 0 <= y + dy < SIDE:
            plane.cells[x + dx, y + dy] = cell


def size(thing):
    return max(dx for dx, _ in thing) + 1


def apart(one, other, gap):
    """Whether two round things, each x, y and half its size, leave a gap between them."""
    return (one[0] - other[0]) ** 2 + (one[1] - other[1]) ** 2 >= (one[2] + other[2] + gap) ** 2


def changing(pictures, chance, stages, known, births, gap):
    """Things that come and pass through their stages, one with each picture. `known` are those of the picture itself
    that reach over its edge, `births` the pictures in which one comes and about how high, for each side."""
    planes = [Plane(picture, -SIDE, 2 * SIDE) for picture in pictures]
    there = [[] for _ in range(len(pictures) + len(stages))]

    def live(birth, x, y, show):
        for stage in range(len(stages)):
            there[birth + stage].append((x, y, size(stages[stage])))
            if show and birth + stage < len(planes):
                put(planes[birth + stage], stages[stage], x, y)

    for birth, x, y in known:
        live(birth, x, y, True)
    most = size(max(stages, key=size))
    for first, own in zip((-SIDE + 2, SIDE + most), births):
        for birth, height in own:
            for attempt in range(400):
                x = first + chance.randrange(SIDE - most - 1)
                y = height + chance.randint(-1 - attempt // 60, 1 + attempt // 60)
                if 0 <= y < SIDE and all(apart((x, y, size(stage)), other, gap)
                                         for n, stage in enumerate(stages) for other in there[birth + n]):
                    live(birth, x, y, True)
                    break
    return [plane.quarters() for plane in planes]


def lump_births(pictures):
    """Where the pictures have a lump's first stage: picture, corner; and those that their edge cuts."""
    whole, cut = [], []
    for n, picture in enumerate(pictures):
        for y in range(1, SIDE):
            for x in range(SIDE + 1):
                own = [(dx, dy) for dx, dy in LUMPS[0] if 0 <= x + dx < SIDE]
                if all(picture[y + dy][x + dx] == LUMPS[0][dx, dy] for dx, dy in own):
                    (whole if len(own) == 4 else cut).append((n, x, y))
    return whole, cut


def bubbles(pictures, chance, quarters):
    """One picture that drifts by: other bubbles in the quarters that follow it."""
    plane = Plane(pictures[0], -SIDE, (quarters + 1) * SIDE)
    small = DISCS[5]
    there = [(0, 7, 1), (SIDE, 7, 1), (4, 3, 3), (3, 10, 2), (13, 11, 3), (14, 2, 1)]
    put(plane, small, 0, 7)
    put(plane, small, SIDE, 7)
    for left in range(-SIDE, (quarters + 1) * SIDE, SIDE):
        if left == 0:
            continue
        for thing in (2, 2, 3, 3, 4, 4, 5, 5, 6, 6):
            half = size(DISCS[thing])
            for _ in range(600):
                x, y = left + chance.randrange(SIDE), chance.randint(half, SIDE - 1 - half)
                own = x, y, half
                inside = x + half <= 0 or x - half >= SIDE
                if inside and x - half >= plane.first and x + half <= plane.end \
                        and all(apart(own, other, 0.4) for other in there):
                    there.append(own)
                    put(plane, DISCS[thing], x, y)
                    break
    return [plane.quarters()]


# ---- lightning ----

def strand(end, *tiles):
    """A piece of a bolt from the corner (0, 0): where it ends, and its cells: across, down and the tile."""
    return end, tuple(tiles)


# Drawn from the lower left to the upper right, or upward.
THIN = [
    strand((0, -1), (-1, -1, 0x00), (0, -1, 0x02)), strand((0, -1), (-1, -1, 0x04), (0, -1, 0x06)),
    strand((1, -1), (0, -1, 0x0A)), strand((1, -1), (0, -1, 0x28)),
    strand((1, -1), (0, -1, 0x2A)), strand((1, 0), (0, -1, 0x0C), (0, 0, 0x2C)),
    strand((1, 0), (0, -1, 0x0E), (0, 0, 0x2E)), strand((1, -2), (0, -2, 0x20), (0, -1, 0x40)),
    strand((2, -1), (0, -1, 0x24), (1, -1, 0x26))]
THICK = [
    strand((1, -2), (-1, -2, 0x60), (0, -2, 0x62), (-1, -1, 0x80), (0, -1, 0x82)),
    strand((2, -2), (1, -2, 0x6A), (0, -1, 0x88), (1, -1, 0x8A)),
    strand((2, -2), (0, -2, 0x6C), (1, -2, 0x6E), (0, -1, 0x8C), (1, -1, 0x8E)),
    strand((1, -2), (0, -2, 0xA0), (1, -2, 0xA2), (0, -1, 0xC0)),
    strand((2, -2), (0, -2, 0xA4), (1, -2, 0xA6), (0, -1, 0xC4), (1, -1, 0xC6)),
    strand((2, -1), (0, -2, 0xA8), (1, -2, 0xAA), (0, -1, 0xC8), (1, -1, 0xCA)),
    strand((2, -1), (0, -1, 0xAC), (1, -1, 0xAE), (0, 0, 0xCC))]

# Two that end short of their corner: the pictures have them, but none are laid.
SHORT = [strand((1, -1), (0, -1, 0x08)), strand((1, -1), (0, -1, 0x22))]


def every_way(strands):
    """Turned to all sides, and from the other end."""
    out = []
    for end, tiles in strands:
        for across in (0, 1):
            for down in (0, 1):
                turned = [(-1 - x if across else x, -1 - y if down else y, art(tile, across, down))
                          for x, y, tile in tiles]
                ex, ey = -end[0] if across else end[0], -end[1] if down else end[1]
                out.append(((ex, ey), tuple(turned)))
                out.append(((-ex, -ey), tuple((x - ex, y - ey, cell) for x, y, cell in turned)))
    return out


class Bolts:
    """Lightning beside a picture, on the corners of its cells."""

    def __init__(self, picture, chance, strands, first=-SIDE, end=2 * SIDE, round_down=False):
        self.plane = Plane(picture, first, end)
        self.chance = chance
        self.ways = every_way(strands)
        self.round_down = round_down
        self.nodes = {}                 # corners that a strand comes to, on each side of the picture
        self.open = []                  # and those from which one has to go on
        cells = self.plane.cells
        whole = every_way(THIN + THICK + SHORT)
        for x, y in sorted(cells):
            if x not in (0, SIDE - 1):
                continue
            out = -1 if x == 0 else 1
            for (ex, ey), tiles in whole:
                for tx, ty, cell in tiles:
                    if cell != cells[x, y]:
                        continue
                    ox, oy = x - tx, y - ty
                    own = [(ox + dx, oy + dy, c) for dx, dy, c in tiles]
                    if not all(cells.get((cx, cy)) == c for cx, cy, c in own
                               if 0 <= cx < SIDE and 0 <= cy < SIDE):
                        continue
                    for cx, cy, c in own:
                        if self.plane.beside(cx) and 0 <= cy < SIDE:
                            self.plane.cells[cx, cy] = c
                    edge = 0 if out < 0 else SIDE
                    if (ex + ox - edge) * out >= 0:
                        self.start(ex + ox, ey + oy, out)
        self.open = sorted(set(self.open))

    def start(self, x, y, out):
        self.nodes.setdefault((x, y), out)
        if 0 < y < SIDE or self.round_down:
            self.open.append((x, y, out))

    def free(self, x, y):
        if self.round_down:
            y %= SIDE
        return (x, y) not in self.plane.cells

    def walk(self, start, goal, out, most, joins=True, ends=False, loose=0.8):
        """Strands from a corner toward a goal, until they come to the edge or, if it `joins`, to another bolt: the
        corners and the cells, or None if there is no way. With `ends` it may end anywhere."""
        x, y = start
        cells, corners = {}, [start]
        last = None
        left, right = (self.plane.first, 0) if out < 0 else (SIDE, self.plane.end)
        for _ in range(most):
            choices, weights = [], []
            for (ex, ey), tiles in self.ways:
                nx, ny = x + ex, y + ey
                if not left <= nx <= right or (nx, ny) in corners:
                    continue
                if not self.round_down and not 0 <= ny <= SIDE:
                    continue
                own = [(x + tx, y + ty, cell) for tx, ty, cell in tiles]
                if any(not left <= cx < right or (cx, cy) in cells or not self.free(cx, cy)
                       or not self.round_down and not 0 <= cy < SIDE for cx, cy, _ in own):
                    continue
                length = (ex * ex + ey * ey) ** 0.5
                gx, gy = goal[0] - x, goal[1] - y
                far = (gx * gx + gy * gy) ** 0.5 or 1
                toward = (ex * gx + ey * gy) / length / far
                along = 0 if last is None else (ex * last[0] + ey * last[1]) / length / (last[0] ** 2 + last[1] ** 2) ** 0.5
                if along < -0.1:
                    continue
                choices.append(((ex, ey), (nx, ny), own))
                weights.append(2.718 ** ((toward * 2.2 + along) / loose) * (0.35 if 0 in (ex, ey) else 1))
            if not choices:
                return None
            last, (x, y), own = self.chance.choices(choices, weights)[0]
            cells.update({(cx, cy): cell for cx, cy, cell in own})
            corners.append((x, y))
            if x in (left, right) and x not in (0, SIDE) or not self.round_down and y in (0, SIDE):
                return corners, cells
            if joins and self.nodes.get((x, y % SIDE if self.round_down else y)) == out:
                return corners, cells
        return (corners, cells) if ends else None

    def crowded(self, cells, ends):
        """How many of the cells lie next to another bolt, away from the new one's ends."""
        count = 0
        for x, y in cells:
            if any(abs(x - ex) + abs(y - ey) < 3 for ex, ey in ends):
                continue
            count += any(not self.free(x + dx, y + dy) and (x + dx, y + dy) not in cells
                         for dx in (-1, 0, 1) for dy in (-1, 0, 1))
        return count

    def take(self, corners, cells, out):
        for (x, y), cell in cells.items():
            self.plane.cells[x, y % SIDE if self.round_down else y] = cell
        for x, y in corners:
            self.nodes[x, y % SIDE if self.round_down else y] = out

    def share(self, out):
        """How much of a side is not empty."""
        columns = range(self.plane.first, 0) if out < 0 else range(SIDE, self.plane.end)
        return sum((x, y) in self.plane.cells for x in columns for y in range(SIDE)) / (len(columns) * SIDE)

    def go_on(self, most=60, ends=False, reach=SIDE):
        """What leaves the picture goes on: to the end of the side, or for a few strands."""
        for x, y, out in self.open:
            for _ in range(300):
                goal = x + out * reach, y + self.chance.randint(-9, 9)
                if not self.round_down:
                    goal = goal[0], max(-2, min(SIDE + 2, goal[1]))
                way = self.walk((x, y), goal, out, most, ends=ends)
                if way and len(way[0]) > 2:
                    self.take(*way, out)
                    break

    def net(self, share):
        """More bolts between those that are there, until so much of each side is filled."""
        for out in (-1, 1):
            left, right = (self.plane.first, 0) if out < 0 else (SIDE, self.plane.end)
            tries = 0
            while self.share(out) < share and tries < 900:
                tries += 1
                own = sorted(corner for corner, side in self.nodes.items() if side == out
                             and left < corner[0] < right)
                if own and (tries % 3 or self.round_down):
                    start = self.chance.choice(own)
                else:
                    start = self.chance.randrange(left + 1, right), self.chance.choice((0, SIDE))
                if own and (tries % 2 or self.round_down):
                    goal = self.chance.choice(own)
                else:
                    goal = self.chance.randrange(left, right), self.chance.choice((-1, SIDE + 1))
                if abs(goal[0] - start[0]) + abs(goal[1] - start[1]) < 6:
                    continue
                way = self.walk(start, goal, out, 40)
                if not way or len(way[0]) < 5 or self.crowded(way[1], (way[0][0], way[0][-1])) > tries // 400:
                    continue
                if abs(way[0][0][0] - way[0][-1][0]) + abs(way[0][0][1] - way[0][-1][1]) < 6:
                    continue
                self.take(*way, out)


def filled(pictures):
    return sum(cell != EMPTY for picture in pictures for row in picture for cell in row) / len(pictures) / SIDE ** 2


def nets(pictures, chance, strands=THIN, quarters=1, round_down=False, share=None):
    sides = []
    for picture in pictures:
        bolts = Bolts(picture, chance, strands, -SIDE, (quarters + 1) * SIDE, round_down)
        bolts.go_on()
        bolts.net(share if share is not None else filled([picture]))
        sides.append(bolts.plane.quarters())
    return sides


def running(pictures, chance, turns):
    """Bolts that run over the sides from picture to picture, as those in the middle do; each of `turns` is a row of
    pictures in which some come and go. What leaves the picture goes on for a little way."""
    sides = [None] * len(pictures)
    for first, end in turns:
        ways = []
        for out in (-1, 1):
            own = Bolts([[EMPTY] * SIDE for _ in range(SIDE)], chance, THIN + THICK)
            left = own.plane.first if out < 0 else SIDE
            for start in (0, 2, 4, 6):
                for _ in range(300):
                    begin = left + chance.randrange(3, SIDE - 3), chance.randrange(2, SIDE - 2)
                    goal = left + chance.randrange(SIDE), chance.choice((-3, SIDE + 3))
                    way = own.walk(begin, goal, out, 30, joins=False, loose=1)
                    if way and len(way[0]) >= 7:
                        ways.append((first + start, way[0], way[1]))
                        own.take(*way, out)
                        break
        for n in range(first, end):
            bolts = Bolts(pictures[n], chance, THIN + THICK)
            bolts.go_on(3, ends=True)
            for start, corners, cells in ways:
                steps = len(corners) - 1
                head = (n - start) * 2 + 1
                tail = head - 4
                if head <= 0 or tail >= steps:
                    continue
                own = strands_between(corners, cells, max(tail, 0), min(head, steps))
                if all(bolts.free(x, y) for x, y in own):
                    bolts.plane.cells.update(own)
            sides[n] = bolts.plane.quarters()
    return sides


def strands_between(corners, cells, first, end):
    """The cells of a way's strands from one of its corners to another: each has those it was laid with, in order."""
    order = list(cells.items())
    out, at = {}, 0
    for n, (one, other) in enumerate(zip(corners, corners[1:])):
        step = other[0] - one[0], other[1] - one[1]
        for (ex, ey), tiles in WAYS:
            count = len(tiles)
            if (ex, ey) == step and [((one[0] + x, one[1] + y), cell) for x, y, cell in tiles] == order[at:at + count]:
                if first <= n < end:
                    out.update(order[at:at + count])
                at += count
                break
    return out


WAYS = every_way(THIN + THICK)


# ---- the effects ----

DISC_KNOWN = ((2, 12, 12), (5, 2, 14), (6, 13, 0))
DISC_BIRTHS = (((1, 9), (2, 3), (4, 12), (5, 5), (7, 10), (9, 3)),
               ((0, 11), (3, 5), (4, 8), (6, 12), (8, 4), (10, 10)))


def discs(pictures, chance):
    """A picture that is all one colour is so on its sides."""
    sides = changing(pictures, chance, DISCS, DISC_KNOWN, DISC_BIRTHS, 0.9)
    return [[picture, picture] if all(row == picture[0] for row in picture) and picture[0][0] != EMPTY else own
            for picture, own in zip(pictures, sides)]


def lumps(pictures, chance):
    whole, cut = lump_births(pictures)
    births = [(birth, y) for birth, _, y in whole + cut]
    return changing(pictures, chance, LUMPS, cut, (births, births), 0.42)


def bolts_all_over(pictures, chance):
    sides = running(pictures[:20], chance, ((0, 10), (10, 20)))
    return sides + nets(pictures[20:], chance)


EFFECT_SIDES = {
    0x00: (discs, 1), 0x66: (discs, 2),
    0x02: (nets, 1), 0x3E: (nets, 1),
    0x23: (lambda pictures, chance: nets(pictures, chance, THICK, share=0), 1),
    0x29: (lambda pictures, chance: nets(pictures, chance, round_down=True), 1),
    0x3D: (lambda pictures, chance: nets(pictures, chance, quarters=4), 1),
    0x22: (bolts_all_over, 1), 0x48: (bolts_all_over, 1),
    0x1C: (lumps, 1), 0x3F: (lumps, 1), 0x77: (lumps, 1),
    0x2B: (lambda pictures, chance: bubbles(pictures, chance, 3), 1),
    0x3A: (lambda pictures, chance: bubbles(pictures, chance, 3), 1),
    0x70: (lambda pictures, chance: bubbles(pictures, chance, 3), 1)}


def sides_of(effect, data, seed=None):
    """The effect's side pictures, those of one picture after those of another, from the left."""
    if effect not in EFFECT_SIDES:
        return []
    make, chosen = EFFECT_SIDES[effect]
    return make(unpacked(data), random.Random(seed or chosen))


def side_blocks(maps):
    return [b''.join(packed(picture) for own in sides_of(effect, data) for picture in own)
            for effect, data in enumerate(maps)]
