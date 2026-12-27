"""cloud_field.py: a wide sheet of clouds out of the small square that the cartridge has. No part itself.

The clouds under the floating land are a square of 64 dots that is laid side by side, and near the horizon the same
square pressed flat. A wide window shows it ten times next to itself. Here pieces of the square are laid over the sheet
at other places of it, round ones of all sizes, each cut out along the closed line on which it differs least from what
lies there already. Near the horizon a piece is moved sideways alone. The drawing is also stretched a little, here
more and there less, so that no cloud is quite like another. By chance, but the same each time.
"""
import math
import random

SIDE = 64                               # of the square
TURN, LEAST, STEP = 96, 10, 2           # directions of a cut, its least distance from the middle and between two tries
OFFERS = 18                             # places in the square tried for each piece
ALIKE = 12                              # pieces moved by nearly the same are not laid next to each other
NEAR = 130                              # how near that is
STRETCH = 5.0                           # dots that the drawing is moved by at most
WAYS = [(math.cos(2 * math.pi * n / TURN), math.sin(2 * math.pi * n / TURN)) for n in range(TURN)]


def closed_cut(costs):
    """For each direction the number of a distance, neighbours at most one apart, for the least sum of `costs`; the
    end meets the beginning. And that sum."""
    count = len(costs[0])

    def way(start):
        sums = [0 if start in (None, n) else 1e9 for n in range(count)]
        back = []
        for row in costs:
            wide = [1e9] + sums + [1e9]
            froms = [min((wide[n], n - 1), (wide[n + 1], n), (wide[n + 2], n + 1)) for n in range(count)]
            sums = [cost + before[0] for cost, before in zip(row, froms)]
            back.append([before[1] for before in froms])
        return sums, back

    sums, back = way(None)
    at = sums.index(min(sums))
    for froms in reversed(back[TURN // 2:]):
        at = froms[at]
    costs = costs[TURN // 2:] + costs[:TURN // 2]       # once more, from a place on the way that is good
    sums, back = way(at)
    total, out = sums[at], []
    for froms in reversed(back):
        out.append(at)
        at = froms[at]
    out.reverse()
    return out[TURN - TURN // 2:] + out[:TURN - TURN // 2], total


def far_apart(one, other, flat):
    x, y = (abs(one[n] - other[n]) % SIDE for n in range(2))
    x, y = min(x, SIDE - x), 0 if flat else min(y, SIDE - y)
    return x * x + y * y >= ALIKE * ALIKE


def cloud_field(art, wide, flat_from, colour_of, cover=3.0, seed=1):
    """`art`: rows of SIDE dots, which go round sideways; from the row `flat_from` on they come again every SIDE rows.
    `colour_of`: a dot's 15-bit colour. The sheet, as many rows, `wide` dots long, which goes round."""
    chance = random.Random(seed)
    high = len(art)
    dots = sorted({dot for row in art for dot in row})
    differ = {(a, b): sum(abs((colour_of(a) >> at & 31) - (colour_of(b) >> at & 31)) for at in (0, 5, 10))
              for a in dots for b in dots}
    waves = [(chance.randrange(1, 9), chance.uniform(0.5, 1.5) * math.pi / 90, chance.uniform(0, 6.3))
             for _ in range(6)]

    def moved(x, y):
        """How far the drawing is moved at a place: gently, and nothing near the horizon downwards."""
        across = down = 0
        for n, (turns, fall, start) in enumerate(waves):
            wave = math.sin(2 * math.pi * turns * x / wide + fall * y + start)
            if n % 2:
                across += wave
            else:
                down += wave
        return across * STRETCH / 3, down * STRETCH / 3 * min(max(y - flat_from, 0) / SIDE, 1)

    moves = [[tuple(int(round(way)) for way in moved(x, y)) for x in range(wide)] for y in range(high)]

    def dot_of(x, y, offset):
        a, b = moves[y][x]
        row = y + b + offset[1]
        if y + b >= flat_from + 4 or offset[1]:
            row = flat_from + (row - flat_from) % SIDE
        return art[min(row, high - 1)][(x + a + offset[0]) % SIDE]

    out = [[dot_of(x, y, (0, 0)) for x in range(wide)] for y in range(high)]
    laid = [[(0, 0)] * wide for _ in range(high)]
    middles = []
    area = 0
    while area < cover * wide * high:
        most = chance.randrange(26, 62)
        x, y = chance.randrange(wide), chance.randrange(high + 30)
        flat = y - most < flat_from + 8
        if flat:
            most = min(most, 30)
        near = [offset for a, b, offset in middles
                if min(abs(a - x), wide - abs(a - x)) ** 2 + (b - y) ** 2 < NEAR * NEAR]
        best = None
        radii = range(LEAST, most, STEP)
        places = [[((x + int(radius * across)) % wide, y + int(radius * down)) for radius in radii]
                  for across, down in WAYS]
        for _ in range(OFFERS):
            offset = chance.randrange(SIDE), 0 if flat else chance.randrange(SIDE)
            here = laid[min(y, high - 1)][x]
            if not far_apart(offset, here, flat) or sum(not far_apart(offset, one, flat) for one in near[-6:]):
                continue
            costs = [[differ[out[b][a], dot_of(a, b, offset)] + 1 if 0 <= b < high else 0 for a, b in line]
                     for line in places]
            cut, total = closed_cut(costs)
            if best is None or total < best[0]:
                best = total, cut, offset
        if best is None:
            area += 200                 # never for ever
            continue
        _, cut, offset = best
        limits = [LEAST + STEP * n for n in cut]
        for b in range(max(y - most, 0), min(y + most + 1, high)):
            for a in range(x - most, x + most + 1):
                distance = math.hypot(a - x, b - y)
                if distance >= most:
                    continue
                turn = math.atan2(b - y, a - x) * TURN / (2 * math.pi) % TURN
                low, part = int(turn), turn % 1
                if distance < limits[low % TURN] * (1 - part) + limits[(low + 1) % TURN] * part:
                    out[b][a % wide] = dot_of(a % wide, b, offset)
                    laid[b][a % wide] = offset
                    area += 1
        middles.append((x, y, offset))
    return out
