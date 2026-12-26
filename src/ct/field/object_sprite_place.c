/*
 * object_sprite_place.c: putting an object's sprites where the object stands.
 *
 * Every object of the map has a list of sprites in work RAM, eight bytes
 * each: x and y on the screen, the distances from the object they come from
 * (x a word, y a byte), the tile and the look. A second list, laid out alike,
 * holds the pose being made ready. An object is made of 4, 8, 12 or 24
 * sprites. Here the distances become places on the screen, and a new pose is
 * taken over once all of it is there.
 */
#include "ct.h"

enum {
    SPRITE_BYTES = 8,
    ROW_BYTES = 4 * SPRITE_BYTES,
    BIG_SPRITES = 0xAA,         /* the size bit of four sprites */
    LINE_HIDDEN = 0xE0,         /* the first line below the picture */
    LIST_READY = 0x80
};

/* Which sums of the object's line and a sprite's distance are shown. The
   others go below the picture. The low half is lines 128 to 223. */
enum line_rule {
    SHOW_ALL,
    SHOW_ONLY_WRAPPED_TOP,      /* went past 256 and ends in the last 32 */
    SHOW_NO_WRAPPED_TOP,
    SHOW_PICTURE,               /* lines 0 to 223 */
    SHOW_NO_LOW_HALF,
    SHOW_NO_LOW_HALF_IF_ABOVE,  /* the same, for sprites above the object */
    SHOW_ONLY_HIGH_HALF
};

static bool line_shows(enum line_rule rule, u8 distance, u8 line, bool wrapped)
{
    bool low_half = line >= 0x80 && line < LINE_HIDDEN;

    switch (rule) {
    case SHOW_ONLY_WRAPPED_TOP:
        return wrapped && line >= LINE_HIDDEN;
    case SHOW_NO_WRAPPED_TOP:
        return !wrapped || line < LINE_HIDDEN;
    case SHOW_PICTURE:
        return line < LINE_HIDDEN;
    case SHOW_NO_LOW_HALF:
        return !low_half;
    case SHOW_NO_LOW_HALF_IF_ABOVE:
        return distance < 0x80 || !low_half;
    case SHOW_ONLY_HIGH_HALF:
        return !wrapped && line < 0x80;
    default:
        return true;
    }
}

/* The line of one sprite. Hands back the carry of the sum. */
static bool place_line(u32 sprite, enum line_rule rule, bool new_pose)
{
    bool wrapped = false;
    u8 distance, line;

    if (new_pose) {
        distance = rd8(next_sprite_list + 4 + sprite);
        wr8(shown_sprite_list + 4 + sprite, distance);
    } else {
        distance = rd8(shown_sprite_list + 4 + sprite);
    }
    line = add8(distance, rd8(field_scratch_c5), &wrapped);
    if (!line_shows(rule, distance, line, wrapped)) {
        line = LINE_HIDDEN;
    }
    wr8(shown_sprite_list + 1 + sprite, line);
    return wrapped;
}

static bool place_lines(u32 first, u32 count, enum line_rule rule, bool new_pose)
{
    bool wrapped = false;
    u32 i;

    for (i = 0; i < count; i++) {
        wrapped = place_line(first + i * SPRITE_BYTES, rule, new_pose);
    }
    return wrapped;
}

/* The rule for this object's line: line 256 and up, then 128 and up, then the rest. */
static enum line_rule choose_rule(enum line_rule above, enum line_rule low, enum line_rule high)
{
    if (rd8(shown_lower_edge) != 0) {
        return above;
    }
    return (rd8(field_scratch_c5) & 0x80) != 0 ? low : high;
}

/* x of the four sprites from the one whose offset is kept at first_at, the
   last one first, and their ninth bits, two bits a sprite. */
static u8 place_four_across(u32 first_at, u16 first, bool new_pose)
{
    u16 sprite = (u16)(first + ROW_BYTES - SPRITE_BYTES);

    for (;;) {
        u16 across;
        u8 bits;

        if (new_pose) {
            across = rd16(next_sprite_list + 2 + sprite);
            wr16(shown_sprite_list + 2 + sprite, across);
        } else {
            across = rd16(shown_sprite_list + 2 + sprite);
        }
        across = (u16)(across + rd16(field_scratch_c3));
        wr8(shown_sprite_list + sprite, LO(across));
        wr8(ninth_bit_now, HI(across) & 0x01);
        bits = (u8)(rd8(field_scratch_e5) << 2);
        bits |= rd8(ninth_bit_now);
        if (sprite == rd16(first_at)) {
            return bits | BIG_SPRITES;
        }
        wr8(field_scratch_e5, bits);
        sprite = (u16)(sprite - SPRITE_BYTES);
    }
}

/* Takes the object's place on the screen and sets x of its first four sprites. */
static void place_first_row(u16 object, bool new_pose)
{
    u16 first;
    u8 bits;

    wr16(field_scratch_c5, rd16(object_screen_y + object) & 0x01FF);
    wr16(field_scratch_c3, rd16(object_screen_x + object));
    wr16(field_scratch_e5, 0);
    first = rd16(AT(0x00, PTR(object_sprite_list)) + object);   /* read in bank 0 */
    wr16(field_scratch_word, first);
    bits = place_four_across(field_scratch_word, first, new_pose);
    wr8(sprite_bits_rows_1_2 + rd16(current_object), bits);
}

/* x of four sprites further down the list. */
static void place_row(u16 offset, u32 bits_at, bool new_pose)
{
    u16 first;
    u8 bits;

    wr8(field_scratch_e5, 0);
    first = (u16)(rd16(field_scratch_word) + offset);
    wr16(sprite_row_first, first);
    bits = place_four_across(sprite_row_first, first, new_pose);
    wr8(bits_at + rd16(current_object), bits);
}

/* Tile and look of each sprite, from the pose made ready to the one shown. */
static void take_looks(u32 first, u32 count)
{
    u32 i;

    for (i = 0; i < count; i++) {
        wr16(shown_sprite_list + 6 + first + i * SPRITE_BYTES,
            rd16(next_sprite_list + 6 + first + i * SPRITE_BYTES));
    }
}

/*
 * @routine C0:B701 ObjectSpritesUpdate
 * WHAT IT DOES: Brings the current object's sprites up to date for this frame: takes over
 * its new pose if that is complete, or moves the sprites it has to where it is now.
 * HOW: The object's size says how many sprites it has: 4, 8, 12 or 24. A pose is made in
 * one, two or three parts, one more part than its size number, counted in the low bits of
 * the object's sprite state. When all are there the new list is taken and the room its
 * tiles had in work RAM is given back; the state becomes $80, a list and no parts. Objects
 * of 24 sprites have one pose and are only moved.
 * WAITS: no.
 * Entry: Y, whose high byte is handed on. Exit: carry set when there is nothing to draw
 * yet; for 24 sprites it is the carry of ObjectMoveSprites24. Y as it was, or with its
 * high byte 0 after a new pose.
 */
struct r_y16_c ObjectSpritesUpdate(u16 y)
{
    u16 object = rd16(current_object);
    u8 size = rd8(object_size + object) & 0x03;
    u8 state, parts;

    if (size == 3) {
        bool c = ObjectMoveSprites24();

        return (struct r_y16_c){ y, c };
    }

    state = rd8(object_sprite_state + object);
    parts = state & 0x7F;
    if (parts > size) {
        if (size == 0) {
            ObjectShowPose4(object);
            y = ObjectTileRoomFree1();
        } else if (size == 1) {
            ObjectShowPose8();
            y = ObjectTileRoomFree2();
        } else {
            ObjectShowPose12();
            y = ObjectTileRoomFree3();
        }
        wr8(object_sprite_state + rd16(current_object), LIST_READY);
        return (struct r_y16_c){ y, false };
    }
    if ((state & LIST_READY) == 0) {
        return (struct r_y16_c){ y, true };
    }
    if (size == 0) {
        ObjectMoveSprites4(object);
    } else if (size == 1) {
        ObjectMoveSprites8();
    } else {
        ObjectMoveSprites12();
    }
    return (struct r_y16_c){ y, false };
}

/*
 * @routine C0:B788 ObjectMoveSprites4
 * WHAT IT DOES: Moves the four sprites of a small object to where the object is now.
 * HOW: x is the object's place plus the sprite's distance; the ninth bits go to the byte
 * that is later copied into the sprite table's end. A line that falls outside the picture
 * is set to 224. With the object's line at 256 or more only sums that wrap to the last 32
 * lines are shown; there the original moves five sprites, one too many, so the first one
 * of the next list gets its line changed as well.
 * WAITS: no.
 * Entry: X the object. Exit: nothing.
 */
void ObjectMoveSprites4(u16 object)
{
    u32 first;
    enum line_rule rule;

    place_first_row(object, false);
    first = rd16(field_scratch_word);
    rule = choose_rule(SHOW_ONLY_WRAPPED_TOP, SHOW_NO_WRAPPED_TOP, SHOW_NO_LOW_HALF);
    place_lines(first, rule == SHOW_ONLY_WRAPPED_TOP ? 5 : 4, rule, false);
}

/*
 * @routine C0:B8CA ObjectShowPose4
 * WHAT IT DOES: Takes over the new pose of a small object, four sprites, at the place
 * where the object is now.
 * HOW: Like ObjectMoveSprites4, but the distances come from the pose made ready and are
 * kept in the shown list; tiles and looks follow. With the object's line at 256 or more a
 * fifth sprite, not part of the pose, has its line set too.
 * WAITS: no.
 * Entry: X the object. Exit: nothing.
 */
void ObjectShowPose4(u16 object)
{
    u32 first;
    enum line_rule rule;

    place_first_row(object, true);
    first = rd16(field_scratch_word);
    rule = choose_rule(SHOW_ONLY_WRAPPED_TOP, SHOW_NO_WRAPPED_TOP, SHOW_NO_LOW_HALF);
    place_lines(first, 4, rule, true);
    if (rule == SHOW_ONLY_WRAPPED_TOP) {
        place_line(first + ROW_BYTES, rule, false);
    }
    take_looks(first, 4);
}

/*
 * @routine C0:BA65 ObjectMoveSprites8
 * WHAT IT DOES: Moves the eight sprites of a middle sized object to where the object is.
 * HOW: Two rows of four for x and the ninth bits, then all eight lines. With the object in
 * the upper half of the screen only sprites above its own line can be taken for ones that
 * left the picture at the top; those below it are always shown.
 * WAITS: no.
 * Entry: the current object. Exit: nothing.
 */
void ObjectMoveSprites8(void)
{
    u32 first;

    place_first_row(rd16(current_object), false);
    place_row(ROW_BYTES, sprite_bits_rows_1_2 + 1, false);
    first = rd16(field_scratch_word);
    place_lines(first, 8, choose_rule(SHOW_ONLY_WRAPPED_TOP, SHOW_PICTURE, SHOW_NO_LOW_HALF_IF_ABOVE), false);
}

/*
 * @routine C0:BCDC ObjectShowPose8
 * WHAT IT DOES: Takes over the new pose of a middle sized object, eight sprites, at the
 * place where the object is now.
 * HOW: Two rows of four for x and the ninth bits, then the lines, then tiles and looks,
 * all from the pose made ready. The rule for the upper half of the screen is the one of
 * the small objects, not that of ObjectMoveSprites8.
 * WAITS: no.
 * Entry: the current object. Exit: nothing.
 */
void ObjectShowPose8(void)
{
    u32 first;

    place_first_row(rd16(current_object), true);
    place_row(ROW_BYTES, sprite_bits_rows_1_2 + 1, true);
    first = rd16(field_scratch_word);
    place_lines(first, 8, choose_rule(SHOW_ONLY_WRAPPED_TOP, SHOW_PICTURE, SHOW_NO_LOW_HALF), true);
    take_looks(first, 8);
}

/*
 * @routine C0:BFF2 ObjectMoveSprites12
 * WHAT IT DOES: Moves the twelve sprites of a large object to where the object is now.
 * HOW: Three rows of four for x and the ninth bits, then the lines. With the object in
 * the lower half of the screen no line is changed; at line 256 or more only sums below
 * 128 that did not wrap are shown.
 * WAITS: no.
 * Entry: the current object. Exit: nothing.
 */
void ObjectMoveSprites12(void)
{
    u32 first;

    place_first_row(rd16(current_object), false);
    place_row(ROW_BYTES, sprite_bits_rows_1_2 + 1, false);
    place_row(2 * ROW_BYTES, sprite_bits_rows_3_4, false);
    first = rd16(field_scratch_word);
    place_lines(first, 12, choose_rule(SHOW_ONLY_HIGH_HALF, SHOW_ALL, SHOW_NO_LOW_HALF), false);
}

/*
 * @routine C0:C2BF ObjectShowPose12
 * WHAT IT DOES: Takes over the new pose of a large object, twelve sprites, at the place
 * where the object is now.
 * HOW: Like ObjectMoveSprites12 with the distances of the pose made ready, then its tiles
 * and looks.
 * WAITS: no.
 * Entry: the current object. Exit: nothing.
 */
void ObjectShowPose12(void)
{
    u32 first;

    place_first_row(rd16(current_object), true);
    place_row(ROW_BYTES, sprite_bits_rows_1_2 + 1, true);
    place_row(2 * ROW_BYTES, sprite_bits_rows_3_4, true);
    first = rd16(field_scratch_word);
    place_lines(first, 12, choose_rule(SHOW_ONLY_HIGH_HALF, SHOW_ALL, SHOW_NO_LOW_HALF), true);
    take_looks(first, 12);
}

/*
 * @routine C0:C6E7 ObjectPlaceFourAcross
 * WHAT IT DOES: Sets x of four sprites of a very large object and gathers their ninth bits.
 * HOW: From the first to the last; the first three ninth bits wait in work bytes, and all
 * four are put together at the end, two bits a sprite, with the size bits set.
 * WAITS: no.
 * Entry: X the first sprite's offset in the list, the object's x in work RAM.
 * Exit: A the byte for the end of the sprite table.
 */
u8 ObjectPlaceFourAcross(u16 first)
{
    static const u32 ninth_bit_at[3] = { field_scratch_e5, ninth_bit_now, sprite_row_first };
    u8 bits = 0;
    int i;

    for (i = 0; i < 4; i++) {
        u32 sprite = first + (u32)i * SPRITE_BYTES;
        u16 across = rd16(shown_sprite_list + 2 + sprite);

        across = (u16)(across + rd16(field_scratch_c3));
        wr8(shown_sprite_list + sprite, LO(across));
        bits = HI(across) & 0x01;
        if (i < 3) {
            wr8(ninth_bit_at[i], bits);
        }
    }
    for (i = 2; i >= 0; i--) {
        bits = (u8)(bits << 2);
        bits |= rd8(ninth_bit_at[i]);
    }
    return bits | BIG_SPRITES;
}

/*
 * @routine C0:C73A ObjectMoveSprites24
 * WHAT IT DOES: Moves the twenty-four sprites of a very large object to where it is now.
 * HOW: Six rows of four for x and the ninth bits, then the lines, by the rules of
 * ObjectMoveSprites12.
 * WAITS: no.
 * Entry: the current object. Exit: carry, which the caller takes for "nothing to draw". It
 * is what the last sum left: for an object at line 256 or more that of the last sprite's
 * line, else that of the step past the last sprite, which is 0 for every real list.
 */
bool ObjectMoveSprites24(void)
{
    static const u32 bits_at[6] = {
        sprite_bits_rows_1_2, sprite_bits_rows_1_2 + 1, sprite_bits_rows_3_4, sprite_bits_rows_3_4 + 1,
            sprite_bits_rows_5_6, sprite_bits_rows_5_6 + 1
    };
    u16 object = rd16(current_object);
    enum line_rule rule;
    bool carry;
    u16 sprite;
    int row;

    wr16(field_scratch_c5, rd16(object_screen_y + object) & 0x01FF);
    wr16(field_scratch_c3, rd16(object_screen_x + object));
    sprite = rd16(object_sprite_list + object);
    for (row = 0; row < 6; row++) {
        u8 bits;

        if (row > 0) {
            sprite = (u16)(rd16(field_scratch_word) + ROW_BYTES);
        }
        bits = ObjectPlaceFourAcross(sprite);
        wr16(field_scratch_word, sprite);
        wr8(bits_at[row] + rd16(current_object), bits);
    }

    sprite = rd16(object_sprite_list + rd16(current_object));
    rule = choose_rule(SHOW_ONLY_HIGH_HALF, SHOW_ALL, SHOW_NO_LOW_HALF);
    if (rule == SHOW_ONLY_HIGH_HALF) {
        return place_lines(sprite, 24, rule, false);
    }
    wr8(field_scratch_counter, 24);
    do {
        place_line(sprite, rule, false);
        carry = false;
        sprite = add16(sprite, SPRITE_BYTES, &carry);
    } while (dec8(field_scratch_counter) != 0);
    return carry;
}
