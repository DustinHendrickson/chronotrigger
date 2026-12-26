/* Battle start, sprites: the sprite table's fixed part, the effects' first tiles and the place in video RAM
   and in work RAM where each battler's picture is kept. */
#include "ct.h"

enum {
    BATTLERS = 11,
    ENEMY_SLOTS = 8,
    BATTLER_SPRITES = 16,       /* bytes: four sprites for each battler */
    /* four sprites' bit pairs in the high table: large, on the left side of 256 */
    ALL_LARGE = 0xAA
};

/* The tile numbers and palettes of the battlers' sprites, all at place 0,0 as yet. */
static void make_battler_sprites(void)
{
    u16 from, at;

    for (from = 0, at = 0; at != BATTLERS * BATTLER_SPRITES; at += 4) {
        wr8(battler_sprites + at, 0);
        wr8(battler_sprites + 1 + at, 0);
        wr8(battler_sprites + 2 + at, rd8(battler_sprite_tiles + from++));
        wr8(battler_sprites + 3 + at, rd8(battler_sprite_tiles + from++));
    }
}

/* Makes the sprites of everybody present large ones. A big battler uses the next slots' sprites as well. */
static void size_battler_sprites(void)
{
    u16 i = 0;
    u8 size;

    do {
        if (rd8(fighter_present + i) != 0) {
            wr8(battler_sprite_sizes + i, ALL_LARGE);
            size = rd8(battler_sizes + i);
            wr8(gfx_work_1, size);
            if (size != 0) {
                i++;
                wr8(battler_sprite_sizes + i, ALL_LARGE);
                if (dec8(gfx_work_1) != 0) {
                    i++;
                    wr8(battler_sprite_sizes + i, ALL_LARGE);
                    if (dec8(gfx_work_1) != 0) {
                        i++;
                        wr8(battler_sprite_sizes + i, ALL_LARGE);
                        i++;
                        wr8(battler_sprite_sizes + i, ALL_LARGE);
                        i++;
                        wr8(battler_sprite_sizes + i, ALL_LARGE);
                    }
                }
            }
        }
        i++;
    } while (i != BATTLERS);
}

/* Palette and priority of an enemy slot's four sprites. */
static void mark_sprites(u8 at, u8 marks)
{
    wr8(battler_sprites + 51 + at, marks);
    wr8(battler_sprites + 55 + at, marks);
    wr8(battler_sprites + 59 + at, marks);
    wr8(battler_sprites + 63 + at, marks);
}

/* The next slot's sprites get the same marks, read again from their place. Returns that slot's offset. */
static u8 mark_next_slot(u8 at)
{
    at = (u8)(at + BATTLER_SPRITES);
    mark_sprites(at, rd8(gfx_work_1));
    return at;
}

static void mark_enemy_sprites(void)
{
    u16 i = 0;
    u8 at = 0, marks, size;

    do {
        if (rd8(enemies_present + i) != 0) {
            marks = (u8)(rd8(enemy_palettes + i) + 0x20);
            wr8(gfx_work_1, marks);
            mark_sprites(at, marks);
            size = rd8(battler_sizes + 3 + i);
            wr8(gfx_work_2, size);
            if (size != 0) {
                at = mark_next_slot(at);
                i++;
                if (dec8(gfx_work_2) != 0) {
                    at = mark_next_slot(at);
                    i++;
                    if (dec8(gfx_work_2) != 0) {
                        at = mark_next_slot(at);
                        at = mark_next_slot(at);
                        at = mark_next_slot(at);
                        i += 3;
                    }
                }
            }
        }
        at = (u8)(at + BATTLER_SPRITES);
        i++;
    } while (i != ENEMY_SLOTS);
}

/* The effects' first sprite tiles: 16 tiles of two planes, made four planes deep, then 64 whole ones. */
static void unpack_effect_tiles(void)
{
    u16 from = 0, to = 0;

    wr8(gfx_work_1, 0x10);
    do {
        wr8(gfx_work_1 + 1, 0x10);
        do {
            wr8(effect_first_tiles + to++, rd8(effect_tiles_two_planes + from++));
        } while (dec8(gfx_work_1 + 1) != 0);
        wr8(gfx_work_1 + 1, 0x10);
        do {
            wr8(effect_first_tiles + to++, 0);
        } while (dec8(gfx_work_1 + 1) != 0);
    } while (dec8(gfx_work_1) != 0);

    from = 0;
    wr8(gfx_work_1, 0x40);
    do {
        wr8(gfx_work_1 + 1, 0x20);
        do {
            wr8(effect_first_tiles + to++, rd8(effect_tiles_whole + from++));
        } while (dec8(gfx_work_1 + 1) != 0);
    } while (dec8(gfx_work_1) != 0);
}

/* The first four sprites of the table: the cursor's, off until it is needed. */
static void clear_cursor_sprites(void)
{
    wr8(sprite_table + 2, 0);
    wr8(sprite_table + 6, 0);
    wr8(sprite_table + 10, 0);
    wr8(sprite_table + 14, 0);
    wr8(sprite_table + 3, 0x32);
    wr8(sprite_table + 7, 0x32);
    wr8(sprite_table + 11, 0x32);
    wr8(sprite_table + 15, 0x32);
    wr8(sprite_high_table, 0xFF);
    wr8(sprite_table, 0);
    wr8(sprite_table + 4, 0);
    wr8(sprite_table + 8, 0);
    wr8(sprite_table + 12, 0);
    wr8(sprite_table + 1, 0);
    wr8(sprite_table + 5, 0);
    wr8(sprite_table + 9, 0);
    wr8(sprite_table + 13, 0);
}

/* Where each battler's picture lies: two places in video RAM, two buffers in work RAM and their two sizes. */
static void set_picture_places(void)
{
    enum { TWO_HIGH = 2, FOURTH_BATTLER = 6 };
    u16 battler;
    u8 at, size, entry;

    wr16(gfx_work_1, 0);
    do {
        battler = rd16(gfx_work_1);
        if (rd8(fighter_present + battler) != 0) {
            at = (u8)(rd8(gfx_work_1) << 1);
            size = rd8(battler_sizes + battler);
            if (size != TWO_HIGH) {
                entry = (u8)(size << 1);
                wr16(picture_upper_sizes + at, rd16(picture_upper_size_table + entry));
                wr16(picture_lower_sizes + at, rd16(picture_lower_size_table + entry));
                wr16(picture_upper_vram + at, rd16(picture_upper_vram_table + at));
                wr16(picture_lower_vram + at, rd16(picture_lower_vram_table + at));
                wr16(picture_upper_buffers + at, rd16(picture_upper_buffer_table + at));
                wr16(picture_lower_buffers + at, rd16(picture_lower_buffer_table + at));
            } else if (at == FOURTH_BATTLER) {
                wr16(picture_upper_vram + at, 0x0400);
                wr16(picture_lower_vram + at, 0x0700);
                wr16(picture_upper_sizes + at, 0x0500);
                wr16(picture_lower_sizes + at, 0x0100);
                wr16(picture_upper_buffers + at, 0x6BAD);
                wr16(picture_lower_buffers + at, 0x71AD);
            } else {
                wr16(picture_upper_vram + at, 0x0680);
                wr16(picture_lower_vram + at, 0x0780);
                wr16(picture_upper_sizes + at, 0x0100);
                wr16(picture_lower_sizes + at, 0x0500);
                wr16(picture_upper_buffers + at, 0x70AD);
                wr16(picture_lower_buffers + at, 0x72AD);
            }
        }
        inc8(gfx_work_1);
    } while (rd8(gfx_work_1) != BATTLERS);
}

/* Whether a member wears one of two accessories. */
static bool wears_either(u32 worn)
{
    u8 item = rd8(worn);

    return item == 0xA4 || item == 0xB8;
}

/*
 * @routine CC:ED87 BattleGfxStartSprites
 * WHAT IT DOES: Prepares the sprites of the battle: the four large sprites that show each of the eleven
 * battlers, the first effect tiles, the cursor's sprites, a few colours, and where in video RAM and work RAM
 * each battler's picture belongs. It then lets the frame routine send the fonts and window tiles, and waits
 * until they are there.
 * HOW: The picture places come from tables by battler and by size; size 2, a battler as tall as two, has its
 * own numbers, one set for the first enemy and one for the others. If any member wears accessory $A4 or $B8 a
 * mark is set that the battle menu reads. At the end the step number of the video RAM copies goes from 0 to
 * 1.
 * WAITS: until the frame routine has done the three steps of video RAM copies (step number 4).
 * Entry: the records of the battle are filled in. Exit: nothing.
 */
void BattleGfxStartSprites(void)
{
    enum { ALL_SENT = 4 };
    u16 i;

    make_battler_sprites();
    size_battler_sprites();
    mark_enemy_sprites();
    unpack_effect_tiles();
    clear_cursor_sprites();
    for (i = 0; i < 0x10; i++) {
        wr8(window_colour_copy + i, rd8(window_colour_source + i));
    }
    for (i = 0; i < 6; i++) {
        wr8(shown_sprite_palettes + 90 + i, rd8(window_colours_a + i));
    }
    for (i = 0; i < 6; i++) {
        wr8(shown_sprite_palettes + 122 + i, rd8(window_colours_b + i));
    }
    set_picture_places();
    if (wears_either(first_member_accessory) || wears_either(second_member_accessory)
        || wears_either(third_member_accessory)) {
        inc8(enemy_life_shown);
    }
    inc8(start_copy_step);
    while (rd8(start_copy_step) != ALL_SENT) {
    }
}
