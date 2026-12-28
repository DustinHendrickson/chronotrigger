"""Train on five-frame sequences after movie_reference.py. Run from build/ct/movie-net."""
import json
import struct
import sys
import time
from functools import partial
from pathlib import Path

import numpy as np
sys.path.insert(0, str(Path.cwd()))
from net7 import Net, mx, nn, opt
from mlx.utils import tree_map

root = Path('sequence')
clips = json.loads((root/'clips.json').read_text())
mx.set_memory_limit(30*2**30)
mx.set_cache_limit(3*2**30)
mx.random.seed(151)
H, W, LENGTH = 178, 320, 5
S, B = 48, 4
F = 7  # receptive radius of seven convolutions
FIELDS = ((1,4),(1,3),(4,1),(2,2))
refine = '--refine' in sys.argv
EPOCHS = 8 if refine else 18
select = '--select' in sys.argv
destination = root/'selected' if select else root/'stable' if refine else root

def read(name, start):
    stream = np.memmap(root/'clips'/f'{name}-{start}.bin',np.float16,'r')
    offset = 0
    arrays = []
    for scale,channels in FIELDS:
        shape = (LENGTH,H*scale,W*scale,channels)
        end = offset + np.prod(shape)
        arrays.append(stream[offset:end].reshape(shape))
        offset = end
    assert offset == stream.size
    return arrays

def split(which):
    return [read(f,n) for f,n,part in clips if part==which]

def crop(row,y,x,flip):
    return tuple(a[:,y*s:(y+S)*s,x*s:(x+S)*s][:,::flip[0],::flip[1]].copy()
                 for a,(s,_) in zip(row,FIELDS))

def examples(train,rng):
    # Two independently drawn views per clip. Bias one toward edges or
    # changing details. The other samples flat backgrounds and fades too.
    for i in rng.permutation(2*len(train)):
        row = train[i//2]
        def position():
            return rng.integers(H-S+1),rng.integers(W-S+1)
        def activity(pos):
            y,x = pos
            a = row[1][:,y:y+S:2,x:x+S:2,0].astype(np.float32)
            return np.abs(np.diff(a,axis=2)).mean()+np.abs(np.diff(a,axis=0)).mean()
        y,x = max([position() for _ in range(4)],key=activity) if i%2 else position()
        yield crop(row,y,x,rng.choice([-1,1],2))

def batch(rows):
    return tuple(mx.array(np.concatenate(v)).astype(mx.float32) for v in zip(*rows))

def batches(rows):
    chunk = []
    for row in rows:
        chunk.append(row)
        if len(chunk)==B:
            yield batch(chunk)
            chunk = []
    if chunk:
        yield batch(chunk)

def differences(a):
    return a[:,1:]-a[:,:-1],a[:,:,1:]-a[:,:,:-1]

def sequence(a):
    return a.reshape(-1,LENGTH,*a.shape[1:])

def quiet_mask(src):
    z = sequence(src)
    delta = mx.maximum(mx.abs(z[:,1:-1]-z[:,:-2]),mx.abs(z[:,1:-1]-z[:,2:]))
    return mx.exp(-mx.sum((delta*55)**2,axis=-1))

def jitter(a,scale,mask):
    z = sequence(a)
    diff = z[:,1:-1]-.5*(z[:,:-2]+z[:,2:])
    b,t,h,w = mask.shape
    return ((diff**2).reshape(b,t,h,scale,w,scale,-1).mean((3,5,6))*mask).sum()

def inside(a,k):
    return a[:,k:-k,k:-k]

def measures(model,x,src,ref,col):
    y,c = model(x)
    y,c = inside(y,F*4),inside(c,F*2)
    ref,col = inside(ref,F*4),inside(col,F*2)
    mask = quiet_mask(inside(src,F))
    # Match both tone and gradients. Retain actual changes on moving edges.
    e = y-ref
    ce = c-col
    yerr = mx.abs(e).mean()
    cerr = mx.abs(ce).mean()
    detail = sum(mx.abs(v).mean() for v in differences(e))
    colour_detail = sum(mx.abs(v).mean() for v in differences(ce))
    motion = mx.abs(sequence(e)[:,1:]-sequence(e)[:,:-1]).mean()
    gradients = differences(y)
    target_gradients = differences(ref)
    def rms(a):
        return mx.sqrt(mx.mean(a*a,axis=(1,2,3))+1e-9)
    contrast = sum(mx.mean(mx.abs(rms(a)-rms(b))) for a,b in zip(gradients,target_gradients))
    edge = sum((g*g).mean() for g in gradients)
    return mx.stack([yerr,cerr,detail,colour_detail,motion,contrast,edge,
                     jitter(y,4,mask),jitter(c,2,mask),mask.sum()])

def objective(model,*args):
    m = measures(model,*args)
    # A changing source gets almost no temporal penalty. The first differences
    # still follow the teacher, including fast motion and exposure changes.
    j = (m[7]+1.5*m[8])/(m[9]+1e-6)
    spatial = m[0]+1.5*m[1]+m[2]+m[3]+.25*m[4]
    if refine:
        return spatial+.25*m[5]+360*j
    return spatial+.35*m[5]+105*j

def score(model,data):
    totals = np.zeros(10)
    frames = 0
    for x,*args in data:
        v = np.array(measures(model,x,*args)).astype(np.float64)
        v[:7] *= len(x)
        totals += v
        frames += len(x)
    totals[:7] /= frames
    totals[6] = np.sqrt(totals[6])
    totals[7:9] = np.sqrt(totals[7:9]/totals[9])
    return totals[:9]*255

def choose(value,base):
    # Fixed validation policy. Reject excess blur or a regression in fidelity,
    # motion tracking or brightness stability even if another metric improves.
    ratio = value/base
    if ratio[6]<.975 or max(ratio[0],ratio[2],ratio[4],ratio[7])>1.001:
        return float('inf')
    return ratio @ [.15,.06,.17,.05,.10,.04,0,.38,.05]

def export(model,folder):
    with (folder/'library.tmp').open('wb') as f:
        f.write(struct.pack('<4sI',b'CT4Y',model.a.bias.size))
        for layer in [model.a,*model.b,model.c]:
            for v in (layer.weight.transpose(1,2,3,0),layer.bias):
                a = np.array(v).astype('<f4')
                assert np.isfinite(a).all()
                a.tofile(f)
    (folder/'library.tmp').replace(folder/'library.bin')

def load(width,folder):
    model = Net(width)
    model.load_weights(str(folder/f'c{width}/library.safetensors'))
    mx.eval(model.parameters())
    return model

def fit(width,train,valid):
    rng = np.random.default_rng(9981)
    folder = destination/f'c{width}'
    folder.mkdir(parents=True,exist_ok=True)
    base = score(load(width,Path('temporal')),valid)
    if refine:
        # Choose the strongest reconstruction as the starting point, even
        # if it still needs stabilization. Use validation scenes exclusively.
        records = json.loads((root/f'c{width}/scores.json').read_text())
        def fidelity(v):
            return np.dot(v/base,[.32,.08,.30,.05,.15,.10,0,0,0])
        start_epoch = min(range(1,len(records['epochs'])),key=lambda i:fidelity(records['epochs'][i]))
        checkpoint = root/f'c{width}/epoch-{start_epoch}.safetensors'
        print(width,'refining epoch',start_epoch)
    else:
        checkpoint = Path(f'temporal/c{width}/library.safetensors')
    model,averaged = Net(width),Net(width)
    for net in (model,averaged):
        net.load_weights(str(checkpoint))
    print(width,'baseline',base)
    best,epoch_best = 1.,0
    steps = (2*len(train)+B-1)//B
    top = 3.5e-5 if width==96 else 2.1e-5
    if refine:
        top *= .45
    lr = opt.join_schedules([opt.linear_schedule(1e-6,top,steps),
                             opt.cosine_decay(top,steps*(EPOCHS-1),1e-6)],[steps])
    optimizer = opt.Adam(learning_rate=lr)
    grad = nn.value_and_grad(model,objective)
    state = [model.state,optimizer.state]
    @partial(mx.compile,inputs=state,outputs=state)
    def step(*args):
        value,g = grad(model,*args)
        g,_ = opt.clip_grad_norm(g,1.)
        optimizer.update(model,g)
        return value
    results = [base.tolist()]
    for epoch in range(1,EPOCHS+1):
        start = time.monotonic()
        for i,args in enumerate(batches(examples(train,rng))):
            loss = step(*args)
            mx.eval(loss,state)
            if i%50 == 0:
                print(width,epoch,i,round(loss.item(),6),round(time.monotonic()-start,1))
            # Average nearby checkpoints to limit changes in contrast caused
            # by any one batch. The optimizer follows the unaveraged weights.
            if i%5 == 4:
                averaged.update(tree_map(lambda a,b: .91*a+.09*b,averaged.parameters(),model.parameters()))
                mx.eval(averaged.parameters())
        value = score(averaged,valid)
        results.append(value.tolist())
        rank = choose(value,base)
        print(width,epoch,'validation',value,'score',rank)
        averaged.save_weights(str(folder/f'epoch-{epoch}.safetensors'))
        if rank < best:
            best,epoch_best = rank,epoch
            averaged.save_weights(str(folder/'library.safetensors'))
            export(averaged,folder)
        (folder/'scores.json').write_text(json.dumps(dict(best=epoch_best,epochs=results),indent=2))
        if epoch_best and epoch >= 10 and epoch-epoch_best>=5:
            break
    print(width,'best validation epoch',epoch_best)

def select_model(width,valid):
    # Both passes share the same filters and training lineage. Interpolate
    # weights offline, keeping a single graph and a single inference at runtime.
    base = score(load(width,Path('temporal')),valid)
    detail = load(width,root)
    stable = load(width,root/'stable')
    model = Net(width)
    folder = destination/f'c{width}'
    folder.mkdir(parents=True,exist_ok=True)
    best = 1.
    selected = None
    results = []
    for i in range(11):
        t = i/10
        model.update(tree_map(lambda a,b: (1-t)*a+t*b,detail.parameters(),stable.parameters()))
        value = score(model,valid)
        ratio = value/base
        results.append(value.tolist())
        print(width,'blend',t,ratio)
        # Leave headroom for generalization to the untouched scenes.
        if max(ratio[0],ratio[2],ratio[4])>.99 or ratio[1]>1 or ratio[6]<.99:
            continue
        rank = choose(value,base)
        if rank < best:
            selected,best = t,rank
            model.save_weights(str(folder/'library.safetensors'))
            export(model,folder)
    if selected is None:
        raise ValueError('No candidate met the validation thresholds')
    print(width,'selected',selected)
    (folder/'scores.json').write_text(json.dumps(dict(stable_fraction=selected,base=base.tolist(),blends=results),indent=2))

def test(width):
    data = split('test')
    def frames():
        for row in data:
            yield batch([row])
    base = score(load(width,Path('temporal')),frames())
    new = score(load(width,destination),frames())
    print(width,'independent baseline',base,'candidate',new,'ratio',new/base)
    (destination/f'c{width}'/'test.json').write_text(json.dumps(dict(base=base.tolist(),candidate=new.tolist()),indent=2))

if __name__=='__main__':
    print('MAE luma, chroma, gradients Y/C, motion, contrast error, edge RMS, jitter Y/C')
    if '--test' in sys.argv:
        for width in (160,96):
            test(width)
    else:
        train = None if select else split('train')
        validation = list(batches(crop(row,y,x,(1,1)) for row in split('valid')
                                  for y,x in [(18,30),(18,230),(108,30),(108,230),(65,136)]))
        for width in (160,96):
            if select:
                select_model(width,validation)
            else:
                fit(width,train,validation)
