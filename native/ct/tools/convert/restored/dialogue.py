"""dialogue.py: the restored text for each text of the dialogue, from its three sources and what was decided."""
import re

from . import decisions, markup, terms
from .layout import DoesNotFit, EDGE, Layout, RIGHT, SPEAKER
from .sources import CLOSES

SOFT = re.compile(r'(?<![.!?:\N{HORIZONTAL ELLIPSIS}\N{EM DASH}\N{EIGHTH NOTE}*)\N{RIGHT DOUBLE QUOTATION MARK}])\n')
ANSWER = re.compile(r'\n|\{(?:line|page|page line)\}')
WAIT = re.compile(r'\{wait ([1-9]\d*)\}')
QUOTES = '\N{LEFT DOUBLE QUOTATION MARK}\N{RIGHT DOUBLE QUOTATION MARK}'
MIDDLE = '{middle} '
LEAD = re.compile(r'^ {2,4}(?=\S)')


def flowing(text):
    """An official text without the lines it was broken into: those that end a sentence stay."""
    text = re.sub(r'\s*\{(page|on)(?: line)?\}\s*', r'{\1}', text)
    text = re.sub(r'\s*\{line\}\s*', '\n', text)
    text = SOFT.sub(' ', re.sub(r' *\n *', '\n', text.strip()))
    return text.replace('\n', ' / ')


class Dialogue:
    def __init__(self, scripts, widths):
        self.scripts, self.layout = scripts, Layout(widths)
        self.names = terms.table(scripts.american, scripts.ds)
        self.pattern = terms.pattern_of(self.names)

    def ds(self, one):
        return terms.established(one.ds, one.american, self.names, self.pattern)

    def _answers(self, text, one):
        """The question, and its answers."""
        if ' * ' in text:
            question, *answers = text.split(' * ')
            return question.strip(), [answer.strip() for answer in answers]
        count = one.choice[1] - one.choice[0] + 1
        breaks = list(ANSWER.finditer(text))[-count:]
        ends = [found.start() for found in breaks[1:]] + [len(text)]
        question = text[:breaks[0].end() if 'page' in breaks[0][0] else breaks[0].start()]
        return question, [text[found.end():end].strip() for found, end in zip(breaks, ends)]

    @staticmethod
    def _changed(raw, old, new):
        """The first `old` in it is `new`, wherever lines begin in the one."""
        wanted = r'(?: / | )'.join(re.escape(word) for word in old.split(' '))
        found = re.search(re.sub('[%s]' % QUOTES, '[%s]' % QUOTES, wanted), raw)
        if not found:
            raise ValueError('%r is not in %r' % (old, raw))
        return raw[:found.start()] + new + raw[found.end():]

    def text(self, one, decision):
        """The restored text, readable, with its lines and pages."""
        if decision.source == decisions.AMERICAN:
            return one.american
        raw = decision.text
        if raw is None:
            base = decision.base or decision.source
            raw = one.american if base == decisions.AMERICAN else self.ds(one)
            closes, raw = raw.endswith(CLOSES), raw.removesuffix(CLOSES)
            if one.choice:
                question, answers = self._answers(raw, one)
                raw = ' * '.join([question, *answers])
            raw = flowing(raw)
            for old, new in decision.edits:
                raw = self._changed(raw, markup.plain_signs(old), markup.plain_signs(new))
            raw += CLOSES if closes else ''
        else:
            raw = markup.plain_signs(raw)
            if raw.startswith(MIDDLE):
                return self._in_the_middle(raw[len(MIDDLE):], one)
        answers = ()
        if one.choice:
            raw, answers = self._answers(raw, one)
        waits = [int(n) for n in WAIT.findall(one.american)]
        if one.american.endswith(CLOSES) and not raw.endswith(CLOSES):
            raw += CLOSES
        raw = flowing(raw)
        lead = LEAD.match(one.american)
        if lead and not SPEAKER.match(raw):       # somebody goes on speaking: set in, as the American version has it
            raw = lead[0] + raw
        try:
            return self._laid_out(raw, one, answers, waits)
        except DoesNotFit:
            return self._laid_out(raw.replace(' / ', ' '), one, answers, waits)

    def _in_the_middle(self, raw, one):
        """A notice or an inscription: each line in the middle of the window, on as many lines down as the American one."""
        line = '{line}' if '{line}' in one.american else '\n'
        blank = self.layout.dots(' ')
        lines = [' ' * round((RIGHT - EDGE - self.layout.dots(part)) / 2 / blank) + part for part in raw.split(' / ')]
        return (line if one.american.startswith(('\n', '{line}')) else '') + line.join(lines)

    def _laid_out(self, raw, one, answers, waits):
        """At the edge as the American one, or set in. Where the lines that end with a sentence make a page too long they
        are filled instead."""
        at_edge = '{line}' in one.american or not SPEAKER.match(one.american) and '\n' not in one.american
        pages = []
        for part in re.split(r'(\{(?:page|on)\})', raw):
            if ' / ' in part and sum(1 for _ in self._lines(part, at_edge)) > 4:
                part = part.replace(' / ', ' ')
            pages.append(part)
        return self.layout.laid_out(''.join(pages), at_edge, one.choice, answers, waits[-1] if waits else None)

    def _lines(self, part, at_edge):
        text = self.layout.laid_out(part.replace(CLOSES, ''), at_edge)
        return re.split(r'\n|\{(?:line|page|page line|on|on line)\}', text)
