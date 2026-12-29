"""What the other scripts here share: the decoded movies, the scenes and how they are split, and the lessons.

Everything that is made goes to build/ct/movie-net/vsr, which git ignores: it holds pictures from the player's disc.
"""
import ctypes
import json
import multiprocessing
import os
import subprocess
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
GAME = ROOT / 'native/ct'
TEACHERS = ROOT / 'build/ct/movie-net'
WORK = TEACHERS / 'vsr'
INCLUDES = [f'-I{GAME}/src', f'-I{ROOT}/../nativeshvc/include']

H, W = 178, 320                 # the picture on the disc
TIMES = 4
SIDE, FRAMES, INPUTS = 64, 8, 20  # of a lesson: dots each way, frames, numbers a dot (lessons.c has the same)
NOWHERE = 32767                 # MOVIE_NOWHERE
AROUND = (-1, 1, -2, 2)         # the neighbours, in the order that movie_net.c lays them
FILMS = ('opening robo reptites masamune magus dactyls epoch ocean_palace ending ending_last '
         'ending_written ending_last_written').split()
POINTER = ctypes.c_void_p


def pointer(array):
    return array.ctypes.data_as(POINTER)


def library(name, sources, *options):
    """A C library of these sources, built anew when one of them is newer."""
    out = WORK / name
    sources = [Path(s) for s in sources]
    if not out.exists() or out.stat().st_mtime < max(s.stat().st_mtime for s in sources):
        fresh = out.with_suffix(f'.{os.getpid()}')      # several programs may build it at once
        subprocess.run(['cc', '-O3', '-dynamiclib', *INCLUDES, *options, *map(str, sources), '-o', str(fresh)],
                       check=True)
        fresh.replace(out)      # a program that has the old one loaded keeps it
    return ctypes.CDLL(str(out))


MOTION = GAME / 'src/movie/movie_motion.c'


def motion_library(loaded=None):
    lib = loaded or library('motion.dylib', [MOTION])
    lib.movie_motion.argtypes = [ctypes.c_uint, POINTER, POINTER, ctypes.c_int, ctypes.c_int, POINTER]
    lib.movie_lay_over.argtypes = [POINTER, POINTER, POINTER, ctypes.c_int, ctypes.c_int, POINTER, ctypes.c_uint]
    lib.movie_motion.restype = lib.movie_lay_over.restype = None
    return lib


def unpack_films():
    """Every frame of every movie, by the game's own decoder (frames.c), to frames/."""
    (WORK / 'frames').mkdir(parents=True, exist_ok=True)
    sources = [HERE / 'frames.c', GAME / 'src/movie/movie_frame.c', GAME / 'src/movie/movie_smooth.c']
    subprocess.run(['cc', '-O3', *INCLUDES, *map(str, sources), '-o', str(WORK / 'frames-tool')], check=True)
    for film in FILMS:
        if not (WORK / f'frames/{film}.txt').exists():
            subprocess.run([str(WORK / 'frames-tool'), str(GAME / f'assets/{film}.str'), str(WORK / 'frames' / film)],
                           check=True)


class Film:
    """A movie's frames: brightness as it was unpacked, the same smoothed, and the colour at half the size."""

    def __init__(self, name):
        self.raw = np.memmap(WORK / f'frames/{name}.src', np.int16, 'r').reshape(-1, H * W * 5 // 2)
        table = np.loadtxt(WORK / f'frames/{name}.txt', dtype=int)
        self.coarse = table[:, 1]
        self.at = {number: i for i, number in enumerate(table[:, 0])}

    def _plane(self, number, start, shape):
        return self.raw[self.at[number], start:start + int(np.prod(shape))].reshape(shape).astype(np.float32) / 100

    def rough(self, number):
        return self._plane(number, 0, (H, W))

    def bright(self, number):
        return self._plane(number, H * W, (H, W))

    def colour(self, number):
        return self._plane(number, 2 * H * W, (2, H // 2, W // 2))      # blue, red

    def dots(self, number):
        """The four numbers that a net gets for each dot, as put_in in movie_net.c makes them."""
        planes = [self.rough(number)[..., None], self.bright(number)[..., None],
                  twice(self.colour(number).transpose(1, 2, 0))]
        return np.ascontiguousarray(np.concatenate(planes, -1) / 255, np.float32)


def twice(planes):
    """Planes (h, w, n) evenly enlarged by two, as movie_enlarge_row does it."""
    for axis in (0, 1):
        n = planes.shape[axis]
        padded = np.concatenate([planes.take([0], axis), planes, planes.take([-1], axis)], axis)
        before, here, after = (padded.take(range(k, k + n), axis) for k in (0, 1, 2))
        shape = list(planes.shape)
        shape[axis] *= 2
        planes = np.stack([.25 * before + .75 * here, .75 * here + .25 * after], axis + 1).reshape(shape)
    return planes


def scenes():
    """(film, first, last, use) of every scene. A whole scene is for one use: train, valid or test. The endings with
    writing show the plain ones' scenes, so those are left out."""
    parts = json.loads((TEACHERS / 'parts.json').read_text())['parts']
    films = sorted({p[0] for p in parts})
    rng = np.random.default_rng(202612)
    out = []
    for title in sorted({f.removesuffix('_written') for f in films}):
        names = [f for f in films if f.removesuffix('_written') == title]
        bounds = sorted({n for film, first, last, _ in parts if film in names for n in (first, last + 1)})
        found = [(a, b) for a, b in zip(bounds, bounds[1:]) if b - a >= 8]
        rng.shuffle(found)
        held = max(1, len(found) // 9)
        for i, (a, b) in enumerate(found):
            use = 'test' if i < held else 'valid' if i < 2 * held else 'train'
            out.append((title, int(a), int(b) - 1, use))
    return out


def still_parts():
    """Each part of the pool that stills.py made: its rows (film, frame, use, frames put together) and its pictures."""
    for part in range(4):
        rows = json.loads((WORK / f'pool/{part}.json').read_text())
        bright = np.memmap(WORK / f'pool/{part}.y', np.uint8, 'r').reshape(len(rows), H * TIMES, W * TIMES)
        colour = np.memmap(WORK / f'pool/{part}.c', np.uint8, 'r').reshape(len(rows), 2, H * 2, W * 2)
        yield rows, bright, colour


class Lessons:
    """Made lessons (lessons.c): in, ways to the frame before, and the clean brightness and colour that are asked for."""

    def __init__(self, uses=('train',)):
        bright, colour = [], []
        for rows, y, c in still_parts():
            keep = [i for i, row in enumerate(rows) if row[2] in uses]
            bright.append(y[keep])
            colour.append(c[keep])
        self.bright, self.colour = np.concatenate(bright), np.concatenate(colour)
        self.lib = motion_library(library('lessons.dylib', [HERE / 'lessons.c', MOTION], '-ffast-math'))
        self.lib.lesson_make.argtypes = [ctypes.c_ulonglong, POINTER, POINTER, ctypes.c_int, ctypes.c_float,
                                         ctypes.c_int] + [POINTER] * 4
        self.lib.lesson_make.restype = None
        self.taps = np.load(WORK / 'taps.npy').astype(np.float64)
        self.soften(0)
        coarse = np.concatenate([np.loadtxt(WORK / f'frames/{film}.txt', dtype=int)[:, 1] for film in FILMS[:10]])
        self.coarse = coarse[coarse <= 9]

    def soften(self, part):
        """How the stills are made small: as was fitted to the disc, or that much on the way to a plain mean."""
        plain = np.r_[np.zeros(4), np.full(4, .25), np.zeros(4)]
        taps = (self.taps + part * (plain - self.taps)).astype(np.float32)
        self.lib.lesson_kernel(pointer(taps), pointer(taps))

    def one(self, seed):
        rng = np.random.default_rng(seed)
        given = np.empty((FRAMES, SIDE, SIDE, INPUTS), np.float32)
        ways = np.empty((FRAMES, SIDE, SIDE, 2), np.int16)
        bright = np.empty((FRAMES, 4 * SIDE, 4 * SIDE), np.uint8)
        colour = np.empty((FRAMES, 2 * SIDE, 2 * SIDE, 2), np.int8)
        noise = float(rng.uniform(.1, 1.5))
        coarse = int(rng.choice(self.coarse))
        self.lib.lesson_make(seed, pointer(self.bright), pointer(self.colour), len(self.bright), noise, coarse,
                             *map(pointer, (given, ways, bright, colour)))
        return given, ways, bright, colour, np.ones((FRAMES, SIDE, SIDE), np.uint8)


class Holds:
    """Lessons of the disc's own frames, of drawings that stand. What is asked for is the still that was made of all of
    them, and it counts only where the drawing is sure to stand (the fifth array)."""

    def __init__(self, uses=('train',)):
        from scipy import ndimage
        self.image = ndimage
        self.lib = motion_library()
        self.films = {}
        self.parts = list(still_parts())
        self.at = [(p, i, row[0], row[1]) for p, (rows, _, _) in enumerate(self.parts) for i, row in enumerate(rows)
                   if row[2] in uses and row[3] > 4.5]

    def calm(self, plane):
        return self.image.gaussian_filter(plane, (0, 1, 1) if plane.ndim == 3 else 1.5)

    def _stands(self, film, frame, still):
        apart = self.image.maximum_filter(abs(self.calm(film.bright(frame)) - self.calm(film.bright(still))), 5)
        colour = abs(self.calm(film.colour(frame)) - self.calm(film.colour(still))).max(0)
        return (apart < 1.6) & (np.repeat(np.repeat(colour, 2, 0), 2, 1) < 2.5)

    def _place(self, rng, sure, picture):
        """Of a dozen places, the one with the most to see that is sure to stand."""
        best = None
        for _ in range(12):
            top, left = 2 * rng.integers(0, (H - SIDE) // 2 + 1), 2 * rng.integers(0, (W - SIDE) // 2 + 1)
            here = sure[top:top + SIDE, left:left + SIDE].mean()
            score = here * min(30, picture[top:top + SIDE, left:left + SIDE].std())
            if here > .5 and (best is None or score > best[0]):
                best = score, top, left
        return best and best[1:]

    def one(self, seed):
        rng = np.random.default_rng(seed)
        while True:
            part, row, name, still = self.at[rng.integers(len(self.at))]
            film = self.films.setdefault(name, None) or Film(name)
            self.films[name] = film
            first = still - int(rng.integers(0, FRAMES))
            frames = range(first - 2, first + FRAMES + 2)
            if any(n not in film.at for n in frames):
                continue
            sure = np.stack([self._stands(film, first + t, still) for t in range(FRAMES)])
            place = self._place(rng, sure.all(0), film.bright(still))
            if place:
                break
        top, left = place
        cut = np.s_[top:top + SIDE, left:left + SIDE]
        dots = {n: film.dots(n) for n in frames}
        bright = {n: np.ascontiguousarray(film.bright(n), np.float32) for n in frames}
        given = np.empty((FRAMES, SIDE, SIDE, INPUTS), np.float32)
        ways = np.empty((FRAMES, SIDE, SIDE, 2), np.int16)
        for t in range(FRAMES):
            laid, back = lay_around(self.lib, dots, bright, first + t)
            given[t], ways[t] = laid[cut], back[cut]
        _, ys, cs = self.parts[part]
        y = ys[row][4 * top:4 * (top + SIDE), 4 * left:4 * (left + SIDE)]
        c = cs[row][:, 2 * top:2 * (top + SIDE), 2 * left:2 * (left + SIDE)].transpose(1, 2, 0).astype(np.int16) - 128
        return (given, ways, np.repeat(y[None], FRAMES, 0), np.repeat(c[None].astype(np.int8), FRAMES, 0),
                sure[(slice(None), *cut)].astype(np.uint8))


def lay_around(lib, dots, bright, number):
    """A frame's numbers with its neighbours' laid over it, as movie_net.c does it, and each dot's way to the frame
    before. A neighbour that is not in `dots` is the frame itself."""
    laid = np.empty((H, W, INPUTS), np.float32)
    laid[..., :4] = dots[number]
    way = np.full((H, W, 2), NOWHERE, np.int16)
    for n, step in enumerate(AROUND):
        other = number + step
        if other not in dots:
            laid[..., 4 + 4 * n:8 + 4 * n] = dots[number]
            continue
        cells = np.empty(((H + 3) // 4, W // 4, 2), np.int16)
        over = np.empty((H, W, 4), np.float32)
        lib.movie_motion(0, pointer(bright[number]), pointer(bright[other]), W, H, pointer(cells))
        lib.movie_lay_over(pointer(dots[number]), pointer(dots[other]), pointer(cells), W, H, pointer(over), 4)
        laid[..., 4 + 4 * n:8 + 4 * n] = over
        if step == -1:
            way = np.repeat(np.repeat(cells, 4, 0), 4, 1)[:H, :W]
    return laid, way


def _teach(uses, seed, step, queue, real):
    lessons, holds = Lessons(uses), Holds(uses) if real else None
    while True:
        lessons.soften(np.random.default_rng(seed).uniform(0, .6))
        is_real = real and np.random.default_rng(seed + 7).random() < real
        queue.put((holds if is_real else lessons).one(seed))
        seed += step


class Feed:
    """Batches of lessons from a few processes. Each has seeds of its own, so no lesson comes twice. `real` is the part
    of them that is the disc's own frames."""

    def __init__(self, uses=('train',), workers=3, start=10**6, ahead=48, real=0.):
        context = multiprocessing.get_context('spawn')
        self.queue = context.Queue(ahead)
        self.workers = [context.Process(target=_teach, args=(uses, start + i, workers, self.queue, real), daemon=True)
                        for i in range(workers)]
        for worker in self.workers:
            worker.start()

    def batch(self, size):
        return [np.stack(arrays) for arrays in zip(*(self.queue.get() for _ in range(size)))]

    def stop(self):
        for worker in self.workers:
            worker.terminate()
