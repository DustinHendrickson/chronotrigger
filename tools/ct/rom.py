"""rom.py: the two reference ROMs, pinned by SHA-1, and HiROM addressing."""
import csv, hashlib, os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BUILD = os.path.join(ROOT, 'build', 'ct')
VERSIONS = {
    'us': ('Chrono Trigger (USA).sfc', 'de5822f4f2f7a55acb8926d4c0eaa63d5d989312'),
    'jp': ('Chrono Trigger (Japan).sfc', 'a82f0fba9bb111ffd0a878853a4563917d9b67bb'),
}
SIZE = 0x400000


def path(ver):
    return os.path.join(ROOT, 'references', VERSIONS[ver][0])


def load(ver):
    d = open(path(ver), 'rb').read()
    if hashlib.sha1(d).hexdigest() != VERSIONS[ver][1]:
        raise SystemExit('rom.py: %s is not the pinned dump' % path(ver))
    return d


# Code that runs from work RAM: config/ct/overlays.csv says which packed piece
# of the ROM is laid where, or what the game writes there itself. It is mapped
# as if it were ROM, in two banks of its own after the cartridge's last: $7E at
# 0x400000, $7F at 0x410000. What the game writes itself lies from MADE on: it
# can share its run address with an unpacked program, which is never there at
# the same time.
MADE = SIZE + 0x1C000
_over, _made = {}, {}


def copier():
    """What C3:09E9 writes, called with X=$0C00 and Y=$0200."""
    d, out, x, page = load('us'), bytearray(), 0, 0x0C
    for i in range(8):
        t = d[0x309D9 + 2 * i] | d[0x309DA + 2 * i] << 8
        for f2 in range(0, 32, 4):
            for f4 in (0, 2):
                for f6 in range(0, 0x100, 0x20):
                    if x == 0:
                        out += bytes((0xA9, 0, page, 0x5B))
                        page += 1
                    v = t + f2 + f4 + f6 + 0x200
                    out += bytes((0xAD, v & 255, v >> 8, 0x85, x))
                    x = (x + 2) & 255
    return bytes(out + b'\x60')


def overlays(ver):
    """[(name, ROM offset or None, run address, bytes)] of one version."""
    if ver not in _over:
        import lz
        d, out = load(ver), []
        for r in csv.DictReader(l for l in open(os.path.join(ROOT, 'config', 'ct', 'overlays.csv')) if not l.startswith('#')):
            if r['bytes']:
                if r[ver]:
                    out.append((r['name'], None, int(r['run'], 16), copier() if r['bytes'] == '@copier' else bytes.fromhex(r['bytes'])))
            elif r[ver]:
                o = int(r[ver], 16) - 0xC00000
                out.append((r['name'], o, int(r['run'], 16), lz.unpack(d, o) if r['packed'] == '1' else d[o:o + int(r['size'])]))
        _over[ver] = out
    return _over[ver]


def made(o):
    """The offset lies in code the game writes itself: it is in no ROM."""
    return o >= MADE


def writes(ver=None):
    """[(offset, run address, bytes)] of the code the game writes itself, of
    one version or of both."""
    if None not in _made:
        o, seen = MADE, {}
        for v in VERSIONS:
            _made[v] = []
            for n, q, run, c in overlays(v):
                if q is None:
                    if n not in seen:
                        seen[n] = (o, run, c)
                        o += len(c)
                    _made[v].append(seen[n])
        _made[None] = list(seen.values())
    return _made[ver]


def near(o, v):
    """Offset of what a JSR or JMP at o means by a 16-bit address: code the
    game made is laid elsewhere than the rest of its bank."""
    t = o & ~0xFFFF | v
    if o >= SIZE:
        return next((q for q, run, _ in writes() if run == addr(t) and q > MADE and run != 0x7E9690), t)
    return t


def image(ver):
    """The ROM with the code that runs from work RAM laid after it."""
    ram = bytearray(0x20000)
    for _, q, run, c in overlays(ver):
        if q is not None:
            ram[run - 0x7E0000:run - 0x7E0000 + len(c)] = c
    for o, _, c in writes():
        ram[o - SIZE:o - SIZE + len(c)] = c
    return load(ver) + bytes(ram)


def off(addr):
    """Offset in image() of a CPU address (HiROM, 4 MB), or None."""
    b, a = addr >> 16, addr & 0xFFFF
    if b in (0x7E, 0x7F):
        for o, run, _ in writes():
            if run == addr:
                return o
        if any(run <= addr < run + len(c) for v in VERSIONS for _, q, run, c in overlays(v) if q is not None):
            return SIZE + addr - 0x7E0000
        return None
    if 0xC0 <= b <= 0xFF:
        return ((b - 0xC0) << 16) | a
    if 0x40 <= b < 0x7E:
        return ((b - 0x40) << 16) | a
    if (b < 0x40 or 0x80 <= b < 0xC0) and a >= 0x8000:
        return ((b & 0x3F) << 16) | a
    return None


def addr(o):
    if o >= MADE:
        return next((run + o - q for q, run, c in writes() if q <= o < q + len(c)), 0x7E0000 + o - SIZE)
    return 0xC00000 + o if o < SIZE else 0x7E0000 + o - SIZE


def at(a):
    """Offset of an address as the tables write it: a ROM or an overlay address."""
    if a >= 0xC00000:
        return a - 0xC00000
    return next((q for q, run, _ in writes() if run == a), SIZE + a - 0x7E0000)
