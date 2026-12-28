"""review.py: the three scripts side by side as files to read, in build/ct/restored (never committed).

    @18 choice lines 1-2        the text's number, and the lines of the window on which the answers stand
    J ...                       Japanese
    U ...                       American
    D ...                       the DS version's, with the established names (terms.py)
"""
import os

from ..cartridge import ROOT
from . import terms
from .sources import Scripts

FOLDER = os.path.join(ROOT, 'build', 'ct', 'restored')


def write(folder=FOLDER):
    scripts = Scripts()
    os.makedirs(folder, exist_ok=True)
    names = terms.table(scripts.american, scripts.ds)
    pattern = terms.pattern_of(names)
    for number, texts in enumerate(scripts.dialogue):
        seen = {}
        with open(os.path.join(folder, '%02d.txt' % number), 'w') as f:
            for n, one in enumerate(texts):
                mark = '' if one.places else ' never shown'
                if one.choice:
                    mark += ' choice lines %d-%d' % one.choice
                three = one.japanese, one.american, one.ds
                if three in seen:
                    f.write('@%d%s the same as %d\n' % (n, mark, seen[three]))
                    continue
                seen[three] = n
                f.write('@%d%s\nJ %s\nU %s\nD %s\n' % (n, mark, one.japanese.replace('\N{IDEOGRAPHIC SPACE}', ' '),
                                                       one.american,
                                                       terms.established(one.ds, one.american, names, pattern)))
