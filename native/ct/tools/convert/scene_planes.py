"""scene_planes.py: larger grounds and longer horizons from the small ones of the cartridge. No part itself.

A ground of the scenes is a small square of tiles that comes round and round, which a wide window or a view into the
distance shows several times over. `wider` and `world` lay it out as often as is asked and then change all of it but
the first: patches from other places of the art are laid over it, each grown until all along its edge there are only
tiles side by side that are so in the art itself, and no seam is seen. First some patches of the ground's own plain
pattern make room. `panorama` does the same for a strip on the horizon, column by column. What goes where is by
chance, but the same each time.
"""
import collections
import random

STEP = 4                                # the ground's own pattern comes round after so many tiles
SEED = 3                                # tiles each way, that a patch begins with
LEAST, MOST, PLAIN_MOST = 16, 2400, 4500        # tiles of a patch
TRIES, WORLD_TRIES = 600, 300           # for each square of the result
SQUARE = 64 * 64                        # tiles


class Ground:
    """A ground in the making: `out`, its tiles row by row, of which the first ones, up to `kept`, stay as they are."""

    def __init__(self, art, wide, high, out, full_wide, full_high, kept):
        self.wide, self.high, self.full_wide, self.full_high, self.kept = wide, high, full_wide, full_high, kept
        self.art, self.out = art, out
        # by the two tiles' numbers: whether the second is there right of the first, and below it
        self.beside, self.below = bytearray(0x10000), bytearray(0x10000)
        for y in range(high):
            for x in range(wide):
                tile = art[y * wide + x] << 8
                self.beside[tile | art[y * wide + (x + 1) % wide]] = 1
                self.below[tile | art[(y + 1) % high * wide + x]] = 1

    def grow(self, from_, from_wide, across, down, from_high, most, x, y):
        """A patch of `from_`, moved by so much, that can be taken over: its places and their tiles; None if it would
        be too large or reach what stays."""
        wide, out, beside, below = self.full_wide, self.out, self.beside, self.below
        kept_wide, kept_high, size = self.kept[0], self.kept[1], wide * self.full_high
        patch, edge = {}, []

        def take(at):
            row, column = divmod(at, wide)
            if row < kept_high and column < kept_wide:
                return False
            patch[at] = from_[(row + down) % from_high * from_wide + (column + across) % from_wide]
            edge.append(at)
            return True

        for row in range(SEED):
            for column in range(SEED):
                if not take((y + row) % self.full_high * wide + (x + column) % wide):
                    return None
        while edge:
            at = edge.pop()
            tile = patch[at]
            right = at + 1 if (at + 1) % wide else at + 1 - wide
            left = at - 1 if at % wide else at - 1 + wide
            under, over = (at + wide) % size, (at - wide) % size
            for near, fits in ((right, beside[tile << 8 | out[right]]), (left, beside[out[left] << 8 | tile]),
                               (under, below[tile << 8 | out[under]]), (over, below[out[over] << 8 | tile])):
                if not fits and near not in patch and (len(patch) >= most or not take(near)):
                    return None
        return patch

    def change(self, pattern_side, plain, tries=TRIES, level=0):
        """Lay patches: for each square `plain` tries with the pattern alone, the others up to `tries` with the art.
        In the first `level` rows, where there is a thing that must not leave its place, the art is moved sideways
        alone."""
        chance = random.Random(1)
        art, out, wide, high = self.art, self.out, self.wide, self.high
        blocks = collections.Counter(
            tuple(art[(y + n) * wide + x + k] for n in range(pattern_side) for k in range(pattern_side))
            for y in range(0, high, pattern_side) for x in range(0, wide, pattern_side))
        pattern = blocks.most_common(1)[0][0]
        bare = [tile in pattern for tile in range(0x100)]
        squares = self.full_wide * self.full_high // SQUARE
        for number in range(tries * squares):
            across, down = STEP * chance.randrange(wide // STEP), STEP * chance.randrange(high // STEP)
            x, y = chance.randrange(self.full_wide), chance.randrange(self.full_high)
            if number < plain * squares:
                patch = self.grow(pattern, pattern_side, 0, 0, pattern_side, PLAIN_MOST, x, y)
            else:
                patch = self.grow(art, wide, across, 0 if y < level else down, high, MOST, x, y)
                # nothing is covered with less than there was
                if patch and sum(bare[tile] - bare[out[at]] for at, tile in patch.items()) > 0:
                    continue
            if patch and len(patch) >= LEAST:
                for at, tile in patch.items():
                    out[at] = tile
        return out


def wider(square, side, copies, pattern_side, plain):
    """`square`: side times side tiles, whose plain pattern has pattern_side tiles each way. The same art, `copies`
    times as large each way, as a list of tiles; `plain`: how many tries for each square are for the pattern alone."""
    full = side * copies
    square = list(square)
    out = [square[y % side * side + x % side] for y in range(full) for x in range(full)]
    return Ground(square, side, side, out, full, full, (side, side)).change(pattern_side, plain)


def world(art, wide, high, rest, full_wide, full_high, pattern_side, plain):
    """As `wider`, for `art` of any shape that has a thing in it that is there once, as a road: under the art come
    its rows from `rest` on, over and over."""
    art = list(art)
    rows = list(range(high)) + [rest + n % (high - rest) for n in range(full_high - high)]
    out = [art[row * wide + x % wide] for row in rows for x in range(full_wide)]
    ground = Ground(art, wide, high, out, full_wide, full_high, (wide, high))
    return ground.change(pattern_side, plain, WORLD_TRIES, high)


# ---- what stands on the horizon ----

def apart(one, other):
    """How different two columns of dots are, each dot a 15-bit colour or None where nothing is."""
    bare, out = 60, 0
    for a, b in zip(one, other):
        if a is None or b is None:
            out += bare * (a is not b)
        else:
            out += sum(abs((a >> at & 31) - (b >> at & 31)) for at in (0, 5, 10))
    return out


def panorama(columns, length, most):
    """Which of a strip's columns of tiles come one after the other in a strip of `length`: the strip itself first,
    then in another order each time, only with neighbours whose edges fit to `most`. `columns`: for each its first
    and its last column of dots."""
    count = len(columns)
    after = [[other for other in range(count) if apart(columns[one][1], columns[other][0]) <= most
              or other == (one + 1) % count] for one in range(count)]
    chance = random.Random(1)
    out = list(range(count))
    while len(out) < length or 0 not in after[out[-1]]:
        choice = [other for other in after[out[-1]] if other not in out[-3:]] or after[out[-1]]
        out.append(chance.choice(choice))
        if len(out) > length:           # the end has to lead back to the beginning: a stretch of it once more
            del out[max(count, length - 4 * count):]
    return out
