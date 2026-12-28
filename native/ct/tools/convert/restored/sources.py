"""sources.py: the three scripts side by side.

    scripts = Scripts()
    scripts.dialogue[1][18]         a Text: .japanese, .american, .ds, .places, .choice

The SNES versions' lists of texts have the same texts in the same order, and the DS version has an archive for each
list, again with the same texts in the same order: a text is found in all three by its list and its number.
"""
import struct
from collections import namedtuple

from .. import field_scripts, text
from ..cartridge import Cartridge
from . import markup
from .ds import DsCartridge

# choice: the lines of the window that the first and the last answer stand on, or None; places: whose scripts show it
Text = namedtuple('Text', 'japanese american ds places choice', defaults=((), None))

# The archives of the DS version, by the numbers of the lists (field_scripts.TEXT_LISTS).
ARCHIVES = ('msg04', 'cmes2', 'mesi0', 'mess0', 'mesk3', 'mesk2', 'cmes0', 'cmes1', 'cmes4', 'mest0', 'mest1', 'mest2',
            'mest3', 'mest4', 'mest5', 'kmes0', 'kmes1', 'kmes2', 'msg01', 'msg03', 'mesk0', 'mesk1', 'mesk4', 'msg02',
            'cmes3', 'cmes5')
SAY, ASK = (0xBB, 0xC1, 0xC2), (0xC0, 0xC3, 0xC4)
CLOSES = '{wait 0}'


def ended(one):
    """A window that closes by itself ends its text there; what is behind belongs to the next one."""
    before, closes, _ = one.partition(CLOSES)
    return before + closes


class Scripts:
    def __init__(self):
        self.american, self.japanese, self.ds = Cartridge('us'), Cartridge('jp'), DsCartridge()
        self.american_words = text.common_words(self.american)
        self.japanese_words = text.common_words(self.japanese)
        self.places, self.choices = self._uses()
        self.dialogue = []
        for number, (american, japanese, count) in enumerate(field_scripts.TEXT_LISTS):
            ours, theirs = self.lists(american, japanese, count)
            ds = self.ds.messages(ARCHIVES[number])
            self.dialogue.append([
                Text(theirs[n], ours[n], ds[n], tuple(sorted(self.places.get((number, n), ()))),
                     self.choices.get((number, n)))
                for n in range(count)])

    def lists(self, american, japanese, count, japanese_count=None):
        """The same list of both cartridges as characters."""
        ours = [ended(markup.readable(one, self.american_words, False))
                for one in text.texts(self.american, american, count)]
        theirs = [ended(markup.readable(one, self.japanese_words, True))
                  for one in text.texts(self.japanese, japanese, japanese_count or count)]
        return ours, theirs

    def _uses(self):
        """Which places show a text, and on which lines the answers stand. By (list, number)."""
        rom, places, choices = self.american, {}, {}
        lists = {one[0]: number for number, one in enumerate(field_scripts.TEXT_LISTS)}
        scripts = rom.u24(0xFCF9F0, field_scripts.SCRIPTS)
        for place in range(field_scripts.FIRST_WORLD):
            number = struct.unpack_from('<H', rom.bytes(0xF60000 + place * 14, 14), 8)[0]
            if 231 <= number <= 235 or 320 <= number <= 322:
                continue
            block = rom.unpack(scripts[number])
            script = block[1:]
            commands = field_scripts.commands_of(script, block[0])
            named = {lists[int.from_bytes(script[at + 1:at + 4], 'little')]
                     for at in commands if script[at] == field_scripts.SET_TEXT}
            for at in commands:
                if script[at] not in SAY + ASK:
                    continue
                for one in named:
                    places.setdefault((one, script[at + 1]), set()).add(place)
                    if script[at] in ASK:
                        lines = script[at + 2]
                        choices[one, script[at + 1]] = lines >> 2 & 3, lines & 3
        return places, choices
