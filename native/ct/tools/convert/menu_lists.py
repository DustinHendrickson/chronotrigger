"""menu_lists.py: the menus' help, the words that are drawn as pictures of letters, and the lists the menus go by
(src/data/menu_lists_tables.h)."""
from .menu_screens import text as menu_text
from .pack import share
from .text import texts

share('menu_shop_wares', 'menu_shop_wares.starts', 'menu_technique_heals', 'menu_bare_hand_attack',
      'menu_chapter_starts', 'menu_place_eras', 'menu_exchange_waves', 'menu_number_heights', 'menu_first_techniques')

ITEMS, TECHNIQUES, SHOPS, LEVELS, NUMBER_HEIGHTS = 242, 117, 24, 100, 84
LETTERS_IN_A_NAME_TABLE = 96


def until_none(rom, place):
    out = []
    while rom.u8(place + len(out))[0]:
        out += rom.u8(place + len(out))
    return bytes(out)


def build(rom, pack):
    # Letters of the text program (convert/text.py).
    pack.blocks('menu_item_help', texts(rom, rom.ver(0xCC2EB1, 0xCC2E3F), ITEMS))
    pack.blocks('menu_technique_help', texts(rom, rom.ver(0xCC3A09, 0xCC3800), 130))
    pack.blocks('menu_setting_help', texts(rom, rom.ver(0xFFD3FE, 0xFFD0CD), 50))
    pack.blocks('menu_notices', texts(rom, rom.ver(0xFFCF3B, 0xFFCD95), rom.ver(7, 4)))
    pack.blocks('menu_chapter_names', texts(rom, rom.ver(0xFFD03E, 0xFFCE34), rom.ver(27, 26)))
    pack.blocks('menu_era_names', texts(rom, rom.ver(0xFFD396, 0xFFD090), rom.ver(8, 9)))
    if not rom.jp:
        # Signs of the menus' own: what kind of thing an item is. The Japanese names have a picture for it.
        kinds = []
        for place in rom.u16(0xFFB310, ITEMS):
            letters = []
            menu_text(rom, 0xFF, place, letters)
            kinds.append(bytes(letters))
        pack.blocks('menu_item_kinds', kinds)
    # The words over the list of the equipment screen, all as long as each other: weapon, helmet, armour, accessory.
    size, blank = rom.ver(10, 8), b'\xFF'
    words = rom.bytes(rom.ver(0xC2A3BA, 0xC2A387), 4 * size)
    pack.blocks('menu_place_names',
                [words[n:n + size] + blank * (10 - size) + b'\0' for n in range(0, 4 * size, size)])
    letters = rom.ver(80, 2 * LETTERS_IN_A_NAME_TABLE)
    pack.numbers('menu_name_letters', 'u8', rom.u8(rom.ver(0xFFC9AC, 0xFFC7D6), letters))

    wares = rom.ver(0xCC2C6D, 0xCC2ADB)
    pack.blocks('menu_shop_wares', [until_none(rom, 0xCC0000 | at) for at in rom.u16(wares, SHOPS)])
    # What a technique gives back when it is used in the menu: twelve bytes for each, from number 0 on.
    heals = rom.ver(0xCC2140, 0xCC1DFD)
    rows = [rom.u8(heals + n * 12, 2) for n in range(TECHNIQUES)]
    pack.records('menu_technique_heals', '2B', [(kind & 0xC0, amount & 0x1F) for amount, kind in rows])
    pack.numbers('menu_bare_hand_attack', 'u16', rom.u16(rom.ver(0xCC2D69, 0xCC2C93), LEVELS))
    pack.numbers('menu_chapter_starts', 'u8', rom.u8(rom.ver(0xFFD024, 0xFFCE1A), 26))
    eras = rom.u8(rom.ver(0xFFD296, 0xFFCF90), 256)
    pack.numbers('menu_place_eras', 'u8', [era for two in eras for era in (two & 15, two >> 4)])
    pack.numbers('menu_exchange_waves', 's16', rom.s16(rom.ver(0xFFF759, 0xFFEF8D), 64))
    pack.numbers('menu_number_heights', 'u8', rom.u8(rom.ver(0xFFCEBA, 0xFFCD14), NUMBER_HEIGHTS))
    # How many techniques each character knows before anybody has learnt one: those who join later.
    pack.numbers('menu_first_techniques', 'u8', rom.u8(0xCC0230, 7))
