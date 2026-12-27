"""field_side_water.py: the water of Lavos beside its 256 dots.

The original has one picture of rings that goes round in every direction, so a wide window would show the same two rings
again and again. Here others are worked out beside it. Its 14 colours are a round of waves: each dot says how far on a
wave is there, and the colours running through the palette make the waves run. A ring of the picture is therefore read as
a surface, turned and drawn again round another middle in another size and at another time; each dot belongs to the ring
that is nearest. Towards the original's edge the waves are drawn on until they meet the ones that stand there.

Up and down the sides go round after 256 dots, as the water does that drifts there.
"""
import math

from .field_side_noise import rough

DOTS = 256                              # of the picture, and up and down of a side
WAVE = 14                               # colours in the round
MIDDLE_X, MIDDLE_Y = 128, 64            # of a ring of the original
WIDER = 1.55                            # than high, that a ring is drawn
BENDS = 9                               # how far the line where two rings meet swings
JOIN = 56                               # so many dots from the edge the waves lead over

# The rings of each side: middle x and y, size, turned by, and how far on its waves are.
LEFT = ((-100, 150, 1.15, 1.1, 0), (-46, 14, .9, 2.2, 5), (-222, 46, 1.0, .6, 9), (-268, 200, .9, 2.7, 3))
RIGHT = ((362, 36, 1.2, 2.0, 3), (326, 166, .9, .7, 8), (470, 150, 1.05, 2.6, 0), (556, 30, .95, 1.4, 6))

ROUND = [(math.cos(2 * math.pi * n / WAVE), math.sin(2 * math.pi * n / WAVE)) for n in range(WAVE)]


def wave_at(picture, x, y):
    """How far on the wave is between the dots of the picture."""
    column, row = math.floor(x), math.floor(y)
    right, below = x - column, y - row
    across = up = 0
    for down, much in ((0, 1 - below), (1, below)):
        for on, part in ((0, 1 - right), (1, right)):
            one = ROUND[picture[(row + down) % DOTS][(column + on) % DOTS]]
            across += one[0] * part * much
            up += one[1] * part * much
    return math.atan2(up, across) * WAVE / 2 / math.pi


def ring_wave(picture, x, y, rings):
    nearest = None
    around = 2 * math.pi * y / DOTS
    bend = BENDS * rough(40, x / 60 + 1.5 * math.cos(around), 1.5 * math.sin(around))
    for middle_x, middle_y, size, turn, time in rings:
        right = (x - middle_x) / WIDER / size
        down = ((y - middle_y + DOTS / 2) % DOTS - DOTS / 2) / size
        far = math.hypot(right, down)
        meets = far + bend
        bend = -bend
        if nearest is None or meets < nearest[3]:
            nearest = far, math.atan2(down, right) + turn, time, meets
    far, angle, time, _ = nearest
    return wave_at(picture, MIDDLE_X + far * math.cos(angle) * WIDER, MIDDLE_Y + far * math.sin(angle)) + time


def leads_over(gaps):
    """What is to be added in each row at the edge: whole waves more or less, so that rows below each other agree."""
    choices = [[gap + WAVE * n for n in range(-2, 3) if abs(gap + WAVE * n) <= WAVE] for gap in gaps]
    costs, came = [[abs(one) * .15 for one in choices[0]]], []
    for row in range(1, len(gaps)):
        costs.append([])
        came.append([])
        for one in choices[row]:
            ways = [cost + min(abs(before - one), 6) for before, cost in zip(choices[row - 1], costs[row - 1])]
            best = min(range(len(ways)), key=ways.__getitem__)
            costs[row].append(ways[best] + abs(one) * .15)
            came[-1].append(best)
    at = min(range(len(costs[-1])), key=costs[-1].__getitem__)
    chosen = [choices[-1][at]]
    for row in range(len(gaps) - 2, -1, -1):
        at = came[row][at]
        chosen.append(choices[row][at])
    return chosen[::-1]


def beside(picture, on_left, wide):
    """A side of the picture, rows of how far on the waves are. The picture has its own first column at 0."""
    rings, first, edge = (LEFT, -wide, 0) if on_left else (RIGHT, DOTS, DOTS - 1)
    waves = [[ring_wave(picture, first + x + .5, y + .5, rings) for x in range(wide)] for y in range(DOTS)]
    more = leads_over([picture[y][edge] - waves[y][wide - 1 if on_left else 0] for y in range(DOTS)])
    rows = []
    for y in range(DOTS):
        row = []
        for x in range(wide):
            far = wide - 1 - x if on_left else x
            much = max(0, 1 - far / JOIN)
            much *= much * (3 - 2 * much)
            around = far // 4
            near = [more[(y + n) % DOTS] for n in range(-around, around + 1, max(1, around // 6))]
            row.append(round(waves[y][x] + much * sum(near) / len(near)) % WAVE)
        rows.append(row)
    return rows
