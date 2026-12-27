"""field_side_valley.py: how the valley of the North Cape goes on: night clouds, a far ridge and the crags before it.

The original has 256 dots of it, and its left half is its right one turned round. So each side is laid of the wall that
is there already, never of the other one, and of pieces that are not wider than a few crags. Each is taken from a wall
whose columns have moved up and down like a rope, so that neither its crest nor its slabs are the same twice.
"""
from .field_side_noise import rough
from .field_side_quilt import Quilt
from .field_side_shapes import tips

CLOUDS_TO, RIDGE_TO, CRAGS_FROM = 74, 128, 104     # the rows above which the first two are; crags may be so high
RIDGE = dict(high=RIDGE_TO - CLOUDS_TO, wide=78, moves=9, foot=.3, piece=(48, 54), cut=26, moved=0)
CRAGS = dict(high=152, wide=80, moves=24, foot=.7, piece=(50, 152), cut=28, moved=0)
WALLS = 30


def moved_wall(rows, shape, moves, foot=1., above=None):
    """The rows with each column higher or lower than the one beside it by a little; the last row by `foot` of that."""
    high, wide = len(rows), len(rows[0])
    walls = [[above] * wide for _ in range(high)]
    for x in range(wide):
        down = moves * 1.6 * rough(shape, x / 44 + shape * 3.1, 0, 2)
        for y in range(high):
            source = round(y - down * (1 - (1 - foot) * y / high))
            if 0 <= source < high or above is None:
                walls[y][x] = rows[max(0, min(high - 1, source))][x]
    return walls


def ragged(line, shape):
    """The line of a cut, never upright for long: among crags an even one is seen, a ragged one is not."""
    count = [0]

    def cut(apart):
        count[0] += 1
        wide, uneven = len(apart[0]), 9
        return [max(0, min(wide, round(max(uneven, min(wide - uneven, at))
                                       + 1.8 * uneven * rough(shape, y / 9, count[0] * 1.7, 4))))
                for y, at in enumerate(line(apart))]
    return cut


def wall(picture, on_left, wide, apart, line, top, shape, high, moves, foot, piece, cut, moved, tries=260, of=62):
    rows = [row[:] for row in picture[top:top + high]]
    first = 0 if on_left else len(rows[0]) - of
    rows = [row[first:first + of] for row in rows]
    walls = [(moved_wall(rows, shape + n, moves, foot), 0, of, 0) for n in range(WALLS)]
    # Beyond the edge the wall itself goes on a few dots as it came, and what is laid cuts into that.
    edge = [row[cut:0:-1] if on_left else row[-2:-2 - cut:-1] for row in rows]
    best = None
    for chance in range(1, 5):
        around = [[0] * wide for _ in rows]
        for y, row in enumerate(edge):
            around[y][wide - cut:] = row if on_left else around[y][wide - cut:]
            around[y][:cut] = around[y][:cut] if on_left else row
        quilt = Quilt(around, apart, ragged(line, shape + chance), piece=piece, cut=cut, moved=moved,
                      tries=tries, again=2600, chance=chance,
                      sources=walls, goes_round=False)
        laid = quilt.lay(0, wide, not on_left, on_left)
        if best is None or quilt.cost < best[0]:
            best = quilt.cost, laid
    return best[1]


def clouds(picture, on_left, wide, apart, line):
    """Clouds that are cut off at the edge come to an end there; others are beyond them."""
    rows = picture[:CLOUDS_TO]
    counts = {}
    for row in rows:
        for dot in row:
            counts[dot] = counts.get(dot, 0) + 1
    sky = max(counts, key=counts.get)
    quilt = Quilt(rows, apart, line, piece=(58, 40), cut=16, moved=14, tries=200, again=9000,
                  chance=5 + on_left, goes_round=False,
                   sources=[(moved_wall(rows, 70 + n, 16, 1., sky), 14, 242, 0) for n in range(8)],
                  soft=True)
    laid = quilt.lay(0, wide, False, False)
    ends = tips([[0 if dot == sky else dot for dot in row] for row in rows], on_left, wide, longest=2.2, inside=8)
    edge = 0 if on_left else len(rows[0]) - 1
    for y, row in enumerate(laid):
        for x in range(wide):
            far = wide - x if on_left else x + 1
            much = (far - 30 - 22 * rough(9, y / 11, on_left, 3)) / 26
            if much < .5 + .7 * rough(4, x / 5, y / 5, 3):
                row[x] = sky
            if ends[y][x]:
                inner = (far * 5 + y * 3) % 11
                row[x] = rows[y][edge + inner if on_left else edge - inner]
    return laid


def beside(picture, on_left, wide, apart, line):
    how = dict(RIDGE)
    how['of'] = how.pop('wide')
    ridge = wall(picture, on_left, wide, apart, line, CLOUDS_TO, 20 + 40 * on_left, **how)
    how = dict(CRAGS)
    how['of'] = how.pop('wide')
    dark = picture[RIDGE_TO - 4][len(picture[0]) // 2]
    alone = [[dark] * len(row) if y < RIDGE_TO else row for y, row in enumerate(picture)]
    crags = wall(alone, on_left, wide, apart, line, CRAGS_FROM, 120 + 40 * on_left, **how)
    behind = clouds(picture, on_left, wide, apart, line) + ridge
    for y, row in enumerate(crags[:RIDGE_TO - CRAGS_FROM], CRAGS_FROM):
        row[:] = [behind[y][x] if dot == dark else dot for x, dot in enumerate(row)]
    return behind[:CRAGS_FROM] + crags
