/* The short orders that shake the screen or let its colours flash, taken apart into the tables that the
   frame's work runs from. */
#include "ct.h"

/*
 * @routine D1:F67A BattleGfxScreenOrder
 * WHAT IT DOES: Begins a flash of colours, begins a shake of the screen, or stops the shake.
 * HOW: The order's first byte has the kind in its high four bits: 0 to 3 a flash, 4 a shake, 5 stop.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the order in scratch. Exit: a, high byte as the routine leaves it.
 */
u16 BattleGfxScreenOrder(u16 a)
{
    u16 kind = (u16)((a & 0xFF00) | (rd8(shake_setting) & 0xF0) >> 3);

    return BattleGfxScreenOrderKind(kind, kind);
}

/*
 * @routine D1:F692 BattleGfxStopShake
 * WHAT IT DOES: Stops the screen's shake.
 * HOW: Turns both directions off, and the layers that take part.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxStopShake(void)
{
    wr8(shake_x_on, 0);
    wr8(shake_y_on, 0);
    wr8(shake_layers, 0);
}

/* One direction of a shake: how often it takes a new way, how often its strength changes, and the strengths
   it goes to and from. */
static void set_direction(u16 high, u32 rates, u32 strengths, u32 direction)
{
    u8 value;

    value = (rd8(rates) & 0x1C) >> 2;
    wr8(direction + 3, rd8(shake_way_frames + (high | value)));
    wr8(direction + 2, 0);
    value = rd8(rates) >> 5;
    wr8(direction + 5, rd8(shake_strength_frames + (high | value)));
    wr8(direction + 4, 0);
    wr8(direction + 7, rd8(strengths) & 0x0F);
    wr8(direction + 6, rd8(strengths) >> 4);
}

/*
 * @routine D1:F6B4 BattleGfxStartShake
 * WHAT IT DOES: Begins a shake of the screen, sideways and up and down, each with its own speed and strength.
 * HOW: The order has two bytes for each direction. In the first, two bits say which layers take part and also
 * turn the direction on, three bits are the number of frames between new ways and three the number between
 * changes of the strength, all through small tables. The second holds the strength at the end and at the
 * beginning.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the order in scratch. Exit: nothing.
 */
void BattleGfxStartShake(u16 a)
{
    u16 high = a & 0xFF00;
    u8 layers;

    BattleGfxStopShake();
    set_direction(high, shake_setting + 1, screen_scratch_offset, shake_x_on);
    set_direction(high, screen_scratch_offset + 1, tile_unpack_pointer, shake_y_on);
    layers = rd8(shake_setting + 1) & 0x03;
    wr8(tiles_built, rd8(shake_layers_across + (high | layers)));
    layers = rd8(screen_scratch_offset + 1) & 0x03;
    layers = rd8(shake_layers_down + (high | layers));
    wr8(shake_layers, layers | rd8(tiles_built));
    wr8(shake_x_on, rd8(shake_setting + 1) & 0x03);
    wr8(shake_y_on, rd8(screen_scratch_offset + 1) & 0x03);
}

/* Makes a level of the flash the full one, if it is not 0. */
static void level_to_full(u32 level)
{
    wr8(level, rd8(level) != 0 ? 0x80 : 0x00);
}

/* Makes a level of the flash the full one, if it is 0. */
static void level_from_none(u32 level)
{
    u8 now = rd8(level);

    wr8(level, now != 0 ? now : 0x80);
}

static void swap_levels(u32 one, u32 other)
{
    u8 first = rd8(one);

    wr8(one, rd8(other));
    wr8(other, first);
}

/*
 * @routine D1:F74D BattleGfxStartFlash
 * WHAT IT DOES: Begins a flash of the battle's colours: fills in two records for the palettes' animations.
 * HOW: The first byte picks the last bytes of each record from a table. The second byte gives the rest: bit 6
 * the direction, three bits the range of colours, three bits the pace. With bit 7 set the two levels of each
 * record are made full, or full only where they were none; and with bit 6 set they change places. A count
 * tells the frame's work that the records are ready.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the order in scratch. Exit: a, high byte 0.
 */
u16 BattleGfxStartFlash(u16 a)
{
    enum { ON = 0x40, BACK = 0x10, BACKWARDS = 0x40, FULL_LEVELS = 0x80 };
    u16 from = (u16)((a & 0xFF00) | (rd8(shake_setting) & 0xF0));
    u16 at;
    u8 value;

    for (at = 0; at != 8; at++) {
        wr8(ordered_colour_changes + 1 + at, rd8(flash_background + from));
        wr8(ordered_colour_changes + 13 + at, rd8(flash_sprites + from));
        from++;
    }
    value = (rd8(shake_setting + 1) & BACKWARDS) != 0 ? ON | BACK : ON;
    wr8(ordered_colour_changes, value);
    wr8(ordered_colour_changes + 12, value);
    value = rd8(shake_setting + 1) & 0x07;
    wr8(ordered_colour_changes + 6, value);
    wr8(ordered_colour_changes + 18, value);
    from = (rd8(shake_setting + 1) & 0x38) >> 1;
    wr8(ordered_colour_changes + 4, rd8(flash_colour_ranges + from));
    wr8(ordered_colour_changes + 5, rd8(flash_colour_ranges + 1 + from));
    wr8(ordered_colour_changes + 16, rd8(flash_colour_ranges + 2 + from));
    wr8(ordered_colour_changes + 17, rd8(flash_colour_ranges + 3 + from));
    from = (rd8(shake_setting + 1) & 0x38) >> 2;
    wr8(ordered_colour_changes + 3, rd8(flash_paces + from));
    wr8(ordered_colour_changes + 15, rd8(flash_paces + 1 + from));

    if (rd8(shake_setting + 1) & FULL_LEVELS) {
        if ((rd8(shake_setting + 1) & BACKWARDS) == 0) {
            level_to_full(ordered_colour_changes + 7);
            level_to_full(ordered_colour_changes + 8);
            level_to_full(ordered_colour_changes + 19);
            level_to_full(ordered_colour_changes + 20);
            inc8(colour_order);
            return 0;
        }
        level_from_none(ordered_colour_changes + 7);
        level_from_none(ordered_colour_changes + 8);
        level_from_none(ordered_colour_changes + 19);
        level_from_none(ordered_colour_changes + 20);
    }
    if ((rd8(shake_setting + 1) & BACKWARDS) != 0) {
        swap_levels(ordered_colour_changes + 7, ordered_colour_changes + 8);
        swap_levels(ordered_colour_changes + 19, ordered_colour_changes + 20);
    }
    inc8(colour_order);
    return 0;
}
