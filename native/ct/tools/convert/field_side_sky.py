"""field_side_sky.py: the night sky and the mountains beside Guardia's prison bridge and Magus' tower.

The original's picture is 256 dots wide with one mountain, and goes round. Beside it the clouds, the pale hills behind
the plain and the ridges go on here in other shapes. The colours of the sky are in the palette from the dark of the
night to the brightest cloud, so a dot's number says how bright it is, and clouds are heights that the numbers are read
from. The ridges have new lines, and under these the ground of the original's.
"""
import random

from .field_side_noise import dot_number, lead, rough

WIDE = 256                              # of the original's picture
NIGHT, FIRST_CLOUD, BRIGHTEST, BLACK = 47, 33, 45, 79
STEPS = BRIGHTEST - FIRST_CLOUD + 1
CLOUDS_END = 92                         # the row from which on all is bright, and the hills begin
HILLS = (                               # colour, row, how much it goes up and down, how wide its waves are, how rough
    (43, 103, 5, 60, .45), (42, 111, 3.4, 30, .6), (40, 114.5, 2.2, 17, .6), (39, 116, 1.8, 14, .6),
    (37, 118.4, 1, 12, .5), (35, 119.4, .7, 30, .5), (34, 122, 2.5, 90, .3), (33, 131, 7, 120, .25))
RIDGES = (138, 17, 70, 70), (161, 15, 42, 55)   # row, up and down, how wide, and over so many dots from the edge
GROUND = 70                             # rows of the original's under a ridge
CUT = 10                                # dots in which one stretch of ground goes over into the next


class NightSky:
    """The original's picture, rows of dots, and the colours that they have."""

    def __init__(self, picture, colours, least_line, colours_apart):
        self.picture, self.colours = picture, colours
        self.least_line, self.apart = least_line, colours_apart
        self.sky = {colours[dot] for dot in (*range(FIRST_CLOUD, BRIGHTEST + 1), 49, 50, 61, 62)}
        self.ridge = [self.ridge_at(x) for x in range(WIDE)]

    def ridge_at(self, x):
        """The first row of land in a column."""
        for y in range(CLOUDS_END, 250):
            if all(self.colours[self.picture[y + n][x]] not in self.sky for n in range(3)):
                return y
        return 250

    def beside(self, on_left, wide, shape):
        edge = 0 if on_left else WIDE - 1
        self.wide, self.shape = wide, shape
        self.far = [wide - 1 - n if on_left else n for n in range(wide)]
        self.at = [n - wide if on_left else WIDE + n for n in range(wide)]
        self.nearest = wide - 1 if on_left else 0
        rows = self.clouds(edge)
        rows += [[BRIGHTEST] * wide for _ in range(WIDE - CLOUDS_END)]
        self.hills(rows, edge)
        for number, ridge in enumerate(RIDGES):
            self.land(rows, edge, number, *ridge)
        return rows

    def clouds(self, edge):
        shape, wide = self.shape, self.wide
        bright = [[0.] * wide for _ in range(CLOUDS_END)]
        for n, x in enumerate(self.at):
            line = 79 + 13 * rough(shape, x / 75, 0, 2)
            for y in range(CLOUDS_END):
                high = (y - line) / 9 + 1.9 * rough(shape + 10, x / 24, y / 13, 5, .62) * max(
                    .25, min(1, 1.4 - abs(y - line) / 26))
                value = (high + 1.1) * 7
                shade = rough(shape + 30, x / 30, y / 9, 4, .6) - .12
                if high > .6:
                    value = min(STEPS, STEPS - 11 * shade * max(0, min(1, (90 - y) / 9)) if shade > 0 else STEPS)
                value = max(0, min(STEPS, value))
                bright[y][n] = value + (STEPS - value) * max(0, min(1, (y - 78) / 12))
        gaps = []
        for y in range(CLOUDS_END):
            dot = self.picture[y][edge]
            gaps.append((0 if dot == NIGHT else max(0, dot - FIRST_CLOUD + 1)) - bright[y][self.nearest])
        rows = []
        for y in range(CLOUDS_END):
            row = []
            for n, far in enumerate(self.far):
                around = far // 5
                near = [gaps[min(CLOUDS_END - 1, max(0, y + k))] for k in range(-around, around + 1)]
                much = lead(far + (9 * rough(shape + 70, n / 9, y / 5, 3) + 3) * min(1, far / 6), 40)
                value = max(0, min(STEPS, round(bright[y][n] + much * sum(near) / len(near))))
                row.append(FIRST_CLOUD - 1 + value if value else NIGHT)
            rows.append(row)
        return rows

    def hills(self, rows, edge):
        for number, (colour, row, high, wide, much) in enumerate(HILLS):
            there = next((y for y in range(CLOUDS_END + 2, 150) if self.picture[y][edge] <= colour), row)
            line = [row + high * 1.6 * rough(self.shape + 50 + number * 7, x / wide, 0, 5, much) for x in self.at]
            gap = there - line[self.nearest]
            for n, far in enumerate(self.far):
                first = line[n] + gap * lead(far, 40)
                for y in range(CLOUDS_END + 2, WIDE):
                    if y >= first + (.5 if number == 0 and (y + n) & 1 else 0):
                        rows[y][n] = min(rows[y][n], colour)

    def land(self, rows, edge, number, row, high, wide, over):
        shape = self.shape
        line = [row + high * 1.7 * rough(shape + 90 + number * 9, x / wide, 0, 6, .5) for x in self.at]
        gap = self.ridge[edge] - line[self.nearest]
        ground = self.ground(random.Random(shape * 7 + number))
        for n, (x, far) in enumerate(zip(self.at, self.far)):
            first = round(line[n] + (26 * lead(far, 40) if number else gap * lead(far, over)))
            deep = 24 + 20 * rough(shape + 110 + number, x / 23, 0, 3, .6)
            deep = deep * min(1, far / 60) - 12 * lead(far, 50)      # the original's edge is dark under its line
            for y in range(max(first, CLOUDS_END), WIDE):
                under = y - first
                dark = (under - deep) / 16 + .35 * rough(shape + 120 + number, x / 3, y / 3, 2)
                seen = under < GROUND and dark < dot_number(shape + 130, x, y) * .25 + .25
                rows[y][n] = ground[under][n] if seen else BLACK

    def ground(self, chance):
        """Stretches of the original's ground side by side, with its line in row 0, each cut into the next one."""
        def dot(x, under):
            return self.picture[min(self.ridge[x] + under, 250)][x] if x < WIDE else BLACK

        rows = [[BLACK] * self.wide for _ in range(GROUND)]
        first, before = 0, None
        while first < self.wide:
            many = chance.randrange(36, 64)
            source = chance.randrange(130, 254 - many)
            for n in range(first, min(self.wide, first + many)):
                for under in range(GROUND):
                    rows[under][n] = dot(source + n - first, under)
            if before is not None and first + CUT <= self.wide:
                old = [[dot(before + n, under) for n in range(CUT)] for under in range(GROUND)]
                cuts = self.least_line([[self.apart(self.colours[old[under][n]], self.colours[rows[under][first + n]])
                                         for n in range(CUT)] for under in range(GROUND)])
                for under in range(GROUND):
                    rows[under][first:first + cuts[under]] = old[under][:cuts[under]]
            first, before = first + many, source + many
        return rows
