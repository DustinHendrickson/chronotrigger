"""Run in build/ct/movie-net with MLX and the shared Chrono checkpoint."""
import json, random, struct, subprocess, sys, time
from pathlib import Path
from functools import partial
import numpy as np
sys.path.insert(0, str(Path.cwd()))
from net7 import Net, mx, nn, opt, up, loss
from teach import big, W3

out = Path('library')
out.mkdir(exist_ok=True)
parts = json.loads(Path('parts.json').read_text())['parts']
samples = [(name,i) for name,a,b,_ in parts
           for i in sorted({a+(b-a)//4,(a+b)//2,b-(b-a)//4})]
films = sorted({name for name,_ in samples})
rows = []
for folder in ('l','in'):
    (out/folder).mkdir(exist_ok=True)
with (out/'raw').open('wb') as raw:
    for name in films:
        frames = sorted({i for film,i in samples if film==name})
        (out/'l'/name).write_text(''.join(f'{i}\n' for i in frames))
        subprocess.run(['../look','pick',name],cwd=out,check=True)
        rows.extend((name,*line.split()) for line in (out/'in'/f'{name}.txt').read_text().splitlines())
        raw.write((out/'in'/name).read_bytes())
rng = random.Random(71)
mx.set_cache_limit(1024**3)
# Hold out one whole frame per film. Use four spatially stratified crops per frame.
test = {rng.choice([i for i,r in enumerate(rows) if r[0]==name]) for name in sorted(films)}
assert {r[0] for i,r in enumerate(rows) if i not in test} == set(films)
def patches():
    train,valid = [],[]
    with (out/'raw').open('rb') as f:
        for i,(name,n,w,h,_) in enumerate(rows):
            w,h = int(w),int(h)
            d = w*h
            raw = np.fromfile(f,np.uint8,8*d)
            rgb = mx.array(raw[:3*d].reshape(1,h,w,3)).astype(mx.float32)/255
            g = big(rgb) @ W3.T
            y = g[...,:1]
            c = g[...,1:].reshape(1,h*2,2,w*2,2,2).mean((2,4))
            v = mx.array(raw[3*d:].view(np.int16).astype(np.float32)/25500)
            x = mx.concatenate([v[:2*d].reshape(2,h,w).transpose(1,2,0)[None],
                                up(v[2*d:].reshape(2,h//2,w//2).transpose(1,2,0)[None],2)],-1)
            crops = []
            for j in range(4):
                a = j//2*(h//2)+rng.randrange(h//2-47)
                b = j%2*(w//2)+rng.randrange(w//2-47)
                crops.append(tuple(t[0,a*s:(a+48)*s,b*s:(b+48)*s].astype(mx.float16)
                                   for t,s in [(x,1),(y,4),(c,2)]))
            mx.eval(crops)
            (valid if i in test else train).extend(crops)
            if i%200==0: print('targets',i,time.ctime())
    return train,valid

def widen(base,start,width):
    model = Net(width)
    ids = np.arange(width)%start
    split = np.ones(width,np.float32)
    for index in range(start):
        copies = np.flatnonzero(ids==index)
        share = np.linspace(.6,.4,len(copies))
        split[copies] = share/share.sum()
    for k,(old,new) in enumerate(zip([base.a,*base.b,base.c],[model.a,*model.b,model.c])):
        w,b = np.array(old.weight),np.array(old.bias)
        if k<6:
            w,b = w[ids],b[ids]
        if k:
            w = w[...,ids]*split
        new.weight,new.bias = mx.array(w),mx.array(b)
    return model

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

def batch(data,i):
    return [mx.stack(t).astype(mx.float32) for t in zip(*data[i:i+16])]

def score(model):
    return np.mean([loss(model,*batch(valid,i)).item() for i in range(0,len(valid),16)])

def fit(base,start,width):
    model = widen(base,start,width)
    steps = (len(train)+15)//16
    top = .00008 if width==96 else .00004
    schedule = opt.join_schedules([opt.linear_schedule(top/30,top,80),
                                   opt.cosine_decay(top,2*steps-80,4e-6)],[80])
    optimizer = opt.Adam(learning_rate=schedule)
    grad = nn.value_and_grad(model,loss)
    state = [model.state,optimizer.state]
    @partial(mx.compile,inputs=state,outputs=state)
    def step(x,y,c):
        value,g = grad(model,x,y,c)
        g,_ = opt.clip_grad_norm(g,1.)
        optimizer.update(model,g)
        return value
    best = float('inf')
    for epoch in range(2):
        rng.shuffle(train)
        for i in range(steps):
            value = step(*batch(train,16*i))
            mx.eval(value,state)
            if i%100==0: print(width,epoch,i,value.item(),time.ctime())
        result = score(model)
        print(width,epoch,'validation',result)
        if result<best:
            best = result
            export(model,width)
    model.load_weights(str(out/f'c{width}/library.safetensors'))
    return model

train,valid = patches()
base = Net()
base.load_weights('shared.safetensors')
print(len(films),'films',len(train),'training patches',len(valid),'validation patches, shared loss',score(base))
medium = fit(base,16,96)
fit(medium,96,160)
print('complete',time.ctime())
