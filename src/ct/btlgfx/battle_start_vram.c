/* Battle start, picture memory: the fonts, window tiles and tile maps that go to video RAM, one step a
   frame. */
#include "ct.h"

/* The channel's kind of copy: two bytes at a time to the video RAM's data port. */
static void set_vram_copy(void)
{
    wr8(DMAP7, 0x01);
    wr8(BBAD7, 0x18);
}

/* Starts a copy to a video RAM word address. The source bank is what the channel already holds. */
static void copy_to_vram(u16 source, u16 size, u16 vram)
{
    wr8(A1T7L, LO(source));
    wr8(A1T7H, HI(source));
    wr8(DAS7L, LO(size));
    wr8(DAS7H, HI(size));
    wr8(VMADDL, LO(vram));
    wr8(VMADDH, HI(vram));
    wr8(MDMAEN, 0x80);
}

/* The same, with the source bank written between the source's address and the size. */
static void copy_bank_to_vram(u8 bank, u16 source, u16 size, u16 vram)
{
    wr8(A1T7L, LO(source));
    wr8(A1T7H, HI(source));
    wr8(A1B7, bank);
    wr8(DAS7L, LO(size));
    wr8(DAS7H, HI(size));
    wr8(VMADDL, LO(vram));
    wr8(VMADDH, HI(vram));
    wr8(MDMAEN, 0x80);
}

/*
 * @routine CC:E000 BattleGfxStartVramStep
 * WHAT IT DOES: Sends the battle's font, window tiles and first tile maps to video RAM while the battle
 * starts, one part each time it is called.
 * HOW: A step number says which part is next. 0 is nothing to do yet. 1 sends the font (4 KB) and two rows of
 * small tiles; 2 sends the window tile map, two empty tile rows, the panel's tile map and four more tiles; 3
 * sends the tile map of the lower window and 3 KB of sprite tiles. Each step moves the number on; from 4 on
 * it does nothing.
 * WAITS: no. It is meant for the vertical blank, when video RAM can be written.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxStartVramStep(void)
{
    enum { FONT_STEP = 1, WINDOW_STEP = 2, SPRITE_STEP = 3 };
    u8 step = rd8(start_copy_step);

    if (step == 0) {
        return;
    }
    if (step == FONT_STEP) {
        set_vram_copy();
        copy_bank_to_vram(BANK(battle_font), PTR(battle_font), 0x1000, 0x5800);
        copy_bank_to_vram(BANK(panel_tiles_upper), PTR(panel_tiles_upper), 0x0040, 0x0060);
        copy_bank_to_vram(BANK(panel_tiles_lower), PTR(panel_tiles_lower), 0x0040, 0x0020);
        inc8(start_copy_step);
        return;
    }
    if (step == WINDOW_STEP) {
        set_vram_copy();
        copy_bank_to_vram(0x00, PTR(command_window_map), 0x0780, 0x7820);
        copy_bank_to_vram(BANK(empty_tiles), PTR(empty_tiles), 0x0040, 0x0160);
        copy_bank_to_vram(BANK(empty_tiles), PTR(empty_tiles), 0x0040, 0x0120);
        copy_bank_to_vram(BANK(path_maps_or_message_map), PTR(path_maps_or_message_map), 0x01C0, 0x7B00);
        copy_bank_to_vram(BANK(panel_window_map + 192), PTR(panel_window_map + 192), 0x0040, 0x7800);
        BattleGfxSendMarkerTiles();
        inc8(start_copy_step);
        return;
    }
    if (step == SPRITE_STEP) {
        set_vram_copy();
        copy_bank_to_vram(0x00, PTR(lower_window_map), 0x0180, 0x7A00);
        set_vram_copy();
        copy_bank_to_vram(BANK(effect_tile_buffer), PTR(effect_tile_buffer), 0x0C00, 0x1800);
        inc8(start_copy_step);
    }
}

/*
 * @routine CC:E22E BattleGfxSendMarkerTiles
 * WHAT IT DOES: Sends two tiles, each in an upper and a lower half, to the start of the sprite tiles in video
 * RAM.
 * HOW: Two copies of 64 bytes out of the font bank, to words $0000 and $0100: the two halves lie one tile row
 * apart.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSendMarkerTiles(void)
{
    set_vram_copy();
    copy_bank_to_vram(BANK(small_sprite_1_upper), PTR(small_sprite_1_upper), 0x0040, 0x0000);
    copy_to_vram(PTR(small_sprite_1_lower), 0x0040, 0x0100);
}

/*
 * @routine CC:E290 BattleGfxSendSpareMarkerTiles
 * WHAT IT DOES: Sends the next two tiles of the same set to video RAM, beside the ones the battle does send.
 * HOW: Two copies of 64 bytes, to words $0060 and $0160. The kind of copy and the source bank are left from
 * whatever used the channel last. Nothing is known to call this.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxSendSpareMarkerTiles(void)
{
    copy_to_vram(PTR(small_sprite_2_upper), 0x0040, 0x0060);
    copy_to_vram(PTR(small_sprite_2_lower), 0x0040, 0x0160);
}
