#!/usr/bin/env python3
"""localization.py: the restored script beside the two original ones, in the game.dat that is there.

    python3 native/ct/tests/localization.py

It asks that the English and the Japanese sections are what the cartridges give, with the restored script there or not; that
the restored one stands only for English sections, in their form; that without it none of it is left in the file; that the
lines that were given word for word are so; and that the manifest is that of these decisions. How the texts come out in the
game's window is tests/languages.sh's.
"""
import concurrent.futures
import importlib
import json
import os
import re
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'tools'))

from convert import pack as packing  # noqa: E402
from convert.cartridge import Cartridge  # noqa: E402
from convert.restored import check, manifest  # noqa: E402

DATA = os.path.join(os.path.dirname(HERE), 'assets', 'game.dat')
SIDES = 'field_sides'                   # shared scenery without any text, and very slow to make
SLOW = {'world_map', 'scene_race', 'scene_flight'}      # these are made beside the others
WORD_FOR_WORD = ('Ayla like strong man. So Ayla like Crono!', 'You strong, too. Ayla like strong person.',
                 'Man, woman...both like!', 'Oh, dear...', "I...I don't...", "I mean, I'm not--!")


def parts():
    with open(os.path.join(os.path.dirname(HERE), 'src', 'data', 'parts.h')) as f:
        return re.findall(r'^(?:SOUND_)?PART\((\w+)\)$', f.read(), re.M)


def made(version, slow):
    """All sections of a version's cartridge but the scenery beside the places, in two halves."""
    rom, pack = Cartridge(version), packing.Pack()
    for part in parts():
        if part != SIDES and (part in SLOW) == slow:
            importlib.import_module('convert.' + part).build(rom, pack)
    return pack.sections, packing.SHARED, packing.SHARED_JAPANESE


def plain(text):
    """A text as it is read: names as they are by default, one blank for every break, three dots for the one letter."""
    for name in ('Crono', 'Marle', 'Lucca', 'Robo', 'Frog', 'Ayla', 'Magus'):
        text = text.replace('{%s}' % name, name).replace('{%s}' % name.lower(), name)
    for old, new in (('{page line}', ' '), ('{line}', ' '), ('{page}', ' '), ('\n', ' '), ('…', '...'), ('\N{EM DASH}', '--'), ('’', "'")):
        text = text.replace(old, new)
    return ' '.join(text.split())


def main():
    wrong = []

    def ask(what, so):
        print(('ok     ' if so else 'WRONG  ') + what)
        if not so:
            wrong.append(what)

    with concurrent.futures.ProcessPoolExecutor(3) as pool:
        cartridges = [[pool.submit(made, version, slow) for slow in (True, False)] for version in ('us', 'jp')]
        there = packing.read(DATA)
        originals = [section for section in there if section[0] != packing.RESTORED]
        restored = [section for section in there if section[0] == packing.RESTORED]
        checked = check.Checked()
        entries = json.loads(json.dumps(list(manifest.entries(checked))))
        packs = []
        for jobs in cartridges:
            pack = packing.Pack()
            for job in jobs:
                sections, shared, shared_japanese = job.result()
                pack.sections += sections
                pack.names |= {section[0] for section in sections}
                packing.SHARED.update(shared)
                packing.SHARED_JAPANESE.update(shared_japanese)
            packs.append(pack)

    by_name = {(language, name): rest for language, name, *rest in originals}
    expected = packing.merged(*packs)
    differ = [name for language, name, *rest in expected if by_name.get((language, name)) != rest]
    ask('%d English, Japanese and shared sections are as the cartridges have them %s' % (len(expected), differ[:5] or ''),
        not differ)
    forms = {name: rest[0] for language, name, *rest in originals if language != packing.JAPANESE}
    ask('%d restored sections stand for one in English, in its form' % len(restored),
        restored and all(forms.get(name) == element for _, name, element, _, _ in restored))
    with tempfile.TemporaryDirectory() as folder:
        path = os.path.join(folder, 'game.dat')
        packing.write_sections(path, originals)
        ask('without it the file has the originals and nothing restored', packing.read(path) == originals)
    texts = ' '.join(plain(shown or '') for number in range(len(checked.scripts.dialogue))
                     for shown, _ in (checked.result(number, n) for n in range(len(checked.scripts.dialogue[number]))))
    for line in WORD_FOR_WORD:
        ask('is said: ' + line, line in texts)
    ask('nothing wrong with any of %d texts' % len(entries), all(one['checked'] == 'yes' for one in entries))
    with open(manifest.PATH, encoding='utf-8') as f:
        ask('the manifest is that of these decisions', json.load(f) == entries)
    sys.exit(1 if wrong else 0)


if __name__ == '__main__':
    main()
