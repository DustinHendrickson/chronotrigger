"""ds.py: the English texts of the DS version, from the player's own cartridge.

    ds = DsCartridge()
    ds.messages('cmes2')[18]        a text as characters: a new line is \\n, and what the game puts in is {Ayla}, {item}

The cartridge's files have names (NitroFS). An archive msg/big/<name>.msg begins with four words, then where each text
begins, counted from the archive's start. Four texts belong together: nothing, English, nothing, French. Only the
English one is ever read. A letter is a number written as in UTF-8, by how often it is used; the font msgcmn.fnt has
the table from a character to its number.
"""
import hashlib
import os
import struct

from ..cartridge import ROOT

FILE = 'Chrono Trigger (USA) (En,Fr).nds'
SHA1 = '11f9e8204e484eab42181b210c9f214584be75bf'
GAME = b'YQUE'
PATH = os.path.join(ROOT, 'references', FILE)

FILE_NAMES_AT = 0x40                    # in the head: the names' place and size, then the files' own
FOLDER, NAME_BYTES, NUMBER = 0x80, 0x7F, 0x0FFF
LANGUAGES, ENGLISH = 4, 1
ARCHIVE_HEAD, FONT_TABLE, FONT_COUNT = 16, 12, 8
NO_LETTER = 0xFFFF
FIRST_CHARACTER = 0x20

# Around the answers of a choice, for the touch screen; and what a line in the middle has before and behind it.
UNSEEN = set(range(0x18A, 0x194)) | {0x7A, 0x7F, 0x8D}
# A pause: its length between the two, as two hexadecimal digits; then a new page or the end, without the button.
PAUSE, PAUSE_ENDS, PAGE_TURNS, CLOSES = 0x195, 0x196, 0x197, 0x198

# What the numbers above the letters stand for. The rest are the touch screen's, the buttons' and the windows'.
CODES = {
    0x177: '{Crono}', 0x178: '{Marle}', 0x179: '{Lucca}', 0x17A: '{Robo}', 0x17B: '{Frog}', 0x17C: '{Ayla}',
    0x17D: '{Magus}', 0x17E: '{Epoch}', 0x17F: '{page}', 0x181: '{item}', 0x182: '{first}', 0x183: '{second}',
    0x184: '{third}', 0x188: '{crono}', 0x16F: '{number}', 0x180: '{notice}', 0x38: ' ', 0x72: 'x', 0x70: ' ', 0x56: '\N{EM DASH}', 0x62: '\N{EIGHTH NOTE}',
}


def there():
    return os.path.exists(PATH)


class DsCartridge:
    def __init__(self, path=PATH):
        with open(path, 'rb') as f:
            self.data = f.read()
        if hashlib.sha1(self.data).hexdigest() != SHA1 or self.data[12:16] != GAME:
            raise SystemExit('wrong dump: ' + path)
        names, _, self.places, _ = struct.unpack_from('<4I', self.data, FILE_NAMES_AT)
        self.files = {}
        self._folder(names, 0, '')
        self.characters = self._characters()

    def _folder(self, names, number, path):
        at, file, _ = struct.unpack_from('<IHH', self.data, names + number * 8)
        at += names
        while self.data[at]:
            size = self.data[at] & NAME_BYTES
            name = path + self.data[at + 1:at + 1 + size].decode('ascii')
            folder = self.data[at] & FOLDER
            at += 1 + size
            if folder:
                self._folder(names, struct.unpack_from('<H', self.data, at)[0] & NUMBER, name + '/')
                at += 2
            else:
                self.files[name] = file
                file += 1

    def file(self, name):
        start, end = struct.unpack_from('<II', self.data, self.places + self.files[name] * 8)
        return self.data[start:end]

    def _characters(self):
        font = self.file('msg/big/msgcmn.fnt')
        table = struct.unpack_from('<%dH' % struct.unpack_from('<H', font, FONT_COUNT)[0], font, FONT_TABLE)
        found = {}
        for character, number in enumerate(table[:0x7F]):
            if number != NO_LETTER and (character >= FIRST_CHARACTER or character in (0, 10)):
                found.setdefault(number, chr(character))
        return found

    def archives(self):
        return sorted(name[8:-4] for name in self.files if name.startswith('msg/big/') and name.endswith('.msg'))

    def _text(self, raw):
        out = []
        for letter in raw.decode('utf-8', 'surrogateescape'):
            number = ord(letter)
            if number in UNSEEN:
                continue
            if number == PAUSE_ENDS:
                at = len(out) - 1 - out[::-1].index(None)
                out[at:] = ['{wait %d}' % int(''.join(out[at + 1:]), 16)]
                continue
            if number in (PAUSE, PAGE_TURNS, CLOSES):
                out.append({PAUSE: None, PAGE_TURNS: '{on}', CLOSES: '{wait 0}'}[number])
                continue
            character = CODES.get(number) or self.characters.get(number) or '{ds:%x}' % number
            if character == '\0':
                break
            out.append(character)
        return ''.join(out)

    def messages(self, archive):
        """The English texts of an archive."""
        data = self.file('msg/big/%s.msg' % archive)
        first = struct.unpack_from('<I', data, ARCHIVE_HEAD)[0]
        starts = list(struct.unpack_from('<%dI' % ((first - ARCHIVE_HEAD) // 4), data, ARCHIVE_HEAD)) + [len(data)]
        return [self._text(data[starts[n]:starts[n + 1]]) for n in range(ENGLISH, len(starts) - 1, LANGUAGES)]
