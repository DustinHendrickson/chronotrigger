"""field_side_noise.py: shapes that never come twice, for the pictures that are worked out beside a place: the same
numbers each time, from where a dot is and which shape it belongs to."""
import math


def dot_number(shape, x, y=0):
    """From -1 to 1."""
    value = (x * 374761393 + y * 668265263 + shape * 2147483647 + 12345) & 0xFFFFFFFF
    value = ((value ^ value >> 13) * 1274126177) & 0xFFFFFFFF
    return ((value ^ value >> 16) & 0xFFFF) / 32768 - 1


def smooth(shape, x, y=0.):
    """A surface through such numbers, one for each whole x and y."""
    column, row = math.floor(x), math.floor(y)
    right, down = x - column, y - row
    right *= right * (3 - 2 * right)
    down *= down * (3 - 2 * down)
    above = dot_number(shape, column, row) * (1 - right) + dot_number(shape, column + 1, row) * right
    if not down:
        return above
    below = dot_number(shape, column, row + 1) * (1 - right) + dot_number(shape, column + 1, row + 1) * right
    return above * (1 - down) + below * down


def rough(shape, x, y=0., finer=4, much=.55):
    """The surface with ever finer ones on it, each `much` as high as the one before."""
    total, high, most = 0, 1, 0
    for n in range(finer):
        total += high * smooth(shape + n, x, y)
        most += high
        high *= much
        x, y = x * 2 + 3.7, y * 2 + 1.3
    return total / most


def lead(far, over):
    """How much of the original's edge there still is so far from it: all at 0, nothing from `over` on."""
    left = max(0, 1 - far / over)
    return left * left * (3 - 2 * left)
