"""Fine-tune library checkpoints on consecutive frames in build/ct/movie-net."""
import ctypes
import struct
import json
import subprocess
import sys
from functools import partial
from pathlib import Path

import numpy as np
sys.path.insert(0, str(Path.cwd()))
from net7 import Net, mx, nn, opt, twice

contours = '--contours' in sys.argv
out = Path('contour' if contours else 'temporal')
checkpoint = Path('sequence/selected' if contours else 'library')
# Exclude the native playback benchmark intervals, including the warm-up frames.
starts = dict(zip('opening robo reptites masamune magus dactyls epoch ocean_palace ending ending_last ending_written ending_last_written'.split(),
                  (147,125,265,425,330,232,151,355,1130,210,1130,210)))
for folder in ('l', 'in'):
    (out / folder).mkdir(parents=True, exist_ok=True)
rng = np.random.default_rng(715)
mx.random.seed(715)
mx.set_cache_limit(1024**3)
parts = json.loads(Path('parts.json').read_text())['parts']
train, valid, filtered = [], [], []
evaluate = '--evaluate' in sys.argv
if evaluate:
    stabilize = ctypes.CDLL('temporal/filter.dylib').movie_temporal
    stabilize.argtypes = [ctypes.c_void_p, ctypes.c_bool]
    stabilize.restype = None
H, W, S = 178, 320, 40
D = H*W

def unpack(row):
    v = row[3*D:].view(np.int16).astype(np.float32)/25500
    y = v[:2*D].reshape(2,H,W).transpose(1,2,0)
    c = v[2*D:].reshape(2,H//2,W//2).transpose(1,2,0)
    return np.concatenate([y, twice(c)], axis=-1)

# Reserve complete scenes per film. Never span a cut or share a frame between splits.
for film in sorted({r[0] for r in parts}):
    centers = [(a+b)//2 for name,a,b,_ in parts if name == film and b-a >= 6]
    if contours:
        centers = [n for n in centers if not starts[film]-3 <= n <= starts[film]+28]
    rng.shuffle(centers)
    frames = sorted(n+k for n in centers for k in (-1,0,1))
    (out/'l'/film).write_text(''.join(f'{i}\n' for i in frames))
    if not evaluate:
        subprocess.run(['../look','pick',film], cwd=out, check=True)
    ids = [int(s.split()[0]) for s in (out/'in'/f'{film}.txt').read_text().splitlines()]
    assert ids == frames
    data = np.memmap(out/'in'/film, np.uint8, 'r').reshape(-1,8*D)
    for i,n in enumerate(centers):
        p = ids.index(n)
        held = i < max(1,len(centers)//8)
        triple = np.stack([unpack(r) for r in data[p-1:p+2]])
        if evaluate and held:
            smooth = triple.copy(order='C')
            assert smooth.dtype == np.float32
            for k,frame in enumerate(smooth):
                stabilize(frame.ctypes.data, k != 0)
        for j in range(4):
            y = j//2*(H//2)+rng.integers(H//2-S+1)
            x = j%2*(W//2)+rng.integers(W//2-S+1)
            if evaluate and held:
                filtered.append(smooth[:,y:y+S,x:x+S].copy())
            dest = valid if held else train
            dest.append(triple[:,y:y+S,x:x+S].copy())
print(len(train), 'training triples,', len(valid), 'validation triples')

def metrics(model, x, target_y, target_c):
    y,c = model(x)
    # Seven layers need seven pixels of context. Ignore the crop boundary.
    y, c = y[:,28:-28,28:-28], c[:,14:-14,14:-14]
    target_y, target_c = target_y[:,28:-28,28:-28], target_c[:,14:-14,14:-14]
    src = x[:,7:-7,7:-7,1:]
    change = mx.maximum(mx.abs(src[::3]-src[1::3]), mx.abs(src[2::3]-src[1::3]))
    mask = mx.exp(-mx.sum((change*55)**2,axis=-1))
    if contours:
        # Emphasize stationary dark lines, including both sides of thin curves.
        mid = x[1::3,6:-6,6:-6,1:2]
        pool = nn.MaxPool2d(3,1)
        low, high = -pool(-mid), pool(mid)
        dark = ((low < 72/255) & (high-low > 48/255))[...,0]
        mask = mx.exp(-mx.sum((change*35)**2,axis=-1))*(1+14*dark)
    def jitter(a, scale):
        diff = a[1::3] - .5*(a[::3]+a[2::3])
        energy = (diff**2).reshape(-1,S-14,scale,S-14,scale,a.shape[-1]).mean((2,4,5))
        return (energy*mask).sum()/(mask.sum()+1e-6)
    anchor = mx.mean((y-target_y)**2)+2*mx.mean((c-target_c)**2)
    for axis in (1,2):
        def grad(a):
            return a[:,1:]-a[:,:-1] if axis == 1 else a[:,:,1:]-a[:,:,:-1]
        g,r = grad(y),grad(target_y)
        anchor += mx.mean((g-r)**2)
        def contrast(a):
            return mx.sqrt(mx.mean(a*a,axis=(1,2,3))+1e-9)
        anchor += 40*mx.mean((contrast(g)-contrast(r))**2)
    return mx.stack([anchor,jitter(y,4),jitter(c,2),jitter(src[...,:1],1)])

def loss(model,x,y,c):
    v = metrics(model,x,y,c)
    return 1000*(v[0]+3*v[1]+2*v[2])

def batches(rows):
    for i in range(0,len(rows),6):
        yield mx.array(np.concatenate(rows[i:i+6]))

def fit(width):
    base, model = Net(width), Net(width)
    for net in (base,model):
        net.load_weights(str(checkpoint/f'c{width}/library.safetensors'))
    rate = opt.cosine_decay(5e-6,6*((len(train)+5)//6),3e-7) if contours else 0.000012
    optimizer = opt.Adam(learning_rate=rate)
    grad = nn.value_and_grad(model,loss)
    state = [model.state,optimizer.state]
    @partial(mx.compile, inputs=state, outputs=state)
    def step(x):
        value,g = grad(model,x,*base(x))
        optimizer.update(model,g)
        return value
    def score(epoch):
        a,y,c,s = np.mean([np.array(metrics(model,x,*base(x))) for x in batches(valid)],axis=0)
        print(width,epoch,'RMS anchor, luma, chroma, source',255*np.sqrt([a,y,c,s]))
        return a+3*y+2*c
    best = score(0)
    for epoch in range(1,7 if contours else 5):
        rng.shuffle(train)
        for x in batches(train):
            mx.eval(step(x),state)
        value = score(epoch)
        if value < best:
            best = value
            export(model,width)

def export(model,width):
    folder = out/f'c{width}'
    folder.mkdir(exist_ok=True)
    model.save_weights(str(folder/'library.safetensors'))
    with (folder/'library.tmp').open('wb') as f:
        f.write(struct.pack('<4sI',b'CT4Y',width))
        for layer in [model.a,*model.b,model.c]:
            for v in [layer.weight.transpose(1,2,3,0),layer.bias]:
                a = np.array(v).astype('<f4')
                assert np.isfinite(a).all()
                a.tofile(f)
    (folder/'library.tmp').replace(folder/'library.bin')

def compare(width):
    base, model = Net(width), Net(width)
    base.load_weights(str(checkpoint/f'c{width}/library.safetensors'))
    model.load_weights(str(out/f'c{width}/library.safetensors'))
    # Use the exact same source mask for all variants, including the filtered input.
    for label,network,inputs in [('old',base,valid), ('trained',model,valid), ('combined',model,filtered)]:
        scores = []
        for x,z in zip(batches(valid),batches(inputs)):
            y,c = network(z)
            v = metrics(lambda _: (y,c),x,*base(x))
            g = y[:,28:-28,29:-28]-y[:,28:-28,28:-29]
            scores.append(np.array(mx.concatenate([v,mx.mean(g*g).reshape(1)])))
        print(width,label,'anchor, luma, chroma, source, edge RMS',255*np.sqrt(np.mean(scores,axis=0)))

for width in (96,160):
    (compare if evaluate else fit)(width)
