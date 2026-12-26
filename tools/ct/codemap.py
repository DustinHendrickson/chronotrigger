#!/usr/bin/env python3
"""codemap.py: the static code map of a ROM, found by following the code.

Every instruction is decoded from known entries with the M and X widths that
reach it. A routine's exit widths are carried back to its callers, and PHP
and PLP are followed, so the widths after a call are the callee's, not a
guess. JMP and JSR (abs,X) tables are read to their full length.

Seeds: the vectors, the jump tables at the head of each code bank, and
config/ct/seeds.csv (handlers reached through RAM pointers, code run from
RAM), each with the place that shows it is code.

    codemap.py us|jp [--gaps]
"""
import csv, glob, hashlib, os, pickle, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rom as R  # noqa: E402
from isa65816 import OPS, length  # noqa: E402

BAD = {0x42, 0xDB, 0x02, 0x00, 0xCB}


def tables(name='*'):
    """The files of config/ct that count. CT_PART=menu leaves out what other
    parts' files (name_PART.csv) say, while a part's map is being worked on."""
    part = os.environ.get('CT_PART')
    fs = sorted(glob.glob(os.path.join(R.ROOT, 'config', 'ct', '*.csv')))
    base = {f for f in fs if not any(f != g and os.path.basename(f).startswith(os.path.basename(g)[:-4] + '_') for g in fs)}
    return [f for f in fs if (f in base or not part or f.endswith('_%s.csv' % part)) and
            (name == '*' or os.path.basename(f) == name + '.csv' or f not in base and os.path.basename(f).startswith(name + '_'))]


def rows(name):
    """A table of config/ct: name.csv, and after it any name_PART.csv."""
    out = []
    for p in tables(name[:-4]):
        out += list(csv.DictReader(l for l in open(p) if not l.startswith('#')))
    return out


def stepped(row):
    """(offset of the first, bytes a step, how many) of a row whose pointer
    leads into an unrolled loop: CEE1C7+6*257, the same in both versions."""
    m = re.fullmatch(r'([0-9A-F]{6})\+(\d+)\*(\d+)', row['targets'])
    return (R.at(int(m[1], 16)), int(m[2]), int(m[3])) if m else None


def listed(row, ver):
    """The targets an indirect.csv row spells out, US/JP pairs, or None:
    C30F35/C30F76 C30F48/C30F89 (one address: the same in both; -: not in it)."""
    if stepped(row):
        return [stepped(row)[0]]
    if not re.fullmatch(r'[0-9A-F]{6}(/([0-9A-F]{6}|-))?|-/[0-9A-F]{6}', row['targets'].split()[0]) or ' ' not in row['targets'] and '/' not in row['targets']:
        return None
    pairs = [(q.split('/') * 2)[:2] for q in row['targets'].split()]
    return [R.at(int(q[ver == 'jp'], 16)) for q in pairs if q[ver == 'jp'] != '-']


class Map:
    def __init__(self, ver, forbid=(), stops=()):
        self.ver, self.rom, self.forbid, self.stops = ver, R.image(ver), set(forbid), set(stops)
        self.ins = {}       # offset -> set of (m, x)
        self.exits = {}     # (entry, m, x) -> set of (m, x)
        self.callers = {}   # (entry, m, x) -> set of contexts to redo
        self.entries = {}   # routine entry offset -> set of how found
        self.tables = {}    # table offset -> [targets]
        self.calls = {}     # call instruction offset -> targets
        self.bad = []
        self.refs = {}
        self.queue = []
        self.data = bytearray(len(self.rom))
        for r in rows('not_code.csv'):
            if r[ver]:
                a, b = (R.off(int(q, 16)) for q in r[ver].split('-'))
                self.data[a:b + 1] = b'\1' * (b + 1 - a)
        self.unused = {}    # table offset -> places that hold no routine
        self.done = set()
        self.goto = {R.at(int(r[ver], 16)): listed(r, ver) for r in rows('indirect.csv') if r[ver] and listed(r, ver)}
        self.never = {R.at(int(r[ver], 16)) for r in rows('exits.csv') if r[ver] and r['past'] == '1'}
        self.odd = {R.at(int(r[ver], 16)) for r in rows('odd_ops.csv') if r[ver]}
        self.only = {R.at(int(r[ver], 16)): (int(r['m']), int(r['x'])) for r in rows('exits.csv') if r[ver]}
        self.gone = {R.at(int(r[ver], 16)) for r in rows('indirect.csv') if r[ver] and r.get('back') == 'no'}
        self.plp = {R.at(int(r[ver], 16)): (int(r['m']), int(r['x'])) for r in rows('widths.csv') if r[ver]}
        self.also = {}      # instruction written over -> where it can lead besides
        self.ends = set()   # one that is an RTS at times
        for r in rows('patched.csv'):
            if r[ver] and r['goes'] == 'rts':
                self.ends.add(R.at(int(r[ver], 16)))
            elif r[ver] and r['goes']:
                self.also[R.at(int(r[ver], 16))] = [R.at(int((q.split('/') * 2)[ver == 'jp'], 16)) for q in r['goes'].split()]
        self.through = {R.at(int(r[ver], 16)) for r in rows('indirect.csv') if r[ver]}
        for a, m, x, why in self.seeds():
            self.want(R.off(a), m, x, why)
        for a, n, m, x, skip in self.ptables():
            o = R.at(a)
            ts = [(o & ~0xFFFF) | self.rom[o + 2 * i] | self.rom[o + 2 * i + 1] << 8 for i in range(n)]
            self.unused[o] = skip
            self.tables[o] = ts
            if m is not None:
                for t in ts:
                    self.want(t, m, x, 'table')
        self.run()
        self.pointers()
        self.orphans()

    def ptables(self):
        """config/ct/tables.csv: tables whose length or use the code alone does
        not show. m and x blank: read by a JMP or JSR (abs,X), only the count given."""
        for r in rows('tables.csv'):
            if r[self.ver]:
                yield (int(r[self.ver], 16), int(r['count']), int(r['m']) if r['m'] else None,
                       int(r['x']) if r['x'] else None, {int(i) for i in r['unused'].split()})

    def clean(self, o, m, x):
        """Code from o at these widths decodes to its ends without meeting data,
        the middle of a known instruction, or a call to what is not code. The
        bytes it covers, or None."""
        got, work, ok = {}, [(o, m, x)], False
        while work:
            o, m, x = work.pop()
            while True:
                if o in got:
                    break
                if o in self.ins:
                    ok = True
                    break
                op = self.rom[o]
                n = length(op, m, x)
                if op in BAD or self.data[o] or op == 0xFF == self.rom[o + 1] or o + n >= len(self.rom) or any(self.cov[o:o + n]) or (o ^ (o + n)) >> 16:
                    return None
                got[o] = n
                arg = int.from_bytes(self.rom[o + 1:o + n], 'little')
                mn, mode = OPS[op]
                nxt = o + n
                if op == 0xC2:
                    m, x = (0 if arg & 0x20 else m), (0 if arg & 0x10 else x)
                elif op == 0xE2:
                    m, x = (1 if arg & 0x20 else m), (1 if arg & 0x10 else x)
                elif op in (0x20, 0x22):
                    t = ((o & ~0xFFFF) | arg) if op == 0x20 else R.off(arg)
                    if t is None or (t not in self.ins and (self.cov[t] or not self.plausible(t, m, x))):
                        return None
                elif op in (0x4C, 0x5C):
                    t = ((o & ~0xFFFF) | arg) if op == 0x4C else R.off(arg)
                    if t is None or (t not in self.ins and self.cov[t]):
                        return None
                    work.append((t, m, x))
                    ok = True
                    break
                elif op in (0x60, 0x6B, 0x40):
                    ok = True
                    break
                elif op == 0x7C:
                    t = (o & ~0xFFFF) | arg
                    w = (o & ~0xFFFF) | self.rom[t] | self.rom[t + 1] << 8
                    if self.cov[t] or t in self.ins or not self.plausible(w, m, x):
                        return None
                    ok = True
                    break
                elif op == 0xFC:
                    t = (o & ~0xFFFF) | arg
                    w = (o & ~0xFFFF) | self.rom[t] | self.rom[t + 1] << 8
                    if self.cov[t] or t in self.ins or not self.plausible(w, m, x):
                        return None
                elif op == 0x6C and o in self.through:
                    ok = True
                    break
                elif op in (0x6C, 0xDC):
                    return None
                elif mode in ('rel', 'rell') and mn != 'per':
                    w = 8 if mode == 'rel' else 16
                    t = (o & ~0xFFFF) | ((nxt + (arg - (1 << w) if arg >> (w - 1) else arg)) & 0xFFFF)
                    if t not in self.ins and self.cov[t]:
                        return None
                    if mn in ('bra', 'brl'):
                        o = t
                        continue
                    work.append((t, m, x))
                o = nxt
        # Each instruction owns its bytes.
        own = set()
        for q, n in got.items():
            for i in range(q, q + n):
                if i in own:
                    return None
                own.add(i)
        return got if ok and got else None

    # The widths a bank's code runs with between routines.
    WIDTHS = dict.fromkeys((0, 1, 2, 3, 6, 7, 0xC, 0xD, 0xE, 0xF, 0x11, 0x3D, 0x3F, 0x40), (1, 0))

    def taker(self, o, takers):
        """The instruction at o takes the address just loaded as a routine's."""
        f, v = self.rom[o], self.rom[o + 1] | self.rom[o + 2] << 8
        while f in (0xA0, 0xA2, 0xA9) and o in self.ins:    # another register loaded in between
            o += length(f, *min(self.ins[o]))
            f, v = self.rom[o], self.rom[o + 1] | self.rom[o + 2] << 8
        return self.who(o, f, v, takers)

    def who(self, o, f, v, takers):
        if f in (0x20, 0x4C):
            return takers.get(o & ~0xFFFF | v)
        return takers.get(v) if f in (0x8E, 0x8C, 0x8D) else takers.get(v & 255) if f in (0x86, 0x84, 0x85) else None

    def pointers(self):
        """Handlers named by an immediate: LDX/LDY #addr then a call or a store
        that config/ct/pointer_takers.csv lists."""
        takers = {}
        for r in rows('pointer_takers.csv'):
            if r[self.ver]:
                a = int(r[self.ver], 16)
                takers[R.off(a) if a >= 0x10000 else a] = r['us'] or r['jp']
        while True:
            self.cov = self.cover()
            n = 0
            for o in sorted(self.ins):
                op, b = self.rom[o], o >> 16
                if op in (0xA0, 0xA2, 0xA9) and b in self.WIDTHS and any(length(op, m, x) == 3 for m, x in self.ins[o]):
                    t = (b << 16) | self.rom[o + 1] | self.rom[o + 2] << 8
                    f = self.taker(o + 3, takers)
                    if not f or t & 0xFFFF < 0x100 or self.data[t]:
                        continue
                    m, x = self.WIDTHS[b]
                    task = len(f) == 6       # handed to a routine that starts it
                    why = 'pointer'
                    if task:
                        self.entries.setdefault(t, set()).add('pointer@' + f)
                    if t in self.ins:       # found another way already
                        if task and why not in self.entries.get(t, ()):
                            self.want(t, m, x, why)
                            n += 1
                        continue
                    if self.cov[t] or not task and not self.after_end(t):
                        continue
                    if self.clean(t, m, x):
                        self.want(t, m, x, why)
                        n += 1
            self.run()
            if not n:
                return

    def after_end(self, t):
        """Code or a table ends just before t."""
        for n in (1, 2, 3, 4):
            q = t - n
            if q in self.ins:
                return self.rom[q] in (0x60, 0x6B, 0x40, 0x4C, 0x5C, 0x80, 0x7C, 0x6C)
        return any(q <= t <= q + 2 * len(ts) for q, ts in self.tables.items())

    def orphans(self):
        """Code nothing names: it follows the end of code, decodes cleanly and
        uses only the instructions the known code uses."""
        use = {}
        for o in self.ins:
            k = self.rom[o]
            use[k] = use.get(k, 0) + 1
        while True:
            self.cov = self.cover()
            n = 0
            for o in sorted(self.ins):
                b = o >> 16
                if self.rom[o] not in (0x60, 0x6B, 0x40, 0x4C, 0x5C, 0x80) or b not in self.WIDTHS:
                    continue
                m, x = next(iter(self.ins[o]))
                t = o + length(self.rom[o], m, x)
                if self.cov[t] or t in self.tables:
                    continue
                for w in dict.fromkeys(((m, x), self.WIDTHS[b])):
                    got = self.clean(t, *w)
                    if got and any(use.get(self.rom[q], 0) < 3 for q in got):
                        continue
                    if got and (len(got) >= 3 or self.rom[t + 1] == 0x7C):
                        self.want(t, *w, 'orphan')
                        n += 1
                        break
            self.run()
            if not n:
                return

    def seeds(self):
        out = [(0xC0FF00, 1, 1, 'reset')]
        for r in rows('seeds.csv'):
            if r[self.ver]:
                out.append((int(r[self.ver], 16), int(r['m']), int(r['x']), 'seed'))
        return out

    def want(self, o, m, x, why):
        if o is None:
            return None
        self.entries.setdefault(o, set()).add(why)
        k = (o, m, x)
        if k not in self.exits:
            self.exits[k] = set()
            self.queue.append(k)
        return k

    def table(self, t, m=1, x=1):
        if t in self.tables:
            return [v for i, v in enumerate(self.tables[t]) if i not in self.unused.get(t, ())]
        bank, out, i, lim = t & ~0xFFFF, [], 0, (t & 0xFFFF) + 512
        while (t & 0xFFFF) + 2 * i < lim:
            q = t + 2 * i
            if q in self.ins or q != t and q in self.stops:
                break
            w = self.rom[q] | self.rom[q + 1] << 8
            if not self.plausible(bank | w, m, x):
                break
            if w > (t & 0xFFFF):
                lim = min(lim, w)
            out.append(bank | w)
            i += 1
        self.tables[t] = out
        return out

    def plausible(self, o, m, x):
        for _ in range(12):
            if o >= len(self.rom) - 4 or self.rom[o] in BAD:
                return False
            op = self.rom[o]
            if op in (0x60, 0x6B, 0x40, 0x4C, 0x5C, 0x80):
                return True
            if op == 0xC2:
                m &= not self.rom[o + 1] & 0x20; x &= not self.rom[o + 1] & 0x10
            if op == 0xE2:
                m |= bool(self.rom[o + 1] & 0x20); x |= bool(self.rom[o + 1] & 0x10)
            o += length(op, m, x)
        return True

    def run(self):
        while self.queue:
            k = self.queue.pop()
            self.func(k)

    def call(self, ctx, o, m, x, why):
        if (o, m, x) in self.forbid:
            return set()
        k = self.want(o, m, x, why)
        if k is None:
            return {(m, x)}
        self.callers.setdefault(k, set()).add(ctx)
        return self.exits[k]

    def func(self, ctx):
        entry, m0, x0 = ctx
        seen, work, exits = set(), [(entry, m0, x0, ())], set()
        while work:
            st = work.pop()
            if st in seen:
                continue
            seen.add(st)
            o, m, x, ps = st
            if o >= len(self.rom):
                continue
            op = self.rom[o]
            if op in BAD and o not in self.odd or self.data[o]:
                self.bad.append((o, op, ctx))
                continue
            self.ins.setdefault(o, set()).add((m, x))
            for t in self.also.get(o, ()):
                work.append((t, m, x, ps))
            if o in self.ends:
                exits.add((m, x))
            n = length(op, m, x)
            mn, mode = OPS[op]
            bank, nxt = o & ~0xFFFF, o + n
            arg = int.from_bytes(self.rom[o + 1:o + n], 'little')
            if op == 0xC2:
                m, x = (0 if arg & 0x20 else m), (0 if arg & 0x10 else x)
            elif op == 0xE2:
                m, x = (1 if arg & 0x20 else m), (1 if arg & 0x10 else x)
            elif op == 0x08:
                ps = (ps + ((m, x),))[-6:]
            elif o in self.plp:     # what was pushed by the routine that jumped or called
                m, x = self.plp[o]
            elif op == 0x28 and ps:
                m, x = ps[-1]; ps = ps[:-1]
            if mode in ('rel', 'rell'):
                w = 8 if mode == 'rel' else 16
                d = arg - (1 << w) if arg >> (w - 1) else arg
                if mn != 'per':
                    t = bank | ((nxt + d) & 0xFFFF)
                    work.append((t, m, x, ps))
                    if mn in ('bra', 'brl'):
                        continue
            elif op in (0x4C, 0x5C):
                t = (bank | arg) if op == 0x4C else R.off(arg)
                self.calls.setdefault(o, set()).add(t if t is not None else arg | 1 << 32)
                if t is not None:
                    work.append((t, m, x, ps))
                continue
            elif op == 0x20 and o in self.goto:     # its operand is written over: any of these
                self.calls.setdefault(o, set()).update(self.goto[o])
                for t in self.goto[o]:
                    for em, ex in list(self.call(ctx, t, m, x, 'pointer')):
                        work.append((nxt, em, ex, ps))
                continue
            elif op in (0x20, 0x22):
                t = R.near(o, arg) if op == 0x20 else R.off(arg)
                self.calls.setdefault(o, set()).add(t if t is not None else arg | 1 << 32)
                if t is not None:
                    for em, ex in list(self.call(ctx, t, m, x, 'jsr' if op == 0x20 else 'jsl')):
                        work.append((nxt, em, ex, ps))
                    continue
            elif op in (0x7C, 0xFC):
                ts = self.goto[o] if o in self.goto else self.table(bank | arg, m, x)
                self.calls.setdefault(o, set()).update(ts)
                out = set()
                for t in ts:
                    if op == 0x7C:
                        self.entries.setdefault(t, set()).add('table')
                        work.append((t, m, x, ps))
                    else:
                        out |= self.call(ctx, t, m, x, 'table')
                for em, ex in out:
                    work.append((nxt, em, ex, ps))
                continue
            elif op in (0x6C, 0xDC):
                if o in self.goto:
                    self.calls.setdefault(o, set()).update(self.goto[o])
                    for t in self.goto[o]:
                        self.entries.setdefault(t, set()).add('table')
                        if o in self.gone:
                            self.want(t, m, x, 'table')
                        else:
                            work.append((t, m, x, ps))
                    continue
                self.calls.setdefault(o, set()).add(arg | 1 << 32)
                if o in self.through and o not in self.gone:    # its routines return to the caller, at the same widths
                    exits.add((m, x))
                continue
            elif op in (0x60, 0x6B, 0x40):
                exits.add((m, x))
                continue
            work.append((nxt, m, x, ps))
        if entry in self.only:
            k = self.only[entry]
            exits = {k} if k in exits or entry in self.never else set()
        if not exits <= self.exits[ctx]:
            self.exits[ctx] |= exits
            for c in self.callers.get(ctx, ()):
                if c not in self.queue:
                    self.queue.append(c)

    def cover(self):
        c = bytearray(len(self.rom))
        for o, fs in self.ins.items():
            for m, x in fs:
                for i in range(o, o + length(self.rom[o], m, x)):
                    c[i] = 1
        return c


def settled(ver, log=None):
    """settle(), kept in build/ct until the ROM's tables or these tools change."""
    here = os.path.dirname(os.path.abspath(__file__))
    fs = tables() + [os.path.join(here, n + '.py') for n in ('codemap', 'rom', 'lz', 'isa65816')]
    h = hashlib.sha1(b'\0'.join(open(f, 'rb').read() for f in fs)).hexdigest()[:16]
    d = os.path.join(R.BUILD, 'maps')
    p = os.path.join(d, '%s_%s.pkl' % (ver, h))
    if os.path.exists(p):
        with open(p, 'rb') as f:
            return pickle.load(f)
    mp = settle(ver, log)
    os.makedirs(d, exist_ok=True)
    with open('%s.%d' % (p, os.getpid()), 'wb') as f:
        pickle.dump(mp, f)
    os.replace('%s.%d' % (p, os.getpid()), p)
    old = sorted(glob.glob(os.path.join(d, ver + '_*.pkl')), key=os.path.getmtime)[:-12]
    for q in old:
        try:
            os.remove(q)
        except FileNotFoundError:
            pass
    return mp


def settle(ver, log=None):
    """The map with the widths settled: a routine entered at two widths, where
    one decodes into what is not code and the other does not, is not entered at
    the first (a path the game never takes with those widths); again until no
    routine is left to settle."""
    forbid, stops = set(), set()
    while True:
        mp = Map(ver, forbid, stops)
        ks = sorted(mp.tables)      # a table ends where the next one starts
        if any(a + 2 * len(mp.tables[a]) > b for a, b in zip(ks, ks[1:])):
            stops |= set(ks)
            continue
        bad = {c for _, _, c in mp.bad}
        ctx = {}
        for k in mp.exits:
            ctx.setdefault(k[0], set()).add(k)
        new = {k for ks in ctx.values() if ks - bad for k in ks & bad}
        if log:
            log('round: %d bad contexts, %d settled' % (len(bad), len(new)))
        if not new:
            return mp
        forbid |= new


def main():
    ver = sys.argv[1]
    mp = settled(ver, print)
    c = mp.cover()
    print('%s: %d code bytes, %d instructions, %d entries, %d tables, %d bad ends' % (
        ver, sum(c), len(mp.ins), len(mp.entries), len(mp.tables), len(mp.bad)))
    for b in range(66):
        n = sum(c[b << 16:(b + 1) << 16])
        if n:
            print('  %02X %6d' % (R.addr(b << 16) >> 16, n))
    amb = [o for o, f in mp.ins.items() if len({length(mp.rom[o], m, x) for m, x in f}) > 1]
    print('both-width immediates: %d' % len(amb), ['%06X' % R.addr(o) for o in sorted(amb)[:12]])
    print('bad:', ['%06X<%06X:%d%d' % (R.addr(o), R.addr(e[0]), e[1], e[2]) for o, op, e in mp.bad[:20]])
    ind = sorted(o for o, t in mp.calls.items() if any(v >> 32 for v in t))
    print('to RAM or through pointers: %d' % len(ind), ' '.join('%06X:%s' % (R.addr(o), mp.rom[o:o + 4].hex()) for o in ind))
    if '--gaps' in sys.argv:
        for b in sorted({o >> 16 for o in mp.ins}):
            s = None
            for i in range(b << 16, (b + 1) << 16):
                if not c[i] and s is None:
                    s = i
                if s is not None and (c[i] or i & 0xFFFF == 0xFFFF):
                    if i - s >= 1:
                        print('gap %06X-%06X %5d %s' % (R.addr(s), R.addr(i - 1), i - s, mp.rom[s:min(i, s + 16)].hex(' ')))
                    s = None


if __name__ == '__main__':
    import codemap      # so that the kept map names this module, not __main__
    codemap.main()
