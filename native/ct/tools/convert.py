#!/usr/bin/env python3
"""convert.py: makes assets/game.dat, the game's data in both languages, from the player's own two cartridges.

    python3 native/ct/tools/convert.py      (from the repository's root)
    python3 native/ct/tools/convert.py --english-only       (from the American cartridge alone: build with CT_ENGLISH_ONLY)

Each part's tables are described in convert/<part>.py by a function
build(rom, pack): it reads the cartridge through `rom` (convert/cartridge.py)
and adds sections to `pack` (convert/pack.py). The cartridge's places are
written there and nowhere else. Data the game would unpack is unpacked here.
The parts are those of src/data/parts.h.

With the disc of the PlayStation version its movies are put beside game.dat
(convert/movies.py). With the cartridge of the DS version the restored script is
in it as a third language (convert/restored, docs/ct/native/RESTORED.md).
"""
import concurrent.futures
import importlib
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

from convert import movies
from convert.cartridge import Cartridge
from convert.pack import SHARED, SHARED_JAPANESE, Pack, write
from convert.restored import build as restored
from convert.restored import ds

ALONE = 'field_sides'


def parts():
    with open(os.path.join(os.path.dirname(HERE), 'src', 'data', 'parts.h')) as f:
        return re.findall(r'^(?:SOUND_)?PART\((\w+)\)$', f.read(), re.M)


def convert(version, of):
    """The sections of some parts, by part, and what they say that the versions share."""
    rom, pack, made = Cartridge(version), Pack(), {}
    for part in of:
        before = len(pack.sections)
        importlib.import_module('convert.' + part).build(rom, pack)
        made[part] = len(pack.sections) - before
    sections = iter(pack.sections)
    return {part: [next(sections) for _ in range(count)] for part, count in made.items()}, SHARED, SHARED_JAPANESE


def both_versions():
    """The scenery beside the places takes longest and needs no other part, nor another it: it is made meanwhile."""
    names = parts()
    rest = [part for part in names if part != ALONE]
    with concurrent.futures.ProcessPoolExecutor(3) as pool:
        jobs = [(version, pool.submit(convert, version, of)) for version, of in
                (('us', [ALONE]), ('us', rest), ('jp', names))]
        made = {'us': {}, 'jp': {}}
        for version, job in jobs:
            sections, shared, shared_japanese = job.result()
            made[version].update(sections)
            SHARED.update(shared)
            SHARED_JAPANESE.update(shared_japanese)
    packs = []
    for version in ('us', 'jp'):
        pack = Pack()
        pack.sections = [section for part in names for section in made[version][part]]
        pack.names = {section[0] for section in pack.sections}
        packs.append(pack)
    return packs


KANA_GLYPHS = 768       # src/data/pause_tables.h


def english_only():
    """The American version alone. What the game opens of the Japanese one whichever language is shown has something of
    the right size in its place, which is never seen: a build with CT_ENGLISH_ONLY has no Japanese to change to."""
    names = parts()
    rest = [part for part in names if part != ALONE]
    made = {}
    with concurrent.futures.ProcessPoolExecutor(2) as pool:
        for job in [pool.submit(convert, 'us', of) for of in ([ALONE], rest)]:
            sections, shared, _ = job.result()
            made.update(sections)
            SHARED.update(shared)
    english, stand_in = Pack(), Pack()
    english.sections = [section for part in names for section in made[part]]
    english.names = {section[0] for section in english.sections}
    element, _ = english.shape('text_glyphs')
    stand_in.raw('text_glyphs', english.data('text_glyphs').ljust(KANA_GLYPHS * element, b'\0'), element)
    element, _ = english.shape('pause_letters_latin')
    stand_in.raw('pause_letters_kana', english.data('pause_letters_latin'), element)
    return english, stand_in


def main(argv):
    alone = argv == ['--english-only']
    if argv and not alone:
        sys.exit(__doc__)
    out = os.path.join(os.path.dirname(HERE), 'assets', 'game.dat')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    english, other = english_only() if alone else both_versions()
    script = restored.build(english) if ds.there() else None
    sections = write(out, english, other, script)
    print('%s: %d sections, %d bytes' % (out, sections, os.path.getsize(out)))
    print('with the restored script' if script else 'without the restored script: %s is not there' % ds.PATH)
    if movies.take(os.path.dirname(out)):
        print('with the movies')


if __name__ == '__main__':
    main(sys.argv[1:])
