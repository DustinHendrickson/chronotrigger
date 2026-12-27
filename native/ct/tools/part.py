#!/usr/bin/env python3
"""part.py: makes one part of game.dat in memory, from both cartridges, and prints its sections. For the writer of the part.

    python3 native/ct/tools/part.py field_map
"""
import importlib
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from convert.cartridge import Cartridge
from convert.pack import Pack


def main(argv):
    if len(argv) != 1:
        sys.exit(__doc__)
    packs = []
    for version in ('us', 'jp'):
        pack = Pack()
        importlib.import_module('convert.' + argv[0]).build(Cartridge(version), pack)
        packs.append({name: (element, count, data) for name, element, count, data in pack.sections})
    for name in sorted(set(packs[0]) | set(packs[1])):
        us, jp = packs[0].get(name), packs[1].get(name)
        shape = lambda of: 'none' if of is None else '%d of %d bytes' % (of[1], of[0])
        print('%-40s %-24s %s' % (name, shape(us), 'the same' if us == jp else shape(jp)))


if __name__ == '__main__':
    main(sys.argv[1:])
