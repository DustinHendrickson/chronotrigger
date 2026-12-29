"""train.py WIDTH OUT STEPS [START [RATE [REAL]]]: teaches the net of that width, from the checkpoint START.

START and OUT are in build/ct/movie-net/vsr. A lesson is eight frames in a row, and the net draws each with its own last
picture before it, as in the game. REAL is the part of the lessons that is the disc's own frames. OUT gets a checkpoint
every 2500 steps, and last.safetensors.

Everything needed to go on is kept every 100 steps: the same command goes on from there. While a file named `pause` is in
OUT nothing is given to the GPU; the log says when it stands.
"""
import sys
import time
from functools import partial

import mlx.core as mx
import mlx.nn as nn
import mlx.optimizers as optim
import numpy as np
from mlx.utils import tree_flatten, tree_map, tree_unflatten

from kit import FRAMES, SIDE, WORK, Feed
from net import Net, begun, carried, nothing_drawn

BATCH, CHECKS = 4, 10
# light, colour, their slopes, and how both change from frame to frame
WEIGHTS = mx.array([1, 1.5, 1, 1.5, 2, 2])


def down(a):
    return a[:, 1:] - a[:, :-1]


def across(a):
    return a[:, :, 1:] - a[:, :, :-1]


def draw(net, given, ways):
    bright, colour, frames = [], [], None
    back = nothing_drawn(given[:, 0])
    for t in range(FRAMES):
        if t:
            back = carried(bright[-1], colour[-1], frames, ways[:, t], given[:, t])
        y, c, frames = net(given[:, t], back)
        bright.append(y)
        colour.append(c)
    return bright, colour


def terms(net, given, ways, bright, colour, sure):
    """The six errors. The rim of a lesson counts less, and dots whose picture is not sure do not count."""
    drawn, drawn_colour = draw(net, given, ways)
    rim = np.ones((1, 4 * SIDE, 4 * SIDE, 1), np.float32)
    rim[:, :24] = rim[:, -24:] = .25
    rim[:, :, :24] = rim[:, :, -24:] = .25
    counts = mx.array(rim / rim.mean()) * mx.repeat(mx.repeat(sure, 4, 2), 4, 3)
    out = [0] * 6
    last = last_colour = None
    for t in range(FRAMES):
        m = counts[:, t]
        half = m[:, ::2, ::2]
        e, k = drawn[t] - bright[:, t], drawn_colour[t] - colour[:, t]
        out[0] += mx.mean(mx.abs(e) * m) / FRAMES
        out[1] += mx.mean(mx.abs(k) * half) / FRAMES
        out[2] += (mx.abs(across(e) * m[:, :, 1:]).mean() + mx.abs(down(e) * m[:, 1:]).mean()) / FRAMES
        out[3] += (mx.abs(across(k) * half[:, :, 1:]).mean() + mx.abs(down(k) * half[:, 1:]).mean()) / FRAMES
        if t:                   # it must change as the film does: where a drawing stands, not at all, least of all lines
            m = mx.minimum(m, counts[:, t - 1])
            half = m[:, ::2, ::2]
            slope = (mx.pad(mx.abs(across(bright[:, t])), ((0, 0), (0, 0), (0, 1), (0, 0)))
                     + mx.pad(mx.abs(down(bright[:, t])), ((0, 0), (0, 1), (0, 0), (0, 0))))
            lines = 1 + 3 * mx.minimum(1, 4 * slope)
            out[4] += mx.mean(mx.abs(e - last) * lines * m) / (FRAMES - 1)
            out[5] += mx.mean(mx.abs(k - last_colour) * half) / (FRAMES - 1)
        last, last_colour = e, k
    return mx.stack(out)


def ready(batch):
    given, ways, bright, colour, sure = batch
    return (mx.array(given), mx.array(ways), mx.array(bright[..., None]).astype(mx.float32) / 255,
            mx.array(colour).astype(mx.float32) / 255, mx.array(sure[..., None]).astype(mx.float32))


def main(width, out, steps, start='', rate='2.5e-4', real='0'):
    width, steps, rate = int(width), int(steps), float(rate)
    out = WORK / out
    out.mkdir(parents=True, exist_ok=True)
    mx.set_cache_limit(4 * 2**30)
    net = begun(str(WORK / start), width) if start else Net(width)
    mean = Net(width)           # the mean of the last steps' weights: this one is kept
    mean.update(tree_map(lambda a: a + 0, net.parameters()))
    mx.eval(mean.parameters())
    warm = min(300, steps // 4)
    schedule = optim.join_schedules([optim.linear_schedule(rate / 50, rate, warm),
                                     optim.cosine_decay(rate, steps - warm, rate / 40)], [warm])
    optimizer = optim.Adam(learning_rate=schedule)
    state = [net.state, optimizer.state]

    def loss(model, *batch):
        errors = terms(model, *batch)
        return (errors * WEIGHTS).sum(), errors

    slopes = nn.value_and_grad(net, loss)

    @partial(mx.compile, inputs=state, outputs=state)
    def step(*batch):
        _, by_weight = slopes(net, *batch)
        by_weight, _ = optim.clip_grad_norm(by_weight, .5)
        optimizer.update(net, by_weight)

    check = mx.compile(lambda *batch: terms(mean, *batch), inputs=[mean.state])
    held = Feed(('valid',), 2, 5 * 10**8)
    checks = [ready(held.batch(BATCH)) for _ in range(CHECKS)]
    held.stop()
    feed = Feed(start=10**6 * (1 + int(time.time()) % 1000), real=float(real))
    began = time.time()
    first, going = 0, out / 'going.safetensors'
    if going.exists():
        kept = mx.load(str(going))
        first = int(kept.pop('step'))
        optimizer.init(net.parameters())    # or its first step would do it, over what is loaded here
        for part, target in (('net.', net), ('mean.', mean), ('optimizer.', optimizer)):
            values = tree_unflatten([(k.removeprefix(part), v) for k, v in kept.items() if k.startswith(part)])
            if target is optimizer:
                optimizer.state.update(values)
            else:
                target.update(values)
        mx.eval(state, mean.parameters())
    for i in range(first, steps + 1):
        if (out / 'pause').exists():
            print('stands', flush=True)
            while (out / 'pause').exists():
                time.sleep(1)
        if i % 500 == 0:
            e = np.mean([np.array(check(*batch)) for batch in checks], 0) * 255
            mean.save_weights(str(out / 'last.safetensors'))
            if i % 2500 == 0:
                mean.save_weights(str(out / f'{i}.safetensors'))
            print(f'{i / steps:.0%} step {i}: light {e[0]:.3f} colour {e[1]:.3f} slope {e[2]:.3f} {e[3]:.3f} '
                  f'change {e[4]:.3f} {e[5]:.3f}, {time.time() - began:.0f} s', flush=True)
        if i % 100 == 0 and i > first:
            parts = (('net.', net.parameters()), ('mean.', mean.parameters()), ('optimizer.', optimizer.state))
            fresh = {name + key: value for name, tree in parts for key, value in tree_flatten(tree)}
            mx.save_safetensors(str(out / 'fresh.safetensors'), fresh | {'step': mx.array(i)})
            (out / 'fresh.safetensors').replace(going)
        step(*ready(feed.batch(BATCH)))
        mx.eval(state)
        if i % 5 == 4:
            keep = min(.98, i / (i + 200))
            mean.update(tree_map(lambda a, b: keep * a + (1 - keep) * b, mean.parameters(), net.parameters()))
            mx.eval(mean.parameters())
    feed.stop()


if __name__ == '__main__':
    main(*sys.argv[1:])
