"""What stands beside three places that are lit in the middle.

The court: its stands end in the dark at the original's edge already, and the people in front of the view go on up to
either side, in ranks one before the other, with less and less light on them. The hall of the machine: the floor ends at
the pillar that the original's edge cuts in half, and beyond it there is what is behind its windows, dark red. The
thing with the long arms: its arms go on in curves of their own to their ends, before rock that is lost in the dark."""

import random

DARK, GLOOM = 106, 90                   # the court's two darkest colours: of the wall and of all that is before it
TOGETHER = {DARK: 73, GLOOM: 74}        # the like of them in one palette, for where both are
IN_FRONT = 192                          # above this row the court's layer 2 stands in front of its layer 1
LEVELS = 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5       # the order that the dots of a 4x4 square change in


def parts(colour):
    return [colour >> at & 31 for at in (0, 5, 10)]


class Dimmer:
    """The dots of a picture with less light, in colours of their own palette."""

    def __init__(self, colours):
        self.colours, self.known = [parts(colour) for colour in colours], {}

    def __call__(self, dot, light, x, y):
        step = max(0, min(32, int(light * 32 + (LEVELS[y % 4 * 4 + x % 4] - 7.5) / 5 + 0.5)))
        if (dot, step) not in self.known:
            palette = dot // 16 * 16
            wanted = [part * step / 32 for part in self.colours[dot]]
            self.known[dot, step] = min(range(palette + 1, palette + 16), key=lambda n: sum(
                (one - other) ** 2 for one, other in zip(self.colours[n], wanted)))
        return self.known[dot, step]


# ---- the court ----

CROWD_TOP, CROWD_WIDE = 272, 90         # the people in front: where the picture of them begins, how wide it is
RISE = .47                              # how much higher the people stand with every dot to the side
RANKS = ((0, 1.), (34, .97), (70, .92), (108, .87), (148, .82), (190, .77))         # how much lower, the light


def court(one, two, colours, wide, high, on_left):
    """The dots of layer 1 and 2 beside the court; `one` and `two` are the two layers' own."""
    there = len(one[0])
    if not on_left:
        one, two = [row[::-1] for row in one], [row[::-1] for row in two]
    dim = Dimmer(colours)
    # Dot 0 is the one beside the original's edge, and they go away from it.
    front = [[0] * wide for _ in range(high)]
    # The wall is seen between the ceiling and the stands, and less of it the further out.
    behind = [[DARK if 32 + at * .3 + LEVELS[y % 4 * 4 + at % 4] * min(1, at / 40) <= y < 116 - at * .16
               - LEVELS[y % 4 * 4 + at % 4] * min(1, at / 40) else GLOOM for at in range(wide)] for y in range(high)]
    ranks(one, front, dim, wide, high, 1 if on_left else 2)
    for y in range(IN_FRONT):
        behind[y] = [dot or under for dot, under in zip(front[y], behind[y])]
        front[y] = [0] * wide
    for top in range(0, high, 8):
        for left in range(0, wide, 8):
            if {behind[y][x] for y in range(top, top + 8) for x in range(left, left + 8)} == {DARK, GLOOM}:
                for y in range(top, top + 8):
                    behind[y][left:left + 8] = [TOGETHER[dot] for dot in behind[y][left:left + 8]]
    if not on_left:
        return front, behind
    return [row[::-1] for row in front], [row[::-1] for row in behind]


def ranks(one, front, dim, wide, high, chance):
    """The people in front of the view, laid of pieces of those that the original has, one rank before the other."""
    chance = random.Random(chance)
    line = [next((y for y in range(round(8 + x * .45), high - CROWD_TOP)
                  if one[CROWD_TOP + y][x] not in (0, DARK, GLOOM)), high - CROWD_TOP) for x in range(CROWD_WIDE)]
    crowd = [[dot if y >= line[x] else 0 for x, dot in enumerate(row[:CROWD_WIDE])]
             for y, row in enumerate(one[CROWD_TOP:high])]
    for rank, (lower, light) in enumerate(RANKS):
        at, before, used = 0, (0, 0), []            # the first joins the original's own at its edge
        while at < wide:
            piece = chance.choice((18, 22, 26, 30)) if at else 12
            goal = 281 - CROWD_TOP - RISE * at + lower
            choices = []
            for x in range(0, CROWD_WIDE - 26 - piece):
                # The pieces are laid the way that they stand: `x` is the end nearer to the original.
                down = round(goal - line[x + piece])
                near = sum(1 for other in used[-3:] if abs(other - x) < 16)
                was, was_down = before
                weight = 1 if at else 4
                apart = weight * sum(self_apart(dim, crowd, was + step, y - was_down, x + piece + step, y - down)
                                     for step in range(-3, 4) for y in range(max(0, down), max(0, down) + 40, 2))
                choices.append((apart + near * 4000 + chance.random() * 300 * bool(at), x, down))
            _, x, down = min(choices)
            for step in range(-3, piece):
                to_x = at + step
                if not 0 <= to_x < wide:
                    continue
                from_x = x + piece - 1 - step
                if not 0 <= from_x < CROWD_WIDE:
                    continue
                fade = max(0, 1 - to_x / 230)
                if not rank:                                    # nothing is seen between them
                    for to in range(max(0, line[from_x] + down + CROWD_TOP), high):
                        front[to][to_x] = DARK
                for y in range(line[from_x], len(crowd)):
                    to = y + down + CROWD_TOP
                    dot = crowd[y][from_x]
                    if 0 <= to < high and dot:
                        deep = max(.75, 1 - max(0, y - line[from_x] - 20) / 120)
                        dot = dim(dot, light * fade * deep, to_x, to)
                        front[to][to_x] = dot if sum(dim.colours[dot]) > 13 * (1.6 - 1.6 * fade) else DARK
            used.append(x)
            before = x, down
            at += piece


def self_apart(dim, crowd, one_x, one_y, other_x, other_y):
    def dot(x, y):
        return crowd[y][x] if 0 <= x < CROWD_WIDE and 0 <= y < len(crowd) else 0
    one, other = dot(one_x, one_y), dot(other_x, other_y)
    if not one or not other:
        return 0 if one == other else 60
    return sum(abs(a - b) for a, b in zip(dim.colours[one], dim.colours[other]))


# ---- the hall of the machine ----

PILLAR = 240                            # where the left half of the pillar begins; the right one ends as far from 256
SHAFT = 60                              # a row where nothing else is beside the shaft
ARCHES = 50                             # down to here an arch stands out from the shaft
FOOT = 162                              # the row below the pillar's foot
FLOOR = 158                             # the floor is seen from here on beside the foot
FLOOR_END = 189                         # where the floor's edge meets the original's
SLATE = 166                             # a row where the floor is plain at the original's edge
RED = 2                                 # the palette of what is behind the windows
VOID = (0, 32, 16, 110), (208, 256, 200, 288), (256, 304, 200, 288), (208, 240, 40, 112), (272, 304, 40, 112)
PIECE, OVER = 24, 8


def pillar(one, two, wide, high, on_left):
    """Layer 1 beside the hall: the other half of the pillar, and the edge of the floor below it."""
    out = [[0] * wide for _ in range(high)]
    for y in range(high):
        for at in range(min(wide, 20)):
            x = 255 - at if on_left else 256 + at
            outer = at >= 11
            if y < FOOT:
                dot = one[SHAFT if outer and y < ARCHES else y][x]
                out[y][at] = 0 if at >= 16 and y < 140 else dot
            if FLOOR <= y < FLOOR_END - 2.1 * at and not out[y][at]:
                # The floor's edge, as it is further down on the other side.
                from_y, from_x = y + 34, 16 - at if on_left else 239 + at
                rim = y + 6 >= FLOOR_END - 2.1 * at
                out[y][at] = rim and one[from_y][from_x] or two[SLATE][0]
    return [row[::-1] for row in out] if on_left else out


def void(two, colours, first, wide, high, on_left, of=(RED, 11, 4), parts_of=VOID, fades=(40, 260)):
    """Layer 2 beside a hall: what is behind it, laid of its own pieces and darker further out. `of`: its palette and
    the most red and green of a piece."""
    chance, dim = random.Random(first + on_left), Dimmer(colours)

    def quiet(x, y):
        dot = two[y][x]
        return dot and dot // 16 == of[0] and dim.colours[dot][0] <= of[1] and dim.colours[dot][1] <= of[2]
    fits = [(x, y) for left, right, top, bottom in parts_of for x in range(left, right - PIECE + 1, 2)
            for y in range(top, min(bottom, len(two)) - PIECE + 1, 2)
            if all(quiet(x + a, y + b) for a in range(0, PIECE, 3) for b in range(0, PIECE, 3))]
    fits = [(x, y) for x, y in fits if all(quiet(x + a, y + b) for a in range(PIECE) for b in range(PIECE))]
    wide, step, used = wide + OVER, PIECE - OVER, []
    out = [[0] * (wide + PIECE) for _ in range(high + PIECE)]
    for y in range(high):                           # the original's own dots at its edge, that the first ones join
        for at in range(OVER):
            x = first + OVER - 1 - at if on_left else first + 256 - OVER + at
            out[y][at] = two[y][x] if quiet(x, y) else 0
    for top in range(0, high, step):
        for left in range(0, wide, step):
            picks = []
            for x, y in (chance.sample(fits, min(160, len(fits))) if left else fits):
                apart = 0
                for b in range(0, PIECE, 2):
                    for a in range(0, PIECE, 2):
                        was = out[top + b][left + a]
                        if was:
                            apart += sum(abs(p - q) for p, q in zip(dim.colours[was], dim.colours[two[y + b][x + a]]))
                near = sum(1 for u, v in used[-24:] if abs(u - x) + abs(v - y) < 12)
                picks.append((apart + near * 60, x, y))
            _, x, y = min(picks)
            used.append((x, y))
            down = seam([[apart_at(dim, out, two, left + a, top + b, x + a, y + b) for a in range(OVER)]
                         for b in range(PIECE)])
            across = seam([[apart_at(dim, out, two, left + a, top + b, x + a, y + b) for b in range(OVER)]
                           for a in range(PIECE)]) if top else [-1] * PIECE
            for b in range(PIECE):
                for a in range(PIECE):
                    if not out[top + b][left + a] or a > down[b] and b > across[a]:
                        out[top + b][left + a] = two[y + b][x + a]
    rows = [[dim(dot, max(0, 1 - max(0, at - fades[0]) / fades[1]), at, y) for at, dot in enumerate(row[OVER:wide])]
            for y, row in enumerate(out[:high])]
    return [row[::-1] for row in rows] if on_left else rows


def apart_at(dim, out, two, to_x, to_y, x, y):
    was = out[to_y][to_x]
    return sum((p - q) ** 2 for p, q in zip(dim.colours[was], dim.colours[two[y][x]])) if was else 0


def seam(cost):
    """The way through rows of costs that costs least, one step to the side at most from row to row."""
    best = [list(cost[0])]
    for row in cost[1:]:
        last = best[-1]
        best.append([cost_at + min(last[max(0, n - 1):n + 2]) for n, cost_at in enumerate(row)])
    at = min(range(len(best[-1])), key=best[-1].__getitem__)
    way = [at]
    for last in reversed(best[:-1]):
        at = min(range(max(0, at - 1), min(len(last), at + 2)), key=last.__getitem__)
        way.append(at)
    return way[::-1]


# ---- the arms ----

ROCK, ROCK_PARTS = (3, 12, 14), ((0, 104, 0, 60), (152, 256, 0, 60), (0, 56, 60, 84), (200, 256, 60, 84))
# Of each arm: the rows that it takes up at the edge, how far across it is there, and the points that its middle goes
# through, from just inside the edge to its end: dots to the side, and rows.
UPPER, LOWER = (25, 38, 13), (68, 85, 12)
ARMS = {
    True: ((UPPER, ((-16, 32), (-8, 31), (0, 31), (40, 41), (84, 72), (136, 92), (190, 80), (226, 48), (226, 18),
                    (206, 12))),
           (LOWER, ((-16, 90), (-8, 84), (0, 76.5), (26, 46), (46, 12), (54, -30), (56, -60)))),
    False: ((UPPER, ((-16, 32), (-8, 31), (0, 31), (36, 40), (68, 72), (86, 116), (124, 150), (176, 152), (204, 126),
                     (196, 104))),
            (LOWER, ((-16, 90), (-8, 84), (0, 76.5), (30, 44), (70, 20), (120, 22), (164, 46), (196, 44), (222, 20),
                     (238, 14)))),
}


def arms(one, wide, high, on_left):
    """Layer 1: the arms that the original's edge cuts off, each with the dots across it that it has there."""
    out = [[0] * wide for _ in range(high)]
    edge = 0 if on_left else 255
    for (top, end, across), points in ARMS[on_left]:
        dots = [one[y][edge] for y in range(top, end)]
        way = list(curve(points))
        nearest = {}
        for n, (x, y, along_x, along_y) in enumerate(way):
            left = 1 - n / (len(way) - 1)
            half = across / 2 * min(1, .3 + 1.1 * left) * min(1, (left * 14) ** .5)
            for to_y in range(max(0, int(y - half - 1)), min(high, int(y + half + 3))):
                for to_x in range(max(0, int(x - half - 1)), min(wide, int(x + half + 3))):
                    away_x, away_y = to_x + .5 - x, to_y + .5 - y
                    apart = away_x * away_x + away_y * away_y
                    # What is further along the arm than a dot's own place across it is another place's.
                    if abs(away_x * along_x + away_y * along_y) > 1.2 or half <= 0:
                        continue
                    side = (along_x * away_y - along_y * away_x) / half
                    if abs(side) <= 1 and apart < nearest.get((to_x, to_y), (1e9,))[0]:
                        nearest[to_x, to_y] = apart, dots[min(len(dots) - 1, int((side + 1) / 2 * len(dots)))]
        for (x, y), (_, dot) in nearest.items():
            out[y][x] = dot
    return [row[::-1] for row in out] if on_left else out


def curve(points):
    """A smooth line through all the points but the first, in steps of half a dot or so, with its direction."""
    points = [*points, points[-1]]
    for before, one, other, after in zip(points, points[1:], points[2:], points[3:]):
        steps = int(2.5 * (abs(one[0] - other[0]) + abs(one[1] - other[1]))) + 1
        for step in range(steps):
            t = step / steps
            place, way = [], []
            for a, b, c, d in zip(before, one, other, after):
                place.append(b + t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a))) / 2)
                way.append((c - a + t * (2 * (2 * a - 5 * b + 4 * c - d) + t * 3 * (3 * (b - c) + d - a))) / 2)
            size = (way[0] ** 2 + way[1] ** 2) ** .5 or 1
            yield (*place, way[0] / size, way[1] / size)


# ---- what field_sides.py puts beside the places ----

def whole(side, layer):
    """The dots of a layer of the place, all that the map has of it."""
    columns, rows = side.maps.size(side.layout, layer)
    looks = [[side.look_of(layer, (side.layout, column, row)).dots for column in range(columns)] for row in range(rows)]
    return [[dot for look in looks[y // 16] for dot in look[y % 16]] for y in range(rows * 16)]


def court_layer(layer):
    def hall(side, picture):
        one, two = ([row[:256] for row in whole(side, n)] for n in (0, 1))
        wide, high = side.columns * 16, len(picture)
        return [court(one, two, side.colours, wide, high, on_left)[layer] for on_left in (True, False)]
    return hall


def machine_layer(layer):
    def hall(side, picture):
        one, two = whole(side, 0), whole(side, 1)
        wide, high = side.columns * 16, len(picture)
        if layer == 0:
            return [pillar(one, two, wide, high, on_left) for on_left in (True, False)]
        return [void(two, side.colours, side.first * 16, wide, high, on_left) for on_left in (True, False)]
    return hall


def arms_layer(layer):
    def tentacle(side, picture):
        wide, high = side.columns * 16, len(picture)
        if layer == 0:
            return [arms(picture, wide, high, on_left) for on_left in (True, False)]
        # The last rows of the map have nothing at all, which a fight's view shows, so there is nothing beside them.
        return [[line if any(own) else [0] * wide for line, own in zip(rows, picture)]
                for rows in (void(picture, side.colours, 0, wide, high, on_left, ROCK, ROCK_PARTS, (0, 210))
                             for on_left in (True, False))]
    return tentacle


PAINTED = (
    ((0x1DB,), 0, 0, 15, 15, arms_layer(0)),
    ((0x1DB,), 1, 0, 15, 15, arms_layer(1)),
    ((0x01B, 0x1B6), 0, 0, 15, 21, court_layer(0)),
    ((0x01B, 0x1B6), 1, 0, 15, 21, court_layer(1)),
    ((0x14B, 0x14D), 0, 0, 15, 18, machine_layer(0)),
    ((0x14B, 0x14D), 1, 0, 15, 18, machine_layer(1)),
    ((0x14C, 0x14E), 0, 16, 31, 18, machine_layer(0)),
    ((0x14C, 0x14E), 1, 16, 31, 18, machine_layer(1)),
)
