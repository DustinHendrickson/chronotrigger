/*
 * The living background of the last battle: its pictures, and colours that run through it and change with how
 * much life the first enemy has left.
 *
 * A set is fourteen colours. The set in use is kept twice in a row, so that fourteen can be read from any
 * start.
 */
#include "ct.h"

enum { SET_COLOURS = 14, SET_BYTES = 0x1C };

/*
 * @routine D1:EA01 BattleGfxFindSceneStep
 * WHAT IT DOES: Finds how far the running colours have come at the battle's start.
 * HOW: Looks for the first set's first colour among fourteen in the background's palette 5. If it is not
 * there the step is 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxFindSceneStep(void)
{
    u16 step;
    u16 first;

    for (step = 0; step != SET_COLOURS; step++) {
        first = rd16(scene_colour_sets);
        if (first == rd16(screen_palettes + 162 + 2 * step)) {
            break;
        }
    }
    wr8(scene_colour_count, step == SET_COLOURS ? 0 : (u8)step);
}

/* Brings one colour of the set a step nearer to the one wanted: red, green and blue by one level each. */
static void approach_colour(u16 wanted, u16 at)
{
    u8 part;
    u8 goal;
    u16 green;
    u16 green_goal;

    wr8(screen_scratch, rd8(scene_colour_sets + wanted) & 0x1F);
    part = rd8(scene_colour_set + at) & 0x1F;
    goal = rd8(screen_scratch);
    if (part != goal) {
        if (part >= goal) {
            wr8(scene_colour_set + at, (u8)(rd8(scene_colour_set + at) - 1));
        } else {
            wr8(scene_colour_set + at, (u8)(rd8(scene_colour_set + at) + 1));
        }
    }

    wr16(screen_scratch, rd16(scene_colour_sets + wanted) & 0x03E0);
    green = rd16(scene_colour_set + at) & 0x03E0;
    green_goal = rd16(screen_scratch);
    if (green != green_goal) {
        if (green >= green_goal) {
            wr16(scene_colour_set + at, (u16)(rd16(scene_colour_set + at) - 0x0020));
        } else {
            wr16(scene_colour_set + at, (u16)(rd16(scene_colour_set + at) + 0x0020));
        }
    }

    wr8(screen_scratch, rd8(scene_colour_sets + 1 + wanted) & 0x7C);
    part = rd8(scene_colour_set + 1 + at) & 0x7C;
    goal = rd8(screen_scratch);
    if (part != goal) {
        if (part >= goal) {
            wr8(scene_colour_set + 1 + at, (u8)(rd8(scene_colour_set + 1 + at) - 0x04));
        } else {
            wr8(scene_colour_set + 1 + at, (u8)(rd8(scene_colour_set + 1 + at) + 0x04));
        }
    }
}

/* One frame of the change to a new set, and the set put into the three palettes, each from its own start. */
static u16 change_set(u16 a)
{
    u16 entry = (u16)((a & 0xFF00) | (u8)(rd8(scene_colours_step) << 1));
    u16 wanted = rd16(scene_colour_set_places + entry);
    u16 at;
    u16 step;

    for (at = 0; at != SET_BYTES; at += 2) {
        approach_colour(wanted, at);
        wanted += 2;
    }
    if (dec8(scene_colours_frames) == 0) {
        wr8(scene_colours_moving, 0);
    }
    for (at = 0; at != SET_BYTES; at += 2) {
        wr16(scene_colour_set_again + at, rd16(scene_colour_set + at));
    }

    step = rd8(scene_colour_count);
    wr8(screen_scratch, rd8(scene_start_first + step));
    a = BattleGfxPutSceneColours(BattleGfxSceneStart(), 0x0000);
    wr8(screen_scratch, rd8(scene_start_second + step));
    a = BattleGfxPutSceneColours((u16)((a & 0xFF00) | BattleGfxSceneStart()), 0x0020);
    wr8(screen_scratch, rd8(scene_start_third + step));
    return BattleGfxPutSceneColours((u16)((a & 0xFF00) | BattleGfxSceneStart()), 0x0040);
}

/* In which eighth of its full hit points the first enemy is, 1 to 8. */
static u8 life_in_eighths(void)
{
    u16 eighths;
    u16 share = rd16(first_enemy_full_hit_points) >> 3;
    u16 sum;

    wr16(screen_scratch, share);
    wr16(screen_scratch + 2, share);
    for (eighths = 1; eighths != 8; eighths++) {
        sum = rd16(first_enemy_hit_points);
        if (sum < rd16(screen_scratch)) {
            break;
        }
        sum = rd16(screen_scratch);
        wr16(screen_scratch, (u16)(sum + rd16(screen_scratch + 2)));
    }
    return (u8)eighths;
}

/*
 * @routine D1:EA4B BattleGfxRunSceneColours
 * WHAT IT DOES: Lets the last battle's background change its colours as the first enemy's life goes down.
 * HOW: Nothing happens while one of five palette animations is busy. While a change is on, each colour goes a
 * step nearer to the new set, for 32 steps, and the set is put into the background's palettes 5 to 7.
 * Otherwise it looks in which eighth of its life the enemy is; if that is not the set shown, a change to the
 * next set in that direction begins. A script can give the set itself, and then the change goes right to it.
 * The set to begin from is laid out afresh from the table.
 * WAITS: no.
 * Entry: a, high byte used (0 in use). Exit: a, high byte 0, or as it came when it did nothing.
 */
u16 BattleGfxRunSceneColours(u16 a)
{
    enum { GIVEN = 0x80, CHANGE_FRAMES = 0x20 };
    u16 at;
    u16 from;
    u16 entry;
    u8 busy;
    u8 set;

    busy = rd8(effect_running);
    busy |= rd8(colour_change_entries + 36);
    busy |= rd8(colour_change_entries + 24);
    busy |= rd8(colour_change_entries + 12);
    busy |= rd8(colour_change_entries);
    if (busy != 0) {
        return a;
    }
    if (rd8(scene_colours_moving) != 0) {
        return change_set(a);
    }

    set = life_in_eighths();
    busy = rd8(scene_colours_order);
    if (busy & GIVEN) {
        set = busy & 0x7F;
    }
    wr8(scene_colours_step, set);
    if (set == rd8(scene_colours_shown)) {
        return 0;
    }
    inc8(scene_colours_moving);
    wr8(scene_colours_frames, CHANGE_FRAMES);
    entry = (u8)(rd8(scene_colours_shown) << 1);
    if (rd8(scene_colours_order) & GIVEN) {
        wr8(scene_colours_shown, rd8(scene_colours_step));
    } else {
        set = rd8(scene_colours_step);
        if (set >= rd8(scene_colours_shown)) {
            inc8(scene_colours_shown);
        } else {
            dec8(scene_colours_shown);
        }
        wr8(scene_colours_step, rd8(scene_colours_shown));
    }
    from = rd16(scene_colour_set_places + entry);
    for (at = 0; at != SET_BYTES; at += 2) {
        wr16(scene_colour_set + at, rd16(scene_colour_sets + from));
        from += 2;
    }
    return 0;
}

/*
 * @routine D1:EBD0 BattleGfxSceneStart
 * WHAT IT DOES: Where in the set a palette begins, for colours that run forwards or backwards.
 * HOW: The table's number, or 14 less that number.
 * WAITS: no.
 * Entry: the number in scratch. Exit: the start.
 */
u8 BattleGfxSceneStart(void)
{
    if (rd8(script_signal) != 0) {
        return rd8(screen_scratch);
    }
    return (u8)(SET_COLOURS - rd8(screen_scratch));
}

/*
 * @routine D1:EBDF BattleGfxPutSceneColours
 * WHAT IT DOES: Puts the set's fourteen colours into one of the background's palettes from 5 on.
 * HOW: Colours 1 to 14 of both copies.
 * WAITS: no.
 * Entry: a, the colour of the set to begin with; y, the palette's offset. Exit: a, high byte 0.
 */
u16 BattleGfxPutSceneColours(u16 a, u16 y)
{
    u16 from = (u16)(a << 1);
    u16 colour;

    wr16(screen_scratch, SET_COLOURS);
    do {
        colour = rd16(scene_colour_set + from);
        wr16(screen_palettes + 162 + y, colour);
        wr16(shown_palettes + 162 + y, colour);
        from += 2;
        y += 2;
    } while (dec16(screen_scratch) != 0);
    return 0;
}

/* Unpacks data to the buffer, from the pointer that is in place already. */
static void unpack_to_buffer(void)
{
    wr16(unpack_target, PTR(effect_maps));
    wr8(unpack_target_bank, BANK(effect_maps));
    SystemUnpackDataEntry();
}

/*
 * @routine D1:ECF3 BattleGfxLoadScene
 * WHAT IT DOES: Loads one of the last battle's background pictures: up to four sheets of tiles, three
 * palettes and the tile map.
 * HOW: A list has four sheet numbers for each picture, $FF for none. Each sheet is unpacked to a buffer and
 * handed over for video RAM, 4 KB each from $2000 on. The colours go only to the copy that is kept back, to
 * be faded in. The tile map comes last. A mark is set meanwhile so that it is not begun twice.
 * WAITS: in the hand-over, for the vertical blanks that send the data.
 * Entry: a, the picture, high byte used (0 in use). Exit: a, high byte 0; c, from the last hand-over.
 */
struct r_a16_c BattleGfxLoadScene(u16 a)
{
    enum { NO_SHEET = 0xFF, SHEETS = 4, SHEET_BYTES = 0x1000, MAP_BYTES = 0x0800, MAP_PLACE = 0x6800 };
    struct r_a16_c sent;
    u16 at;
    u16 from;
    u16 entry;
    u8 value;

    inc8(extra_tiles_loading);
    wr8(scene_picture, LO(a));
    wr16(scene_sheet_entry, (u16)((a & 0xFF00) | (u8)(a << 2)));
    wr16(scene_sheet_vram, 0x2000);
    wr8(scene_sheet_count, 0);
    do {
        value = rd8(scene_sheets + rd16(scene_sheet_entry));
        if (value != NO_SHEET) {
            entry = (u16)((a & 0xFF00) | value);
            wr16(shake_setting, entry);
            entry = (u16)(entry << 1);
            entry = (u16)(entry + rd16(shake_setting));
            wr16(unpack_source, rd16(packed_sheet_addresses + entry));
            wr16(unpack_target, PTR(effect_maps));
            wr8(unpack_source_bank, rd8(packed_sheet_banks + entry));
            wr8(unpack_target_bank, BANK(effect_maps));
            SystemUnpackDataEntry();
            wr16(shake_setting, SHEET_BYTES);
            BattleGfxSendInPartsFar(BANK(effect_maps), PTR(effect_maps), rd16(scene_sheet_vram));
        }
        wr16(scene_sheet_vram, (u16)(rd16(scene_sheet_vram) + SHEET_BYTES / 2));
        inc16(scene_sheet_entry);
        a = 0;
        inc8(scene_sheet_count);
    } while (rd8(scene_sheet_count) != SHEETS);

    from = rd16(scene_palette_places + (u8)(rd8(scene_picture) << 1));
    for (at = 0; at != 0x60; at += 2) {
        wr16(screen_palettes + 64 + at, rd16(scene_palettes + from));
        from += 2;
    }

    value = rd8(scene_picture);
    wr8(shake_setting, value);
    value = (u8)(value << 1);
    entry = (u8)(value + rd8(shake_setting));
    wr8(unpack_source, rd8(scene_maps + entry));
    wr8(unpack_source + 1, rd8(scene_maps + 1 + entry));
    wr8(unpack_source_bank, rd8(scene_maps + 2 + entry));
    unpack_to_buffer();
    wr16(shake_setting, MAP_BYTES);
    sent = BattleGfxSendInPartsFar(BANK(effect_maps), PTR(effect_maps), MAP_PLACE);
    wr8(extra_tiles_loading, 0);
    return sent;
}
