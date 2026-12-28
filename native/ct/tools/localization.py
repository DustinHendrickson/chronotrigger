#!/usr/bin/env python3
"""localization.py: the tools of the restored script (docs/ct/native/RESTORED.md).

    python3 native/ct/tools/localization.py sources         the three scripts side by side, into build/ct/restored
    python3 native/ct/tools/localization.py show 1 17 25    texts 17 to 25 of list 1 as they come out
    python3 native/ct/tools/localization.py check [1 ...]   everything that can be checked, for some lists or all
    python3 native/ct/tools/localization.py pack            the restored script anew in the game.dat that is there
    python3 native/ct/tools/localization.py manifest        writes native/ct/localization/manifest.json and the counts
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from convert.restored import build, check, manifest, review  # noqa: E402

DATA = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'assets', 'game.dat')


def main(argv):
    command, numbers = (argv[0] if argv else ''), [int(one) for one in argv[1:]]
    if command == 'sources':
        review.write()
        print(review.FOLDER)
    elif command == 'show' and numbers:
        check.show(*numbers)
    elif command == 'check':
        sys.exit(check.run(numbers))
    elif command == 'pack':
        print('%s: %d sections' % (DATA, build.renew(DATA)))
    elif command == 'manifest':
        manifest.write()
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main(sys.argv[1:])
