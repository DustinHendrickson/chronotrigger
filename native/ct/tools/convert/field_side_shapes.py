"""field_side_shapes.py: things that the edge of the original's screen cut through, drawn to their end: spikes and claws
that run out into a point, rays that go on from their middle, and the rim of the Earth."""
import math

from .field_side_noise import dot_number, rough


def runs(column, joined=1):
    """The stretches of a column of dots in which something is there: (first row, the row after the last)."""
    found = []
    for y, dot in enumerate(column):
        if dot:
            if found and y - found[-1][1] <= joined:
                found[-1][1] = y + 1
            else:
                found.append([y, y + 1])
    return [tuple(run) for run in found]


def tips(picture, on_left, wide, first=0, longest=3., inside=10):
    """What is cut off at the edge, from row `first` on, goes on as it did in the last dots and comes to a point."""
    edge, inner = (0, inside) if on_left else (len(picture[0]) - 1, len(picture[0]) - 1 - inside)
    rows = [[0] * wide for _ in picture]
    before = runs([row[inner] for row in picture])
    for top, foot in runs([row[edge] for row in picture]):
        if top < first:
            continue
        high, middle, lean, grows = foot - top, (top + foot) / 2, 0, -.5
        near = [run for run in before if run[0] < foot + 6 and run[1] > top - 6]
        if near:
            was = min(near, key=lambda run: abs((run[0] + run[1]) / 2 - middle))
            lean = max(-.7, min(.7, (middle - (was[0] + was[1]) / 2) / inside))
            grows = (high - (was[1] - was[0])) / inside
        far_most = min(wide - 1, max(high * .8 + 3, min(high * longest, high / max(.05, -grows))))
        for far in range(1, int(far_most) + 1):
            part = far / far_most
            half = high / 2 * (1 - part) ** .8
            at = middle + lean * far * (1 - part / 3)
            for y in range(max(0, round(at - half)), min(len(picture), max(round(at + half), round(at - half) + 1))):
                source = top + (y + .5 - at + half) / max(half * 2, 1) * high
                dot = picture[max(top, min(foot - 1, int(source)))][edge]
                rows[y][wide - far if on_left else far - 1] = dot
    return rows


def rays(picture, on_left, wide, middle, bright):
    """Rays from a point: each goes on where it leaves the picture, and new ones begin between them. `bright`: a dot's
    strength."""
    middle_x, middle_y = middle
    there = len(picture[0])
    dots = sorted({dot for row in picture for dot in row if dot}, key=bright)
    filled = [y for y, row in enumerate(picture) if row[0]]
    first, last = filled[0], filled[-1]
    shards = []
    for n in range(150 if on_left else 151, 1200, 2):
        turn = (dot_number(7, n) * .5) * math.pi
        from_far = 150 + 330 * abs(dot_number(8, n)) ** .8
        shards.append((turn, from_far, 60 + 90 * abs(dot_number(9, n)), .006 + .018 * abs(dot_number(10, n)),
                       dots[int(abs(dot_number(11, n)) * (len(dots) - .01))]))
    rows = [[0] * wide for _ in picture]
    for y in range(first, last + 1):
        for n in range(wide):
            x = n - wide if on_left else there + n
            across, down = x + .5 - middle_x, y + .5 - middle_y
            edge = (0 if on_left else there - 1) + .5 - middle_x
            row = int(middle_y + down * edge / across)
            dot = picture[max(first, min(last, row))][0 if on_left else there - 1]
            turn, far = math.atan2(down, abs(across)), math.hypot(across, down)
            for angle, start, long, half, of in shards:
                part = (far - start) / long
                if 0 <= part and abs(turn - angle) < half * min(1, part * 1.5):
                    dot = of
            rows[y][n] = dot
    return rows


def earth_rim(picture, on_left, wide, last, flat=128):
    """The Earth's bow, down to row `last`: the edge's column again and again, lower as the bow goes down."""
    edge = 0 if on_left else len(picture[0]) - 1

    def line(x):
        return max(y for y in range(last) if picture[y][x])

    bend = (line(edge) - line(flat)) / (flat * flat)
    rows = [[0] * wide for _ in picture]
    for n in range(wide):
        far = wide - n if on_left else n + 1
        lower = round(bend * ((flat + far) ** 2 - flat * flat))
        for y in range(last + lower):
            if y < len(picture):
                rows[y][n] = picture[max(0, y - lower)][edge]
    return rows


# The far side of a tower of Magus' castle, which stands at the end of its map: from this row of each of its storeys on,
# how many dots it goes on beyond the map. It is as round there as on its bright side.
TOWER_SHADE = ((0, 118), (24, 110), (56, 108), (62, 112), (76, 111), (80, 103), (100, 100), (106, 93), (180, 90),
               (186, 80), (192, 72), (198, 69), (216, 67), (256, 66))


def tower_shade(picture, on_left, wide, top, storey, dark, rims):
    """The side of a tower that is away from the light: all `dark`, with a little of the sky's light on some stones."""
    rows = [[0] * wide for _ in picture]
    for y in range(top, len(picture)):
        at = (y - top) % storey
        of = max(n for n, (row, _) in enumerate(TOWER_SHADE) if row <= at)
        (row, far), (below, then) = TOWER_SHADE[of], TOWER_SHADE[of + 1]
        uneven = round(dot_number(51 + on_left, y // 9) + 1)
        end = round(far + (then - far) * (at - row) / (below - row)) - uneven
        for x in range(min(end, wide)):
            rows[y][wide - 1 - x if on_left else x] = dark
        lit = rough(61 + 7 * on_left, y / 13)
        if lit > .15 and y % 9:
            for depth in range(1 + (lit > .4)):
                rows[y][wide - end + depth if on_left else end - 1 - depth] = rims[depth]
    return rows
