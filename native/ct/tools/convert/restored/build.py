"""build.py: the sections of game.dat that are the restored script's own (pack.RESTORED).

    sections = build(english)       english: the American version's sections (pack.Pack)

Only what is not the American version's is there; for everything else the game takes that one's, or what is for all.

    renew(path)                     the same in a game.dat that is there, whose other sections stay as they are
"""
from ..pack import BOTH, ENGLISH, RESTORED, Pack, read, write_sections
from . import lists, markup, pictures
from .check import Checked
from .letters import DASH, WAVE

GLYPH_DOTS = 144
SIGN_FIRST, SIGN_TILES, TILE_DOTS = 0x100, 12, 64       # "Lightning" among menu_loaded_tiles


def dialogue(pack, english, checked):
    for number, texts in enumerate(checked.scripts.dialogue):
        name = 'dialogue_texts_%02d' % number
        blocks = english.blocks_of(name)
        if len(blocks) != len(texts):
            raise ValueError('%s: %d texts and %d decisions' % (name, len(blocks), len(texts)))
        for n, one in enumerate(texts):
            shown, wrong = checked.result(number, n)
            if wrong:
                raise ValueError('%d.%d: %s' % (number, n, '; '.join(wrong)))
            if shown != one.american:
                blocks[n] = markup.encoded(shown)
        pack.blocks(name, blocks)


def letters(pack, english, widths):
    dots = bytearray(english.data('text_glyphs'))
    for number, drawing in ((DASH, pictures.DASH), (WAVE, pictures.WAVE)):
        if any(dots[number * GLYPH_DOTS:(number + 1) * GLYPH_DOTS]):
            raise ValueError('the font has a letter %02X already' % number)
        dots[number * GLYPH_DOTS:(number + 1) * GLYPH_DOTS] = pictures.glyph(drawing)
    pack.raw('text_glyphs', dots, GLYPH_DOTS)
    pack.numbers('text_glyph_widths', 'u8', widths)


def signs(pack, english):
    tiles = bytearray(english.data('menu_loaded_tiles'))
    at, size = SIGN_FIRST * TILE_DOTS, SIGN_TILES * TILE_DOTS
    tiles[at:at + size] = pictures.heaven(bytes(tiles[at:at + size]))
    pack.raw('menu_loaded_tiles', tiles, TILE_DOTS)


def build(english, checked=None):
    checked = checked or Checked()
    pack = Pack()
    dialogue(pack, english, checked)
    lists.add_to(pack, checked.lists, english)
    letters(pack, english, checked.widths)
    signs(pack, english)
    return pack


def renew(path):
    sections = [section for section in read(path) if section[0] != RESTORED]
    english = Pack()
    for language, *section in sections:
        if language in (BOTH, ENGLISH):
            english.sections.append(tuple(section))
            english.names.add(section[0])
    return write_sections(path, sections, build(english))
