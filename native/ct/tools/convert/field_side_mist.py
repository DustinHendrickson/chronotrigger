"""field_side_mist.py: the mountains in the mist that are seen from the top of Death Peak, further to both sides.

The original's picture is 256 dots wide. Its 15 colours are one row from the white of the sky to the dark of the nearest
slope, so a dot's number says how deep in the mist it is, and the mountains beside it are worked out as such depths:
ridges behind each other, each with a line of its own, dark at the top and going off into the mist below. At the edge
they have the original's lines and shades.
"""
from .field_side_noise import lead, rough

WIDE, ROWS = 256, 256                   # of the original's picture
SKY = 81                                # its colour; the darkest is 14 further on

# Each ridge from the furthest to the nearest: the row of its line, how much that goes up and down, how wide its waves
# are; how dark it is at the line and in the mist below, and over how many rows it goes from the one to the other; then
# how much lower the line is at the original's edge, on the left and on the right side, and over how many dots it comes up.
RIDGES = (
    (92, 5, 60, 1.2, .3, 9, (0, 0), 40),
    (99, 5, 34, 4.2, 1.2, 9, (0, 6), 40),
    (106, 5, 70, 9.2, 4.2, 26, (3, 0), 40),
    (131, 7, 44, 6.5, 4.6, 12, (12, 22), 70),
    (146, 11, 52, 11., 6.4, 44, (-2, 90), 200),
    (178, 16, 80, 14., 14., 1, (-5, 140), 230),
)
JOIN = 64                               # so many dots from the edge the shades of the original lead over


def beside(picture, on_left, wide):
    edge = 0 if on_left else WIDE - 1
    shape = 400 if on_left else 700
    far = [wide - 1 - n if on_left else n for n in range(wide)]
    at = [n - wide if on_left else WIDE + n for n in range(wide)]
    nearest = wide - 1 if on_left else 0
    shades = [[0.] * wide for _ in range(ROWS)]
    for number, (row, high, waves, dark, mist, over, lower, up) in enumerate(RIDGES):
        of = shape + number * 20
        line = [row + high * 1.7 * rough(of, x / waves, 0, 6, .5) for x in at]
        gap = row + lower[not on_left] - line[nearest]
        for n, x in enumerate(at):
            first = line[n] + gap * lead(far[n], up)
            sides = over * (1 + .7 * rough(of + 7, x / 40, 0, 3))
            for y in range(max(0, round(first)), ROWS):
                down = (y - first) / sides
                streak = rough(of + 9, (x + 2 * y) / 46, y / 9, 4, .6)
                much = max(0, min(1, down + .5 * streak * min(1, down * 3)))
                shades[y][n] = dark + (mist + 1.6 * streak - dark) * much if mist < dark else dark
    gaps = [picture[y][edge] - SKY + .25 - shades[y][nearest] for y in range(ROWS)]
    rows = []
    for y in range(ROWS):
        row = []
        for n in range(wide):
            around = far[n] // 5
            near = [gaps[min(ROWS - 1, max(0, y + k))] for k in range(-around, around + 1, max(1, around // 6))]
            much = lead(far[n], JOIN)
            shade = shades[y][n]
            if shade < 13.9:
                shade += much * sum(near) / len(near)
            row.append(SKY + max(0, min(14, int(shade + .5 * (y + at[n] & 1)))))
        rows.append(row)
    return rows
