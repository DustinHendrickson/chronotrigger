"""field_side_scatter.py: more of a sky that has things on it apart from each other, clouds or stars: each is taken from
the original's picture as a whole and put somewhere else, some of them into each other, so that they have new shapes.
"""
import random


def things_of(picture, apart):
    """The things on a picture that goes round: lists of (x, y, dot) round their middle. What is nearer to each other
    than `apart` dots belongs together."""
    high, wide = len(picture), len(picture[0])
    many = {}
    for row in picture:
        for dot in row:
            many[dot] = many.get(dot, 0) + 1
    sky = max(sorted(many), key=many.get)
    left = {(x, y) for y in range(high) for x in range(wide) if picture[y][x] != sky}
    things = []
    near = [(x, y) for y in range(-apart, apart + 1) for x in range(-apart, apart + 1)]
    for start in sorted(left):
        if start not in left:
            continue
        left.discard(start)
        found, reach = [start], [start]
        while reach:
            x, y = reach.pop()
            for right, down in near:
                at = (x + right) % wide, (y + down) % high
                if at in left:
                    left.discard(at)
                    reach.append((x + right, y + down))
                    found.append((x + right, y + down))
        middle_x = (min(x for x, _ in found) + max(x for x, _ in found)) // 2
        middle_y = (min(y for _, y in found) + max(y for _, y in found)) // 2
        things.append([(x - middle_x, y - middle_y, picture[y % high][x % wide]) for x, y in found])
    return sky, things


def reaching_over(picture, sky, apart, wide):
    """What of the picture's things comes into the new part, where these stand at its edge: (x, y, dot)."""
    high, there = len(picture), len(picture[0])
    for on_left in (True, False):
        edge = {(there - 1 if on_left else 0, y) for y in range(high)}
        reach, seen = [at for at in edge if picture[at[1]][at[0]] != sky], set()
        while reach:                                        # from the edge on into the picture's other end
            x, y = reach.pop()
            for right in range(-apart, apart + 1):
                for down in range(-apart, apart + 1):
                    at = x + right, (y + down) % high
                    far = at[0] - there if on_left else -1 - at[0]
                    if at not in seen and 0 <= far < there // 2 and picture[at[1]][at[0] % there] != sky:
                        seen.add(at)
                        reach.append(at)
        for x, y in sorted(seen):
            yield x - there if on_left else wide + x, y, picture[y][x % there]


def clustered(picture, wide, bright, step=16, most=9, chance=1):
    """`wide` columns more of a pattern of discs that stand in each other in clusters, as the shade of leaves does: the
    disc that stands alone is taken, and other clusters are made of it, until as much is covered as in the picture."""
    high, there = len(picture), len(picture[0])
    sky, things = things_of(picture, 1)
    disc = min((thing for thing in things if len(thing) > step * step), key=len)
    chance = random.Random(chance)
    rows = [[sky] * wide for _ in range(high)]
    covered = 0
    for x, y, dot in reaching_over(picture, sky, 1, wide):
        rows[y][x] = dot
        covered += 1
    enough = sum(dot != sky for row in picture for dot in row) * wide / there
    while covered < enough:
        x, y = chance.randrange(step, wide - step), chance.randrange(high)
        near = [rows[(y + down) % high][max(0, min(wide - 1, x + right))] for right in range(-40, 41, 8)
                for down in range(-40, 41, 8)]
        if sum(dot != sky for dot in near) > len(near) // 6:
            covered += 1                                    # (so that it ends)
            continue
        cluster = [(x, y)]
        for _ in range(chance.choice((0, 0, 2, 2, 3, 4, 5, most))):
            x, y = chance.choice(cluster)
            cluster.append((x + chance.choice((-step, 0, step)), y + chance.choice((-step, step))))
        for x, y in cluster:
            for right, down, dot in disc if step <= x < wide - step else ():
                row = rows[(y + down) % high]
                covered += row[x + right] == sky
                if bright(dot) > bright(row[x + right]):
                    row[x + right] = dot
    return rows


def scattered(picture, wide, bright, apart=2, room=6, joined=0., small=12, chance=1):
    """`wide` columns of sky that follow on the picture and lead to it again. `bright`: how strong a dot is, for things
    that lie over each other. `room`: dots between two of them. `joined`: what part of them lies partly over
    another one. Things of fewer than `small` dots fill what is left."""
    high, there = len(picture), len(picture[0])
    sky, things = things_of(picture, apart)
    chance = random.Random(chance)
    rows = [[sky] * wide for _ in range(high)]
    taken = [bytearray(wide) for _ in range(high)]
    for x, y, dot in reaching_over(picture, sky, apart, wide):
        rows[y][x] = dot
        for far in range(max(0, x - room), min(wide, x + room + 1)):
            taken[y][far] = 1
    big = [thing for thing in things if len(thing) >= small]
    little = [thing for thing in things if len(thing) < small]
    turns = max(1, round(wide / there * len(big)))
    order = []
    while len(order) < turns:
        order += chance.sample(big, len(big))
    last = {}

    def put(thing, tries, over):
        for _ in range(tries):
            x, y = chance.randrange(wide), chance.randrange(high)
            before = last.get(id(thing))
            if before is not None and abs(before - x) < wide // 3:
                continue
            if not all(room <= x + right < wide - room for right, _, _ in thing):
                continue
            hits = sum(taken[(y + down) % high][x + right] for right, down, _ in thing)
            if hits and not over or over and not len(thing) // 8 < hits < len(thing) // 2:
                continue
            for right, down, dot in thing:
                row = (y + down) % high
                if bright(dot) > bright(rows[row][x + right]):
                    rows[row][x + right] = dot
                for far in range(-room, room + 1):
                    taken[row][min(wide - 1, max(0, x + right + far))] = 1
                    taken[(row + far) % high][x + right] = 1
            last[id(thing)] = x
            return
    for thing in order[:turns]:
        put(thing, 400, chance.random() < joined)
    for _ in range(round(wide / there * len(little))):
        put(chance.choice(little), 60, False) if little else None
    return rows
