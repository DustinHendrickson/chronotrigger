"""field_side_gate.py: the dead trees before the gate of Magus' castle (place 0A5), further to both sides.

The original has two on its 256 dots, one the other's mirror image and three map tiles lower. Their limbs that the edge
cuts lead to more trees here: the same one again, but each leans and is as large in its own way, so that no two look
alike. All are one dark shape with a thin rim.
"""
from .field_side_noise import rough

DARK, RIM = 19, 18
TREE, TOP, WIDE, HIGH = 128, 416, 128, 208      # where the right one stands in the layer's picture, in dots
FULL = 64                                       # the tree's own size

# For each side, all from the picture's edge outward. A tree: how far out it begins, how much lower, whether its long
# limbs are on the far side, its size, and how many dots its top leans outward for 64 rows. A limb leads to a tree: from
# where to where, and its upper and lower edge at both ends.
LEFT = (((44, 70, True, 58, 14), (184, 34, False, 60, -10)),
        ((0, 74, 585, 640, 598, 640), (0, 9, 519, 527, 524, 525)))
RIGHT = (((46, 38, True, 70, -8), (190, 84, False, 54, 10)),
         ((0, 62, 537, 577, 588, 628), (0, 22, 613, 640, 634, 640), (0, 7, 471, 479, 473, 474)))


def tree(shape, dark, at, lower, limbs_far, size, lean):
    for y in range(TOP + lower, len(shape)):
        from_y = (y - TOP - lower) * FULL // size
        shift = at + (HIGH - from_y) * lean // 64
        for out in range(WIDE * size // FULL):
            n, from_x = shift + out, out * FULL // size
            if 0 <= n < len(shape[y]) and dark[min(from_y, HIGH - 1)][WIDE - 1 - from_x if limbs_far else from_x]:
                shape[y][n] = True


def limb(shape, seed, start, end, top, foot, last_top, last_foot):
    for n in range(start, end):
        part = (n - start) * 64 // (end - start)
        part = part * part * (192 - 2 * part)               # slow, fast, slow: 0 to 2 ** 18
        upper, lower = ((one * (2 ** 18 - part) + other * part) // 2 ** 18 for one, other in
                        ((top, last_top), (foot, last_foot)))
        much = min(n - start, end - n, 8)
        upper += int(much * rough(seed, n / 15, 0, 3))
        lower += int(much * rough(seed + 9, n / 15, 0, 3))
        for y in range(upper, min(lower, len(shape))):
            shape[y][n] = True


def trees(picture, on_left, wide):
    """The layer's rows beside its picture."""
    dark = [[dot != 0 for dot in row[TREE:TREE + WIDE]] for row in picture[TOP:TOP + HIGH]]
    shape = [[False] * wide for _ in picture]
    more, limbs = LEFT if on_left else RIGHT
    for one in more:
        tree(shape, dark, *one)
    for n, one in enumerate(limbs):
        limb(shape, 1100 + 20 * n + on_left, *one)
    rows = [[0] * wide for _ in picture]
    for y, row in enumerate(shape):
        for n in range(wide):
            if row[n]:
                inside = (n == 0 or row[n - 1]) and (n == wide - 1 or row[n + 1]) and (y == 0 or shape[y - 1][n]) \
                    and (y == len(shape) - 1 or shape[y + 1][n])
                rows[y][wide - 1 - n if on_left else n] = DARK if inside else RIM
    return rows
