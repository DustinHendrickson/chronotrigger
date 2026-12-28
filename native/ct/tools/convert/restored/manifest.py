"""manifest.py: what became of every text, for whoever goes on with the script (native/ct/localization/manifest.json).

One line for each text: where it is in the three versions and in the game, who says it, what it was made from, what was
wrong with the American one, why, and how far it has been looked at. None of the texts themselves is in it, as they are not
ours to give away.
"""
import collections
import json
import os
import re

from . import decisions, terms
from .check import Checked
from .layout import SPEAKER
from .lists import NAMES, TABLES
from .sources import ARCHIVES

PATH = os.path.join(decisions.FOLDER, 'manifest.json')
OPEN = os.path.join(decisions.FOLDER, 'open.txt')
NAMED = re.compile(r'[{}:]')


def left_open():
    found = set()
    with open(OPEN, encoding='utf-8') as f:
        for line in f:
            if line.strip() and not line.startswith('#'):
                number, *texts = line.split()
                found |= {'%s.%s' % (number, n) for n in texts}
    return found


def _entry(name, n, decision, wrong, changed, is_open, **more):
    source = decision.source if decision else decisions.AMERICAN
    entry = {'id': '%s.%d' % (name, n), **more, 'source': decisions.SOURCES[source]}
    if source == decisions.CHANGED:
        entry['from'] = decisions.SOURCES[decision.base]
    if decision and decision.classes:
        entry['classes'] = [decisions.CLASSES[letter] for letter in decision.classes]
    if decision and decision.reason:
        entry['reason'] = decision.reason
    entry['changed'] = changed
    entry['reviewed'] = 'open' if is_open else 'read in all three versions'
    entry['checked'] = '; '.join(wrong) if wrong else 'yes'
    return entry


def entries(checked):
    is_open = left_open()
    for number, texts in enumerate(checked.scripts.dialogue):
        name = '%02d' % number
        for n, one in enumerate(texts):
            shown, wrong = checked.result(number, n)
            speaker = SPEAKER.match((shown or one.american).lstrip())
            yield _entry(name, n, checked.decided[number].get(n), wrong, shown != one.american, '%s.%d' % (name, n) in is_open,
                         section='dialogue_texts_' + name, places=['%03X' % place for place in one.places],
                         speaker=NAMED.sub('', speaker[0]) if speaker else None,
                         japanese=n, american=n, ds='%s.msg %d' % (ARCHIVES[number], 4 * n + 1))
    for table in TABLES:
        own = {ours + k: theirs + k for theirs, ours, count in terms.ITEM_RUNS for k in range(count)} \
            if table.name == 'item_names' else None
        for n, one in enumerate(checked.lists.originals[table.name]):
            archive = 'item' if own is not None else table.archive
            at = own.get(n) if own is not None else n
            wrong = list(checked.lists.wrong_with(table, n))
            shown = checked.lists.text(table, n)
            yield _entry(table.name, n, checked.lists.decided[table.name].get(n), wrong, shown != one.american, False,
                         section=table.sections[0], japanese=n, american=n,
                         ds='%s.msg %d' % (archive, 4 * at + 1) if archive and one.ds else None,
                         kind='name' if table.kind == NAMES else 'text')


def counts(found):
    """The numbers of the report."""
    yield 'Texts examined', len(found)
    yield '  of them dialogue', sum(one['section'].startswith('dialogue') for one in found)
    for source in decisions.SOURCES.values():
        yield source, sum(one['source'] == source for one in found)
    yield 'Not as in the American version', sum(one['changed'] for one in found)
    classes = collections.Counter(name for one in found for name in one.get('classes', ()))
    for name in decisions.CLASSES.values():
        yield name, classes[name]
    yield 'Any censorship restored', sum(any(name.startswith('Censorship') for name in one.get('classes', ())) for one in found)
    yield 'More than one good reading', sum(one['reviewed'] == 'open' for one in found)
    yield 'With something wrong', sum(one['checked'] != 'yes' for one in found)


def write():
    found = list(entries(Checked()))
    with open(PATH, 'w', encoding='utf-8') as f:
        f.write('[\n' + ',\n'.join(json.dumps(one, ensure_ascii=False) for one in found) + '\n]\n')
    for name, count in counts(found):
        print('%-62s %5d' % (name, count))
