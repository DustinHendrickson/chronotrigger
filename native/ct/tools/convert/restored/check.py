"""check.py: everything about the restored script that can be checked without playing (tools/localization.py check)."""
import re

from .. import text
from . import decisions, markup, touch
from .lists import Lists, TABLES
from .dialogue import Dialogue
from .layout import EDGE, HAND_ENDS, INDENT, LINES, DASH_DOTS, WAVE_DOTS
from .letters import DASH, WAVE
from .sources import CLOSES, Scripts

INSERTS = re.compile(r'\{(8|16|24|who|tech|enemy|item)\}')
WAITS = re.compile(r'\{wait [1-9]\d*\}')
PAGES = re.compile(r'\{(?:page|page line|on|on line)\}')
ENDS = re.compile(r'\n|\{(?:line|button|button line)\}')
WINDOW = 241                            # behind the last dot of the American version's own lines
WIDEST_NAME = 55                        # five of the widest letters
# What only the DS version's own additions have, and its names for what has been called otherwise since 1995.
STRANGERS = re.compile(r"Fiendlord|[Ff]iends?\b|Dimensional Vortex|Lost Sanctum|Dream Devourer|Time's Eclipse|Masa and Mune's|"
                       r"\b(?:Hi|Mid)-(?:Potion|Ether)|Megalixir|Capsule|Touch Screen|stylus|Kaeru|Grandleon|Silbird")


def widths(scripts):
    found = text.widths(scripts.american, 256)
    found[DASH], found[WAVE] = DASH_DOTS, WAVE_DOTS
    return found


def wrong_with(shown, one, layout):
    """What is wrong with a text of the dialogue."""
    if markup.readable(markup.encoded(shown), (), False).replace('{?f4}', '\N{EM DASH}').replace('{?f5}', '~') != shown:
        yield 'does not come back from its bytes'
    if INSERTS.findall(shown) != INSERTS.findall(one.american):
        yield 'puts in %s and not %s' % (INSERTS.findall(shown), INSERTS.findall(one.american))
    if shown.endswith(CLOSES) != one.american.endswith(CLOSES):
        yield 'the window closes by itself in only one of the two'
    if WAITS.search(one.american) and not WAITS.search(shown):
        yield 'has no pause any more'
    for name in STRANGERS.findall(shown.replace('\N{RIGHT SINGLE QUOTATION MARK}', "'")):
        if name not in one.american:
            yield 'has a name of the DS version: ' + name
    begins = [''] + [found[0] for found in PAGES.finditer(shown)]
    pages = PAGES.split(shown)
    for page, begin in zip(pages, begins):
        breaks = [begin] + [found[0] for found in ENDS.finditer(page)]
        lines = ENDS.split(page)
        if len(lines) > LINES:
            yield '%d lines on a page' % len(lines)
        for line, begin in zip(lines, breaks):
            wide = (EDGE if not begin or 'line' in begin else INDENT) + layout.dots(line, WIDEST_NAME)
            if wide > WINDOW and shown != one.american:
                yield 'may be too wide with a long name (%d): %s' % (wide, line)
        if not page.strip() and len(pages) > 1:
            yield 'an empty page'
    if one.choice and shown != one.american:
        first, last = one.choice
        lines = ENDS.split(pages[-1])
        if len(lines) != last + 1 or not all(line.strip() for line in lines[first:]):
            yield 'its answers are not on the lines %d to %d' % one.choice
        breaks = [begins[-1]] + [found[0] for found in ENDS.finditer(pages[-1])]
        for line, begin in list(zip(lines, breaks))[first:]:
            blanks = line[:len(line) - len(line.lstrip())]
            if (EDGE if not begin or 'line' in begin else INDENT) + layout.dots(blanks) < HAND_ENDS:
                yield 'the hand stands on the answer: ' + line.strip()


class Decided(dict):
    """The decisions of each list, read when it is asked for."""
    def __missing__(self, number):
        self[number] = decisions.read('%02d' % number)
        return self[number]


class Checked:
    """The whole dialogue as it comes out."""
    def __init__(self, scripts=None):
        self.scripts = scripts or Scripts()
        self.widths = widths(self.scripts)
        self.dialogue = Dialogue(self.scripts, self.widths)
        self.lists = Lists(self.scripts, self.dialogue.layout)
        self.decided = Decided()

    def result(self, number, n):
        """(the text or None, what is wrong with it)"""
        one = self.scripts.dialogue[number][n]
        decision = self.decided[number].get(n)
        if decision is None:
            return None, ['nothing is decided']
        try:
            shown = self.dialogue.text(one, decision)
            return shown, list(wrong_with(shown, one, self.dialogue.layout))
        except (ValueError, KeyError) as wrong:
            return None, ['%s' % wrong]


def same_as_before(texts, n):
    """An earlier text that is the same in all three."""
    return next((k for k in range(n) if texts[k][:3] == texts[n][:3] and texts[k].choice == texts[n].choice), None)


def run(numbers=()):
    checked = Checked()
    bad = 0
    for number, texts in enumerate(checked.scripts.dialogue):
        if numbers and number not in numbers:
            continue
        for n in range(len(texts)):
            for wrong in checked.result(number, n)[1]:
                bad += 1
                print('%d.%d: %s' % (number, n, wrong))
        for n in checked.decided[number]:
            if n >= len(texts):
                bad += 1
                print('%d.%d: no such text' % (number, n))
    for table in TABLES if not numbers else ():
        for n in range(table.count):
            for wrong in checked.lists.wrong_with(table, n):
                bad += 1
                print('%s.%d: %s' % (table.name, n, wrong))
        for n in checked.lists.decided[table.name]:
            if n >= table.count:
                bad += 1
                print('%s.%d: no such text' % (table.name, n))
    for wrong in touch.wrong_with(checked) if not numbers else ():
        bad += 1
        print(wrong)
    print('%d wrong' % bad)
    return bad != 0


def show(number, first=0, last=None):
    checked = Checked()
    texts = checked.scripts.dialogue[number]
    for n in range(first, min(len(texts), (last or first) + 1)):
        shown, wrong = checked.result(number, n)
        print('@%d %s%s' % (n, checked.decided[number][n].source if n in checked.decided[number] else '?',
                            ' WRONG: ' + '; '.join(wrong) if wrong else ''))
        print(shown)
