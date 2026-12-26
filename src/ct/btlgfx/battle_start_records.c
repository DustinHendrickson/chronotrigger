/* Battle start, variables: clears what the battle's pictures work with and fills in the party, the enemies,
   their names and the lists of what each member can do. */
#include "ct.h"

enum {
    PARTY_SIZE = 3,
    ENEMY_SLOTS = 8,
    BATTLERS = PARTY_SIZE + ENEMY_SLOTS,
    NOBODY = 0x80,              /* top bit of a member or enemy number: the place is empty */
    NONE = 0xFF,
    BLANK_TILE = 0xFF,
    WINDOW_TILE_MARKS = 0x29,   /* palette and priority of a window tile */
    NAME_LETTERS = 5,           /* letters of a character's name */
    ENEMY_NAME_SPAN = VER(12, 8),
    TECH_LIST_LENGTH = 0x14
};

/* Writes `last` + 1 bytes, from the last one down. */
static void fill_down(u32 place, u16 last, u8 value)
{
    int i;

    for (i = last; i >= 0; i--) {
        wr8(place + (u32)i, value);
    }
}

static void copy_bytes(u32 to, u32 from, u16 count)
{
    u16 i;

    for (i = 0; i < count; i++) {
        wr8(to + i, rd8(from + i));
    }
}

/* Everything with a fixed first value: queues, cursors, the timers of the eleven battlers. */
static void clear_battle_places(void)
{
    int i;
    u8 value, setting;

    wr8(battle_records_prepared, 0x40);
    fill_down(enemy_frame_waits, 3, 1);
    fill_down(enemy_frame_waits_last_four, 3, 2);
    wr8(WMADDH, 0);
    fill_down(battle_field_places, 0xFF, 0);
    wr8(partner_target_mark, NONE);
    wr8(command_queue, NONE);
    wr8(command_queue + 1, NONE);
    wr8(command_queue + 2, NONE);
    wr8(command_queue + 3, NONE);
    wr8(battle_mark_95d2, NONE);
    wr8(drawn_item_row, NONE);
    wr8(sort_step, NONE);
    wr8(command_window_members, NONE);
    wr8(command_window_members + 1, NONE);
    wr8(command_window_members + 2, NONE);
    wr8(command_window_members + 3, NONE);
    wr8(active_window, NONE);
    wr8(drawn_window, NONE);
    wr8(panel_member_turn, NONE);
    fill_down(active_menu_member, 4, NONE);
    fill_down(tech_lists, 0x101, NONE);
    for (i = ENEMY_SLOTS - 1; i >= 0; i--) {
        wr8(enemy_walk_kinds + (u32)i, NONE);
        wr8(enemy_walk_targets + (u32)i, NONE);
        wr8(enemy_palettes + (u32)i, NONE);
        wr8(listed_enemy_kinds + (u32)i, NONE);
        wr8(sprite_leader + (u32)i, NONE);
    }
    for (i = BATTLERS - 1; i >= 0; i--) {
        wr8(shown_directions + (u32)i, NONE);
        wr8(wanted_state_looks + (u32)i, NONE);
        wr8(shown_state_looks + (u32)i, NONE);
    }
    fill_down(window_cursor_marks, 6, NONE);
    wr8(start_frame_countdown, 8);
    wr8(cursor_sprite_marks, 2);
    wr8(busy_battler, 3);
    wr8(battle_mode_setting, (rd8(game_settings) & 0x40) ^ 0x40);
    setting = rd8(game_settings + 2);
    wr8(gauge_style, rd8(gauge_style_by_setting + setting));
    wr8(keep_command_cursor, rd8(message_settings) & 0x40);
    wr8(keep_list_cursors, rd8(message_settings) & 0x80);
    wr8(help_window_setting, rd8(game_settings) & 0x80);
    fill_down(enemy_walk_marks, 0x0E, NONE);
    wr8(fighter_name_numbers + 4, 0);
    for (i = PARTY_SIZE - 1; i >= 0; i--) {
        wr8(fighter_body_dx + (u32)i, 0);
        wr8(fighter_body_dy + (u32)i, 0xF0);
    }
    for (i = PARTY_SIZE - 1; i >= 0; i--) {
        wr8(fighter_half_widths + (u32)i, 8);
        wr8(fighter_box_heights + (u32)i, 8);
    }
    for (i = PARTY_SIZE - 1; i >= 0; i--) {
        wr8(fighter_usual_speed + (u32)i, 2);
        wr8(fighter_usual_delay + (u32)i, 1);
    }
    fill_down(enemy_walk_countdowns, 0x0F, 0x20);
    value = rd8(sprite_priority_bits);
    for (i = BATTLERS - 1; i >= 0; i--) {
        wr8(battler_priorities + (u32)i, value);
        wr8(battler_usual_priorities + (u32)i, value);
    }
    for (i = ENEMY_SLOTS - 1; i >= 0; i--) {
        wr8(sprite_priorities + (u32)i, value);
        wr8(sprite_usual_priorities + (u32)i, value);
    }
}

/* Tables by sprite number, 512 long: the bit pair in the sprites' high table to set and to keep, and which
   byte of a sixteenth it is. */
static void make_sprite_tables(void)
{
    u16 i, at;
    u8 sprite, bits;

    for (at = 0; at != 0x200; at += 16) {
        for (sprite = 0; sprite < 4; sprite++) {
            bits = rd8(sprite_x_bit_by_place + sprite);
            for (i = 0; i < 4; i++) {
                wr8(sprite_high_x_bits + at + sprite * 4u + i, bits);
            }
            bits = rd8(sprite_keep_bits_by_place + sprite);
            for (i = 0; i < 4; i++) {
                wr8(sprite_high_keep_bits + at + sprite * 4u + i, bits);
            }
        }
    }
    fill_down(member_square_marks, BATTLERS - 1, 0xC0);
    for (i = 0; i != 0x200; i++) {
        wr8(sprite_high_offsets + i, LO(i >> 4));
    }
}

/* Which squares of the 16 by 16 battle field can be stood on: a fixed frame, then the walls of the place
   itself. */
static void make_field_squares(void)
{
    u16 at = 0;
    int i;
    u8 upper, bits, frame;

    for (i = 0; i < 0x20; i++) {
        wr8(ground_map + at++, rd8(field_edge_squares + (u32)i));
    }
    wr8(gfx_work_1, 11);
    do {
        for (i = 0; i < 0x10; i++) {
            wr8(ground_map + at++, rd8(field_middle_squares + (u32)i));
        }
    } while (dec8(gfx_work_1) != 0);
    for (i = 0; i < 0x30; i++) {
        wr8(ground_map + at++, rd8(field_edge_squares + (u32)i));
    }
    for (i = 0xFF; i >= 0; i--) {
        wr8(gfx_work_1, (rd8(battle_square_walls + 256 + (u32)i) & 0x80) >> 1);
        bits = rd8(battle_square_walls + (u32)i) & 0x80;
        upper = rd8(gfx_work_1);
        frame = rd8(ground_map + (u32)i);
        wr8(ground_map + (u32)i, bits | upper | frame);
    }
}

/* Blank tiles in a tile map, `size` bytes of it. */
static void blank_window(u32 map, u16 size)
{
    u16 i;

    for (i = 0; i != size; i += 2) {
        wr8(map + i, 0);
        wr8(map + 1 + i, WINDOW_TILE_MARKS);
    }
}

/* Sixteen tiles with rising numbers in the tile map of the marks above the windows. */
static void number_tiles(u16 at, u8 first)
{
    u8 i;

    for (i = 0; i < 16; i++) {
        wr8(path_maps_or_message_map + at + i * 2u, (u8)(first + i));
    }
}

static void make_window_maps(void)
{
    u16 i;

    blank_window(list_window_map, 0x500);
    blank_window(shown_list_map, 0x180);
    blank_window(command_window_map, 0x4C0);
    copy_bytes(lower_window_map, lower_window_map_source, 0x180);
    for (i = 0; i != 0x100; i += 2) {
        wr8(path_maps_or_message_map + i, BLANK_TILE);
        wr8(path_maps_or_message_map + 1 + i, WINDOW_TILE_MARKS);
    }
    number_tiles(0x40, 0x00);
    number_tiles(0x60, 0x30);
    number_tiles(0x80, 0x10);
    number_tiles(0xA0, 0x40);
    copy_bytes(panel_window_map, panel_window_map_source, 0xC0);
    for (i = 0xC0; i != 0x200; i += 2) {
        wr8(panel_window_map + i, BLANK_TILE);
        wr8(panel_window_map + 1 + i, WINDOW_TILE_MARKS);
    }
}

/* Turns `count` names of five letters into two rows each: the letters, and the marks above them. */
static void make_name_rows(u32 names, u32 rows, u8 count)
{
    u16 at, done;
    u8 i, number;

    wr16(gfx_work_1, 0);
    do {
        number = rd8(gfx_work_1);
        at = rd8(name_letter_offsets + number);
        copy_bytes(text_letters, names + at, NAME_LETTERS);
        wr8(text_letters + 5, 0);
        done = BattleGfxSplitText();
        number = rd8(gfx_work_1);
        at = rd8(name_row_offsets + W(HI(done), number));
        at = W(HI(done), at);
        for (i = 0; i < NAME_LETTERS; i++) {
            wr8(rows + at++, rd8(text_letters + i));
        }
        for (i = 0; i < NAME_LETTERS; i++) {
            wr8(rows + at++, rd8(text_marks + i));
        }
        inc8(gfx_work_1);
    } while (rd8(gfx_work_1) != count);
}

/* All characters' names, then the party's in party order. Notes where Frog and Magus stand in the party. */
static void make_names(void)
{
    enum { ALL_CHARACTERS = 7, NAME_RECORD = 6, FROG = 4, MAGUS = 6 };
    u16 from, to, member;
    u8 who, v, whose;

    from = 0;
    to = 0;
    do {
        copy_bytes(all_name_letters + to, character_names + from, NAME_LETTERS);
        from += NAME_RECORD;
        to += NAME_LETTERS;
    } while (to != ALL_CHARACTERS * NAME_LETTERS);
    make_name_rows(all_name_letters, all_name_rows, ALL_CHARACTERS);

    wr16(gfx_work_1, 0);
    wr16(gfx_work_2, 0);
    do {
        member = rd16(gfx_work_1);
        who = rd8(party_members + member);
        if (!(who & NOBODY)) {
            who &= 7;
            if (who == FROG) {
                wr16(frog_equipment_offset, member);
            } else if (who == MAGUS) {
                wr16(magus_place, member);
                inc8(magus_present);
            }
            whose = rd8(character_name_offsets + who);
            to = rd16(gfx_work_2);
            copy_bytes(party_name_letters + to, character_names + whose, NAME_LETTERS);
            member = rd16(gfx_work_1);
            inc8(fighter_present + member);
        }
        inc8(gfx_work_1);
        v = (u8)(rd8(gfx_work_2) + NAME_LETTERS);
        wr8(gfx_work_2, v);
    } while (v != PARTY_SIZE * NAME_LETTERS);
    /* from here on it is the offset of Frog's equipment, 5 bytes a member */
    v = (u8)(rd8(frog_equipment_offset) << 2);
    wr8(frog_equipment_offset, (u8)(v + rd8(frog_equipment_offset)));
    make_name_rows(party_name_letters, party_name_rows, PARTY_SIZE);
}

/* The windows' colours, the colours of the members' weapons, and the copy of all colours that effects start
   from. */
static void make_palettes(void)
{
    enum { COLOURS_SIZE = 6 };
    u16 from, to;
    int i;
    u8 value, which;

    copy_bytes(screen_palettes + 16, window_palette_a, 8);
    copy_bytes(screen_palettes + 24, window_palette_b, 8);
    copy_bytes(sprite_palettes + 58, panel_colours, 6);
    for (i = 0x1FF; i >= 0; i--) {
        wr8(shown_palettes + (u32)i, rd8(screen_palettes + (u32)i));
    }
    for (i = 0; i < PARTY_SIZE; i++) {
        value = (u8)(0x0A + i * 2);
        wr8(fighter_palettes + (u32)i, value);
        wr8(battler_palettes + (u32)i, value);
    }
    wr16(gfx_work_2, 0);
    wr16(gfx_work_3, 0);
    do {
        which = rd8(party_equipment + rd16(gfx_work_2));
        from = rd8(weapon_colour_sets + which);
        wr16(gfx_work_1, from);
        from = (u16)(from << 1);
        from = (u16)((from + rd16(gfx_work_1)) << 1);
        to = (u8)(rd8(gfx_work_3) << 5);
        wr8(gfx_work_1, COLOURS_SIZE);
        do {
            wr8(shown_sprite_palettes + 186 + to, rd8(weapon_colours + from));
            from++;
            to++;
        } while (dec8(gfx_work_1) != 0);
        wr8(gfx_work_2, (u8)(rd8(gfx_work_2) + 5));
        inc8(gfx_work_3);
    } while (rd8(gfx_work_3) != PARTY_SIZE);
}

/* Where a member's record of techs begins: the pointer goes through work RAM. */
static u16 tech_records(u8 member)
{
    u8 at = (u8)(member << 1);

    wr8(gfx_work_3, rd8(tech_record_starts + at));
    wr8(gfx_work_3 + 1, rd8(tech_record_starts + 1 + at));
    return rd16(gfx_work_3);
}

/* How far a member's list has come, kept between the passes. */
static void keep_list_end(u16 end)
{
    u8 at;

    wr16(gfx_work_3, end);
    at = (u8)(rd8(gfx_work_2 + 1) << 1);
    wr8(DP(gfx_work_4, at), rd8(gfx_work_3));
    wr8(DP(gfx_work_4 + 1, at), rd8(gfx_work_3 + 1));
}

static u16 kept_list_end(void)
{
    u8 at = (u8)(rd8(gfx_work_2 + 1) << 1);

    wr8(gfx_work_3, rd8(DP(gfx_work_4, at)));
    wr8(gfx_work_3 + 1, rd8(DP(gfx_work_4 + 1, at)));
    return rd16(gfx_work_3);
}

/* Puts the techs a member has into the list, each with its place in the record: `places` of them, numbered
   from `first`. Returns the list's new end. */
static u16 list_techs(u32 techs, u16 record, u16 end, u8 first, u8 places)
{
    enum { TECH_RECORD = 7 };
    u8 last = first + places;
    u8 tech;
#if JP
    enum { ODD_FILLER = 0xFB };
    u8 listed;
#endif

    do {
        tech = rd8(techs + record);
        if (tech != NONE) {
            wr8(tech_lists + end, tech);
            wr8(tech_list_places + end, rd8(gfx_work_2));
            end++;
            inc8(gfx_work_10);
        }
        record += TECH_RECORD;
        inc8(gfx_work_2);
    } while (rd8(gfx_work_2) != last);
#if JP
    listed = rd8(gfx_work_10);
    if (listed != places && (listed & 1)) {
        wr8(tech_lists + end, ODD_FILLER);
        end++;
    }
#endif
    return end;
}

/* The heading that follows a member's techs of one kind. */
static u16 list_heading(u16 end, u8 heading)
{
    wr8(tech_lists + end, heading);
    end++;
#if JP
    wr8(tech_lists + end, 0xFE);
    end++;
#endif
    return end;
}

/* The three members' lists of single, double and triple techs, one behind the other. */
static void make_tech_lists(void)
{
    enum { DOUBLES = 0xFC, TRIPLES = 0xFD, FIRST_DOUBLE = 10, TRIPLE = 0x12 };
    u16 record, end, member;
    int i;
    u8 at, who, tech;

    for (i = PARTY_SIZE - 1; i >= 0; i--) {
        at = (u8)(i << 1);
        wr8(gfx_work_1, rd8(tech_record_starts + at));
        wr8(gfx_work_1 + 1, rd8(tech_record_starts + 1 + at));
        record = rd16(gfx_work_1);
        if (!(rd8(double_tech_records + record) & 0x80)) {
            wr8(has_double_techs + (u32)i, 1);
        }
        if (!(rd8(triple_tech_records + record) & 0x80)) {
            wr8(has_triple_tech + (u32)i, 1);
        }
    }

    wr16(gfx_work_1, 0);
    wr16(gfx_work_2, 0);
    do {
        wr8(gfx_work_2, 0);
        wr8(gfx_work_10, 0);
        who = rd8(gfx_work_2 + 1);
        end = rd8(tech_list_starts + who);
        who = rd8(gfx_work_2 + 1);
        record = tech_records(who);
        end = list_techs(battle_tech_records, record, end, 0, 8);
        who = rd8(gfx_work_2 + 1);
        if (rd8(has_double_techs + who) != 0) {
            end = list_heading(end, DOUBLES);
        }
        keep_list_end(end);
        inc8(gfx_work_2 + 1);
    } while (rd8(gfx_work_2 + 1) != PARTY_SIZE);

    wr16(gfx_work_1, 0);
    wr16(gfx_work_2, 0);
    do {
        wr8(gfx_work_2, FIRST_DOUBLE);
        wr8(gfx_work_10, 0);
        end = kept_list_end();
        who = rd8(gfx_work_2 + 1);
        record = tech_records(who);
        end = list_techs(double_tech_records, record, end, FIRST_DOUBLE, 6);
        who = rd8(gfx_work_2 + 1);
        if (rd8(has_triple_tech + who) != 0) {
            end = list_heading(end, TRIPLES);
        }
        keep_list_end(end);
        inc8(gfx_work_2 + 1);
    } while (rd8(gfx_work_2 + 1) != PARTY_SIZE);

    wr16(gfx_work_1, 0);
    wr16(gfx_work_2, 0);
    do {
        who = rd8(gfx_work_2 + 1);
        if (rd8(has_triple_tech + who) != 0) {
            wr8(gfx_work_2, TRIPLE);
            end = kept_list_end();
            who = rd8(gfx_work_2 + 1);
            record = tech_records(who);
            tech = rd8(triple_tech_records + record);
            wr8(tech_lists + end, tech);
            if (!(tech & 0x80)) {
                wr8(tech_list_places + end, TRIPLE);
            }
#if JP
            wr8(tech_lists + 1 + end, 0xFB);
#endif
        }
        inc8(gfx_work_2 + 1);
    } while (rd8(gfx_work_2 + 1) != PARTY_SIZE);

    /* the length of each list, its headings counted */
    wr16(gfx_work_1, PARTY_SIZE - 1);
    do {
        who = rd8(gfx_work_1);
        end = rd8(tech_list_starts + who);
        member = rd16(gfx_work_1);
        wr8(tech_list_lengths + member, 0);
        do {
            if (rd8(tech_lists + end) == NONE) {
                break;
            }
            end++;
            inc8(tech_list_lengths + member);
        } while (rd8(tech_list_lengths + member) != TECH_LIST_LENGTH);
    } while (!(dec8(gfx_work_1) & 0x80));
}

/* Cursors remembered from the last battle, for the members who are still there. */
static void recall_cursors(void)
{
    u16 member;
    u8 who, at, row, tech, column;
    bool carry;

    wr16(gfx_work_1, PARTY_SIZE - 1);
    do {
        member = rd16(gfx_work_1);
        who = rd8(party_members + member);
        if (who & NOBODY) {
            continue;
        }
        at = (u8)(who << 2);
        if (rd8(keep_command_cursor) != 0) {
            wr8(recalled_command_cursors + member, rd8(kept_menu_cursors + at));
        }
        if (rd8(keep_list_cursors) != 0) {
            wr8(recalled_techs + member, rd8(kept_menu_cursors + 3 + at));
            wr8(recalled_tech_rows + member, rd8(kept_menu_cursors + 2 + at));
            row = rd8(kept_menu_cursors + 1 + at);
            wr8(recalled_tech_scrolls + member, row);
#if JP
            row = (u8)(row << 1);
#endif
            carry = false;
            column = rd8(recalled_tech_rows + member);
            row = add8(row, column, &carry);
            member = rd16(gfx_work_1);
            row = add8(row, rd8(tech_list_starts + member), &carry);
            tech = rd8(kept_menu_cursors + 3 + at);
            if (tech != rd8(tech_lists + row)) {
                member = rd16(gfx_work_1);
                wr8(recalled_tech_rows + member, 0);
                wr8(recalled_tech_scrolls + member, 0);
            }
        }
    } while (!(dec8(gfx_work_1) & 0x80));
    if (rd8(keep_list_cursors) != 0) {
        wr8(item_list_top, rd8(kept_item_list_top));
        wr8(item_hand_row, rd8(kept_item_hand_row));
    }
}

/* A place on the field in pixels: a square number and the pixels inside the square. */
static u8 field_pixels(u32 square, u32 inside)
{
    u8 pixels = (u8)(rd8(square) << 4);

    return (u8)(pixels + rd8(inside));
}

/* Copies a three byte table entry. */
static void copy_long(u32 to, u32 from)
{
    copy_bytes(to, from, 3);
}

/* Places and animation tables of the party. */
static void place_party(void)
{
    enum { MEMBER_RECORD = 5, ANIMATION_BANK = 0xE4 };
    u16 member, from, at;
    u8 v, who, twice, index;

    copy_bytes(party_place_records, battle_party_places, PARTY_SIZE * MEMBER_RECORD);
    for (member = 0, from = 0; member != PARTY_SIZE; member++, from += MEMBER_RECORD) {
        wr8(fighter_x + member, field_pixels(party_place_records + from, party_place_records + 2 + from));
        wr8(fighter_y + member, field_pixels(party_place_records + 1 + from, party_place_records + 3 + from));
        wr8(battle_field_places + 127 + member, 0x0F);
        wr8(start_directions + member, rd8(party_place_records + 4 + from));
        wr8(fighter_facing + member, 0);
    }

    wr8(gfx_work_1, 0);
    wr8(gfx_work_1 + 1, 0);
    do {
        member = rd16(gfx_work_1);
        who = rd8(party_members + member);
        twice = (u8)(who << 1);
        from = (u8)(twice + rd8(party_members + member));
        at = (u8)((u8)(LO(member) << 1) + rd8(gfx_work_1));
        copy_long(picture_pointers + at, figure_tiles_table + from);
        copy_long(picture_list_pointers + at, figure_layouts_table + from);
        v = rd8(figure_movements_table + twice);
        wr8(battler_movement_pointers + at, v);
        wr8(gfx_work_2, v);
        v = rd8(figure_movements_table + 1 + twice);
        wr8(battler_movement_pointers + 1 + at, v);
        wr8(gfx_work_2 + 1, v);
        wr8(battler_movement_pointers + 2 + at, ANIMATION_BANK);
        v = rd8(figure_durations_table + twice);
        wr8(battler_duration_pointers + at, v);
        wr8(gfx_work_3, v);
        v = rd8(figure_durations_table + 1 + twice);
        wr8(battler_duration_pointers + 1 + at, v);
        wr8(gfx_work_3 + 1, v);
        wr8(battler_duration_pointers + 2 + at, ANIMATION_BANK);
        /* the next entry's pointers end these, so the differences are the lengths */
        index = (u8)((u8)((twice >> 1) + 1) << 1);
        wr8(gfx_work_4, rd8(figure_movements_table + index));
        wr8(gfx_work_4 + 1, rd8(figure_movements_table + 1 + index));
        wr8(gfx_work_5, rd8(figure_durations_table + index));
        wr8(gfx_work_5 + 1, rd8(figure_durations_table + 1 + index));
        from = rd16(gfx_work_4);
        from = (u16)(from - rd16(gfx_work_2));
        wr16(gfx_work_2, from >> 2);
        from = rd16(gfx_work_5);
        from = (u16)(from - rd16(gfx_work_3));
        wr16(gfx_work_3, from);
        member = rd16(gfx_work_1);
        wr8(pose_list_lengths + member, rd8(gfx_work_2));
        wr8(pose_list_lengths_high + member, rd8(gfx_work_2 + 1));
        inc8(gfx_work_1);
    } while (rd8(gfx_work_1) != PARTY_SIZE);
}

/* What the enemy's kind says about its body: how it floats, how large it is, which marks it has. */
static void set_enemy_kind(void)
{
    enum { FOLLOWED = 0x08, FACES_AWAY = 0x20, MARK_04 = 0x04, KIND_RECORD = 10 };
    u16 kind, enemy, twice;
    u8 marks, v;

    twice = (u16)(rd16(gfx_work_10) << 1);
    wr16(gfx_work_2, twice);
    kind = (u16)((u16)(twice << 2) + rd16(gfx_work_2));   /* number * KIND_RECORD */
    enemy = rd16(gfx_work_1);
    marks = rd8(enemy_kind_records + 4 + kind);
    wr8(enemy_kind_marks + enemy, marks);
    marks &= 0x80;
    if (marks != 0) {
        wr8(enemy_square_marks + enemy, marks);
        wr8(enemy_floats + enemy, marks);
    }
    if (rd8(enemy_kind_marks + enemy) & FOLLOWED) {
        inc8(leading_enemy_present);
        wr8(leading_enemy, rd8(gfx_work_1));
    }
    if (rd8(enemy_kind_marks + enemy) & FACES_AWAY) {
        v = rd8(gfx_work_1);
        inc8(enemy_faces_away + v);
    }
    wr8(enemy_kind_mark_04 + enemy, rd8(enemy_kind_marks + enemy) & MARK_04);
    wr8(enemy_float_step + enemy, 0);
    wr8(enemy_body_dx + enemy, rd8(enemy_kind_records + 5 + kind));
    wr8(enemy_body_dy + enemy, rd8(enemy_kind_records + 6 + kind));
    wr8(enemy_half_widths + enemy, rd8(enemy_kind_records + 7 + kind));
    wr8(enemy_box_heights + enemy, rd8(enemy_kind_records + 8 + kind));
    wr8(enemy_usual_speed + enemy, rd8(enemy_kind_records + 9 + kind) & 7);
    v = rd8(enemy_kind_records + 9 + kind) >> 4;
    wr8(enemy_usual_delay + enemy, v);
    wr8(enemy_step_countdowns + enemy, v);
    wr8(gfx_work_2, (u8)((v >> 1) << 2));
    v = rd8(enemy_usual_speed + enemy) >> 1;
    v = (u8)(v + rd8(gfx_work_2));
    v = rd8(walk_pause_by_speed + v);
    wr8(enemy_walk_pauses + enemy, v);
    wr8(enemy_walk_countdowns + enemy, (u8)(v + rd8(gfx_work_1)));
}

/* Places, animation tables and kind of the enemies. */
static void place_enemies(void)
{
    enum { ENEMY_RECORD = 12, ANIMATION_BANK = 0xE4 };
    u16 from, to, kind, enemy, value;
    u8 i, slot, at, v;

    from = 0;
    to = 0;
    wr8(gfx_work_1, 0);
    do {
        wr8(gfx_work_1 + 1, 0);
        do {
            wr8(enemy_place_records + to, rd8(battle_enemy_records + from));
            from++;
            to++;
            inc8(gfx_work_1 + 1);
        } while (rd8(gfx_work_1 + 1) != 5);
        from = (u8)(from + ENEMY_RECORD - 5);
        inc8(gfx_work_1);
    } while (rd8(gfx_work_1) != ENEMY_SLOTS);

    wr8(gfx_work_1, 0);
    wr8(gfx_work_1 + 1, 0);
    do {
        from = rd8(enemy_record_offsets + rd16(gfx_work_1));
        if (rd8(battle_enemy_records + 6 + from) & NOBODY) {
            continue;
        }
        slot = (u8)(rd8(gfx_work_1) + PARTY_SIZE);
        v = rd8(battle_enemy_records + 7 + from) & 7;
        wr8(battler_sizes + slot, v);
        wr8(battle_field_places + 127 + slot, rd8(first_place_marks_by_size + v));
        wr8(fighter_x + slot, field_pixels(battle_enemy_records + from, battle_enemy_records + 2 + from));
        wr8(fighter_y + slot, field_pixels(battle_enemy_records + 1 + from, battle_enemy_records + 3 + from));
        wr8(start_directions + slot, rd8(battle_enemy_records + 4 + from));
        wr8(fighter_facing + slot, 0);
        wr8(enemy_facing_before_by_fighter + slot, 0);
        v = (u8)(rd8(battle_enemy_records + 8 + from) << 1);
        wr8(fighter_palettes + slot, v);
        wr8(battler_palettes + slot, v);
        wr8(fighter_hidden + slot, rd8(battle_enemy_records + 7 + from) & 0x80);
        at = (u8)(rd8(gfx_work_1) << 1);
        at = (u8)(at + rd8(gfx_work_1));
        wr8(picture_pointers + 11 + at, rd8(battle_enemy_records + 11 + from));
        wr16(picture_pointers + 9 + at, rd16(battle_enemy_records + 9 + from));

        kind = rd16(battle_enemy_records + 5 + from);
        wr16(gfx_work_10, kind);
        kind = (u16)(kind << 1);
        wr16(gfx_work_2, kind);
        kind = (u16)((u16)(kind << 2) + rd16(gfx_work_2));
        wr16(gfx_work_11, rd16(enemy_kind_records + 3 + kind) & 0x00FF);
        value = rd16(enemy_kind_records + 1 + kind) & 0x00FF;
        wr16(gfx_work_2, value);
        value = (u16)((value << 1) + rd16(gfx_work_2));
        wr16(picture_list_pointers + 9 + at, rd16(figure_layouts_table + value));
        wr8(picture_list_pointers + 11 + at, rd8(figure_layouts_table + 2 + value));
        value = (u16)(rd16(gfx_work_11) << 1);
        kind = rd16(figure_movements_table + value);
        wr16(battler_movement_pointers + 9 + at, kind);
        wr16(gfx_work_3, kind);
        kind = rd16(figure_durations_table + value);
        wr16(battler_duration_pointers + 9 + at, kind);
        wr16(gfx_work_4, kind);
        wr8(battler_movement_pointers + 11 + at, ANIMATION_BANK);
        wr8(battler_duration_pointers + 11 + at, ANIMATION_BANK);
        value = (u16)((rd16(gfx_work_11) + 1) << 1);
        wr16(gfx_work_5, rd16(figure_movements_table + value));
        wr16(gfx_work_6, rd16(figure_durations_table + value));
        value = rd16(gfx_work_5);
        value = (u16)(value - rd16(gfx_work_3));
        wr16(gfx_work_3, value >> 2);
        value = rd16(gfx_work_6);
        value = (u16)(value - rd16(gfx_work_4));
        wr16(gfx_work_4, value);
        slot = (u8)(rd8(gfx_work_1) + PARTY_SIZE);
        wr8(pose_list_lengths + slot, rd8(gfx_work_3));
        wr8(pose_list_lengths_high + slot, rd8(gfx_work_3 + 1));

        set_enemy_kind();
        i = (u8)(rd8(gfx_work_1) << 1);
        wr8(enemy_kinds + i, rd8(gfx_work_10));
        v = rd8(gfx_work_10 + 1);
        wr8(enemy_kinds + 1 + i, v);
        if (v == 0) {
            v = rd8(enemy_kinds + i);
            if (v == 0xD8 || v == 0x94 || v == 0xAD) {
                enemy = rd16(gfx_work_1);
                inc8(fighter_y + 3 + enemy);
            }
        }
        enemy = rd16(gfx_work_1);
        inc8(enemies_present + enemy);
    } while (inc8(gfx_work_1), rd8(gfx_work_1) != ENEMY_SLOTS);

    if (rd8(leading_enemy_present) != 0) {
        v = rd8(leading_enemy);
        wr8(gfx_work_1, rd8(fighter_x + 3 + v));
        wr8(gfx_work_1 + 1, rd8(fighter_y + 3 + v));
        for (i = 0; i < ENEMY_SLOTS; i++) {
            if (rd8(enemies_present + i) != 0) {
                v = rd8(fighter_x + 3 + i);
                wr8(enemy_leader_distance_x + i, (u8)(v - rd8(gfx_work_1)));
                v = rd8(fighter_y + 3 + i);
                wr8(enemy_leader_distance_y + i, (u8)(v - rd8(gfx_work_1 + 1)));
            }
        }
    }
}

/* A table of enemies that want something special of the pictures: what each asks for. */
static void find_special_enemies(void)
{
    u16 slot, row, kind, wish;

    wr16(gfx_work_1, 0);
    wr16(gfx_work_2, 0);
    for (slot = 0; slot != ENEMY_SLOTS * 2; slot += 2) {
        for (row = 0;; row += 4) {
            kind = rd16(special_enemy_table + row);
            if (kind & 0x8000) {
                break;
            }
            if (kind != rd16(enemy_kinds + slot)) {
                continue;
            }
            wish = rd16(special_enemy_table + 2 + row);
            if (wish == 3) {
                wr16(gfx_work_1, 1);
            } else if (wish == 4) {
                wr16(gfx_work_2, wish);
            } else {
                wr16(special_enemy_kind, wish);
            }
        }
    }
    kind = rd8(no_escape);
    wr8(no_escape, LO(kind) | rd8(gfx_work_1));
    wr8(joined_enemy_mark, rd8(gfx_work_2));
}

/* The kinds of enemy for the list of names, up to three, and how many there are of each. */
static void count_enemy_kinds(void)
{
    u16 slot, i, kind;

    wr16(gfx_work_1, 0);
    wr16(gfx_work_2, 0);
    wr16(gfx_work_3, 0);
    wr16(gfx_work_4, 0);
    wr16(gfx_work_5, 0);
    for (slot = 0; slot != ENEMY_SLOTS * 2; slot += 2) {
        i = rd16(gfx_work_5);
        if (rd8(enemies_present + i) != 0 && !(rd8(enemy_hidden + i) & 0x80)) {
            for (i = 0; i != 6; i += 2) {
                kind = rd16(enemy_kinds + slot);
                if (kind == rd16(listed_enemy_kinds + i)) {
                    break;
                }
            }
            if (i == 6) {
                i = rd16(gfx_work_4);
                wr16(listed_enemy_kinds + i, kind);
                inc16(gfx_work_4);
                inc16(gfx_work_4);
            }
            inc16(DP(gfx_work_1, i));
        }
        inc8(gfx_work_5);
    }
    wr8(enemy_kind_counts, rd8(gfx_work_1));
    wr8(enemy_kind_counts + 1, rd8(gfx_work_2));
    wr8(enemy_kind_counts + 2, rd8(gfx_work_3));
}

/* The names of those kinds, letters and marks. */
static void make_enemy_names(void)
{
    u16 at, i, done;
    u8 v;

    wr16(gfx_work_1, 0);
    do {
        i = rd16(gfx_work_1);
        if (!(rd8(listed_enemy_kinds + 1 + i) & 0x80)) {
#if JP
            at = (u16)(rd16(listed_enemy_kinds + i) << 3);
            wr16(text_letters, rd16(enemy_names + 4 + at));
#else
            at = (u16)(rd16(listed_enemy_kinds + i) << 2);
            wr16(gfx_work_2, at);
            at = (u16)((u16)(at << 1) + rd16(gfx_work_2));
            at = (u16)(at - rd16(listed_enemy_kinds + i));        /* 11 letters each */
            wr16(text_letters, rd16(enemy_names + at));
            wr16(text_letters + 2, rd16(enemy_names + 2 + at));
            wr16(text_letters + 4, rd16(enemy_names + 4 + at));
#endif
            wr16(text_letters + VER(6, 2), rd16(enemy_names + 6 + at));
            wr16(text_letters + VER(8, 4), rd16(enemy_names + 8 + at));
            wr16(text_letters + VER(10, 6), rd16(enemy_names + 10 + at));
            wr16(text_letters + VER(11, 8), 0);
            done = BattleGfxSplitText();
            v = (u8)(rd8(gfx_work_1) << 2);
#if JP
            v = (u8)(v << 1);
#else
            wr8(gfx_work_2, v);
            v = (u8)(v << 1);
            v = (u8)(v + rd8(gfx_work_2));
#endif
            at = W(HI(done), v);
            for (i = 0; i < ENEMY_NAME_SPAN; i++) {
                wr8(enemy_name_rows + at++, rd8(text_letters + i));
            }
            for (i = 0; i < ENEMY_NAME_SPAN; i++) {
                wr8(enemy_name_rows + at++, rd8(text_marks + i));
            }
        }
        inc8(gfx_work_1);
        inc8(gfx_work_1);
    } while (rd8(gfx_work_1) != 6);
}

/*
 * @routine CC:E2E4 BattleGfxStartRecords
 * WHAT IT DOES: Prepares everything the battle's pictures and menus work with: it clears the queues, cursors
 * and timers, makes the window tile maps, writes out the names of the characters, the party and the enemies,
 * loads the windows' and weapons' colours, lists the techs each member can use, brings back the remembered
 * cursors, and gives every member and enemy its place on the field and its animation tables.
 * HOW: The parts follow one another as the helpers above. The field's record of the battle names the party
 * and holds a record of 5 bytes for each member and 12 bytes for each enemy: square, pixels inside the
 * square, direction, kind, size and sprite marks. An enemy's kind picks a 10 byte entry with its animation,
 * size and marks. The tech lists of the three members lie 20 apart: single techs, a heading, double techs, a
 * heading, the triple tech. The Japanese version shows techs in two columns, so it fills odd rows and
 * headings up to an even number, and it keeps 8 letters of an enemy's name instead of 11. More than three
 * different kinds of enemy would run past the list of names and into the counters.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxStartRecords(void)
{
    clear_battle_places();
    make_sprite_tables();
    make_field_squares();
    make_window_maps();
    make_names();
    make_palettes();
    make_tech_lists();
    recall_cursors();
    place_party();
    place_enemies();
    find_special_enemies();
    count_enemy_kinds();
    make_enemy_names();
}

/*
 * @routine CC:F063 BattleGfxSplitText
 * WHAT IT DOES: Splits a short text into the row of its letters and the row of the marks above them.
 * HOW: Calls the battle graphics' service number 0, which turns up to 16 letters into two rows of tiles.
 * WAITS: no.
 * Entry: the text in the text place, ended by 0. Exit: the high byte of A as the service leaves it.
 */
u16 BattleGfxSplitText(void)
{
    return BattleGfxTextServiceEntry(0);
}
