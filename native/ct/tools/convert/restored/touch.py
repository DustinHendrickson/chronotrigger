"""touch.py: the words about the pad's buttons in the restored texts, for which src/data/touch_texts.c has others.

The places there are counted in bytes, so they move when a text is written anew. wrong_with says for which texts the
table words_restored has to have a line, and where its lines do not stand on such words.
"""
import os
import re

from . import markup
HERE = os.path.dirname(os.path.abspath(__file__))
SOURCE = os.path.join(HERE, '..', '..', '..', 'src', 'data', 'touch_texts.c')
ROW = re.compile(r'\{ (\d+), (\d+), (\d+), (\d+), "([^"]*)" \}')
BUTTONS = re.compile(r'Button|button|Press|L ?& ?R|LRXYB|Control Pad')
LISTS = 26                              # behind them are the menu's notices, which are the American version's


def table(name):
    with open(SOURCE, encoding='utf-8') as f:
        source = f.read()
    body = source.split('words_%s[] = {' % name)[1].split('\n};')[0]
    return [(int(a), int(b), int(c), int(d), words) for a, b, c, d, words in ROW.findall(body)]


def wrong_with(checked):
    own = {(number, n): (at, size) for number, n, at, size, _ in table('restored')}
    english = {(number, n) for number, n, *_ in table('english') if number < LISTS}
    for number, n in sorted(english | set(own)):
        shown = checked.result(number, n)[0]
        if shown is None:
            continue
        changed = shown != checked.scripts.dialogue[number][n].american
        if changed != ((number, n) in own):
            yield '%d.%d: touch_texts.c has %s for it in words_restored' % (number, n, 'nothing' if changed else 'a line too many')
        elif changed:
            at, size = own[number, n]
            raw = markup.encoded(shown)
            words = markup.readable(raw[at:at + size], (), False)
            if at + size > len(raw) or not BUTTONS.search(words) or BUTTONS.search(
                    markup.readable(raw[:at] + raw[at + size:], (), False)):
                yield '%d.%d: touch_texts.c has another place for %r' % (number, n, words)
