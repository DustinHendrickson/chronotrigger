"""lists.py: the texts beside the dialogue: names, what things do, what is said in battle, chapters and places.

A table has a file of its own in native/ct/localization with the texts that are not the American version's; the head of
the file says so for the others. What a line of it means is said in decisions.py.
"""
import re
import struct
from collections import namedtuple

from .. import world_map
from . import decisions, markup, terms
from .letters import AMERICAN_LETTERS, JAPANESE_LETTERS, RESTORED_NUMBERS

# A name ends at the first common blank, in a text and in the menus. The one between its words is another sign, as in the
# American names themselves: no font has anything there, and it is as wide as the common one.
NAME_END, NAME_BLANK = 0xEF, 0xFF
PICTURE = 0x2F                          # the sign before the names of some techniques
ROW, PICTURED = 11, 10                  # the letters of a name; of one that has a picture before it
CHAPTERS_WIDE, BLANK = 125, ' '
RUN_TOGETHER = re.compile(r'[a-z.][A-Z]')
STORY_LETTERS, NO_STORY_LETTER = 24, 0xFFFF

# sections: those of game.dat that hold it; widest: dots of a line, or letters of a name; kind: how it is kept
Table = namedtuple('Table', 'name sections kind widest count archive')
NAMES, TEXTS, PLACES = 'names', 'texts', 'places'
TABLES = (
    Table('item_names', ('item_names',), NAMES, PICTURED, 242, None),
    Table('technique_names', ('technique_names',), NAMES, ROW, 117, 'tech'),
    Table('enemy_names', ('enemy_names',), NAMES, ROW, 251, 'monster'),
    Table('item_helps', ('menu_item_help',), TEXTS, 212, 242, None),
    Table('technique_helps', ('technique_helps', 'menu_technique_help'), TEXTS, 218, 121, 'tec_mes'),
    Table('enemy_speeches', ('enemy_speeches',), TEXTS, 233, 227, 'mon_tec'),
    Table('battle_messages', ('battle_messages',), TEXTS, 233, 14, None),
    Table('setting_helps', ('menu_setting_help',), TEXTS, 212, 50, None),
    Table('notices', ('menu_notices',), TEXTS, 212, 7, None),
    Table('era_names', ('menu_era_names',), TEXTS, 120, 8, None),
    Table('chest_texts', ('chest_texts',), TEXTS, 233, 3, None),
    Table('chapter_names', ('menu_chapter_names',), TEXTS, 120, 26, 'ev_title'),
    Table('place_names', ('world_place_names',), PLACES, 96, 112, 'w_map'),
)
LISTS = {                               # where each version has its lists of texts, and how many the Japanese one has
    'item_helps': (0xCC2EB1, 0xCC2E3F, 242), 'technique_helps': (0xCC3A09, 0xCC3800, 121),
    'enemy_speeches': (0xCCCBC9, 0xCCD000, 227), 'battle_messages': (0xCEEF11, 0xCEEF11, 14),
    'setting_helps': (0xFFD3FE, 0xFFD0CD, 50), 'notices': (0xFFCF3B, 0xFFCD95, 4), 'era_names': (0xFFD396, 0xFFD090, 8),
    'chest_texts': (0xDEFF00, 0xF6AC10, 3), 'chapter_names': (0xFFD03E, 0xFFCE34, 26),
}
ROWS = {                                # where each version has its lists of names, and how long one is
    'item_names': (0xCC0B5E, 11, 0xCC0B5E, 9), 'technique_names': (0xCC15C4, 11, 0xCC13E0, 8),
    'enemy_names': (0xCC6500, 11, 0xCC6700, 8),
}
One = namedtuple('One', 'japanese american ds pictured', defaults=(False,))


def _name(row, letters):
    return ''.join(' ' if letter in (NAME_END, NAME_BLANK) else letters.get(letter, '') for letter in row).strip()


def originals(scripts, table):
    """A table's texts in the three versions."""
    us, jp = scripts.american, scripts.japanese
    if table.kind == NAMES:
        ours, long, theirs, short = ROWS[table.name]
        american = [_name(us.bytes(ours + n * long, long), AMERICAN_LETTERS) for n in range(table.count)]
        japanese = [_name(jp.bytes(theirs + n * short, short), JAPANESE_LETTERS) for n in range(table.count)]
    elif table.kind == PLACES:
        american, japanese = ([
            markup.readable(world_map.place_name(rom, 0xC60000 | at), words, rom is jp).replace('{on line}', '')
            for at in rom.u16(world_map.NAMES, table.count)]
            for rom, words in ((us, scripts.american_words), (jp, scripts.japanese_words)))
    else:
        american, japanese = scripts.lists(*LISTS[table.name][:2], table.count, LISTS[table.name][2])
        japanese += [''] * (table.count - len(japanese))
    if table.name == 'item_names':
        ds = [''] * table.count
        own = scripts.ds.messages('item')
        for theirs, ours, count in terms.ITEM_RUNS:
            for n in range(count):
                if theirs + n < len(own) and ours + n < table.count:
                    ds[ours + n] = own[theirs + n]
    else:
        ds = scripts.ds.messages(table.archive) if table.archive else []
    pictured = table.name == 'technique_names'
    return [One(japanese[n], american[n], terms.MARKS.sub('', ds[n]) if n < len(ds) else '',
                pictured and us.bytes(ROWS[table.name][0] + n * ROW, 1)[0] == PICTURE) for n in range(table.count)]


class Lists:
    def __init__(self, scripts, layout):
        self.scripts, self.layout = scripts, layout
        self.originals = {table.name: originals(scripts, table) for table in TABLES}
        self.decided = {table.name: decisions.read(table.name) for table in TABLES}

    def text(self, table, n):
        """The restored text, readable."""
        one, decision = self.originals[table.name][n], self.decided[table.name].get(n)
        if decision is None or decision.source == decisions.AMERICAN:
            return one.american
        if decision.source == decisions.NEW:
            raw = decision.text
        else:
            raw = one.american if (decision.base or decision.source) == decisions.AMERICAN else one.ds
            for old, new in decision.edits:
                if old not in raw:
                    raise ValueError('%r is not in %r' % (old, raw))
                raw = raw.replace(old, new, 1)
        raw = markup.plain_signs(raw)
        if table.name == 'chapter_names':       # it stands in the middle by the blanks before it
            blank = self.layout.dots(BLANK)
            raw = BLANK * max(0, round((CHAPTERS_WIDE - self.layout.dots(raw)) / 2 / blank)) + raw
        return raw

    def wrong_with(self, table, n):
        try:
            shown = self.text(table, n)
            markup.encoded(shown)
        except (ValueError, KeyError) as wrong:
            yield '%s' % wrong
            return
        if shown == self.originals[table.name][n].american:
            return
        if not shown.strip():
            yield 'is empty'
        if table.kind == NAMES:
            widest = table.widest - self.originals[table.name][n].pictured
            if len(shown) < widest and RUN_TOGETHER.search(shown):
                yield 'there is room for a blank between its words: ' + shown
            if len(shown) > widest:
                yield '%d letters, and there is room for %d: %s' % (len(shown), widest, shown)
        elif self.layout.dots(shown, 45) > table.widest:
            yield '%d dots, and there is room for %d: %s' % (self.layout.dots(shown, 45), table.widest, shown)


def _row(name, before, pictured):
    """A name in its row, behind the picture it had."""
    lead = before[:1] if pictured or before[0] == PICTURE else b''
    letters = lead + bytes(NAME_BLANK if letter == ' ' else RESTORED_NUMBERS[letter] for letter in name)
    return letters + bytes([NAME_END]) * (len(before) - len(letters))


def _stops_early(row):
    """Two of the American names have the common blank inside them, and a text says only what is before it."""
    return NAME_END in row.rstrip(bytes([NAME_END, NAME_BLANK]))


def add_to(pack, lists, english):
    """The sections of these tables that are not the American version's."""
    for table in TABLES:
        changed = {n: lists.text(table, n) for n in lists.decided[table.name]
                   if lists.text(table, n) != lists.originals[table.name][n].american}
        for section in table.sections if changed else ():
            if table.kind == NAMES:
                size, count = english.shape(section)
                data = bytearray(english.data(section))
                if table.name != 'enemy_names':         # of those a text says all the letters
                    changed.update({n: lists.text(table, n) for n in range(table.count)
                                    if _stops_early(bytes(data[n * size + 1:n * size + size]))})
                for n, name in changed.items():
                    data[n * size:n * size + size] = _row(name, bytes(data[n * size:n * size + size]),
                                                            table.name == 'item_names')
                pack.raw(section, data, size)
            else:
                blocks = english.blocks_of(section)
                for n, shown in changed.items():
                    blocks[n] = markup.encoded(shown)
                pack.blocks(section, blocks)
        if table.name == 'chapter_names' and changed:
            _story_names(pack, english, 'pause_chapters', changed)


def _story_names(pack, english, section, changed):
    """The pause screen has the chapters as numbers of letters, all as long as each other."""
    size, _ = english.shape(section)
    data = bytearray(english.data(section))
    for n, shown in changed.items():
        letters = [RESTORED_NUMBERS[letter] for letter in shown]
        letters += [NO_STORY_LETTER] * (STORY_LETTERS - len(letters))
        data[n * size:n * size + size] = struct.pack('<%dH' % STORY_LETTERS, *letters)
    pack.raw(section, data, size)
