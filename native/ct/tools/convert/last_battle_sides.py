"""last_battle_sides.py: what stands beside the last battle's place, for windows that are wider than the original's
screen. (Beside the pictures that fade in over it: last_battle_eras.py.)

The place is a burst of rays. Each ray is a wedge from the middle of the picture, and its colours go on by one of the
fourteen that run (scene_colour_sets) as the logarithm of the way from there, faster in one ray than in another. So the
rays at the picture's edge go on beyond it as they are. They would grow broader and broader: new ones begin between
them, each in a point, as they do in the picture itself."""
import bisect
import math
import random

WIDE, HIGH = 256, 224
SEEN = 224                              # beside it, in a picture of 32:9
RUNNING = 14
MIDDLE_X, MIDDLE_Y = 127.5, 111.5
PALETTES = ((7, 5), (6, 7))             # above and below the middle, on its left and right
FIRST_OF = {5: 0, 6: 4, 7: 10}          # where in the set of colours each palette begins


def step_of(dot):
    """A dot's place in the round of colours."""
    return (dot % 16 - 1 + FIRST_OF[dot // 16]) % RUNNING


def dot_of(step, palette):
    return palette * 16 + 1 + (step - FIRST_OF[palette]) % RUNNING


class Ray:
    """`slant`: how many colours further one of the ray's edges is than the other, by the angle from its middle."""

    def __init__(self, first, pace, middle, slant):
        self.first, self.pace, self.middle, self.slant = first, pace, middle, slant

    def step(self, far, angle):
        return int(math.floor(self.first + self.pace * math.log(far) + self.slant * (angle - self.middle))) % RUNNING


class Burst:
    """One side of the picture: `hand` is -1 for the left and 1 for the right. Angles are the ways down for one way
    across, so that a ray's edges are straight lines through the middle."""

    def __init__(self, dots, hand, seed):
        self.dots, self.hand = dots, hand
        self.chance = random.Random(seed)
        self.edges, self.rays = self.rays_at_edge()
        self.new = []

    def seen(self, angle, across):
        x = int(math.floor(MIDDLE_X + self.hand * across + 0.5))
        y = int(math.floor(MIDDLE_Y + angle * across + 0.5))
        return step_of(self.dots[min(max(y, 0), HIGH - 1) * WIDE + min(max(x, 0), WIDE - 1)])

    def pace_of(self, angle):
        """How fast the colours go on in the ray at an angle, by its last stretch before the edge: as long as they only
        go on by one each time."""
        stretch, steps, before = math.sqrt(1 + angle * angle), 0, self.seen(angle, 127.5)
        marks = []
        for n in range(1, 100):
            across = 127.5 - n
            now = self.seen(angle, across)
            if (before - now) % RUNNING == 1:
                steps += 1
                marks.append((math.log((across + 0.5) * stretch), -steps))
            elif now != before:
                break
            before = now
        if len(marks) < 2:
            return None, n
        (low, one), (high, other) = marks[-1], marks[0]
        return (other - one) / (high - low), n

    def rays_at_edge(self):
        """The rays that reach the edge: the angles between them, and the rays."""
        lines = []
        for y in range(HIGH):
            angle = (y - MIDDLE_Y) / 127.5
            pace, length = self.pace_of(angle)
            lines.append((angle, self.seen(angle, 127.5), pace, length))
        groups = [[lines[0]]]
        for one, other in zip(lines, lines[1:]):
            apart = (other[1] - one[1] + 7) % RUNNING - 7
            differ = one[2] and other[2] and abs(math.log(one[2] / other[2])) > 0.35
            if abs(apart) > 1 or differ:
                groups.append([])
            groups[-1].append(other)
        paces = [line[2] for line in lines if line[2]]
        self.paces = paces
        edges, rays, self.slants = [], [], []
        for group in groups:
            known = sorted(line[2] for line in group if line[2])
            pace = known[len(known) // 2] if known else self.chance.choice(paces)
            angle, step = group[len(group) // 2][:2]
            slant = self.slant_of(group, pace)
            far = 127.5 * math.sqrt(1 + angle * angle)
            # As far into its step as the picture shows it at the edge.
            within = 0.5
            for n in range(1, 60):
                if self.seen(angle, 127.5 - n) != step:
                    within = min(pace * math.log(127.5 / (127.5 - n + 0.5)), 0.95)
                    break
            rays.append(Ray(step + within - pace * math.log(far), pace, angle, slant))
            edges.append(group[0][0] - 0.5 / 127.5)
        return edges, rays

    def slant_of(self, group, pace):
        """How the colours go on from one of a ray's edges to the other, by its dots at the picture's edge."""
        if len(group) < 4:
            return 0
        steps, at = [], 0
        for one, other in zip(group, group[1:]):
            steps.append(at)
            at += (other[1] - one[1] + 7) % RUNNING - 7
        steps.append(at)
        plain = [step - pace * math.log(math.sqrt(1 + line[0] ** 2)) for step, line in zip(steps, group)]
        middle, mean = sum(line[0] for line in group) / len(group), sum(plain) / len(plain)
        slant = sum((line[0] - middle) * (step - mean) for line, step in zip(group, plain)) \
            / sum((line[0] - middle) ** 2 for line in group)
        self.slants.append(slant * (group[-1][0] - group[0][0]))
        return slant

    def grow(self, across_most, widths):
        """New rays, so that they stay as narrow as they are at the edge: where the picture is twice as wide there are
        twice as many. `widths`: of the rays at the edge, as angles."""
        lowest, highest = self.edges[0], -self.edges[0]
        many = int((highest - lowest) / (sum(widths) / len(widths)) * 1.5)
        places = [(self.chance.random() + n) / many for n in range(many)]
        self.chance.shuffle(places)
        for n, place in enumerate(places):
            # Evenly by the logarithm, and so that some have begun just beyond the edge.
            tip = 129 * (across_most / 129) ** (0.9 * (n + self.chance.random()) / many)
            whole = tip * self.chance.uniform(1.15, 1.7)
            width = max(self.chance.choice(widths) * self.chance.uniform(0.5, 1) * (129 / tip) ** 0.5, 5 / whole)
            pace = self.chance.choice(self.paces) * self.chance.uniform(0.85, 1.15)
            lean = self.chance.uniform(0.2, 0.8)
            angle = lowest + (highest - lowest) * place
            slant = self.chance.choice((-1, 1)) * self.chance.uniform(1, 3.5) / width
            self.new.append((tip, whole, angle, width * lean, width * (1 - lean),
                             Ray(self.chance.uniform(0, RUNNING), pace, angle, slant)))
        self.new.sort(key=lambda ray: ray[0])

    def step(self, across, down):
        angle = down / across
        far = math.hypot(across, down)
        for tip, whole, middle, before, after, ray in reversed(self.new):
            if across > tip:
                share = min((across - tip) / (whole - tip), 1)
                if middle - before * share < angle <= middle + after * share:
                    return ray.step(far, angle)
        return self.rays[max(bisect.bisect_right(self.edges, angle) - 1, 0)].step(far, angle)


def without_specks(rows):
    """Where a ray is thinner than a dot, single dots of it are left: they take the colour of the dot above."""
    def alike(one, other):
        return (step_of(one) - step_of(other) + 1) % RUNNING <= 2

    clean = [list(row) for row in rows]
    for y in range(1, HIGH - 1):
        for x in range(1, len(rows[0]) - 1):
            beside = rows[y - 1][x], rows[y + 1][x], rows[y][x - 1], rows[y][x + 1]
            if not any(alike(rows[y][x], dot) for dot in beside):
                clean[y][x] = dot_of(step_of(clean[y - 1][x]), rows[y][x] // 16)
    return clean


def burst(dots, columns):
    """The dots beside the place's picture, `columns` on each side: two pictures of that width, the left and the
    right."""
    sides = []
    for hand, seed in ((-1, 3), (1, 8)):
        side = Burst(dots, hand, seed)
        widths = [after - before for before, after in zip(side.edges, side.edges[1:] + [-side.edges[0]])]
        side.grow(127.5 + min(columns, SEEN), widths)
        rows = []
        for y in range(HIGH):
            palette = PALETTES[y > MIDDLE_Y][hand > 0]
            row = [dot_of(side.step(128.5 + n, y - MIDDLE_Y), palette) for n in range(columns)]
            rows.append(row[::-1] if hand < 0 else row)
        sides.append(without_specks(rows))
    return sides
