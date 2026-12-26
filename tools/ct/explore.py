#!/usr/bin/env python3
"""explore.py: looks for code the map does not have yet, one bank at a time.

    explore.py us|jp dis ADDR N [MX]       N instructions from ADDR (MX: widths, 10 = A8 X16)
    explore.py us|jp sites N ADDR ...      every call or jump to ADDR, with the N instructions before it
    explore.py us|jp words ADDR N          N words of a table
    explore.py us|jp refs ADDR ...         instructions and data words that hold ADDR's low 16 bits, in its bank
    explore.py us|jp gaps BANK             stretches of a bank no instruction covers
    explore.py us|jp code BANK             of those, the ones that decode as code
    explore.py us|jp runs BANK             runs of words there that each name the start of code
The map is kept (codemap.settled), so only the first call after a change to config/ct takes seconds.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import codemap, rom as R  # noqa: E402
from isa65816 import OPS, length  # noqa: E402


def text(d, o, m, x):
    n = length(d[o], m, x)
    a = int.from_bytes(d[o + 1:o + n], 'little')
    mn, mode = OPS[d[o]]
    if mode in ('rel', 'rell'):
        w = 8 * (n - 1)
        return n, '%s %06X' % (mn, R.addr((o & ~0xFFFF) | (o + n + (a - (1 << w) if a >> (w - 1) else a)) & 0xFFFF))
    return n, mn + (' %s:%0*X' % (mode, 2 * (n - 1), a) if n > 1 else '')


def dis(ver, a, n, m=1, x=0):
    d, o = R.image(ver), R.at(a)
    for _ in range(n):
        k, s = text(d, o, m, x)
        print('%06X %-9s %s' % (R.addr(o), d[o:o + k].hex(), s))
        if d[o] == 0xC2:
            m, x = m & ~(d[o + 1] >> 5) & 1, x & ~(d[o + 1] >> 4) & 1
        if d[o] == 0xE2:
            m, x = m | d[o + 1] >> 5 & 1, x | d[o + 1] >> 4 & 1
        if d[o] in (0x60, 0x6B, 0x40):
            print()
        o += k


def gaps(mp, b):
    s, c = None, mp.cov
    for i in range(b << 16, ((b + 1) << 16) + 1):
        inside = i < (b + 1) << 16 and not c[i]
        if inside and s is None:
            s = i
        if not inside and s is not None:
            yield s, i
            s = None


def code(mp, b):
    d = mp.rom
    for lo, hi in gaps(mp, b):
        o = lo
        while o < hi:
            best = None
            for w in ((1, 0), (0, 0), (1, 1), (0, 1)):
                try:
                    g = mp.clean(o, *w)
                except IndexError:
                    g = None
                if g and len(g) >= 8 and (best is None or len(g) > len(best[0])):
                    best = g, w
            if not best:
                o += 1
                continue
            g, w = best
            last = max(g)
            print('%06X-%06X %3d instructions, A%d X%d, %d calls   %s' % (R.addr(o), R.addr(last + g[last] - 1), len(g), 16 - 8 * w[0], 16 - 8 * w[1], sum(d[q] in (0x20, 0x22, 0x4C) for q in g), d[o:o + 10].hex(' ')))
            q = o
            while q in g:
                q += g[q]
            o = max(q, o + 1)


def runs(mp, b):
    d, memo = mp.rom, {}
    ins = [q for q in mp.ins if q >> 16 == b]
    lo, hi = min(ins) - 0x2000, max(ins) + 0x2000
    known = {q for t, ts in mp.tables.items() for q in range(t, t + 2 * len(ts))}

    def good(t):
        if t not in memo:
            memo[t] = t in mp.ins
            if not memo[t] and not mp.cov[t] and t & 0xFFFF >= 0x40:
                for w in ((1, 0), (0, 0), (1, 1)):
                    try:
                        g = mp.clean(t, *w)
                    except IndexError:
                        g = None
                    if g and len(g) >= 3:
                        memo[t] = True
                        break
        return memo[t]
    for s, e in gaps(mp, b):
        o = s
        while o < e - 5:
            n, ws = 0, []
            while o + 2 * n + 1 < e and o + 2 * n not in known:
                v = b << 16 | d[o + 2 * n] | d[o + 2 * n + 1] << 8
                if not (lo <= v <= hi and good(v)):
                    break
                ws.append(v)
                n += 1
            if n >= 3 and len(set(ws)) >= 2 and any(v not in mp.ins for v in ws):
                print('%06X %d words: %s' % (R.addr(o), n, ' '.join('%04X' % (v & 0xFFFF) for v in ws[:16])))
                o += 2 * n
            else:
                o += 1


def main():
    if len(sys.argv) < 4:
        raise SystemExit(__doc__)
    ver, what, a = sys.argv[1], sys.argv[2], sys.argv[3:]
    if what == 'dis':
        return dis(ver, int(a[0], 16), int(a[1]), *(int(c) for c in (a[2] if len(a) > 2 else '10')))
    mp = codemap.settled(ver)
    mp.cov, d = mp.cover(), mp.rom
    if what == 'words':
        o = R.at(int(a[0], 16))
        print(' '.join('%04X' % (d[o + 2 * i] | d[o + 2 * i + 1] << 8) for i in range(int(a[1]))))
    elif what == 'sites':
        L = sorted(mp.ins)
        at = {o: i for i, o in enumerate(L)}
        for t in a[1:]:
            t = R.at(int(t, 16))
            print('== %06X' % R.addr(t))
            for o in sorted(o for o, ts in mp.calls.items() if t in ts):
                print('  %06X  %s' % (R.addr(o), ' ; '.join(text(d, q, *min(mp.ins[q]))[1] for q in L[max(0, at[o] - int(a[0])):at[o] + 1])))
    elif what == 'refs':
        for t in a:
            t = int(t, 16)
            print('== %06X' % t)
            b = R.at(t) >> 16
            for o in range(b << 16, ((b + 1) << 16) - 1):
                if d[o] | d[o + 1] << 8 == t & 0xFFFF:
                    q = next((q for q in (o - 1, o) if q in mp.ins), None)
                    print('  %06X %s' % (R.addr(o), 'in ' + text(d, q, *min(mp.ins[q]))[1] if q is not None else 'code' if mp.cov[o] else 'data'))
    elif what == 'gaps':
        for s, e in gaps(mp, R.at(int(a[0] + '0000', 16)) >> 16):
            print('%06X-%06X %5d  %s' % (R.addr(s), R.addr(e - 1), e - s, d[s:min(e, s + 16)].hex(' ')))
    elif what in ('code', 'runs'):
        (code if what == 'code' else runs)(mp, R.at(int(a[0] + '0000', 16)) >> 16)
    else:
        raise SystemExit(__doc__)


if __name__ == '__main__':
    main()
