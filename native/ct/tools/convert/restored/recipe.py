"""recipe.py: the restored script as a recipe for the setup of a release (native/ct/setup/convert/restored.c).

    python3 native/ct/tools/convert/restored/recipe.py GAME.DAT OUT.C       (the DS version's cartridge is in references)

A release makes game.dat on the player's own device, and has neither Python nor the texts. It has this: which bytes to take
from where in the player's own cartridges, and between them those that were written anew. GAME.DAT is one with the American
version's sections; the restored ones are made here. No five bytes in a row are written out that stand in what is taken from.
"""
import os
import struct
import sys

if __name__ == '__main__':
    sys.dont_write_bytecode = True
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))

from convert import pack as packing
from convert.restored import build, ds, letters, markup

PLAIN, TEXTS, WIDE = range(3)
WIDE_SECTIONS = {'pause_chapters'}
SHORTEST = 5                            # bytes that are taken; fewer are written out
STOPS, UNSEEN = 1, 2
NUMBERS = 0x400
DOT = letters.RESTORED_NUMBERS['.']
DOTS = letters.RESTORED_NUMBERS['\N{HORIZONTAL ELLIPSIS}']


# ---- what is taken from: restored.c makes the same ----

def spelled(text, words):
    out, at = bytearray(), 0
    while at < len(text):
        code = text[at]
        at += 1
        if markup.FIRST_WORD <= code < letters.FIRST_AMERICAN:
            out += words[code - markup.FIRST_WORD]
        elif code == markup.EXTRA and at < len(text) and text[at] >= markup.FIRST_EXTRA_WORD:
            out += words[text[at] - markup.FIRST_EXTRA_WORD + markup.WORDS_BEFORE]
            at += 1
        else:
            out.append(code)
    return out


def ds_letters(cartridge):
    """By a DS letter's number, what it is in the American font."""
    found = [0] * NUMBERS
    ours = {**letters.RESTORED_NUMBERS, "'": letters.RESTORED_NUMBERS['\N{RIGHT SINGLE QUOTATION MARK}'], '\n': markup.NEW_LINE,
            '\0': STOPS}
    ours.pop('~')
    ours.pop('#')
    for number, character in cartridge.characters.items():
        if number < NUMBERS:
            found[number] = ours.get(character, 0)
    for number, shown in ds.CODES.items():
        if shown[0] == '{':
            found[number] = markup.CODES.get(shown[1:-1], 0)
        else:
            found[number] = letters.RESTORED_NUMBERS[shown]
    for number in ds.UNSEEN:
        found[number] = UNSEEN
    return found


def ds_text(raw, found):
    out, at, dots = bytearray(), 0, 0
    while at < len(raw):
        number = raw[at]
        at += 1
        if 0xC0 <= number < 0xE0 and at < len(raw):
            number = (number & 0x1F) << 6 | raw[at] & 0x3F
            at += 1
        elif number >= 0x80:
            number = NUMBERS
        code = found[number] if number < NUMBERS else 0
        if code == STOPS:
            break
        if code == UNSEEN:
            continue
        dots = dots + 1 if code == DOT else 0
        if dots == 3:
            del out[-2:]
            code, dots = DOTS, 0
        out.append(code)
    return out + b'\0'


def ds_texts(cartridge):
    found, out = ds_letters(cartridge), bytearray()
    for name in (name for name in cartridge.files if name.startswith('msg/big/') and name.endswith('.msg')):
        data = cartridge.file(name)
        if len(data) < ds.ARCHIVE_HEAD + 4:
            continue
        first = struct.unpack_from('<I', data, ds.ARCHIVE_HEAD)[0]
        count = (first - ds.ARCHIVE_HEAD) // 4
        starts = list(struct.unpack_from('<%dI' % count, data, ds.ARCHIVE_HEAD)) + [len(data)]
        for n in range(ds.ENGLISH, count, ds.LANGUAGES):
            out += ds_text(data[starts[n]:starts[n + 1]], found)
    return out


def taken_from(english, names, kinds):
    words, out = english.blocks_of('text_common_words'), bytearray()
    for name in names:
        out += english.data(name)[::2] if kinds[name] == WIDE else english.data(name)
        if kinds[name] == TEXTS:
            for one in english.blocks_of(name):
                out += spelled(one, words)
    return out + ds_texts(ds.DsCartridge())


# ---- the steps ----

def number(n):
    out = bytearray()
    while n >= 0x80:
        out.append(n & 0x7F | 0x80)
        n >>= 7
    return bytes(out) + bytes([n])


class Finder:
    def __init__(self, data):
        self.data, self.places = bytes(data), {}
        for at in range(len(self.data) - SHORTEST + 1):
            self.places.setdefault(self.data[at:at + SHORTEST], []).append(at)

    def longest(self, wanted, at):
        best = 0, 0
        for place in self.places.get(wanted[at:at + SHORTEST], ()):
            if best[0] and self.data[place + best[0]:place + best[0] + 1] != wanted[at + best[0]:at + best[0] + 1]:
                continue
            n = SHORTEST
            while at + n < len(wanted) and place + n < len(self.data) and self.data[place + n] == wanted[at + n]:
                n += 1
            if n > best[0]:
                best = n, place
            if at + n == len(wanted):
                break
        return best


def steps(wanted, finder, own):
    out, at, first = bytearray(), 0, 0

    def written(end):
        if end > first:
            own.append(wanted[first:end])
            return number((end - first) * 2) + wanted[first:end]
        return b''

    while at < len(wanted):
        n, place = finder.longest(wanted, at)
        if n:
            out += written(at) + number(n * 2 + 1) + number(place)
            at += n
            first = at
        else:
            at += 1
    return out + written(at)


def recipe(english, restored):
    sections = [section for section in restored if not section[1].endswith('.starts')]
    starts = {section[1][:-len('.starts')]: section[4] for section in restored if section[1].endswith('.starts')}
    kinds = {name: TEXTS if name in starts else WIDE if name in WIDE_SECTIONS else PLAIN for _, name, *_ in sections}
    finder, own = Finder(taken_from(english, kinds, kinds)), []
    out = bytearray(struct.pack('<H', len(sections)))
    for _, name, element, _, data in sections:
        out += bytes([len(name)]) + name.encode() + struct.pack('<HB', element, kinds[name])
        if kinds[name] == TEXTS:
            at = struct.unpack('<%dI' % (len(starts[name]) // 4), starts[name])
            out += struct.pack('<H', len(at) - 1) + struct.pack('<%dH' % (len(at) - 1), *(b - a for a, b in zip(at, at[1:])))
        if kinds[name] == WIDE:
            numbers = struct.unpack('<%dH' % (len(data) // 2), data)
            if any(n >= 0xFF and n != 0xFFFF for n in numbers):
                raise ValueError(name + ' has other numbers')
            data = bytes(n & 0xFF for n in numbers)
        out += struct.pack('<I', len(data)) + steps(data, finder, own)
    return bytes(out), own


def main(source, path):
    sections = [section for section in packing.read(source) if section[0] != packing.RESTORED]
    english = packing.Pack()
    english.sections = [section[1:] for section in sections if section[0] in (packing.BOTH, packing.ENGLISH)]
    english.names = {section[0] for section in english.sections}
    data, own = recipe(english, list(packing.restored_beside(sections, build.build(english))))
    with open(path, 'w') as f:
        f.write('/* made by tools/convert/restored/recipe.py */\n#include "restored.h"\n\nconst u8 restored_recipe[] = {\n')
        for at in range(0, len(data), 32):
            f.write(','.join(map(str, data[at:at + 32])) + ',\n')
        f.write('};\nconst size_t restored_recipe_bytes = sizeof restored_recipe;\n')
    print('%s: %d bytes, of them %d written anew' % (path, len(data), sum(map(len, own))))
    return own


if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(*sys.argv[1:])
