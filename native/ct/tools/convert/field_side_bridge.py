"""The sky over Zenan Bridge and its capes, beside the sun: the one light band of the evening goes on, without a second
sun. The band's upper and its lower edge and the thin clouds below it are laid each for itself, of runs of the sky that
the bridge's picture has between its two suns. A run: the column of dots it is taken from, how many, how far down."""

DOTS = 16
PATTERN = 0x020, 1                      # the place and layer that has the whole sky
SKY = 64                                # rows of dots
LIGHT, DARK = 97, 110                   # the middle of the band, the sky below it
MIDDLE = 28                             # the row that parts the band's two edges
SEA = 476                               # the map tile of the open sea
CLOUDS = {'dash': (320, 368, 0, 0), 'long': (160, 208, 0, 0), 'bank': (43, 160, 0, 0),   # columns, and how many dots of
          'left': (43, 92, 0, 16), 'right': (74, 160, 14, 0)}                           # either end fade
SHADES = 110, 109, 108, 107, 106, 105, 104, 103, 102, 101, 100, 99, 98, 97      # from dark to light
CLOUD_TOP, CLOUD_ROWS = 51, 13


def edge(sky, runs, wide, upper):
    rows = [[] for _ in range(MIDDLE if upper else SKY - MIDDLE)]
    for from_x, many, down in runs:
        for x in range(from_x, from_x + many):
            for y, row in enumerate(rows):
                at = y - down if upper else y + MIDDLE - down
                if upper:
                    row.append(sky[max(at, 0)][x] if at < MIDDLE else LIGHT)
                else:
                    row.append(sky[at][x] if at < CLOUD_TOP - 1 else DARK)
    assert all(len(row) == wide for row in rows), len(rows[0])
    return rows


def beside(sky, wide, rows, above, below, clouds):
    """`wide` dots of the sky; `clouds`: name, column of dots and row."""
    picture = edge(sky, above, wide, True) + edge(sky, below, wide, False)
    picture += [[DARK] * wide for _ in range(rows - SKY)]
    for name, at, top in clouds:
        from_x, end_x, fades_in, fades_out = CLOUDS[name]
        for y in range(CLOUD_ROWS):
            for x in range(from_x, end_x):
                bright = min(1, (x - from_x + 1) / (fades_in + 1), (end_x - x) / (fades_out + 1))
                dot = SHADES[round(SHADES.index(sky[CLOUD_TOP + y][x]) * bright)]
                if dot != DARK and 0 <= at + x - from_x < wide and top + y < rows:
                    picture[top + y][at + x - from_x] = dot
    return picture


# ---- the bridge: 64 columns of map that go round, whose right half has the second sun ----

KEPT = 28                               # columns of map tiles that stay as they are
SHINE = *range(29, 35), *range(44, 54)  # where another light lies on the sea, in SEA_ROWS
PLAIN = 40                              # a column of the sea without it
SEA_ROWS = range(4, 7)
BRIDGE_ABOVE = ((307, 21, 0), (422, 17, 0), (535, 44, 0), (256, 31, 0), (383, 33, 0), (344, 24, -1), (496, 24, -1),
                (449, 35, -2), (300, 33, -2), (415, 23, -3), (533, 14, -3), (551, 28, -3), (256, 18, -3),
                (367, 18, -3), (385, 21, -3), (454, 25, -3), (351, 21, -3), (275, 30, -3), (479, 36, -3),
                (307, 40, -3), (418, 20, -1), (438, 20, -1))
BRIDGE_BELOW = ((563, 36, 0), (491, 27, 0), (333, 13, 0), (9, 36, 0), (48, 17, 0), (440, 35, 0), (537, 13, 0),
                (394, 36, 0), (542, 15, 0), (557, 26, 0), (343, 14, 0), (13, 33, 0), (46, 32, 0), (80, 14, 0),
                (488, 23, 0), (404, 22, 0), (428, 31, 0), (459, 25, 0), (348, 26, 0), (573, 14, 0), (536, 25, 0),
                (54, 43, 0), (492, 20, 0))
BRIDGE_CLOUDS = (('bank', -5, 51), ('dash', 150, 49), ('left', 226, 51), ('long', 296, 47), ('right', 362, 51),
                 ('dash', 455, 50), ('dash', 560, 51))


def bridge(sky):
    """`sky`: the layer's whole picture. The rows of the columns beside the kept ones, to the left and to the right."""
    from_x, wide = KEPT * DOTS, len(sky[0]) - KEPT * DOTS
    rows = beside(sky, wide, SKY, BRIDGE_ABOVE, BRIDGE_BELOW, BRIDGE_CLOUDS)
    for y in range(SEA_ROWS[0] * DOTS, SEA_ROWS[-1] * DOTS + DOTS):
        rows.append([sky[y][PLAIN * DOTS + x % DOTS if x // DOTS in SHINE else x]
                     for x in range(from_x, from_x + wide)])
    return [row[wide // 2:] for row in rows], [row[:wide // 2] for row in rows]


# ---- the capes: 16 columns of map, 18 more on either side ----

BESIDE = 18 * DOTS

CAPE_LEFT_ABOVE = ((315, 14, 0), (329, 34, 0), (279, 26, 0), (498, 36, 0), (413, 43, 0), (537, 39, 0))
CAPE_LEFT_BELOW = ((417, 38, 0), (567, 33, 0), (75, 19, 0), (503, 19, 0), (41, 19, 0), (60, 19, 0), (15, 12, 0),
                   (538, 20, 0), (382, 13, 0))
CAPE_RIGHT_ABOVE = ((243, 45, 0), (288, 38, 0), (326, 38, 0), (553, 27, 0), (436, 21, -1), (409, 28, -1),
                    (461, 44, -1), (376, 30, -1), (541, 17, -1))
CAPE_RIGHT_BELOW = ((351, 41, 0), (443, 21, 0), (64, 26, 0), (10, 19, 0), (469, 44, 0), (542, 27, 0), (42, 15, 0),
                    (570, 30, 0), (25, 12, 0), (334, 32, 0), (67, 21, 0))
DUSK_LEFT_ABOVE = ((410, 23, 0), (433, 35, 0), (575, 12, 0), (523, 21, -1), (480, 20, -1), (560, 12, -1),
                   (344, 28, -1), (276, 18, -1), (389, 45, -1), (322, 15, -1), (433, 27, -1))
DUSK_LEFT_BELOW = ((417, 38, 0), (567, 33, 0), (75, 19, 0), (503, 19, 0), (41, 19, 0), (60, 19, 0), (15, 12, 0),
                   (538, 20, 0), (296, 26, 0), (323, 51, 0))
DUSK_RIGHT_ABOVE = ((352, 44, 0), (507, 39, 0), (300, 12, 0), (443, 21, 0), (411, 14, -1), (425, 12, -1),
                    (469, 37, -1), (283, 20, -1), (371, 24, -1), (506, 23, -1), (530, 42, -1))
DUSK_RIGHT_BELOW = ((351, 41, 0), (443, 21, 0), (64, 26, 0), (10, 19, 0), (469, 44, 0), (542, 27, 0), (42, 15, 0),
                    (570, 30, 0), (25, 12, 0), (334, 32, 0), (67, 21, 0))

# ---- strips end ----

CAPE = (((*CAPE_LEFT_ABOVE, (64, 96, 0)), (*CAPE_LEFT_BELOW, (64, 96, 0)),
         (('long', 12, 49), ('left', 84, 51), ('bank', 171, 51))),
        (CAPE_RIGHT_ABOVE, CAPE_RIGHT_BELOW, (('bank', -37, 51), ('dash', 113, 48), ('right', 186, 50))))
DUSK = (((*DUSK_LEFT_ABOVE, (64, 32, 0)), (*DUSK_LEFT_BELOW, (64, 32, 0)),
         (('long', -9, 52), ('bank', 235, 51), ('dash', 58, 83), ('right', 118, 66), ('dash', 226, 96),
          ('left', 5, 100))),
        (DUSK_RIGHT_ABOVE, DUSK_RIGHT_BELOW,
         (('dash', -32, 51), ('long', 30, 71), ('left', 96, 99), ('bank', 121, 55), ('dash', 214, 84),
          ('long', 262, 63))))


def cape(sky, sides, rows):
    """The rows of the left and of the right side, `rows` of dots."""
    return [beside(sky, BESIDE, rows, *side) for side in sides]


# ---- the bridge when it is broken: the view keeps to its right end, and its middle is gone ----

BROKEN = 46, 55                         # the columns that stay as they are
SHORE = 64, 66                          # the land's own end past the map, that is laid of pieces
SHORE_TOP = 7                           # above it the pieces have the sky of their own map
BEAM = 3, 5, 20, 25, 44, 4              # the left edge of the light on the sea: columns and rows of the map, and where to


def broken(sky, sea, shore):
    """`sky`: the layer's whole picture, `sea`: a map tile of it, `shore`: the rows of the columns in SHORE."""
    left, right = bridge(sky)
    whole, turn = [row[:KEPT * DOTS] for row in sky], len(sky[0]) // 2
    band = [kept + after + before for kept, after, before in zip(whole, right, left)][:SKY]
    first, last = BROKEN
    beside_it = (len(sky[0]) // DOTS - (last - first + 1)) // 2

    def dots(column, y):
        row, line = y // DOTS, y % DOTS
        if y < SKY:
            at = (column * DOTS - turn) % len(sky[0])
            return band[y][at:at + DOTS]
        from_x, end_x, from_y, end_y, to_x, to_y = BEAM
        if to_x <= column < first and row < to_y + end_y - from_y:
            at = (column - to_x + from_x) * DOTS
            return sky[(row - to_y + from_y) * DOTS + line][at:at + DOTS]
        if last < column < SHORE[0]:
            return sky[y][column * DOTS:column * DOTS + DOTS]
        if SHORE[0] <= column < SHORE[1] and row >= SHORE_TOP:
            return shore[y][(column - SHORE[0]) * DOTS:(column - SHORE[0] + 1) * DOTS]
        return sea[line]

    return [[[dot for column in range(at, at + beside_it) for dot in dots(column, y)] for y in range(16 * DOTS)]
            for at in (first - beside_it, last + 1)]
