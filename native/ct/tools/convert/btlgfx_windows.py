"""btlgfx_windows.py: what a battle's windows are made of (src/data/btlgfx_windows_tables.h): the font, the tiles of
the small sprites, the frames, the words in the windows, the messages."""
from . import pack as packing
from .pictures import cells, tiles
from .text import texts

packing.share('window_frames', 'message_frame', 'command_window_frame', 'battle_text_colours', 'message_times',
              'message_sounds')

ROWS, COLUMNS = 6, 32
COMMON_TILES, EMPTY = 0x200, bytes(64)
MESSAGES, SPEECHES, TECHNIQUES = 14, 228, 128


def common_tiles(rom):
    """The sprite tiles that every battle has, by the numbers they had."""
    out = [EMPTY] * COMMON_TILES
    for first, place, count, planes in ((0x00, 0xFF9CF0, 2, 4), (0x10, 0xFF9D30, 2, 4), (0x02, 0xD15E82, 2, 4),
                                        (0x06, 0xD15EC2, 2, 4), (0x190, 0xD14C80, 16, 2), (0x1A0, 0xD13900, 64, 4)):
        dots = tiles(rom.bytes(place, count * planes * 8), planes)
        for n in range(count):
            out[first + n] = dots[n * 64:n * 64 + 64]
    return b''.join(out)


def build(rom, pack):
    pack.raw('battle_font', tiles(rom.bytes(0xFF8C60, 256 * 16), 2), 64)
    pack.raw('battle_common_tiles', common_tiles(rom), 64)
    pack.raw('battle_text_colours', rom.bytes(0xFF9C68, 16), 8)

    # ---- the frames, cells of layer 1 ----
    pack.raw('window_frames', b''.join(cells(rom.u16(place, ROWS * COLUMNS))
                                       for place in (0xD15800, 0xD15A50, 0xD15BD0)),
             ROWS * COLUMNS * 6)
    pack.raw('message_frame', cells(rom.u16(0xD15D50, 3 * COLUMNS)), COLUMNS * 6)
    pack.raw('command_window_frame', cells(rom.u16(0xD159FC, 6 * 7)), 7 * 6)

    # ---- the words in them, letters of the battle's font ----
    pack.raw('command_words', rom.bytes(rom.ver(0xCCFA41, 0xCCFA5C), 2 * 42), 42)
    pack.raw('technique_window_side', rom.bytes(rom.ver(0xCCFA95, 0xCCFAB0), 6 * 9), 9)
    headings = rom.bytes(rom.ver(0xCCFB4B, 0xCCFB72), rom.ver(36, 32))
    if rom.jp:                                  # eight letters, and the marks over them
        rows = [headings[at:at + 8] for at in range(0, 32, 8)]
    else:
        rows = [headings[:18], b'', headings[18:], b'']
    pack.raw('technique_headings', b''.join(row.ljust(18, b'\xFF') for row in rows), 36)

    # ---- messages ----
    pack.numbers('message_times', 'u8', rom.u8(0xCD019D, 8))
    pack.numbers('message_sounds', 'u8', rom.u8(0xD1EE99, 16))
    pack.blocks('battle_messages', texts(rom, 0xCEEF11, MESSAGES))
    pack.blocks('enemy_speeches', texts(rom, rom.ver(0xCCCBC9, 0xCCD000), SPEECHES))
    pack.blocks('technique_helps', texts(rom, rom.ver(0xCC3A09, 0xCC3800), TECHNIQUES))
