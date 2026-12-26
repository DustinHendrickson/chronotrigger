/*
 * What battle sends to the picture hardware in the vertical blank: sprites, palettes, the figures' tiles and
 * one window tile map; and the small routines that say which window tile map goes next.
 */
#include "ct.h"

enum { START_CHANNEL_7 = 0x80 };

/* Starts a copy that sends one of the frames' tile sets, made of up to two pieces. entry is twice its
   number. */
static void send_figure_tiles(u16 entry)
{
    u16 length;

    wr8(DMAP7, 0x01);
    wr8(BBAD7, 0x18);
    wr8(A1T7L, rd8(figure_set_first_source + entry));
    wr8(A1T7H, rd8(figure_set_first_source + 1 + entry));
    wr8(A1B7, 0x7E);
    wr16(DAS7L, rd16(figure_set_first_size + entry));
    wr16(VMADDL, rd16(figure_set_first_vram + entry));
    wr8(MDMAEN, START_CHANNEL_7);

    wr8(A1T7L, rd8(figure_set_second_source + entry));
    wr8(A1T7H, rd8(figure_set_second_source + 1 + entry));
    length = rd16(figure_set_second_size + entry);
    if (length != 0) {
        wr16(DAS7L, length);
        wr16(VMADDL, rd16(figure_set_second_vram + entry));
        wr8(MDMAEN, START_CHANNEL_7);
    }
}

/* Sends the tiles that the figure whose turn it is has waiting, if it is of one of the three small sizes. */
static void send_acting_figure(void)
{
    u16 figure;
    u16 entry;

    wr8(picture_send_state, 0);
    figure = rd8(picture_fighter);
    if (rd8(battler_sizes + figure) >= 3) {
        return;
    }
    entry = (u8)(figure << 1);
    wr8(DMAP7, 0x01);
    wr8(BBAD7, 0x18);
    wr8(A1T7L, rd8(picture_upper_buffers + entry));
    wr8(A1T7H, rd8(picture_upper_buffers + 1 + entry));
    wr8(A1B7, 0x7E);
    wr8(DAS7L, rd8(picture_upper_sizes + entry));
    wr8(DAS7H, rd8(picture_upper_sizes + 1 + entry));
    wr8(VMADDL, rd8(picture_upper_vram + entry));
    wr8(VMADDH, rd8(picture_upper_vram + 1 + entry));
    wr8(MDMAEN, START_CHANNEL_7);
    wr8(A1T7L, rd8(picture_lower_buffers + entry));
    wr8(A1T7H, rd8(picture_lower_buffers + 1 + entry));
    wr8(DAS7L, rd8(picture_lower_sizes + entry));
    wr8(DAS7H, rd8(picture_lower_sizes + 1 + entry));
    wr8(VMADDL, rd8(picture_lower_vram + entry));
    wr8(VMADDH, rd8(picture_lower_vram + 1 + entry));
    wr8(MDMAEN, START_CHANNEL_7);
}

/*
 * @routine CF:E300 BattleGfxBlankTransfers
 * WHAT IT DOES: Everything battle copies to the picture hardware in one vertical blank: the sprite list, a
 * window tile map if one waits, the panel's tile map if it changed, all colours, and tiles of the figures.
 * HOW: All on channel 7, in that order. While no action is being shown and the main program allows it, the
 * figures' tiles go out in turn, one of four sets a frame, each in one or two pieces. While an action is
 * shown, the figure that acts sends its own two pieces when its picture has changed. A countdown can ask for
 * the first set once more.
 * WAITS: no. It must run in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxBlankTransfers(void)
{
    u8 changed;

    /* The sprite list, $220 bytes. */
    wr8(DMAP7, 0x00);
    wr8(BBAD7, 0x04);
    wr8(A1T7L, LO(PTR(sprite_table)));
    wr8(A1T7H, HI(PTR(sprite_table)));
    wr8(A1B7, 0x00);
    wr8(DAS7L, 0x20);
    wr8(DAS7H, 0x02);
    wr8(OAMADDL, 0);
    wr8(MDMAEN, START_CHANNEL_7);

    /* A window tile map somebody asked for. */
    if (rd8(window_map_waits) != 0) {
        wr8(DMAP7, rd8(map_transfer_kind));
        wr8(BBAD7, rd8(map_transfer_register));
        wr8(A1T7L, rd8(map_transfer_source_low));
        wr8(A1T7H, rd8(map_transfer_source_high));
        wr8(A1B7, rd8(map_transfer_bank));
        wr8(DAS7L, rd8(map_transfer_size_low));
        wr8(DAS7H, rd8(map_transfer_size_high));
        wr8(VMADDL, rd8(map_transfer_vram_low));
        wr8(VMADDH, rd8(map_transfer_vram_high));
        wr8(MDMAEN, START_CHANNEL_7);
        wr8(window_map_waits, 0);
    }

    /* The panel's tile map. */
    if (rd8(panel_map_changed) != 0) {
        wr8(DMAP7, 0x01);
        wr8(BBAD7, 0x18);
        wr8(A1T7L, LO(PTR(lower_window_map)));
        wr8(A1T7H, HI(PTR(lower_window_map)));
        wr8(A1B7, 0x00);
        wr8(DAS7L, 0x80);
        wr8(DAS7H, 0x01);
        wr8(VMADDL, 0x00);
        wr8(VMADDH, 0x7A);
        wr8(MDMAEN, START_CHANNEL_7);
        wr8(panel_map_changed, 0);
    }

    /* All 256 colours. */
    wr8(DMAP7, 0x00);
    wr8(BBAD7, 0x22);
    wr8(A1T7L, LO(PTR(shown_palettes)));
    wr8(A1T7H, HI(PTR(shown_palettes)));
    wr8(A1B7, 0x7E);
    wr8(DAS7L, 0x00);
    wr8(DAS7H, 0x02);
    wr8(CGADD, 0);
    wr8(MDMAEN, START_CHANNEL_7);

    /* One of the four sets of figure tiles, while nobody acts. */
    if (rd8(action_playing) == 0 && rd8(figure_tiles_allowed) != 0) {
        send_figure_tiles((u8)(rd8(figure_tile_turn) << 1));
        inc8(figure_tile_turn);
        if (rd8(figure_tile_turn) == 4) {
            wr8(figure_tile_turn, 0);
        }
    }

    changed = rd8(picture_send_state);
    if (changed == 1) {
        send_acting_figure();
    }

    if (rd8(tiles_resend_countdown) != 0 && dec8(tiles_resend_countdown) == 0) {
        send_figure_tiles(0);
    }
}

/* Asks for a window tile map of $180 bytes to go to video RAM at $7820 in the next vertical blank. */
static void ask_for_window_map(u8 bank, u16 source)
{
    wr8(map_transfer_kind, 0x01);
    wr8(map_transfer_register, 0x18);
    wr8(map_transfer_source_low, LO(source));
    wr8(map_transfer_source_high, HI(source));
    wr8(map_transfer_bank, bank);
    wr8(map_transfer_size_low, 0x80);
    wr8(map_transfer_size_high, 0x01);
    wr8(map_transfer_vram_low, 0x20);
    wr8(map_transfer_vram_high, 0x78);
    wr8(window_map_waits, 0x80);
}

/*
 * @routine CF:FD02 BattleGfxAskPanelMap
 * WHAT IT DOES: Has the lower window's own tile map, the one with the party's figures, sent in the next
 * vertical blank.
 * HOW: Fills in the first of the waiting transfers and marks it.
 * WAITS: no.
 * Entry: nothing. Exit: a, high byte 0.
 */
u16 BattleGfxAskPanelMap(void)
{
    ask_for_window_map(0x00, PTR(command_window_map));
    return 0;
}

/*
 * @routine CF:FD36 BattleGfxAskSpareMap
 * WHAT IT DOES: Has the second tile map for the lower window sent in the next vertical blank.
 * HOW: Fills in the first of the waiting transfers and marks it.
 * WAITS: no.
 * Entry: nothing. Exit: a, high byte 0.
 */
u16 BattleGfxAskSpareMap(void)
{
    ask_for_window_map(0x7E, PTR(shown_list_map));
    return 0;
}

/*
 * @routine CF:FD6A BattleGfxAskCommandMap
 * WHAT IT DOES: Has the third tile map for the lower window, the one the command menus draw in, sent in the
 * next vertical blank.
 * HOW: Fills in the first of the waiting transfers and marks it.
 * WAITS: no.
 * Entry: nothing. Exit: a, high byte 0.
 */
u16 BattleGfxAskCommandMap(void)
{
    ask_for_window_map(0x00, PTR(command_window_map + 448));
    return 0;
}
