"""markup.py: a text of the text program (world/text.h) written so that it can be read, and back again.

    {Crono} {Marle} {Lucca} {Robo} {Frog} {Ayla} {Magus} {Epoch}    the names the player gave
    {crono}         the first as a friend says it       {marle}     the name Marle gives herself at first
    {first} {second} {third}                            whoever stands there in the party
    {item} {who} {8} {16} {24} {tech} {enemy}           what the game puts in, one after the other
    {wait 12}       stands still for a while; {wait 0} until the window closes
    {stop}          code 4: a stop on the same line
    \\n              a new line, set in; {line} one that begins at the edge
    {button}        the button, then a new line set in; {button line} at the edge
    {page}          the button, then a new page set in; {page line} at the edge
    {on}            a new page without the button; {on line} at the edge
"""
import re

from .letters import AMERICAN_LETTERS, JAPANESE_LETTERS, RESTORED_NUMBERS

NAMES = {
    4: 'stop', 5: 'line', 7: 'button line', 8: 'button', 9: 'on line', 10: 'on', 11: 'page line', 12: 'page',
    13: '8', 14: '16', 15: '24', 17: 'who', 19: 'Crono', 20: 'Marle', 21: 'Lucca', 22: 'Robo', 23: 'Frog', 24: 'Ayla',
    25: 'Magus', 26: 'crono', 27: 'first', 28: 'second', 29: 'third', 30: 'marle', 31: 'item', 32: 'Epoch',
}
CODES = {name: code for code, name in NAMES.items()}
END, PAUSE, NEW_LINE, EXTRA, FIRST_WORD = 0, 3, 6, 18, 33
EXTRAS = {0: 'tech', 1: 'enemy'}
FIRST_EXTRA_WORD, WORDS_BEFORE = 8, 31
PLAIN = {'"': None, "'": '\N{RIGHT SINGLE QUOTATION MARK}'}


def readable(text, words, japanese):
    """A text of a cartridge as characters. `words`: the cartridge's common words."""
    letters, first = (JAPANESE_LETTERS, 0x40) if japanese else (AMERICAN_LETTERS, 0xA0)
    out, at = [], 0
    while at < len(text):
        code = text[at]
        at += 1
        if code >= first:
            out.append(letters.get(code, '{?%x}' % code))
        elif code >= FIRST_WORD:
            out.append(readable(words[code - FIRST_WORD], words, japanese))
        elif code in (1, 2):
            out.append(letters.get(code << 8 | text[at], '{?%x}' % (code << 8 | text[at])))
            at += 1
        elif code == END:
            break
        elif code == PAUSE:
            out.append('{wait %d}' % text[at])
            at += 1
        elif code == NEW_LINE:
            out.append('\n')
        elif code == EXTRA:
            extra = text[at]
            at += 1
            if extra >= FIRST_EXTRA_WORD:
                out.append(readable(words[extra - FIRST_EXTRA_WORD + WORDS_BEFORE], words, japanese))
            else:
                out.append('{%s}' % EXTRAS[extra])
        else:
            out.append('{%s}' % NAMES[code] if code in NAMES else '{?%x}' % code)
    return ''.join(out)


def plain_signs(text):
    """The quotation marks and dots of a keyboard as the font has them."""
    text = text.replace('...', '\N{HORIZONTAL ELLIPSIS}').replace("'", '\N{RIGHT SINGLE QUOTATION MARK}')
    text = text.replace('--', '\N{EM DASH}')
    out, inside = [], False
    for letter in text:
        if letter == '"':
            letter = '\N{RIGHT DOUBLE QUOTATION MARK}' if inside else '\N{LEFT DOUBLE QUOTATION MARK}'
            inside = not inside
        out.append(letter)
    return ''.join(out)


TOKEN = re.compile(r'\{([^{}]*)\}|(.)', re.S)


def tokens(text):
    """(what is in braces, None) and (None, a letter), one after the other."""
    return [(code or None, letter or None) for code, letter in TOKEN.findall(text)]


def encoded(text):
    """The bytes of a readable text for the English text program, with its end code, and without common words."""
    out = bytearray()
    for code, letter in tokens(text):
        if letter == '\n':
            out.append(NEW_LINE)
        elif letter is not None:
            if letter not in RESTORED_NUMBERS:
                raise ValueError('no letter for %r in %r' % (letter, text))
            out.append(RESTORED_NUMBERS[letter])
        elif code.startswith('wait '):
            out += bytes([PAUSE, int(code[5:])])
        elif code in EXTRAS.values():
            out += bytes([EXTRA, next(n for n, name in EXTRAS.items() if name == code)])
        elif code in CODES:
            out.append(CODES[code])
        else:
            raise ValueError('no code {%s} in %r' % (code, text))
    out.append(END)
    return bytes(out)
