#!/usr/bin/env python3
"""takenames.py: takes the place names proposed with new C into config/ct and
puts them into the C.

While C is being written its places are called by address (ram_0117). Beside it
stand proposals, build/ct/names/NN.csv (us,type,count,name,meaning) and
NN_tables.csv (id,name) for the jump tables. This merges them: one name for a
place in each part of the game (the one most proposed, then the one explained
best), a name shared by several parts in common.csv, no name twice. Where they
disagree, build/ct/names/decided.csv (part,us,type,count,name,meaning; part as
--look prints it) has the last word.

    takenames.py           writes config/ct/ram|rom/*.csv and dispatch.csv, then
                           replaces the addresses in src/ct and prints what is left
    takenames.py --look    only prints the disagreements
"""
import collections, csv, glob, json, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen, names, program, rom as R  # noqa: E402

DIR = os.path.join(R.BUILD, 'names')
HEAD = ['us', 'type', 'count', 'name', 'meaning']


def proposals():
    """[(part, place, row)] of every proposal; place is (Japanese only, address)."""
    lots = {i['lot']: i['module'] for i in json.load(open(os.path.join(gen.LOTS, 'index.json')))}
    out = []
    for p in sorted(glob.glob(os.path.join(DIR, '[0-9]*.csv'))):
        m = re.fullmatch(r'(\d+)\.csv', os.path.basename(p))
        if not m:
            continue
        for r in csv.DictReader(open(p)):
            us = (r['us'] or '').strip().upper()
            if not us or not r.get('name'):
                continue
            jp = us.startswith('JP:')
            a = int(us.replace('JP:', '').replace(':', '').replace('$', ''), 16)
            if a < 0x2000:
                a |= 0x7E0000
            if a in names.HW:
                continue
            if r['type'] not in names.SIZE or not re.fullmatch(r'[a-z][a-z0-9_]*', r['name']):
                print('left out, not a proper row: %s %s' % (os.path.basename(p), r))
                continue
            c = r.get('count') or '1'
            r['count'] = str(int(c, 0)) if re.fullmatch(r'\d+|0x[0-9A-Fa-f]+', c) else '1'
            out.append((lots[int(m[1])], (jp, a), r))
    return out


def merge(rows, look):
    by = collections.defaultdict(list)
    for part, place, r in rows:
        kind = 'rom' if place[1] >= 0xC00000 else 'ram'
        by[kind, 'jp' if place[0] else 'common' if kind == 'rom' else part, place[1]].append(r)
    best, decided = {}, {}
    p = os.path.join(DIR, 'decided.csv')
    for r in csv.DictReader(open(p)) if os.path.exists(p) else ():
        a = int(r['us'], 16)
        decided['rom' if a >= 0xC00000 else 'ram', r['part'], a] = r
    for k, rs in by.items():
        if k in decided:
            best[k] = dict(decided[k])
            continue
        votes = collections.Counter(r['name'] for r in rs)
        r = max(rs, key=lambda r: (votes[r['name']], len(r['meaning'] or ''), r['name']))
        r = dict(r, count=max((q for q in rs if q['name'] == r['name']), key=lambda q: int(q['count']) * names.SIZE[q['type']])['count'])
        best[k] = r
        if look and len(votes) > 1:
            print('%s %s %06X: %s' % (k[0], k[1], k[2], ' / '.join('%s*%d' % v for v in votes.most_common())))
    # The same name for the same place in several parts is common to them.
    parts = collections.defaultdict(dict)
    for (kind, part, a), r in best.items():
        parts[kind, a][part] = r
    for (kind, a), d in parts.items():
        if 'jp' in d or 'common' in d:
            continue
        name, n = collections.Counter(r['name'] for r in d.values()).most_common(1)[0]
        if n > 1:       # the parts that agree share it; a part with another name keeps its own
            same = [part for part in d if d[part]['name'] == name]
            r = max((d[part] for part in same), key=lambda r: int(r['count']) * names.SIZE[r['type']])
            for part in same:
                del best[kind, part, a]
            best[kind, 'common', a] = r
    # No name twice.
    used, n = {}, 0
    for (kind, part, a), r in sorted(best.items(), key=lambda z: (z[0][1] != 'common', z[0][2], z[0][1])):
        name = r['name']
        if name in used:
            for t in ['%s_%s' % (part, name)] + ['%s_%d' % (name, i) for i in range(2, 99)]:
                if t not in used and not (part == 'common' and t.startswith('common_')) and not name.startswith(part + '_' + part):
                    name = t
                    break
            n += 1
        used[name] = a
        r['name'] = name
    print('%d places named, %d names had to be told apart' % (len(best), n))
    return best


def main():
    look = '--look' in sys.argv
    best = merge(proposals(), look)
    if look:
        return
    files = collections.defaultdict(list)
    for (kind, part, a), r in best.items():
        files[kind, part].append((a, r))
    for (kind, part), rs in files.items():
        p = os.path.join(names.CFG, kind, part + '.csv')
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, 'w', newline='') as f:
            w = csv.writer(f, lineterminator='\n')
            w.writerow(HEAD)
            for a, r in sorted(rs, key=lambda z: z[0]):
                w.writerow([('JP:' if part == 'jp' else '') + '%06X' % a, r['type'], r['count'], r['name'], ' '.join((r['meaning'] or '').split())])
    disp, seen = {}, set()
    for p in sorted(glob.glob(os.path.join(DIR, '*_tables.csv'))):
        for r in csv.DictReader(open(p)):
            disp.setdefault(r['id'], r['name'])
    P = program.Program()
    for i, (k, n) in enumerate(sorted(disp.items())):
        while n in seen or n in {t[0] for t in P.tags.values()}:
            n += 'Table' if not n.endswith('Table') else str(i)
        seen.add(n)
        disp[k] = n
    left = collections.Counter()
    where = {}
    for (jp, o), (_, f, _) in P.tags.items():
        where.setdefault(f, collections.Counter())[names.module(o, jp)] += 1
    for f, ms in where.items():
        p = os.path.join(gen.SRC, f)
        t, mod = open(p).read(), ms.most_common(1)[0][0]

        def sub(m):
            j, a = gen.off_of(m.group(0))
            n, k = P.name_jp(a) if j else P.name(a, mod)
            if program.placeholder(n):
                left[m.group(0)] += 1
                return m.group(0)
            return n + (' + %d' % k if k > 0 else ' - %d' % -k if k else '')
        new = re.sub(r'\bj?(?:ram_7F|ram|sram|rom|mem|hw)_[0-9A-F]+\b', sub, t)
        if new != t:
            open(p, 'w').write(new)
    with open(os.path.join(names.CFG, 'dispatch.csv.new'), 'w', newline='') as f:
        w = csv.writer(f, lineterminator='\n')
        w.writerow(['id', 'name'])
        w.writerows(sorted(disp.items()))
    print('%d addresses are still in the C: %s' % (len(left), ' '.join('%s*%d' % z for z in left.most_common(40))))


if __name__ == '__main__':
    main()
