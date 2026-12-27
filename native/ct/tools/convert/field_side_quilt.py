"""field_side_quilt.py: more of a picture that the original only has 256 or 512 dots of: sea, clouds, lava, rock, snow.

The new part is laid of pieces of the picture, each from another place in it. A piece is chosen, out of many taken by
chance, that goes on best with what lies there already and that was not taken before; then it is cut into that along
the line where the two differ least. So nothing is drawn that is not the original's, and no shape comes round again in
the same surroundings.
"""
import random

from .field_side_noise import dot_number, rough


class Quilt:
    """`picture`: rows of dots, that goes round across and down. `apart`: how far the colours of two dots differ.
    `line`: finds the line of least difference (field_sides.least_line). `sources`: other pictures that pieces may
    come from: rows of dots, the first column and the one past the last, and how much lower they are than the picture;
    without them pieces are from the picture itself. `moved`: how much a piece may go up or down; None: at will.
    `level`: a piece from above that row stays in its rows, as the sky and what stands before it do; from below it none
    comes from above it. `soft`: the pieces go over into each other dot by dot all through the cut, for a picture that is
    itself made of such dots, and has no lines that this would break."""

    def __init__(self, picture, apart, line, piece=(48, 48), cut=16, moved=None, tries=70, again=9000, chance=1,
                 sources=(), goes_round=True, level=0, soft=False):
        self.picture, self.apart, self.line = picture, apart, line
        self.wide, self.high = len(picture[0]), len(picture)
        self.piece, self.moved, self.tries, self.again = piece, moved, tries, again
        self.least_cut, self.goes_round, self.level = cut, goes_round, level
        self.chance = random.Random(chance)
        self.sources, self.soft = sources, soft
        self.cost = 0
        self.taken = []                                             # where pieces are from and where they went

    def dot(self, x, y):
        return self.picture[y % self.high][x % self.wide]

    def lay(self, first, wide, joins_left, joins_right):
        """Rows of the columns from `first` on, as the picture would have them if it did not go round. Towards an edge
        that joins the picture itself goes on for a few dots, and is cut into."""
        self.first, self.columns = first, wide
        self.rows = [[None] * wide for _ in range(self.high)]
        across, down = self.places(wide, self.piece[0], False), self.places(self.high, self.piece[1], self.goes_round)
        self.cut = (self.piece[0] - min((b - a for a, b in zip(across, across[1:])), default=self.piece[0] - 1),
                    self.piece[1] - min((b - a for a, b in zip(down, down[1:])), default=self.piece[1] - 1))
        for joins, columns in ((joins_left, range(self.cut[0])), (joins_right, range(wide - self.cut[0], wide))):
            for x in columns if joins else ():
                for y in range(self.high):
                    self.rows[y][x] = self.dot(first + x, y)
        for y in down:
            for x in reversed(across) if joins_right and not joins_left else across:
                self.put(x, y)
        return self.rows

    def places(self, size, piece, goes_round):
        """Where pieces begin, equally far from each other, so that each lies over the next one by the cut at least."""
        step = piece - self.least_cut
        if goes_round:
            many = -(-size // step)
            return [size * n // many for n in range(many)]
        many = max(1, -(-(size - self.least_cut) // step))
        return [(size - piece) * n // max(1, many - 1) for n in range(many)]

    def there(self, x, y):
        if not 0 <= x < self.columns or not self.goes_round and not 0 <= y < self.high:
            return False
        return self.rows[y % self.high][x] is not None

    def zones(self, x, y):
        """On which sides of a piece something lies already."""
        wide, high = self.piece
        across, down = range(x + 4, x + wide, 8), range(y + 4, y + high, 8)
        inner = range(y + self.cut[1], y + high - self.cut[1] + 1, 4)
        return {'left': any(self.there(x, at) for at in inner), 'right': any(self.there(x + wide - 1, at) for at in inner),
                'top': any(self.there(at, y) for at in across), 'foot': any(self.there(at, y + high - 1) for at in across)}

    def put(self, x, y):
        wide, high = self.piece
        zones = self.zones(x, y)
        cut, foot = self.cut
        lies = [(n, m) for m in range(high) for n in range(wide) if self.there(x + n, y + m)
                and (zones['left'] and n < cut or zones['right'] and n >= wide - cut
                     or zones['top'] and m < foot or zones['foot'] and m >= high - foot)]
        seen = lies[::max(1, len(lies) // 300)]
        best = None
        for n in range(100 * self.tries):
            if n >= self.tries and best is not None:
                break
            rows, first, end, lower = self.chance.choice(self.sources) if self.sources else (self.picture, 0, 0, 0)
            from_x = self.chance.randrange(first, end - wide + 1) if end else self.chance.randrange(self.wide)
            from_y = (self.chance.randrange(len(rows)) if self.moved is None
                      else y + lower + self.chance.randint(-self.moved, self.moved))
            if y < self.level:
                from_y = y + lower
            elif not self.goes_round and self.moved is None:
                from_y = max(self.level + lower, min(len(rows) - high, from_y))
            if not self.goes_round and not 0 <= from_y <= len(rows) - high:
                continue                                    # that source has nothing for these rows
            cost = self.known(rows, from_x, from_y, x, y)
            for n, m in seen:
                cost += 40 * self.apart(self.rows[(y + m) % self.high][x + n],
                                        rows[(from_y + m) % len(rows)][(from_x + n) % len(rows[0])])
                if best is not None and cost >= best[0]:
                    break
            if best is None or cost < best[0]:
                best = cost, rows, from_x, from_y
        cost, rows, from_x, from_y = best
        self.cost += cost
        self.taken.append((id(rows), from_x, from_y, x + self.first, y))
        self.sew(x, y, rows, from_x, from_y, zones)

    def known(self, rows, from_x, from_y, x, y):
        """What it costs that a piece, or one that has much in common with it, was taken already; the picture itself
        stands beside the new part."""
        def round_way(far, size):
            far = abs(far) % size
            return min(far, size - far)

        cost = 0
        itself = [(id(rows), from_x, from_y, turn * self.wide + from_x % self.wide, from_y)
                  for turn in ((0,) if rows is self.picture else ())]
        for other, other_x, other_y, at_x, at_y in (*self.taken, *itself):
            if other != id(rows):
                continue
            near = max(round_way(from_x - other_x, len(rows[0])), round_way(from_y - other_y, len(rows)))
            if near < self.piece[0]:
                far = max(abs(at_x - x - self.first), 1)
                cost += self.again * (1 - near / self.piece[0]) / (1 + far / 200)
        return cost

    def sew(self, x, y, rows, from_x, from_y, zones):
        wide, high = self.piece
        cut, deep = self.cut
        new = [[rows[(from_y + m) % len(rows)][(from_x + n) % len(rows[0])] for n in range(wide)] for m in range(high)]
        old = [[self.rows[(y + m) % self.high][x + n] if self.there(x + n, y + m) else None for n in range(wide)]
               for m in range(high)]

        def lines(cells):
            return self.line([[self.apart(old[m][n], new[m][n]) if old[m][n] is not None else 0 for n, m in row]
                              for row in cells])

        keep = [[old[m][n] is not None for n in range(wide)] for m in range(high)]
        take = [[True] * wide for _ in range(high)]
        if self.soft:
            self.fade(take, x, y, zones)
            zones = {side: False for side in zones}
        if zones['left']:
            for m, at in enumerate(lines([[(n, m) for n in range(cut)] for m in range(high)])):
                take[m][:at] = [False] * at
        if zones['right']:
            for m, at in enumerate(lines([[(wide - cut + n, m) for n in range(cut)] for m in range(high)])):
                take[m][wide - cut + at:] = [False] * (cut - at)
        if zones['top']:
            for n, at in enumerate(lines([[(n, m) for m in range(deep)] for n in range(wide)])):
                for m in range(at):
                    take[m][n] = False
        if zones['foot']:
            for n, at in enumerate(lines([[(n, high - deep + m) for m in range(deep)] for n in range(wide)])):
                for m in range(high - deep + at, high):
                    take[m][n] = False
        for m in range(high):
            for n in range(wide):
                inside = 0 <= x + n < self.columns and (self.goes_round or 0 <= y + m < self.high)
                if inside and (take[m][n] or not keep[m][n]):
                    self.rows[(y + m) % self.high][x + n] = new[m][n]

    def fade(self, take, x, y, zones):
        """Of the dots in a cut more and more are the new piece's; how many is not the same all along it."""
        wide, high = self.piece
        for m in range(high):
            for n in range(wide):
                much = min([1.] + [(far + .5) / cut for side, far, cut in (
                    ('left', n, self.cut[0]), ('right', wide - 1 - n, self.cut[0]),
                    ('top', m, self.cut[1]), ('foot', high - 1 - m, self.cut[1])) if zones[side]])
                if much < 1:
                    at_x, at_y = self.first + x + n, (y + m) % self.high
                    much = much * 1.5 - .25 + .45 * rough(3, at_x / 14, at_y / 14, 3)
                    take[m][n] = much > .5 + .5 * dot_number(4, at_x, at_y)
