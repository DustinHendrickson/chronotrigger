"""layout.py: lines and pages for the dialogue window: four lines, as wide as the American version's widest.

A text comes as it was written: sentences, {page} where the player is to press the button first, ' / ' where a new line
has to begin, {wait 12} for a pause. What has its lines already (the American version's own) does not come here.
"""
import re

from . import markup
from .letters import RESTORED_NUMBERS

LINES = 4
EDGE, INDENT, RIGHT = 8, 20, 240        # where a line begins, one that is set in begins, and the last dot
ANSWER_LINE, ANSWER_PAGE = '\n', '{page}'        # what an answer stands behind: always set in, to be clear of the hand
HAND_ENDS = 32                          # the first dot behind the hand (field/choice_pointer.c)
NAME_DOTS = 55                          # room for a name the player gives: five of the widest letters
NAMES = {'Crono', 'crono', 'Marle', 'marle', 'Lucca', 'Robo', 'Frog', 'Ayla', 'Magus', 'Epoch', 'first', 'second',
         'third', 'who'}
OTHERS = {'item': 70, 'tech': 70, 'enemy': 70, '8': 21, '16': 35, '24': 49}
DASH_DOTS, WAVE_DOTS = 9, 8
PAGE = re.compile(r'\s*\{(page|on)(?: line)?\}\s*')
SENTENCE = re.compile(r'(?<=[.!?\N{HORIZONTAL ELLIPSIS}\N{EM DASH}\N{EIGHTH NOTE}\N{WHITE HEART SUIT}])'
                      r'(?P<close>[\N{RIGHT DOUBLE QUOTATION MARK})]?)\s+(?=[^a-z\s])')
CLOSES = '{wait 0}'
# A name, every word of it with a capital: "Magic is divided into 4 types:" is none.
SPEAKER = re.compile(r'(?:\{\w+\}|[A-Z][\w.\N{RIGHT SINGLE QUOTATION MARK}&-]*'
                     r'(?: (?:[A-Z\d][\w.\N{RIGHT SINGLE QUOTATION MARK}&-]*|&))*):')
BLANK = re.compile(r' (?![^{}]*\})')              # not the one inside {wait 12}


class DoesNotFit(ValueError):
    pass


class Layout:
    def __init__(self, widths):
        """`widths`: the dots of every letter of the restored font, by its number."""
        self.widths = widths

    def dots(self, text, name_dots=NAME_DOTS):
        wide = 0
        for code, letter in markup.tokens(text):
            if letter is not None:
                wide += self.widths[RESTORED_NUMBERS[letter]] if letter != '\n' else 0
            elif code in NAMES:
                wide += name_dots
            else:
                wide += OTHERS.get(code, 0)
        return wide

    def _wrapped(self, text, first, begin):
        """A run of words in lines; the first begins at `first`, the others at `begin`."""
        lines, line, room = [], '', RIGHT - first
        for word in BLANK.split(text):
            longer = line + ' ' + word if line else word
            if line and self.dots(longer) > room:
                lines.append(line)
                line, room = word, RIGHT - begin
            else:
                line = longer
            if self.dots(line) > room:
                raise DoesNotFit('too long for a line: ' + line)
        return lines + [line]

    def _page_lines(self, text, begin, first):
        lines = []
        for n, part in enumerate(re.split(r'\s+/\s+', text)):
            lead = part[:len(part) - len(part.lstrip())] if first and not n else ''
            wrapped = self._wrapped(part.strip(), (begin if n or not first else EDGE) + self.dots(lead), begin)
            lines += [lead + wrapped[0]] + wrapped[1:]
        return lines

    def _pages(self, text, begin, first):
        """One page of the text, or more where it is too long for one: then between two sentences. A page that would have
        a word or two alone takes the sentence before with it. `first`: its first line begins at the edge."""
        pages = []
        while True:
            if len(self._page_lines(text, begin, first)) <= LINES:
                return pages + [self._page_lines(text, begin, first)]
            ends = [found.start() for found in SENTENCE.finditer(text)
                    if len(self._page_lines(text[:found.end()].rstrip(' /'), begin, first)) <= LINES]
            if not ends:
                raise DoesNotFit('a sentence longer than a page: ' + text)
            rest = [text[at:].lstrip(' /') for at in ends]
            best = len(ends) - 1
            if len(self._page_lines(rest[best], begin, False)) == 1 and best:
                best -= 1
            end = SENTENCE.search(text, ends[best])
            pages.append(self._page_lines(text[:end.end()].rstrip(' /'), begin, first))
            text, first = text[end.end():].lstrip(' /'), False

    def laid_out(self, text, at_edge=False, choice=None, answers=(), waits=None):
        """The text with its lines and pages. `at_edge`: no line is set in. `choice`: the lines that the first and the
        last of the answers have to stand on. `waits`: a window that goes on by itself stands so long at the end of a
        page and of the text."""
        begin = EDGE if at_edge else INDENT
        line, page = ('{line}', '{page line}') if at_edge else ('\n', '{page}')
        closes = text.endswith(CLOSES)
        if closes:
            text = text[:-len(CLOSES)]
        parts = PAGE.split(text)
        out, breaks = [], []
        for n in range(0, len(parts), 2):
            part = parts[n].rstrip() if n == 0 else parts[n].strip()
            pages = self._pages(part, begin, n == 0 or bool(SPEAKER.match(part))) if part.strip() else [['']]
            for k, lines in enumerate(pages):
                out.append(lines)
                breaks.append(page if k + 1 < len(pages) or n + 1 >= len(parts) or parts[n + 1] == 'page'
                              else '{on line}' if at_edge else '{on}')
        if choice:
            out, breaks = self._with_answers(out, breaks, choice, answers, page)
        if closes:
            breaks = ['{on line}' if at_edge else '{on}'] * len(breaks)
            out = [lines if '{wait ' in lines[-1] else lines[:-1] + [lines[-1] + '{wait %d}' % (waits or 12)] for lines in out]
        breaks = [found.replace('}', ' line}') if ' line' not in found and SPEAKER.match(out[n + 1][0]) else found
                  for n, found in enumerate(breaks[:len(out) - 1])]     # who begins to speak is not set in
        pages = [line.join(lines) for lines in out]
        if choice:
            question, chosen = out[-1][:choice[0]], out[-1][choice[0]:]
            pages[-1] = ANSWER_LINE.join([line.join(question), *chosen] if question else chosen)
            if not question and len(out) > 1:
                breaks[len(out) - 2] = ANSWER_PAGE
        return ''.join(page + (breaks[n] if n + 1 < len(out) else '') for n, page in enumerate(pages)) \
            + (CLOSES if closes else '')

    @staticmethod
    def _with_answers(out, breaks, choice, answers, page):
        """The question's last lines stand over the answers, the others on pages before."""
        first, last = choice
        if last - first + 1 != len(answers):
            raise DoesNotFit('%d answers for the lines %d to %d' % (len(answers), first, last))
        question = out[-1]
        if len(question) > first:
            before = question[:len(question) - first] if first else question
            if not re.search(r'[.!?:,\N{HORIZONTAL ELLIPSIS}\N{EM DASH}]\W*$', before[-1]):
                raise DoesNotFit('the question is too long for the lines over its answers: ' + ' / '.join(question))
            out[-1:] = [before, question[len(question) - first:] if first else []]
            breaks[-1:] = [page, page]
        elif len(question) < first:
            out[-1] = question + [''] * (first - len(question))
        out[-1] = out[-1] + ['   ' + answer for answer in answers]
        return out, breaks
