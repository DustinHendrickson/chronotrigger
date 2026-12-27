"""scene_race_land.py: the race's land for a wide window. No part itself: scene_race.py calls `wide_land`.

The cartridge has a square of land with each thing in it once, and a wide window sees so much of the land that the same
heap stood in a row twenty times. The art is made of single things on a ground of two tiles that take turns by chance:
a heap of rubble that is laid over itself to larger ones, bushes, lights, holes, a ledge, the road's edges, its white
dashes and dirt on it. Here a land is laid out from these things: no two large heaps are piled alike, the ledges wander
and end, the road's edges run in and out, and dirt lies in different shapes. By chance, but the same each time.
"""
import random

WIDE, HIGH = 64, 128                    # tiles of the art
GROUND, NOTHING = (71, 87), 0xFF        # the ground's tiles; a dot of a thing that is not there
ROAD_FIRST, ROAD_LAST = 18, 45          # rows that belong to the road
# the art's things: where they are, in tiles, and how large
HEAP, HALF_HEAP = (1, 57, 8, 7), (0, 72, 7, 7)
LIGHT, GLOW, BUSH = (9, 1, 4, 4), (54, 1, 2, 2), (31, 1, 4, 2)
SMALL = [((17, 3, 2, 2), 3), ((25, 2, 3, 2), 3), ((32, 8, 2, 2), 2), ((50, 8, 2, 2), 2), ((53, 8, 2, 2), 2),
         ((54, 45, 3, 3), 3), ((21, 67, 3, 3), 2), ((56, 0, 1, 1), 5), ((59, 13, 3, 3), 2)]
# a ledge's columns, from its upper edge down: level, two that take turns; rising; falling; its first two, its last one
LEVEL, RISES, FALLS = ((75, 91), (76, 92)), (94, 110, 126), (93, 109, 125)
LEDGE_BEGINS, LEDGE_ENDS = (94, 92), 93
# the road's: rows of its two kinds of rows, its edges, dashes, dirt
SURFACE = ((88, 89, 90), (104, 105, 106))
UPPER, UPPER_BEFORE, UPPER_DOWN = (100, 101, 102), 107, 108
LOWER, LOWER_BEFORE, LOWER_UP = (116, 117, 118), 123, 124
DASH_FIRST, DASH = 29, ((56, 57, 58), (72, 73, 74), (61, 62, 63), (77, 78, 79))
SPLASH = ((119, 120, 121, 122), (103, 95, 111, 127))
CORNERS = (3, 15, 4, 16)                # of a slab of dirt that stands on its corner
SLABS = [(1, 1), (2, 1), (1, 2), (2, 2), (3, 1), (1, 3), (3, 2)]


class Land:
    def __init__(self, art, tiles, side):
        self.art, self.side, self.chance = art, side, random.Random(5)
        self.tiles = [tiles[at:at + 64] for at in range(0, len(tiles), 64)]
        self.number = {}
        for number, tile in enumerate(self.tiles):
            self.number.setdefault(tile, number)
        self.laid = {}                  # by a tile of the land and one of a thing: the tile that they make
        self.out = [self.chance.choice(GROUND) for _ in range(side * side)]
        self.taken = bytearray(side * side)

    def thing(self, x, y, wide, high):
        """Cuts a thing out of the ground that it is drawn on: its tiles by their places, NOTHING where the ground
        reaches in from its edge."""
        dots = {}
        for row in range(high):
            for column in range(wide):
                number = self.art[(y + row) * WIDE + (x + column) % WIDE]
                for at, dot in enumerate(self.tiles[number]):
                    place = column * 8 + at % 8, row * 8 + at // 8
                    dots[place] = dot, dot in (self.tiles[one][at] for one in GROUND)
        edge = [(a, b) for a, b in dots if a in (0, wide * 8 - 1) or b in (0, high * 8 - 1)]
        bare = set()
        while edge:
            place = edge.pop()
            if place in dots and place not in bare and dots[place][1]:
                bare.add(place)
                a, b = place
                edge += [(a + 1, b), (a - 1, b), (a, b + 1), (a, b - 1)]
        out = {}
        for row in range(high):
            for column in range(wide):
                tile = bytes(NOTHING if (column * 8 + at % 8, row * 8 + at // 8) in bare
                             else dots[column * 8 + at % 8, row * 8 + at // 8][0] for at in range(64))
                if any(dot != NOTHING for dot in tile):
                    out[column, row] = tile
        return out

    def lay(self, thing, x, y):
        """Lays a thing over what is there."""
        for (column, row), tile in thing.items():
            at = (y + row) % self.side * self.side + (x + column) % self.side
            pair = self.out[at], tile
            if pair not in self.laid:
                under = self.tiles[pair[0]]
                new = bytes(b if a == NOTHING else a for a, b in zip(tile, under))
                if new not in self.number:
                    self.number[new] = len(self.tiles)
                    self.tiles.append(new)
                self.laid[pair] = self.number[new]
            self.out[at] = self.laid[pair]

    def is_free(self, x, y, wide, high, room):
        return all(not self.taken[(y + row) % self.side * self.side + (x + column) % self.side]
                   for row in range(-room, high + room) for column in range(-room, wide + room))

    def take(self, x, y, wide, high):
        for row in range(high):
            for column in range(wide):
                self.taken[(y + row) % self.side * self.side + (x + column) % self.side] = 1

    def strew(self, make, count, room, rows=None):
        """Lays `count` things, each made anew by make(), where there is room for them, in all rows or in some."""
        for _ in range(count):
            parts, wide, high = make()
            for _ in range(60):
                x, y = self.chance.randrange(self.side), self.chance.randrange(*rows or (self.side,))
                if self.is_free(x, y, wide, high, room):
                    self.take(x, y, wide, high)
                    for thing, across, down in parts:
                        self.lay(thing, x + across, y + down)
                    break

    def put(self, x, y, tiles):
        """A column of the art's own tiles, down from a place; what was there is gone."""
        for row, tile in enumerate(tiles):
            self.out[(y + row) % self.side * self.side + x % self.side] = tile

    def ledge(self, x, home, length):
        """A ledge that wanders up and down, but not far from the row `home`."""
        chance, y, way, left = self.chance, home, LEVEL, 3
        columns = [(0, y + 1, LEDGE_BEGINS[:1]), (1, y, LEDGE_BEGINS)]
        for column in range(2, length):
            if left == 0:
                before = way
                while way is before:
                    up, down = 2 if y > home - 8 else 0, 2 if y < home + 8 else 0
                    way = chance.choices((LEVEL, RISES, FALLS), (3, up, down))[0]
                left = chance.choice((1, 1, 2, 2, 3, 4)) if way is not LEVEL else chance.choice((1, 2, 3, 4, 5, 7))
                y -= way is RISES and before is LEVEL
                y += before is FALLS and way is LEVEL
            elif way is not LEVEL:
                y += 1 if way is FALLS else -1
            left -= 1
            columns.append((column, y, LEVEL[column & 1] if way is LEVEL else way))
        y += way is FALLS
        columns += [(length, y, LEVEL[0]), (length + 1, y + 1, (LEDGE_ENDS,))]
        for column, top, tiles in columns:
            self.put(x + column, top, tiles)
            self.take(x + column, top - 1, 1, 5)

    def ledges(self):
        """They lie one above the other, each row of them with gaps at other places."""
        home = ROAD_LAST + 34
        while home < self.side + ROAD_FIRST - 26:
            x = first = self.chance.randrange(self.side)
            while x < first + self.side - 60:
                length = min(self.chance.randrange(30, 150), first + self.side - 14 - x)
                self.ledge(x, home + self.chance.randrange(-4, 5), length)
                x += length + self.chance.randrange(12, 90)
            home += self.chance.randrange(28, 46)

    # ---- the road ----

    def edge(self, rows):
        """The row of the road's edge in each column, within `rows`, and what it does there: 1 before it goes down by
        one, 2 where it does. The first columns and the last ones are level: the white line is there."""
        chance, side = self.chance, self.side
        level = rows[1]
        out, y = [], level
        while len(out) < side:
            run = chance.choice((2, 3, 4, 5, 6, 8, 10, 12))
            out += [[y, 0] for _ in range(run)]
            new = level if len(out) > side - 30 else chance.choice([row for row in rows if 0 < abs(row - y) < 3])
            if new > y:
                out[-1][1] = 1
                out += [[row, 2] for row in range(y, new)]
            out += [[row, 0] for row in range(y - 1, new, -1) for _ in range(chance.choice((1, 2, 2, 3)))]
            y = new
        return out[:side - 8] + [[level, 0]] * 8

    def road(self):
        side, chance = self.side, self.chance
        # the lower edge is the upper one seen from below: there it is the way up that has tiles of its own
        above, below = self.edge(range(20, 24)), self.edge(range(-42, -38))
        for x in range(side):
            top, step = above[x]
            upper = UPPER_DOWN if step == 2 else UPPER_BEFORE if step == 1 else UPPER[x % 3]
            foot, step = below[x]
            lower = LOWER_UP if step == 2 else LOWER_BEFORE if step == 1 else LOWER[x % 3]
            self.put(x, top, [upper] + [SURFACE[row & 1][x % 3] for row in range(top + 1, -foot)] + [lower])
        self.dashes()
        self.dirt()

    def dashes(self):
        x = self.chance.randrange(6, 12)
        while x < self.side - 20:
            length = self.chance.randrange(9, 16)
            for column in range(length):
                part = 0 if column == 0 else 2 if column == length - 1 else 1
                self.put(x + column, DASH_FIRST, [row[part] for row in DASH])
            x += length + self.chance.randrange(8, 19)

    def dirt(self):
        """Slabs of all shapes and splashes take turns, on both sides of the road by chance."""
        x, order, last = 6, [], None
        while x < self.side - 14:
            if not order:
                order = SLABS + [None, None]
                self.chance.shuffle(order)
                if order[-1] == last:
                    order.reverse()
            shape = last = order.pop()
            high = 2 if shape is None else sum(shape)
            free = [y for y in range(25, 40 - high) if y + high <= DASH_FIRST or y >= DASH_FIRST + len(DASH)]
            y = self.chance.choice(free)
            if shape is None:
                for column in range(4):
                    self.put(x + column, y, [row[column] for row in SPLASH])
            else:
                self.slab(x + shape[0], y, *shape)
            x += self.chance.randrange(9, 26)

    def slab(self, x, y, left, right):
        """A slab whose upper corner is between two columns, so many tiles long down to the left and to the right."""
        for row in range(left + right):
            begin = -row - 1 if row < left else row - 2 * left
            end = row if row < right else 2 * right - row - 1
            for column in range(begin, end + 1):
                tile = self.chance.choice(GROUND)
                if column == begin:
                    tile = CORNERS[0 if row < left else 2]
                elif column == end:
                    tile = CORNERS[1 if row < right else 3]
                self.out[(y + row) * self.side + (x + column) % self.side] = tile


def wide_land(art, tiles, side):
    """The land, `side` tiles each way, as numbers of tiles, and those tiles: the art's own first."""
    land = Land(art, tiles, side)
    chance = land.chance
    heaps = [land.thing(*HEAP)] * 5 + [land.thing(*HALF_HEAP)]
    small = [(land.thing(*place), place[2:]) for place, often in SMALL for _ in range(often)]

    def one(place):
        thing = land.thing(*place)
        return lambda: ([(thing, 0, 0)], place[2], place[3])

    def pile(least, most):
        """Heaps over each other, the nearer ones over those behind; each lies against one that is there."""
        places = [(0, 0)]
        while len(places) < least or len(places) < most and chance.random() < 0.7:
            # not far from the first one, so that they make a heap and no row
            across, down = min(chance.choices(places, k=2), key=lambda place: abs(place[0]) + 2 * abs(place[1]))
            across += chance.choice((-5, -4, -4, -3, -1, 0, 1, 3, 4, 4, 5))
            down += chance.choice((-4, -3, -2, -1, 0, 0, 1, 2, 3, 4))
            if all(abs(across - a) + abs(down - b) > 3 for a, b in places):
                places.append((across, down))
        left, top = min(a for a, _ in places), min(b for _, b in places)
        parts = [(chance.choice(heaps), a - left, b - top) for a, b in sorted(places, key=lambda place: place[1])]
        return parts, max(a for _, a, _ in parts) + HEAP[2], max(b for _, _, b in parts) + HEAP[3]

    def bit():
        thing, (wide, high) = chance.choice(small)
        return [(thing, 0, 0)], wide, high

    land.take(0, ROAD_FIRST, side, ROAD_LAST - ROAD_FIRST + 1)
    land.road()
    land.ledges()
    squares = side * side // (64 * 64)
    # most of what is seen well lies next to the road
    for rows in ((-10, ROAD_FIRST - 6), (ROAD_LAST + 1, ROAD_LAST + 14)):
        land.strew(lambda: pile(5, 9), side // 100, 0, rows)
        land.strew(lambda: pile(1, 4), side // 50, 0, rows)
        land.strew(one(LIGHT), side // 60, 1, rows)
    land.strew(lambda: pile(7, 12), squares * 2 // 3, 2)
    land.strew(lambda: pile(4, 7), squares // 2, 2)
    land.strew(lambda: pile(2, 4), squares * 3 // 2, 1)
    land.strew(lambda: pile(1, 1), squares // 2, 1)
    land.strew(one(LIGHT), squares * 2, 2)
    land.strew(one(GLOW), squares * 3, 1)
    land.strew(one(BUSH), squares * 3, 1)
    land.strew(bit, squares * 9, 0)
    return land.out, b''.join(land.tiles)
