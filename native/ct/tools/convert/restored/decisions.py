r"""decisions.py: what was decided for each text (native/ct/localization), and the text that comes of it.

A file is a list of texts, and a line in it one of them:

    20 s                            the American version's own
    18 d S                          the DS version's, with the established names
    75 h A d [shum>some] [th>z]     one of the two, changed in places
    79 x N {Robo}: This fluid...    written anew after the Japanese
    16 =15                          the same as another text of the list
    # ...                           a remark; behind a line, `  # why` is the reason for it

The capital letters say what the American version had lost there (CLASSES). In a text, ' / ' begins a new line, {page} a
new page once the button is pressed; the rest of the lines and pages is found (layout.py). The answers of a choice stand
behind the question, each behind ' * '.
"""
import os
import re
from collections import namedtuple

from ..cartridge import ROOT

FOLDER = os.path.join(ROOT, 'native', 'ct', 'localization')
AMERICAN, DS, CHANGED, NEW = 's', 'd', 'h', 'x'
SOURCES = {AMERICAN: 'SNES English retained', DS: 'DS English adopted', CHANGED: 'Hybrid restoration',
           NEW: 'Original Japanese retranslated'}
CLASSES = {
    'S': 'Censorship restoration: attraction, anatomy, bodily humour', 'A': 'Censorship restoration: alcohol',
    'R': 'Censorship restoration: religion and the supernatural', 'P': 'Censorship restoration: harsh language',
    'V': 'Censorship restoration: violence and death', 'M': 'Missing content restored', 'T': 'Translation correction',
    'N': 'Characterization and nuance', 'F': 'Formatting adjustment',
}
LINE = re.compile(r'(\d+) (?:=(\d+)|([sdhx])(?: ([%s]+)(?= |$))?(?: (.*))?)$' % ''.join(CLASSES))
EDIT = re.compile(r'\[([^\[\]>]*)>([^\[\]>]*)\]')
Decision = namedtuple('Decision', 'number source classes text base edits reason')


def parsed(line, seen):
    line, _, reason = line.partition('  # ')
    found = LINE.match(line.rstrip())
    if not found:
        raise ValueError('not a decision: ' + line)
    number, same, source, classes, text = found.groups()
    number = int(number)
    if same is not None:
        return seen[int(same)]._replace(number=number)
    base, edits = None, ()
    if source == CHANGED:
        base, _, rest = (text or '').partition(' ')
        edits = tuple(EDIT.findall(rest))
        if base not in (AMERICAN, DS) or not edits or EDIT.sub('', rest).strip():
            raise ValueError('not a change: ' + line)
        text = None
    elif (source == NEW) != bool(text):
        raise ValueError('a text where none belongs, or none where one does: ' + line)
    return Decision(number, source, classes or '', text, base, edits, reason.strip())


def read(name, folder=FOLDER):
    """The decisions of a file by their numbers."""
    found = {}
    path = os.path.join(folder, name + '.txt')
    if not os.path.exists(path):
        return found
    with open(path, encoding='utf-8') as f:
        for at, line in enumerate(f, 1):
            if not line.strip() or line.startswith('#'):
                continue
            try:
                one = parsed(line.rstrip('\n'), found)
            except (ValueError, KeyError) as wrong:
                raise ValueError('%s, line %d: %s' % (path, at, wrong)) from None
            if one.number in found:
                raise ValueError('%s, line %d: %d is there twice' % (path, at, one.number))
            found[one.number] = one
    return found
