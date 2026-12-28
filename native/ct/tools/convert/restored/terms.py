"""terms.py: the DS version's names for what the American version had named before it, and the words for the first.

A text that is taken from the DS version keeps the names that the game has had in English since 1995. `established`
makes them so; the names of items and techniques come from the two cartridges' own lists.
"""
import re

from .. import text
from .letters import AMERICAN_LETTERS

ITEMS, TECHNIQUES, NAME = 242, 117, 11
# The DS version's list of items has its own new ones between: (its first, the American version's first, how many)
ITEM_RUNS = ((1, 1, 89), (112, 91, 32), (162, 124, 24), (201, 149, 39), (260, 189, 19), (303, 208, 24))
MARKS = re.compile(r'^\{ds:\w+\}')

# What is no item and no technique. The longer ones come first where one is a part of another.
WORDS = (
    ("Fiendlord's Keep", "Magus's Castle"), ("the Fiendlord's", "Magus's"), ("The Fiendlord's", "Magus's"),
    ("Fiendlord's", "Magus's"), ('the Fiendlord', 'Magus'), ('The Fiendlord', 'Magus'), ('Fiendlord', 'Magus'),
    ('Tyranno Lair', 'Tyrano Lair'), ('Black Tyranno', 'Black Tyrano'), ('Mountain of Woe', 'Mt. Woe'),
    ('Derelict Factory', 'Factory'),
    ("Hero's Badge", 'Hero Medal'), ("hero's badge", 'Hero Medal'), ('Denadoro Mountains', 'Denadoro Mts.'),
    ('Earthbound Isle', 'Earthbound Island'), ("Schala's Amulet", 'Amulet'), ('KO\'d', 'fallen'),
    ('Doppel Doll', 'Clone'), ('Naga Bromide', 'Naga-ette Bromide'), ('Master of Kitchens', 'Chef'),
    ('Strange Construct', 'Strange Creature'), ('Tera Mutant', 'Terra Mutant'), ('Diva Flea', 'Flea Plus'),
    ('Red Gemstone', 'Red Rock'), ('fiends', 'Mystics'), ('Fiends', 'Mystics'), ('fiend', 'Mystic'), ('Fiend', 'Mystic'),
    ('reptites', 'Reptites'), ('reptite', 'Reptite'), ('dreamstone', 'Dreamstone'), ('Terasaur', 'Terrasaur'), ('Turbo Ether', 'Hyper Ether'),
)
# Names of items that are ordinary words as well.
ORDINARY = {'Mop', 'Fist', 'Rainbow', 'Seed', 'Horn', 'Fang', 'Petal', 'Feather', 'Pendant', 'Tools', 'Swallow', 'Heal',
            'Barrier', 'Shield', 'Ribbon', 'Relic', 'Accessory', 'Dummy', 'Jerky', 'Raise', 'Cleave', 'Frenzy', 'Aura',
            'Allure', 'Kiss', 'Charm', 'Inferno', 'Dropdown', 'Electrocute', 'Ice', 'Fire', 'Water', 'Haste', 'Cure'}
FIXED = {'C.Trigger': 'Chrono Trigger', 'Toma\N{RIGHT SINGLE QUOTATION MARK}sPop': None, 'BikeKey': None, 'CharmTop': 'Charm Bra', 'FleaVest': 'Flea Bra',
         'DoublevBomb': 'Double Bomb', 'SilverErng': 'Silver Earring', 'GoldErng': 'Gold Earring',
         'R\N{RIGHT SINGLE QUOTATION MARK}bowHelm': 'Rainbow Helm', 'Lightning2': 'Lightning 2', 'SunStone': 'Sun Stone'}


def _names(rom, place, count):
    for number in range(count):
        row = rom.bytes(place + number * NAME, NAME)
        yield ''.join(AMERICAN_LETTERS.get(letter, '') for letter in row).strip()


def spaced(name):
    """LodeSword as it is written in a sentence."""
    return re.sub(r'(?<=[a-z])(?=[A-Z0-9])', ' ', name)


def table(rom, ds):
    """From a name of the DS version to the American one's, the longest first."""
    names = dict(WORDS)
    items, others = list(_names(rom, 0xCC0B5E, ITEMS)), ds.messages('item')
    pairs = [(others[theirs + n], items[ours + n]) for theirs, ours, count in ITEM_RUNS for n in range(count)
             if theirs + n < len(others)]
    pairs += zip(ds.messages('tech'), _names(rom, 0xCC15C4, TECHNIQUES))
    for theirs, ours in pairs:
        theirs, ours = MARKS.sub('', theirs).strip(), FIXED.get(ours, spaced(ours))
        if theirs and ours and theirs != ours and theirs not in ORDINARY:
            names.setdefault(theirs, ours)
    return dict(sorted(names.items(), key=lambda pair: -len(pair[0])))


LABEL = re.compile(r"((?:^|\n|\{(?:page|on)\}))([A-Z][A-Za-z.' \N{RIGHT SINGLE QUOTATION MARK}&-]{1,24}|[A-Z]+ \d):(?=[ \n])")
NUMBER = re.compile(r'\{(?:8|16|24|who|tech|enemy)\}')


def established(ds_text, american, names, pattern):
    """A text of the DS version with the established names, its speakers written as the American version writes them."""
    ds_text = ds_text.replace('{notice}\n', '').replace('{notice}', '')
    ds_text = pattern.sub(lambda found: names[found[0]], ds_text)
    numbers = iter(NUMBER.findall(american))
    ds_text = re.sub(r'\{number\}', lambda found: next(numbers, found[0]), ds_text)
    ours, theirs = LABEL.findall(american), LABEL.findall(ds_text)
    same = len(ours) == len(theirs)
    speakers = iter(ours)

    def speaker(found):
        label = next(speakers)[1] if same else found[2]
        return found[1] + label.upper() + ':'

    return LABEL.sub(speaker, ds_text).replace('!?', '?!').replace("'", '\N{RIGHT SINGLE QUOTATION MARK}').replace('...', '\N{HORIZONTAL ELLIPSIS}')


def pattern_of(names):
    return re.compile(r"(?<![A-Za-z])(?:%s)(?![A-Za-z])" % '|'.join(re.escape(name) for name in names))
