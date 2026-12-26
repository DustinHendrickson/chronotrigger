/* Tiles, colours and line tables that the menus make for themselves out of smaller parts. */
#include "ct.h"

enum { WORK_BANK = 0x7E, DATA_BANK = 0xFF };

/* Copies last + 1 bytes upwards. */
static void copy(u32 to, u32 from, u16 last)
{
    move_up(to, from, (u32)last + 1);
}

/*
 * @routine FF:F548 ShopNumberTiles
 * WHAT IT DOES: Makes tiles with whole small numbers in them for the shop: one tile for each number from 0 to
 * 99, and beside them one for the hundreds.
 * HOW: The digits are five dots wide, so the ones fill the tile's right side, the tens are moved left by five
 * and what does not fit of them goes into the tile before. First the ten ones are laid out and copied on for
 * every ten, then the tens are put over them. The second set has a blank, a 1 and a 2 for the hundreds beside
 * the upper bits of each ten; its very first tile is wiped. A tile has 16 bytes of picture and 16 left as
 * they are.
 * WAITS: no.
 * Entry: nothing. Exit: the tiles are in work RAM.
 */
void ShopNumberTiles(void)
{
    enum { TILE = 0x10, TILE_ROOM = 0x20, TENS_END = 10 * TILE, HUNDREDS_END = 3 * TILE };
    u16 from;
    u16 to = PTR(help_number_tiles);
    u16 at;
    u16 digit;

    for (from = PTR(small_digits); from < (u16)(PTR(small_digits) + TENS_END); from += TILE) {
        copy(AT(WORK_BANK, to), AT(DATA_BANK, from), TILE - 1);
        to += TILE_ROOM;
    }
    copy(AT(WORK_BANK, 0xB140), help_number_tiles, 0x0C7F);

    at = rd16(menu_zero);
    wr16(menu_work, 0);
    do {
        wr8(menu_work + 7, 10);
        do {
            wr8(menu_work + 6, TILE);
            from = rd16(menu_work);
            do {
                u8 tens = (u8)(rd8(small_digits + from) << 5);

                wr8(help_number_tiles + at, tens | rd8(help_number_tiles + at));
                from++;
                at++;
            } while (dec8(menu_work + 6) != 0);
            at += TILE_ROOM - TILE;
        } while (dec8(menu_work + 7) != 0);
        digit = (u8)(rd8(menu_work) + TILE);
        wr8(menu_work, LO(digit));
    } while (digit < TENS_END);

    /* Blank, 1 and 2, one after the other. */
    wr16(menu_work_block, 0);
    copy(menu_work_block + 2, menu_work_block, 0x000D);
    copy(menu_work_block + TILE, AT(DATA_BANK, PTR(small_digits) + TILE), 2 * TILE - 1);

    at = rd16(menu_zero);
    wr16(menu_work, 0);
    do {
        from = rd16(menu_zero);
        do {
            wr8(menu_work + 2, TILE);
            wr8(menu_work + 6, rd8(menu_work));
            do {
                u8 tens = rd8(small_digits + from);
                u8 hundreds;

                wr8(menu_work + 4, tens);
                hundreds = rd8(menu_work_block + rd16(menu_work + 6));
                wr8(menu_work + 4, (u8)(rd8(menu_work + 4) << 1));
                wr8(menu_work + 4, (u8)(rd8(menu_work + 4) << 1));
                wr8(menu_work + 4, (u8)(rd8(menu_work + 4) << 1));
                tens = rd8(menu_work + 4);
                wr8(menu_work + 4, (u8)(tens << 1));
                hundreds = (u8)(hundreds << 1 | tens >> 7);
                tens = rd8(menu_work + 4);
                wr8(menu_work + 4, (u8)(tens << 1));
                hundreds = (u8)(hundreds << 1 | tens >> 7);
                wr8(hundreds_tiles + at, hundreds);
                inc8(menu_work + 6);
                from++;
                at++;
            } while (dec8(menu_work + 2) != 0);
            at += TILE_ROOM - TILE;
        } while (from < TENS_END);
        digit = (u16)(rd16(menu_work) + TILE);
        wr16(menu_work, digit);
    } while (digit < HUNDREDS_END);
    wr16(hundreds_tiles, 0);
    copy(hundreds_tiles + 2, hundreds_tiles, 0x000D);
}

/*
 * @routine FF:F628 ShopFigureColours
 * WHAT IT DOES: Loads the colours of a character's figure into a palette, as they are or half as bright: in
 * the shop those who cannot use an item stand in the dark.
 * HOW: Each character has a palette of the same number. Twelve colours come from the figures' data. Half
 * brightness is a shift that keeps the three parts of a colour apart; it loses the highest bit but one of
 * each.
 * WAITS: no.
 * Entry: the character (0 to 7) in the first work byte, in the fourth not 0 for the dark ones. Exit: X as it
 * was; the palettes are marked as changed.
 */
void ShopFigureColours(void)
{
    enum { COLOURS = 12, HALVES = 0x3DEF, PALETTES = 0x95A2 };
    u16 to;
    u16 from;

    inc16(palettes_changed);
    to = (u16)((rd16(menu_work) & 0x0007) * 32 + PALETTES);
    from = (u16)((rd16(menu_work) & 0x0007) * 2);
    from = (u16)(from + rd16(figure_colours_list));
    from = rd16(pose_data + from);
    if ((rd16(menu_work + 2) & 0xFF00) == 0) {
        copy(AT(WORK_BANK, to), AT(0xE4, from), COLOURS * 2 - 1);
        return;
    }
    wr16(menu_work, COLOURS);
    do {
        wr16(menu_work + to, rd16(pose_data + from) >> 1 & HALVES);
        from += 2;
        to += 2;
    } while (dec16(menu_work) != 0);
}

/*
 * @routine FF:F677 MenuExchangeBackground
 * WHAT IT DOES: Makes the picture behind the party exchange screen: its tiles, its tile map and its colours.
 * HOW: The tiles are packed and are unpacked to work RAM. The map is made of six bands two rows of 16 tiles
 * high; a table gives each band's first tile, the others follow by number, and each half row is copied beside
 * itself. The pattern is then copied on down the map. Two short lists of colours and tables come from the
 * menus' data.
 * WAITS: no.
 * Entry: nothing. Exit: the waves begin at their start.
 */
void MenuExchangeBackground(void)
{
    enum { MAP = 0x4E00, BANDS = 6, TILES_ACROSS = 16 };

    wr8(unpack_source_bank, DATA_BANK);
    wr8(unpack_target_bank, WORK_BANK);
    wr16(unpack_source, VER(0xE8DC, 0xE110));
    wr16(unpack_target, 0xB000);
    SystemUnpackDataEntry();
    wr16(layer_3_scroll_down, 0x01FF);
    wr16(menu_work, 0);
    wr16(menu_work + 2, MAP);
    wr16(menu_work + 4, BANDS);
    do {
        u16 tile = rd16(save_band_tiles + rd16(menu_work));
        u16 to = rd16(menu_work + 2);
        u16 from;
        int i;

        for (i = 0; i < TILES_ACROSS; i++) {
            wr16(menu_work + to, tile);
            tile++;
            to += 2;
        }
        from = rd16(menu_work + 2);
        copy(AT(WORK_BANK, to), AT(WORK_BANK, from), TILES_ACROSS * 2 - 1);
        wr16(menu_work + 2, (u16)(to + TILES_ACROSS * 2));
        inc16(menu_work);
        inc16(menu_work);
    } while (dec16(menu_work + 4) != 0);
    copy(AT(WORK_BANK, MAP + BANDS * 0x40), AT(WORK_BANK, MAP), 0x067F);
    copy(AT(WORK_BANK, 0x94B0), AT(DATA_BANK, VER(0xF706, 0xEF3A)), 0x000F);
    copy(AT(WORK_BANK, 0x9100), AT(DATA_BANK, VER(0xF6FE, 0xEF32)), 0x0007);
}

/*
 * @routine FF:F716 MenuExchangeWaves
 * WHAT IT DOES: Moves the picture behind the party exchange screen on: it drifts and waves from line to line.
 * HOW: Counts two bytes up every turn; every fourth turn the whole picture drifts one dot both ways and the
 * wave is taken back by two. Sixteen words of a sine table, every second one from the present place on, are
 * added to the drift.
 * WAITS: no.
 * Entry: nothing. Exit: the place in the sine table after the last word taken.
 */
u16 MenuExchangeWaves(void)
{
    enum { WORDS_END = 0x20 };
    u16 turn;
    u16 from;
    u16 at;
    bool carry;

    inc8(save_wave_place);
    inc8(save_wave_turns);
    if ((rd8(save_wave_turns) & 0x03) == 0) {
        inc8(save_drift);
        dec8(layer_3_scroll_down);
        dec8(save_wave_place);
        dec8(save_wave_place);
    }
    wr16(menu_work, rd16(save_drift));
    turn = rd16(save_wave_place);
    carry = turn >> 15;
    from = (u16)(turn * 2) & 0x003E;
    at = rd16(menu_zero);
    do {
        u16 wave = rd16(save_wave_table + from);

        wr16(save_wave_lines + at, add16(wave, rd16(menu_work), &carry));
        from += 4;
        at += 2;
        carry = false;
    } while (at < WORDS_END);
    return from;
}

/*
 * @routine FF:F7D9 MenuBarTiles
 * WHAT IT DOES: Gets the ten tiles of the bars ready that show how full something is.
 * HOW: Each picture has two of the four bit planes. For each row of dots the third plane is made of both of
 * them together; the fourth is left as it is.
 * WAITS: no.
 * Entry: nothing. Exit: the tiles are in work RAM.
 */
void MenuBarTiles(void)
{
    enum { PICTURES = 0x9390, PICTURES_END = 0x9430, TILES = 0x8E80, HALF_TILE = 0x10, TILE = 0x20 };
    u16 from = PICTURES;

    wr16(menu_work, TILES);
    do {
        u16 to = rd16(menu_work);

        copy(AT(WORK_BANK, to), AT(DATA_BANK, from), HALF_TILE - 1);
        from += HALF_TILE;
        wr8(menu_work + 2, 8);
        to = rd16(menu_work);
        do {
            u8 dots = rd8(menu_work + to);

            wr8(menu_work + HALF_TILE + to, dots | rd8(menu_work + 1 + to));
            to += 2;
        } while (dec8(menu_work + 2) != 0);
        wr16(menu_work, (u16)(rd16(menu_work) + TILE));
    } while (from < PICTURES_END);
}

/*
 * @routine FF:FC04 MenuNameLineTable
 * WHAT IT DOES: Makes the table that shades the screen where a name is entered from line to line: a bar that
 * is bright at the top and dark at the bottom.
 * HOW: 96 lines as they are, then sixteen steps of three single lines each. Two registers of the colour sums
 * get a byte each: light added, 8 falling to 1, then light taken away, 0 rising to 7. The transfer's own
 * address register is set too.
 * WAITS: no.
 * Entry: nothing. Exit: the table is in work RAM and the second transfer channel points at it.
 */
void MenuNameLineTable(void)
{
    enum { HALF = 8, STEPS = 16, ADD_LIGHT = 0x02, TAKE_LIGHT = 0x82 };
    u8 at = 3;
    u8 step;

    wr16(A1T1L, PTR(shop_prices_or_name_lines));
    wr16(shop_prices_or_name_lines, 0x0060);
    wr16(shop_prices_or_name_lines + 2, 0x00E0);
    wr16(shop_prices_or_name_lines + 147, 0);
    wr8(menu_work + 2, 0);
    wr8(menu_work, ADD_LIGHT);
    do {
        wr8(menu_work + 1, 3);
        do {
            wr8(shop_prices_or_name_lines + at, 1);
            at++;
            wr8(shop_prices_or_name_lines + at, rd8(menu_work));
            at++;
            wr8(shop_prices_or_name_lines + at, rd8(name_screen_light + rd8(menu_work + 2)));
            at++;
        } while (dec8(menu_work + 1) != 0);
        inc8(menu_work + 2);
        step = rd8(menu_work + 2);
        if (step >= HALF) {
            wr8(menu_work, TAKE_LIGHT);
        }
    } while (step < STEPS);
}
