/* Where a battle begins and where it ends: clearing its work RAM, and handing places and palettes back to the
   field. */
#include "ct.h"

enum { MEMBERS = 3, ENEMIES = 8 };

/*
 * @routine CF:FB65 BattleGfxOpen
 * WHAT IT DOES: The start of a battle: loads the battle's screen, clears the display's work RAM and goes on
 * into the battle itself.
 * HOW: Two stretches are cleared, words from the top down: the display's big tables, and the second half of
 * the first page. If the field asks for it, each member gets a byte that the field has set for the character.
 * The registers pushed here are pulled at the battle's end, when the last routine goes back for this one.
 * WAITS: only in the routines it calls.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxOpen(void)
{
    u16 at;
    u16 member;
    u16 kind;
    u8 flags;

    wr8(battle_frame_awaited, 0);
    wr8(battle_frame_awaited_2, 0);
    wr8(window_map_waits, 0);
    wr8(start_copy_step, 0);
    wr8(window_layout_wanted, (rd8(battle_setup_flags) & 0x02) >> 1);
    BattleGfxScreenStartEntry();

    at = VER(0x7FEB, 0x7FBB);
    do {
        wr16(effect_tile_buffer + at, 0);
        at -= 2;
    } while (!(at & 0x8000));
    at = 0x006A;
    do {
        wr16(DP(gfx_work_1, at), 0);
        at -= 2;
    } while (!(at & 0x8000));

    wr8(battle_wanted_brightness, 0x0F);
    wr8(sprite_priority_bits, (rd8(battle_setup_flags) & 0x10) | 0x20);
    flags = rd8(party_extra_flags) & 0x01;
    wr8(member_extra_on, flags);
    if (flags != 0) {
        member = MEMBERS;
        while (member-- != 0) {
            kind = rd8(party_members + member) & 0x07;
            wr8(fighter_sits_out + member, rd8(party_extra_marks + kind));
        }
        wr8(no_escape, (rd8(party_extra_flags) & 0x02) ^ 0x02);
    }
    BattleEnter();
}

/* A figure's place as the field keeps it: tiles across and down, and the points past them. */
static void hand_back_place(u32 record, u32 across, u32 down)
{
    wr8(record, BattleGfxWholeTiles(rd8(across)));
    wr8(record + 2, rd8(across) & 0x0F);
    wr8(record + 1, BattleGfxWholeTiles(rd8(down)));
    wr8(record + 3, rd8(down) & 0x0F);
}

/* What the menus' pointers stood on, kept for each character for the next battle, as the settings ask. */
static void keep_pointers(void)
{
    u16 member = MEMBERS;
    u16 record;
    u8 character;

    while (member-- != 0) {
        character = rd8(party_members + member);
        if (character & 0x80) {
            continue;
        }
        record = (u8)(character << 2);
        if (rd8(keep_command_cursor) != 0) {
            wr8(kept_menu_cursors + record, rd8(recalled_command_cursors + member));
        }
        if (rd8(keep_list_cursors) != 0) {
            wr8(kept_menu_cursors + 1 + record, rd8(recalled_tech_scrolls + member));
            wr8(kept_menu_cursors + 2 + record, rd8(recalled_tech_rows + member));
            wr8(kept_menu_cursors + 3 + record, rd8(recalled_techs + member));
        }
    }
    if (rd8(keep_list_cursors) != 0) {
        wr8(kept_item_list_top, rd8(item_list_top));
        wr8(kept_item_hand_row, rd8(item_hand_row));
    }
}

/*
 * @routine CF:FBE5 BattleGfxClose
 * WHAT IT DOES: The end of a battle: gives the party its own colours back, tells the field where everybody
 * stands and which way they look, keeps the menus' pointers, and lifts everybody who has fallen to 1 hit
 * point.
 * HOW: It lets frames go by until all four sets of figure tiles have been sent, so that the pictures are
 * whole. The party's records on the field's side are five bytes long and the enemies' twelve. Seven character
 * records are looked at for hit points. At the end it pulls what the battle's start had pushed and goes back
 * for it.
 * WAITS: for the vertical blank, a frame at a time.
 * Entry: a, high byte used (0 in use). Exit: nothing.
 */
void BattleGfxClose(u16 a)
{
    enum { PALETTE_BYTES = 0x18, CHARACTERS = 7, LAST_TILE_SET = 3 };
    u16 high = a & 0xFF00;
    u16 member;
    u16 enemy;
    u16 colour;
    u16 count;
    u16 record;

    wr16(gfx_work_1, MEMBERS - 1);
    do {
        member = rd16(gfx_work_1);
        wr8(member_glow + member, 0);
        colour = (u16)(high | (u8)(rd8(battler_palettes + member) << 4));
        for (count = 0; count < PALETTE_BYTES; count++) {
            wr8(shown_sprite_palettes + 2 + colour, rd8(sprite_palettes + 2 + colour));
            colour++;
        }
    } while (!(dec8(gfx_work_1) & 0x80));

    for (member = 0; member != MEMBERS; member++) {
        record = member * 5;
        hand_back_place(battle_party_places + record, fighter_x + member, fighter_y + member);
        wr8(battle_party_places + 4 + record, rd8(shown_directions + member));
    }
    for (enemy = 0; enemy != ENEMIES; enemy++) {
        record = enemy * 12;
        hand_back_place(battle_enemy_records + record, fighter_x + 3 + enemy, fighter_y + 3 + enemy);
        wr8(battle_enemy_records + 4 + record, rd8(shown_directions + 3 + enemy));
    }
    keep_pointers();

    do {
        wr8(figure_tiles_allowed, 0);
        BattleGfxCloseWaitFrame();
        inc8(figure_tiles_allowed);
        BattleGfxCloseWaitFrame();
    } while (rd8(figure_tile_turn) != LAST_TILE_SET);
    wr8(figure_tiles_allowed, 0);
    wr8(sprite_high_table, 0xFF);
    BattleGfxCloseWaitFrame();

    count = CHARACTERS;
    while (count-- != 0) {
        record = rd16(character_record_places + 2 * count);
        if (rd16(character_hit_points + record) == 0) {
            inc16(character_hit_points + record);
        }
    }
    BattleGfxScreenEndEntry(0);
}

/*
 * @routine CF:FCF6 BattleGfxWholeTiles
 * WHAT IT DOES: Turns a place in points into whole tiles of sixteen.
 * HOW: The high four bits.
 * WAITS: no.
 * Entry: a, the place. Exit: the tiles.
 */
u8 BattleGfxWholeTiles(u8 a)
{
    return a >> 4;
}

/*
 * @routine CF:FCFB BattleGfxCloseWaitFrame
 * WHAT IT DOES: Waits until the battle's next frame has been made.
 * HOW: Sets a flag that the frame's work clears.
 * WAITS: for the vertical blank's work to clear the flag.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxCloseWaitFrame(void)
{
    inc8(battle_frame_awaited);
    while (rd8(battle_frame_awaited) != 0) {
    }
}
