"""world_sky.py: layer 3 of the worlds for a wide window. The console's clouds, mist and snow come round after 512
dots, which such a window shows twice. Here they are laid out anew, four times as long: the clouds one by one, each
whole, where chance puts them, and the loose flakes one by one too; driving snow in patches that are grown until all
along their edge there are only tiles side by side that are so in the art itself; mist in bands that hardly touch,
each a strip of its own that is put together from stretches of the art (scene_planes.py). Chance is the same each
time."""
import random

from convert.scene_planes import Ground, apart

WIDE, HIGH, SQUARE, LONG = 64, 32, 32, 256      # cells: the console's map in two squares, and what is made
CLOUDS, MIST, FLAKES, SNOW = 0, 1, 3, 4         # numbers of the maps
CLOUD_TRIES, GAP = 6, 2                         # places tried for each cloud, the best taken; cells between two
WOVEN_TRIES, PATTERN_SIDE = 500, 2
BANDS = (0, 6, 8, 14, 16, 17, 23, 25, 31, 32)   # rows of the mist: where one band ends and the next begins
STRETCH = (9, 25)                               # columns of the art that stay together
CHOICE = 5                                      # where the next stretch can begin: so many of the best fitting columns
TORN = range(59, 64)                            # columns in which the art breaks off


def rows_of(cells):
    """The two squares side by side, row by row."""
    return [cells[SQUARE * SQUARE * (x // SQUARE) + SQUARE * y + x % SQUARE] for y in range(HIGH) for x in range(WIDE)]


def clouds_of(cells, empty):
    """Every cloud once for each time it is there: a dictionary from (column, row) to its cell."""
    left = {(n % WIDE, n // WIDE) for n, cell in enumerate(cells) if cell != empty}
    out = []
    while left:
        first = min(left)
        cloud, edge = {}, [((0, 0), first)]
        left.discard(first)
        while edge:
            (across, down), (x, y) = edge.pop()
            cloud[across, down] = cells[y * WIDE + x]
            for right in (-1, 0, 1):
                for lower in (-1, 0, 1):
                    near = ((x + right) % WIDE, (y + lower) % HIGH)
                    if near in left:
                        left.discard(near)
                        edge.append(((across + right, down + lower), near))
        out.append(cloud)
    return out


def scattered(cells):
    chance = random.Random(4)
    empty = max(set(cells), key=cells.count)
    clouds = clouds_of(cells, empty) * (LONG // WIDE)
    chance.shuffle(clouds)
    out, taken, middles = [empty] * (LONG * HIGH), set(), []

    def far(x, y):
        """How far the nearest cloud is, a row counting as two columns: they are wider than high."""
        return min((min((x - a) % LONG, (a - x) % LONG) ** 2 + 4 * min((y - b) % HIGH, (b - y) % HIGH) ** 2
                    for a, b in middles), default=0)

    for cloud in clouds:
        places = []
        while len(places) < CLOUD_TRIES:
            x, y = chance.randrange(LONG), chance.randrange(HIGH)
            if not any(((x + a) % LONG, (y + b) % HIGH) in taken for a, b in cloud):
                places.append((far(x, y), x, y))
        _, x, y = max(places)
        middles.append((x, y))
        for (a, b), cell in cloud.items():
            out[(y + b) % HIGH * LONG + (x + a) % LONG] = cell
            taken.update(((x + a + right) % LONG, (y + b + lower) % HIGH)
                         for right in range(-GAP, GAP + 1) for lower in range(-GAP, GAP + 1))
    return out


def strewn(cells):
    out = cells * (LONG // WIDE)
    random.Random(4).shuffle(out)
    return out


def seen(cell, tiles):
    """A cell's rows of dots."""
    at = 64 * (cell & 0x3FF)
    rows = [tiles[at + 8 * y:at + 8 * y + 8] for y in range(8)]
    rows = rows[::-1] if cell & 0x8000 else rows
    return [row[::-1] for row in rows] if cell & 0x4000 else rows


def stretches(edges, chance):
    """Which columns follow each other in a strip that is LONG columns long. `edges`: for each column its first and its
    last dots."""
    whole = [x for x in range(WIDE) if x not in TORN]
    early = range(TORN[0] - STRETCH[0])
    best = {x: sorted((other for other in early if other != x + 1),
                      key=lambda other: apart(edges[x][1], edges[other][0]))[:CHOICE] for x in whole}
    out = [chance.choice(early)]
    while len(out) < LONG:
        for _ in range(chance.randrange(*STRETCH)):
            if out[-1] + 1 in TORN:
                break
            out.append(out[-1] + 1)
        out.append(chance.choice([other for other in best[out[-1]] if other not in out[-4 * STRETCH[0]:]]
                                 or best[out[-1]]))
    return out[:LONG]


def banded(cells, tiles):
    chance = random.Random(4)
    out = []
    for first, end in zip(BANDS, BANDS[1:]):
        def edge(column, dot):
            return [row[dot] or None for y in range(first, end) for row in seen(cells[WIDE * y + column], tiles)]

        order = stretches([(edge(x, 0), edge(x, 7)) for x in range(WIDE)], chance)
        out += [cells[WIDE * y + column] for y in range(first, end) for column in order]
    return out


def woven(cells):
    kinds = sorted(set(cells))
    art = [kinds.index(cell) for cell in cells]
    out = [art[y * WIDE + x % WIDE] for y in range(HIGH) for x in range(LONG)]
    return [kinds[n] for n in Ground(art, WIDE, HIGH, out, LONG, HIGH, (0, 0)).change(PATTERN_SIDE, 0, WOVEN_TRIES)]


def long_map(number, cells, tiles):
    """`cells`: a map of the console, as numbers; `tiles`: the mist's, a byte a dot. The long one row by row, none where
    the map's pattern is even."""
    if number == CLOUDS:
        return scattered(rows_of(cells))
    if number == MIST:
        return banded(rows_of(cells), tiles)
    if number == FLAKES:
        return strewn(cells)
    if number == SNOW:
        return woven(rows_of(cells))
    return []
