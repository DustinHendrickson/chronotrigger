#!/usr/bin/env python3
"""spcmap.py: the code map of the sound driver.

    spcmap.py            check the map and print its totals
    spcmap.py --lives    print what each routine's callers read after it

The driver is $1BEF bytes, which the S-CPU loads to $0200 of the sound
processor's memory. Both versions of the game hold the same ones, at C7:24C5
in the American and C7:2433 in the Japanese. The names are in
config/ct/spc: routines.csv (every routine's entry, file and, for the
equivalence check, its arguments and results), tables.csv, ram.csv, io.csv,
patches.csv (operands of the driver's own code that it writes), labels.csv
(the branch targets inside routines), operands.csv and immediates.csv
(operands that are not simply the name at their address).

The map is complete when every byte of the code's two runs, $0200 to $1543
and $1722 to $1D6C, is an instruction that some routine's flow reaches, every
routine runs up to the next one's entry, and the tables fill the rest. Four
instructions hide in the operands of others (HIDDEN).
"""
import csv, os, sys

import rom, spc700

CONFIG = os.path.join(rom.ROOT, 'config', 'ct', 'spc')
BUILD = os.path.join(rom.BUILD, 'spc')
IMAGE_ROM = {'us': 0x0724C5, 'jp': 0x072433}
IMAGE, IMAGE_SIZE = 0x0200, 0x1BEF
IMAGE_END = IMAGE + IMAGE_SIZE
CODE = [(0x0200, 0x1544), (0x1722, 0x1D6D)]     # the two runs of code

# An opcode whose operand is code that a branch jumps to: address, and the
# name asm/ct/sound/driver/names.inc gives the opcode byte.
HIDDEN = {0x03B9: 'MOV_A_IMMEDIATE', 0x0DB1: 'MOV_A_IMMEDIATE', 0x129A: 'MOV_Y_IMMEDIATE',
          0x192B: 'MOV_Y_IMMEDIATE'}

# RETs that go where the pushes before them say: address -> (table of the
# routines they enter, where those return to when that was pushed too).
DISPATCH = {0x0752: ('TrackCommands', None), 0x0BD4: ('SongCommands', None), 0x0E10: ('ControlCommands', None),
            0x0793: ('PeekCommands', 0x0768), 0x1073: ('TransferModes', 0x1029)}
# The same for the RET of a routine another falls into: (address, that other).
FALLEN = {(0x075D, 0x073D): ('TrackCommands', None)}
# AnswerSong runs before the song command's own routine and returns into it.
BEFORE = {0x0D29: 'SongCommands'}
# What each PUSH P is for: the flags tested after the matching POP P.
SAVED_FLAGS = {0x066A: 'c', 0x0E5F: 'c', 0x1908: 'z'}
# Jumps to SetDriverMode with its reset parameter, which never comes back.
RESETS = {0x10C9, 0x1144, 0x11AE, 0x11E0, 0x1202, 0x1290}
# A pop of a return address: whose caller is returned to.
DROPS = {0x1D4A: 0x0507, 0x1BE9: 0x075E, 0x0D36: 0x0BAC}


def rows(name):
    path = os.path.join(CONFIG, name)
    if not os.path.exists(path):
        return []
    out = list(csv.DictReader(open(path)))
    for r in out:
        r['address'] = int(r['address'], 16)
        if 'size' in r:
            r['size'] = int(r['size'])
    return out


def image():
    """The driver's bytes, the same in both versions."""
    a, b = (rom.load(v)[IMAGE_ROM[v] - 2:IMAGE_ROM[v] + IMAGE_SIZE] for v in ('us', 'jp'))
    if a != b or a[0] | a[1] << 8 != IMAGE_SIZE:
        raise SystemExit('spcmap.py: the two versions do not hold the same driver')
    return a[2:]


class Map:
    def __init__(self):
        self.bytes = image()
        self.mem = bytearray(0x10000)
        self.mem[IMAGE:IMAGE_END] = self.bytes
        self.routines = rows('routines.csv')
        self.tables = rows('tables.csv')
        self.ram = rows('ram.csv')
        self.io = rows('io.csv')
        self.patches = rows('patches.csv')
        self.labels = rows('labels.csv')
        self.entry = {r['address']: r for r in self.routines}
        self.table = {t['name']: t for t in self.tables}
        for low, end in CODE:
            starts = sorted(a for a in self.entry if low <= a < end) + [end]
            for a, b in zip(starts, starts[1:]):
                self.entry[a]['size'] = b - a
        self.trace()

    def word(self, a):
        return self.mem[a] | self.mem[a + 1] << 8

    def targets(self, name):
        t = self.table[name]
        return [w for w in (self.word(t['address'] + k) for k in range(0, t['size'], 2)) if w]

    def dispatch(self, a, entry):
        """(routines a RET enters, where they return to) in this entry's flow."""
        table, back = DISPATCH.get(a) or FALLEN.get((a, entry)) or (None, None)
        return self.targets(table) if table else [], back

    def flow(self, a):
        """(successors within the routine, called address or None)."""
        op = self.mem[a]
        v = spc700.operands(op, self.mem[a + 1:a + 3], a)
        n = spc700.length(op)
        if op == 0x6F:
            return [], None
        if op == 0x5F:
            return [v['a']], None
        if op == 0x2F:
            return [v['r']], None
        if op == 0x3F:
            return [a + n], v['a']
        return [a + n] + ([v['r']] if 'r' in v else []), None

    def trace(self):
        self.code, work = {}, [IMAGE] + sum((self.targets(t) for t, _ in DISPATCH.values()), []) + self.targets('SongChecks')
        self.branch_targets = set()
        while work:
            a = work.pop()
            if a in self.code or not IMAGE <= a < IMAGE_END:
                continue
            succ, call = self.flow(a)
            self.code[a] = spc700.length(self.mem[a])
            if self.mem[a] != 0x6F:
                self.branch_targets.update(s for s in succ if s != a + self.code[a])
            work += succ + ([call] if call else [])

    def problems(self):
        out = []
        owner = {}
        for a, n in self.code.items():
            for b in range(a, a + n):
                owner.setdefault(b, a)
        for b in range(IMAGE, IMAGE_END):
            code = any(low <= b < end for low, end in CODE)
            if (b in owner) != code:
                out.append('$%04X is %s' % (b, 'code no flow reaches' if code else 'reached outside the code'))
        for a in sorted(self.code):
            hidden = [b for b in range(a + 1, a + self.code[a]) if b in self.code]
            if hidden and a not in HIDDEN:
                out.append('$%04X hides an instruction' % a)
        called = {self.flow(a)[1] for a in self.code} - {None}
        for t, _ in list(DISPATCH.values()) + [('SongChecks', None)]:
            called |= set(self.targets(t))
        for a in called:
            if a not in self.entry:
                out.append('$%04X is called but is no routine' % a)
        gaps = [(end, low) for (_, end), (low, _) in zip(CODE, CODE[1:] + [(IMAGE_END, 0)])]
        at = None
        for t in self.tables:
            if at is None or at == end:
                at, end = gaps.pop(0)
            if t['address'] != at:
                out.append('%s does not start where the table before it ends' % t['name'])
            at = t['address'] + t['size']
        if at != IMAGE_END or gaps:
            out.append('the tables end at $%04X' % at)
        opcodes = [(a, n) for a, n in self.code.items() if n == 3]
        for p in self.patches:
            if (p['address'] - 1, 3) not in opcodes:
                out.append('%s is no operand' % p['name'])
        return out

    def owner(self, a):
        """The routine a code address lies in."""
        e = max(x for x in self.entry if x <= a)
        return self.entry[e]

    # ------------------------------------------------- what callers read
    def reach(self, entry):
        """The instructions run from an entry on up to its return, calls stepped over."""
        seen, work = set(), [entry]
        while work:
            a = work.pop()
            if a in seen or a not in self.code:
                continue
            seen.add(a)
            work += [] if a in RESETS else self.flow(a)[0]
            into, back = self.dispatch(a, entry)
            work += [back] if back else into
        return seen

    def solve(self, entry, after):
        """What each instruction from an entry on finds in use, given what is
        in use after its return. A call takes what its routine reads, and
        passes on what the routine leaves alone."""
        nodes = self.reached[entry]
        live = dict.fromkeys(nodes, frozenset())
        changed = True
        while changed:
            changed = False
            for a in nodes:
                succ, call = self.flow(a)
                out = after if self.mem[a] == 0x6F else frozenset()
                into, back = self.dispatch(a, entry)
                if into and not back:
                    succ = into
                for x in succ:
                    out |= live.get(x, frozenset())
                if back:
                    now = frozenset()
                    for t in into:
                        now |= self.reads.get(t, frozenset()) | (live[back] & self.passes.get(t, frozenset()))
                elif call:
                    now = self.reads.get(call, frozenset()) | (out & self.passes.get(call, frozenset()))
                else:
                    uses, sets = self.effects[self.mem[a]]
                    if self.mem[a] == 0x0D:
                        uses = frozenset(SAVED_FLAGS[a])
                    now = uses | (out - sets)
                if now != live[a]:
                    live[a] = now
                    changed = True
        return live

    def lives(self):
        """Routine entry -> the registers and flags some caller reads after it."""
        every = frozenset('axynzc')
        self.effects = {op: registers(op) for op in range(256)}
        self.reached = {e: sorted(self.reach(e), reverse=True) for e in self.entry}
        self.reads, self.passes = {}, {}
        while True:
            before = dict(self.reads), dict(self.passes)
            for e in self.entry:
                self.reads[e] = self.solve(e, frozenset())[e]
                self.passes[e] = self.solve(e, every)[e]
            if before == (self.reads, self.passes):
                break
        out = {e: frozenset() for e in self.entry}
        solved = {}
        while True:
            before = dict(out)
            for e in self.entry:
                if solved.get(e, (None,))[0] != out[e]:
                    solved[e] = out[e], self.solve(e, out[e])
                live = solved[e][1]
                for a in self.reached[e]:
                    call = self.flow(a)[1]
                    into, back = self.dispatch(a, e)
                    if call:
                        out[call] |= live[a + 3]
                    elif into:
                        for t in into:
                            out[t] |= live[back] if back else out[e]
                    elif a not in RESETS:
                        for t in self.flow(a)[0]:
                            if t in self.entry:
                                out[t] |= out[e]
                    if a in DROPS:
                        out[e] |= out[DROPS[a]]
                if e in BEFORE:
                    for t in self.targets(BEFORE[e]):
                        out[e] |= self.reads[t]
            if before == out:
                return out


def registers(op):
    """(registers and flags an instruction reads, those it sets). V and H are
    left out: the driver has no instruction that tests them."""
    t = spc700.OPS[op][0]
    m, _, args = t.partition(' ')
    m = m.split('.')[0]
    first = args.split(',')[0]
    uses, sets = set(), set()
    if '+x' in args or '(x' in args:
        uses.add('x')
    if '+y' in args or '(y' in args:
        uses.add('y')
    if '(x+)' in args:
        sets.add('x')
    reg = {'a': 'a', 'x': 'x', 'y': 'y'}
    last = args.split(',')[-1]
    nz = {'n', 'z'}
    if m in ('or', 'and', 'eor', 'adc', 'sbc'):
        if first == 'a':
            uses.add('a'); sets.add('a')
        sets |= nz
        if m in ('adc', 'sbc'):
            uses.add('c'); sets.add('c')
    elif m == 'cmp':
        if first in reg:
            uses.add(first)
        sets |= nz | {'c'}
    elif m == 'mov':
        if last in reg:
            uses.add(last)
        if first in reg:
            sets |= {first} | nz
    elif m == 'movw':
        if first == 'ya':
            sets |= {'a', 'y'} | nz
        else:
            uses |= {'a', 'y'}
    elif m in ('addw', 'subw', 'cmpw'):
        uses |= {'a', 'y'}
        sets |= nz | {'c'}
        if m != 'cmpw':
            sets |= {'a', 'y'}
    elif m == 'mul':
        uses |= {'a', 'y'}; sets |= {'a', 'y'} | nz
    elif m == 'div':
        uses |= {'a', 'y', 'x'}; sets |= {'a', 'y'} | nz
    elif m in ('asl', 'lsr', 'rol', 'ror', 'xcn', 'inc', 'dec'):
        if first in reg:
            uses.add(first); sets.add(first)
        if m in ('rol', 'ror'):
            uses.add('c')
        sets |= nz
        if m in ('asl', 'lsr', 'rol', 'ror'):
            sets.add('c')
    elif m in ('incw', 'decw'):
        sets |= nz
    elif m in ('tset', 'tclr'):
        uses.add('a'); sets |= nz
    elif m == 'push':
        uses |= {'n', 'z', 'c'} if first == 'p' else {first}
    elif m == 'pop':
        sets |= {'n', 'z', 'c'} if first == 'p' else {first}
    elif m in ('bpl', 'bmi'):
        uses.add('n')
    elif m in ('beq', 'bne'):
        uses.add('z')
    elif m in ('bcc', 'bcs'):
        uses.add('c')
    elif m == 'cbne':
        uses.add('a')
    elif m == 'dbnz' and first == 'y':
        uses.add('y'); sets.add('y')
    elif m == 'mov1':
        (sets if first == 'c' else uses).add('c')
    elif m in ('clrc', 'setc'):
        sets.add('c')
    return frozenset(uses), frozenset(sets)


RESULTS = {'': '', 'a': 'a', 'ya': 'ay', 'c': 'c', 'ended': '', 'noeffect': 'a', 'restart': '', 'goeson': ''}


def undeclared(m):
    """Registers a caller reads that a routine's row does not vouch for."""
    out = []
    for e, live in sorted(m.lives().items()):
        r = m.entry[e]
        held = set(RESULTS[r['returns']]) | set(r['keeps'].split())
        if '&x' in r['args']:
            held.add('x')
        if r['ends'] in ('never', 'main'):
            continue
        missing = live - held
        if missing:
            out.append((e, r['name'], ' '.join(sorted(missing))))
    return out


def main(argv):
    m = Map()
    if '--lives' in argv:
        for e, live in sorted(m.lives().items()):
            print('%04X %-22s %s' % (e, m.entry[e]['name'], ' '.join(sorted(live))))
        return 0
    bad = m.problems() + ['%04X %s: callers read %s' % x for x in undeclared(m)]
    for b in bad:
        print(b)
    code = sum(r['size'] for r in m.routines)
    print('%d routines, %d code bytes; %d tables, %d bytes; %d in all' % (
        len(m.routines), code, len(m.tables), sum(t['size'] for t in m.tables),
        code + sum(t['size'] for t in m.tables)))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
