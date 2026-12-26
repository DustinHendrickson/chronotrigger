/* The list of sprites the picture hardware draws, put together from the objects' own sprites every frame in
   the order that lets who stands lower hide who stands higher. The list has three parts: objects in front of
   the others, the ordinary ones, and those behind the others. */
#include "ct.h"

enum {
    OFF_SCREEN = 0xE0,          /* a sprite's place down the screen when it is not to be seen */
    NOBODY = 0x80,
    ORDINARY_FROM = 0x0770,     /* where the three parts of the list begin in work RAM, */
    ORDINARY_END = 0x08A0,      /* and where they end */
    BEHIND_FROM = 0x08A0,
    BEHIND_END = 0x0900,
    BEFORE_FROM = 0x0710,
    BEFORE_END = 0x0770,
    ORDINARY_HIGH = 0x0907,     /* the bytes for the sprites' ninth bits and sizes, one for four sprites */
    BEHIND_HIGH = 0x091A,
    BEFORE_HIGH = 0x0901,
    LAST_ROW = 0x007E,          /* the lowest row's head */
    DRAWN_BEHIND = 0x04,        /* in an object's sprite priority */
    DRAWN_BEFORE_OR_BEHIND = 0x0C
};

/*
 * @routine C0:B262 SpriteFirstFourHide
 * WHAT IT DOES: Takes the list's first four sprites, which belong to no object, off the screen.
 * HOW: Their place down becomes 224.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SpriteFirstFourHide(void)
{
    wr8(sprite_table + 1, OFF_SCREEN);
    wr8(sprite_table + 5, OFF_SCREEN);
    wr8(sprite_table + 9, OFF_SCREEN);
    wr8(sprite_table + 13, OFF_SCREEN);
}

/* Takes the sprites off the screen that this part of the list had in the last frame beyond those of this one,
   and notes where it ends now. */
static void hide_rest(u32 now, u32 last, u16 end)
{
    u16 sprite = rd16(now);

    while (sprite < rd16(last)) {
        wr8(sprite_line_by_address + sprite, OFF_SCREEN);
        sprite = (u16)(sprite + 4);
        if (sprite >= end) {
            break;
        }
    }
    wr16(last, rd16(now));
}

/*
 * @routine C0:B271 SpriteListBuild
 * WHAT IT DOES: Builds the frame's list of sprites from all objects on the screen.
 * HOW: Goes through the rows of the screen from the lowest up, and in each through its list of objects. The
 * hardware lets an earlier sprite hide a later one, so the lower objects win. Each part of the list has a
 * place for its next sprites and one for its next byte of ninth bits and sizes. What a part had more in the
 * last frame is taken off the screen.
 * WAITS: no.
 * Entry: the rows' lists. Exit: nothing.
 */
void SpriteListBuild(void)
{
    u16 row;

    wr16(sprite_bits_next_before, BEFORE_HIGH);
    wr16(sprite_bits_next_before_high, 0);
    wr16(object_sprite_bits_next, ORDINARY_HIGH);
    wr16(sprite_bits_next_high, 0);
    wr16(sprite_bits_next_behind, BEHIND_HIGH);
    wr16(sprite_bits_next_behind_high, 0);
    wr16(field_scratch_df, BEFORE_FROM);
    wr16(field_scratch_count, ORDINARY_FROM);
    wr8(WMADDH, 0);
    wr8(current_object + 1, 0);
    wr16(field_scratch_row, BEHIND_FROM);

    row = LAST_ROW;
    do {
        u8 object = rd8(row_first_object + row);

        while (!(object & NOBODY)) {
            wr8(current_object, object);
            row = W(HI(SpriteListAddObject(row)), LO(row));
            object = rd8(object_after_in_row + rd16(current_object));
        }
        row = (u16)(row - 2);
    } while (!(row & 0x8000));

    hide_rest(field_scratch_count, sprite_group_ends, ORDINARY_END);
    hide_rest(field_scratch_row, sprite_group_end_second, BEHIND_END);
    hide_rest(field_scratch_df, sprite_group_end_third, BEFORE_END);
}

/* One more byte of ninth bits and sizes. The original writes it in bank 0. */
static u16 add_high(u16 at, u8 v)
{
    wr8(AT(0x00, PTR(low_memory)) + at, v);
    return (u16)(at + 1);
}

/* An object's sprites go into one part of the list. An object of size 0 to 3 has 4, 8, 12 or 24 sprites, and
   a byte of ninth bits and sizes for every four. A sprite has eight bytes there: its place across and down,
   four bytes that only serve to build it, and its tile and attributes. */
static void copy_sprites(u8 size, u32 high_at, u32 sprites_at)
{
    static const u8 fours_of[4] = { 1, 2, 3, 6 };
    u8 fours = fours_of[size];
    u16 object = rd16(current_object);
    u8 high[6];
    u16 at, from;

    if (fours == 6) {
        high[5] = rd8(sprite_bits_rows_5_6 + 1 + object);
        high[4] = rd8(sprite_bits_rows_5_6 + object);
        high[3] = rd8(sprite_bits_rows_3_4 + 1 + object);
    }
    if (fours >= 3) {
        high[2] = rd8(sprite_bits_rows_3_4 + object);
    }
    if (fours >= 2) {
        high[1] = rd8(sprite_bits_rows_1_2 + 1 + object);
    }
    high[0] = rd8(sprite_bits_rows_1_2 + object);
    at = rd16(high_at);
    for (size = 0; size < fours; size++) {
        at = add_high(at, high[size]);
    }
    wr16(high_at, at);

    wr16(WMADDL, rd16(sprites_at));
    object = rd16(current_object);
    at = rd16(sprites_at);
    wr16(sprites_at, (u16)(at + fours * 0x10));
    from = rd16(AT(0x00, PTR(object_sprite_list)) + object);    /* read in bank 0 */
    wr8(field_scratch_counter, (u8)(fours * 4));
    do {
        wr8(WMDATA, rd8(shown_sprite_list + from));
        wr8(WMDATA, rd8(shown_sprite_list + 1 + from));
        wr8(WMDATA, rd8(shown_sprite_list + 6 + from));
        wr8(WMDATA, rd8(shown_sprite_list + 7 + from));
        from = (u16)(from + 8);
    } while (dec8(field_scratch_counter) != 0);
}

/*
 * @routine C0:B309 SpriteListAddObject
 * WHAT IT DOES: Puts one object's sprites into the list, if it has any this frame.
 * HOW: Its own sprites are brought up to date first; that also says whether there are any. The object's
 * sprite priority chooses the part of the list, its size the number of sprites. They are copied through the
 * work RAM port, four bytes a sprite out of eight.
 * WAITS: no.
 * Entry: the object handled; only the high byte of y is used, and handed on. Exit: y as the first routine
 * left it.
 */
u16 SpriteListAddObject(u16 y)
{
    struct r_y16_c built = ObjectSpritesUpdate(y);
    u16 object;
    u8 size, part;

    if (built.c) {
        return built.y;
    }
    object = rd16(current_object);
    size = rd8(object_size + object) & 0x03;
    object = rd16(current_object);
    part = rd8(object_depth_rule + object) & DRAWN_BEFORE_OR_BEHIND;
    if (part == 0) {
        copy_sprites(size, object_sprite_bits_next, field_scratch_count);
    } else if (part & DRAWN_BEHIND) {
        copy_sprites(size, sprite_bits_next_behind, field_scratch_row);
    } else {
        copy_sprites(size, sprite_bits_next_before, field_scratch_df);
    }
    return built.y;
}
