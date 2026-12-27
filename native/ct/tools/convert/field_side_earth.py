"""field_side_earth.py: more of the Earth's clouds and seas under the Black Omen.

The original has 256 dots of them, and its right end does not run into its left one. So the clouds first go on from each
edge as they come, along their own slope, and then over, dot by dot, into pieces from elsewhere in the picture. Each
piece is from the picture with its columns moved up and down, so that no sea has the same shore twice.
"""
from .field_side_noise import rough
from .field_side_quilt import Quilt

PIECE, CUT, SLOPE = (96, 112), 38, .16      # the clouds go down to the right by that much


def moved(picture, shape, most):
    high, wide = len(picture), len(picture[0])
    down = [round(most * 1.7 * rough(shape, x / 85 + shape * 2.3, 0, 2)) for x in range(wide)]
    return [[picture[(y - down[x]) % high][x] for x in range(wide)] for y in range(high)]


def beside(picture, on_left, wide, apart, line):
    high, last = len(picture), len(picture[0]) - 1
    around = [[0] * wide for _ in range(high)]
    for y in range(high):
        for far in range(CUT + 40):
            x, inner = (wide - 1 - far, far) if on_left else (far, last - far)
            slope = round(SLOPE * 2 * far + 5 * rough(5 + on_left, far / 17, 0, 2) * min(1, far / 12))
            around[y][x] = picture[(y + (slope if on_left else -slope)) % high][inner]
    sources = [(moved(picture, 3 + n + 20 * on_left, 26), 0, last + 1, 0) for n in range(12)]
    best = None
    for chance in range(1, 4):
        quilt = Quilt(around, apart, line, piece=PIECE, cut=CUT, moved=20, tries=260, again=5200, chance=chance,
                      sources=sources, soft=True)
        laid = quilt.lay(0, wide, not on_left, on_left)
        if best is None or quilt.cost < best[0]:
            best = quilt.cost, laid
    return best[1]
