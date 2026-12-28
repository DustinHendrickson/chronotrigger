"""stills.py: the clean stills that the lessons are made of. In order:

  stills.py frames       every movie unpacked, and the scenes shared out (scenes.json)
  stills.py draw PART    a quarter of the stills, PART 0 to 3, by the large net in build/ct/movie-net
  stills.py taps         how a still is made small so that it is like the disc's frame

A still is drawn from all the frames on which its drawing stands, put together, so what the packing did to one alone is
gone. The large net draws it from four sides, and its light and colour are held to the disc's.
"""
import json
import os
import sys

import numpy as np
from scipy import ndimage

from kit import H, TEACHERS, TIMES, W, WORK, Film, scenes, still_parts, unpack_films

PARTS = 4


def calm(plane):
    return ndimage.gaussian_filter(plane, (0, 1, 1) if plane.ndim == 3 else 1.5)


def put_together(film, still, first, last):
    """The frame's brightness and colour as the mean of those next to it, for as long as each dot stays as it is, and
    on how many frames that was."""
    bright, colour = film.rough(still), film.colour(still)
    calm_bright, calm_colour = calm(film.bright(still)), calm(colour)
    count, half_count = np.ones((H, W), np.float32), np.ones((H // 2, W // 2), np.float32)
    for way in (-1, 1):
        stands = np.ones((H, W), np.float32)
        for step in range(1, 9):
            frame = still + way * step
            if not first <= frame <= last:
                break
            apart = ndimage.maximum_filter(abs(calm(film.bright(frame)) - calm_bright), 5)
            other = abs(calm(film.colour(frame)) - calm_colour).max(0)
            other = np.repeat(np.repeat(other, 2, 0), 2, 1)
            stands = np.minimum(stands, np.clip(1 - np.maximum(apart - 1.5, other - 2.5) / 2, 0, 1))
            if stands.mean() < .02:
                break
            bright += stands * film.rough(frame)
            count += stands
            colour += stands[::2, ::2] * film.colour(frame)
            half_count += stands[::2, ::2]
    return bright / count, colour / half_count, count


def large_net():
    sys.path.insert(0, str(TEACHERS))
    here = os.getcwd()
    os.chdir(TEACHERS)          # it reads its weights from there
    from teach import W3, big, mx
    os.chdir(here)

    @mx.compile
    def draw(x):
        turned = (big(x) + big(x[:, :, ::-1])[:, :, ::-1] + big(x[:, ::-1])[:, ::-1]
                  + big(x[:, ::-1, ::-1])[:, ::-1, ::-1])
        return (turned * .25) @ W3.T
    return lambda picture: np.array(draw(mx.array(picture[None].astype(np.float32)))[0]) * 255


def joined(bright, colour):
    blue, red = np.repeat(np.repeat(colour, 2, 1), 2, 2)
    return np.clip(np.stack([bright + 1.402 * red, bright - .3437 * blue - .7143 * red, bright + 1.772 * blue], -1),
                   0, 255) / 255


def held_to(large, small, blur):
    """The large plane with the small one's level."""
    h, w = small.shape
    apart = ndimage.gaussian_filter(small - large.reshape(h, 4, w, 4).mean((1, 3)), blur)
    return large + ndimage.zoom(apart, 4, order=1, grid_mode=True, mode='nearest')


def draw(part):
    net = large_net()
    jobs = [(film, int(still), first, last, use) for film, first, last, use in scenes()
            for still in sorted({int(n) for n in np.linspace(first, last, max(2, (last - first) // 7) + 2)[1:-1]})]
    jobs = jobs[part::PARTS]
    (WORK / 'pool').mkdir(exist_ok=True)
    rows, films = [], {}
    with (open(WORK / f'pool/{part}.y', 'wb') as ys, open(WORK / f'pool/{part}.c', 'wb') as cs,
          open(WORK / f'pool/{part}.lr', 'wb') as small):
        for i, (name, still, first, last, use) in enumerate(jobs):
            film = films.setdefault(name, None) or Film(name)
            films[name] = film
            bright, colour, count = put_together(film, still, first, last)
            if bright.std() < 6:        # an even picture teaches nothing
                continue
            drawn = net(joined(bright, colour))
            half = drawn[..., 1:].reshape(H * 2, 2, W * 2, 2, 2).mean((1, 3)).transpose(2, 0, 1)
            ys.write(np.clip(held_to(drawn[..., 0], bright, 3) + .5, 0, 255).astype(np.uint8).tobytes())
            for plane in range(2):
                cs.write(np.clip(held_to(half[plane], colour[plane], 2) + 128.5, 0, 255).astype(np.uint8).tobytes())
            small.write(np.round(np.concatenate([bright.ravel(), colour.ravel()]) * 100).astype(np.int16).tobytes())
            rows.append((name, still, use, float(count.mean())))
            if i % 50 == 0:
                print(f'{i / len(jobs):.0%}', flush=True)
    (WORK / f'pool/{part}.json').write_text(json.dumps(rows))
    print(len(rows), 'stills of', np.mean([row[3] for row in rows]), 'frames each')


def taps():
    """Twelve weights, the same down and across, that make the first part's stills most like the disc's frames."""
    from scipy.optimize import minimize
    rows, stills, _ = next(still_parts())
    small = np.memmap(WORK / 'pool/0.lr', np.int16, 'r').reshape(len(rows), -1)
    given, wanted = [], []
    for i in range(0, len(rows), 8):
        padded = np.pad(np.asarray(stills[i], np.float32), 4, mode='edge')
        views = np.lib.stride_tricks.sliding_window_view(padded, (12, 12))[::TIMES, ::TIMES][:H, :W]
        views = views + views[:, :, ::-1] + views[..., ::-1] + views[:, :, ::-1, ::-1]
        some = np.random.default_rng(i).integers(0, H * W, 2500)
        given.append(views[:, :, :6, :6].reshape(-1, 36)[some] / 4)
        wanted.append(small[i, :H * W][some] / 100.)
    given, wanted = np.concatenate(given).astype(np.float64), np.concatenate(wanted)

    def half(free):
        return np.r_[free, 1 - free.sum()]

    def cost(free):
        apart = given @ np.outer(half(free), half(free)).ravel() - wanted
        return (apart * apart).mean() + 60 * np.sum(np.diff(half(free), 2)**2)

    found = half(minimize(cost, np.array([0, 0, 0, .02, .48]), method='BFGS').x)
    found = np.r_[found, found[::-1]] / 2
    np.save(WORK / 'taps.npy', found.astype(np.float32))
    print(found.round(4))


if __name__ == '__main__':
    if sys.argv[1:] == ['frames']:
        unpack_films()
        (WORK / 'scenes.json').write_text(json.dumps(scenes()))
    elif sys.argv[1:] == ['taps']:
        taps()
    elif len(sys.argv) == 3 and sys.argv[1] == 'draw':
        draw(int(sys.argv[2]))
    else:
        sys.exit(__doc__)
