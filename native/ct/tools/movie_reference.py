"""Cache sequences and four-view teacher targets in the movie-net workspace."""
import ctypes
import json
import subprocess
import sys
from pathlib import Path

import numpy as np
sys.path.insert(0, str(Path.cwd()))
from net7 import mx, twice
from teach import big, W3

root = Path('sequence')
for folder in ('l', 'in', 'clips'):
    (root/folder).mkdir(parents=True,exist_ok=True)
src = Path(__file__).resolve().parents[1]/'src'
subprocess.run(['cc','-dynamiclib','-O3','-I'+str(src),'-I../../../../nativeshvc/include',
                str(src/'movie/movie_temporal.c'),'-o',root/'filter.dylib'],check=True)
filter_input = ctypes.CDLL(str(root/'filter.dylib')).movie_temporal
filter_input.argtypes = [ctypes.c_void_p, ctypes.c_bool]
filter_input.restype = None
mx.set_memory_limit(30*2**30)
mx.set_cache_limit(3*2**30)
H,W = 178,320
D = H*W

# The ending variants use slightly different scene lists. Use the union of
# their boundaries, and assign each shared interval to the same split.
parts = json.loads(Path('parts.json').read_text())['parts']
films = sorted({p[0] for p in parts})
rng = np.random.default_rng(202612)
clips = []
for title in sorted({f.removesuffix('_written') for f in films}):
    names = [f for f in films if f.removesuffix('_written') == title]
    bounds = sorted({n for f,a,b,_ in parts if f in names for n in (a,b+1)})
    scenes = [(a,b) for a,b in zip(bounds,bounds[1:]) if b-a>=8]
    rng.shuffle(scenes)
    hold = max(1,len(scenes)//9)
    for i,(a,b) in enumerate(scenes):
        split = 'test' if i<hold else 'valid' if i<2*hold else 'train'
        # Sample more than one stretch in long shots.
        for start in np.linspace(a+1,b-7,min(3,1+(b-a)//55),dtype=int):
            for name in names:
                clips.append((name,int(start),split))
(root/'clips.json').write_text(json.dumps(clips))
print('seven-frame clips', {s:sum(r[2]==s for r in clips) for s in ('train','valid','test')})

@mx.compile
def target(rgb):
    # Flip each prediction back before averaging. This suppresses directional
    # ringing and detail that only appears in one orientation.
    result = big(rgb) + big(rgb[:,:,::-1])[:,:,::-1]
    result += big(rgb[:,::-1])[:,::-1] + big(rgb[:,::-1,::-1])[:,::-1,::-1]
    yc = (result*.25) @ W3.T
    y = yc[...,:1]
    c = yc[...,1:].reshape(5,H*2,2,W*2,2,2).mean((2,4))
    return y.astype(mx.float16), c.astype(mx.float16)

def save_clip(data,path):
    v = data[:,3*D:].copy().view(np.int16).astype(np.float32)/25500
    light = v[:,:2*D].reshape(7,2,H,W).transpose(0,2,3,1)
    colour = v[:,2*D:].reshape(7,2,H//2,W//2).transpose(0,2,3,1)
    raw = np.ascontiguousarray(np.concatenate([light,np.stack([twice(c) for c in colour])],axis=-1))
    smooth = raw.copy()
    for i,frame in enumerate(smooth):
        filter_input(frame.ctypes.data,i>0)
    rgb = mx.array(data[2:,:3*D].copy().reshape(5,H,W,3)).astype(mx.float32)/255
    y,c = target(rgb)
    mx.eval(y,c)
    with path.with_suffix('.tmp').open('wb') as stream:
        for array in (smooth[2:],raw[2:,...,1:],np.array(y),np.array(c)):
            array.astype(np.float16,copy=False).tofile(stream)
    path.with_suffix('.tmp').replace(path)

done = 0
for name in films:
    starts = [n for f,n,_ in clips if f==name]
    ids = sorted({n+i for n in starts for i in range(7)})
    (root/'l'/name).write_text(''.join(f'{n}\n' for n in ids))
    subprocess.run(['../look','pick',name],cwd=root,check=True)
    assert ids == [int(s.split()[0]) for s in (root/'in'/f'{name}.txt').read_text().splitlines()]
    data = np.memmap(root/'in'/name,np.uint8,'r').reshape(-1,8*D)
    for start in starts:
        path = root/'clips'/f'{name}-{start}.bin'
        if not path.exists():
            i = ids.index(start)
            save_clip(data[i:i+7],path)
        done += 1
        if done%20 == 0: print(done,len(clips),name)
print('complete',done)
