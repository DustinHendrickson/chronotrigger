"""field_side_moonlight.py: the clouds about the moon behind Magus' castle, further to both sides.

The original has them on 256 dots, and they stop there. They are a dark haze with bright wisps where it ends. Beside the
picture the haze goes on in other shapes and thins out, with the same wisps at its rim. In the picture it ends flat, two
map tiles below the top, which is seen there; further out it goes on up.
"""
from .field_side_noise import lead, rough

HAZE, WISP, NIGHT = 49, 50, 58          # the wisps' colours are five, each brighter than the one before
JOIN = 44


def beside(picture, on_left, wide):
    edge, shape = (0, 900) if on_left else (len(picture[0]) - 1, 1000)
    rows = [[NIGHT] * wide for _ in picture]
    hazy = [y for y, row in enumerate(picture) if row[edge] != NIGHT]
    if not hazy:
        return rows
    for y in range(len(picture)):
        top = hazy[0] if y >= hazy[0] else 0
        for n in range(wide):
            far = wide - 1 - n if on_left else n
            around = far // 4
            near = [picture[min(len(picture) - 1, max(top, y + k))][edge]
                    for k in range(-around, around + 1, max(1, around // 4))]
            there = sum(-.5 if dot == NIGHT else .5 for dot in near) / len(near)
            x = -far if on_left else far
            deep = .42 - far / 520 - max(0, y - 120) / 130 + 1.5 * rough(shape, x / 66, y / 40, 5, .6)
            much = lead(far, JOIN)
            deep += (there - deep) * much
            streak = rough(shape + 9, (x * .85 - y * .5) / 34, (y * .85 + x * .5) / 6, 4, .6)
            rim = max(0, 1 - abs(deep + .08) / .34) * (1 - much)
            bright = int(rim * (streak * 7.5 + 2.6))
            rows[y][n] = min(WISP + 4, WISP - 1 + bright) if bright > 0 else HAZE if deep > 0 else NIGHT
    return rows
