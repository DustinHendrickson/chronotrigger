#!/usr/bin/env python3
"""patches.py OUT.c: the table native/ct/tools/convert/field_side_patches.py as a C file, for the converter in the Builder
(src/convert/field_side_patches.h). build.sh runs it; the file is not kept."""
import os
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', '..', 'native', 'ct', 'tools', 'convert'))
import field_side_patches as table

WIDE = 120


def rows(items):
    """Items one behind the other in lines of a length."""
    line = ''
    for item in items:
        if len(line) + len(item) > WIDE:
            yield line
            line = ''
        line += item + ','
    if line:
        yield line


def main(path):
    patches, lines = [], []
    for places, layers, first, last, top, high, columns, fill, laid in table.SIDES:
        numbers = [int(n) for n in laid.replace(';', ' ').replace(',', ' ').split()]
        many = len(numbers) // 7
        if len(numbers) % 7:
            raise SystemExit('a patch of place %03X has not seven numbers' % places[0])
        lines.append('{{%s},%d,%d,{%s},%d,%d,%d,%d,%d,{%s},%d,patches+%d,0}' % (
            ','.join(map(str, places)), len(places), len(layers), ','.join(layers), first, last, top, high, columns,
            ','.join(map(str, fill or (-1, 0, 0))), many, len(patches)))
        patches += ['{%d,%d,%d,%d,%d,%d,%d}' % tuple(numbers[n:n + 7]) for n in range(0, len(numbers), 7)]
    ends = ['{%d,%d,%s}' % (place, layer, ','.join(map(str, end)))
            for places, layer, of in table.ENDS for place in places for end in of]
    with open(path, 'w') as f:
        f.write('/* made by tools/patches.py of field_side_patches.py */\n#include "field_side_patches.h"\n\n')
        f.write('static const SidePatch patches[] = {\n%s\n};\n\n' % '\n'.join(rows(patches)))
        f.write('const SideLine side_patch_lines[] = {\n%s\n};\n' % ',\n'.join(lines))
        f.write('const int side_patch_line_count = %d;\n\n' % len(lines))
        f.write('const SideEnd side_ends[] = {\n%s\n};\nconst int side_end_count = %d;\n' % (',\n'.join(ends), len(ends)))


if __name__ == '__main__':
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    main(sys.argv[1])
