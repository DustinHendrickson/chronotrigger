#!/usr/bin/env python3
"""build.py: assembles both images and compares them with the ROMs.

The intake is the ROM with every code byte the map claims, every jump table
and the packed scene program inverted; the assembly has to put each one
right. The scene program is assembled where it runs, packed with the game's
own scheme and laid back at C3:1313. A routine is byte exact when all its
bytes are; the image, when all 4 MB are.

    build.py [us|jp]     writes build/ct/image.json
"""
import concurrent.futures, json, os, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import analysis, lz, rom as R  # noqa: E402


def one(ver):
    d = analysis.load()
    c = d[ver]
    back = {b: a for a, b in d['pair'].items()}
    full = R.image(ver)
    packed = [(o, run, code, lz.unpack_size(full, o)[1]) for _, o, run, code in R.overlays(ver) if o is not None]
    claim = bytearray(len(full))
    for o in c.ins:
        claim[o:o + c.ins[o][0]] = b'\1' * c.ins[o][0]
    code = sum(claim[:R.MADE])
    for t, ts in c.map.tables.items():
        for i, q in enumerate(ts):
            if i not in c.map.unused.get(t, ()) and q in c.input:
                claim[t + 2 * i:t + 2 * i + 2] = b'\1\1'
    base = bytearray(b ^ 0xFF if k else b for b, k in zip(full, claim))
    for o, _, _, n in packed:
        base[o:o + n] = bytes(b ^ 0xFF for b in full[o:o + n])
    p = os.path.join(R.BUILD, 'image_%s.sfc' % ver)
    with open(p, 'wb') as f:
        f.write(base)
    r = subprocess.run([os.path.join(R.BUILD, 'asar'), '--fix-checksum=off', '-DJP=%d' % (ver == 'jp'), os.path.join(R.BUILD, 'asm', 'all.asm'), p],
                       capture_output=True, text=True)
    out = r.stdout + r.stderr
    if r.returncode:
        return ver, None, out
    with open(p, 'rb') as f:
        got = bytearray(f.read())
    for o, run, code_, _ in packed:
        at = R.SIZE + run - 0x7E0000
        z = lz.pack(bytes(got[at:at + len(code_)]))
        got[o:o + len(z)] = z
    with open(p, 'wb') as f:
        f.write(got[:R.SIZE])
    bad = [i for i in range(len(full)) if got[i] != full[i]]
    badset, ok = set(bad), []
    for e in c.entry:
        if not any(o + k in badset for o in c.body[e] for k in range(c.ins[o][0])):
            ok.append(('fn_%06X' % R.addr(e if ver == 'us' else back[e])) if ver == 'us' or e in back else 'fj_%06X' % R.addr(e))
    return ver, {'diff': sum(i < R.SIZE for i in bad), 'unpacked_diff': sum(i >= R.SIZE for i in bad), 'code_bytes': code, 'routines_ok': ok,
                 'first': ['%06X' % R.addr(i) for i in bad[:40]]}, out


def main():
    vs = [v for v in ('us', 'jp') if v in sys.argv[1:]] or ['us', 'jp']
    p = os.path.join(R.BUILD, 'image.json')
    res = json.load(open(p)) if os.path.exists(p) else {}
    fail = False
    with concurrent.futures.ProcessPoolExecutor(2) as ex:
        for ver, r, out in ex.map(one, vs):
            if r is None:
                print('%s: does not assemble\n%s' % (ver, out[:3000]))
                fail = True
                res.pop(ver, None)
                continue
            res[ver] = r
            print('%s: %d bytes differ of %d (%d in the scene program unpacked); %d code bytes, %d routines byte exact%s' % (
                ver, r['diff'], R.SIZE, r['unpacked_diff'], r['code_bytes'], len(r['routines_ok']), '  first ' + ' '.join(r['first'][:12]) if r['first'] else ''))
            fail |= bool(r['diff'] or r['unpacked_diff'])
    json.dump(res, open(p, 'w'))
    return fail


if __name__ == '__main__':
    sys.exit(main())
