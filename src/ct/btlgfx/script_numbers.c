/* The animation scripts' command that lets the numbers of damage and healing jump up over the fighters. */
#include "ct.h"

enum {
    FIGHTERS = 11,
    NUMBER_BYTES = 0xB0,        /* eleven numbers of four sprites with four bytes each */
    OFF_SCREEN = 0xF0,
    WINDOW_SHADES = 8,          /* bytes of colours */
    NO_DIGIT = 0x90,            /* the tile of an empty place */
    MISS_LEFT = 0x9A,           /* the two tiles of the word for a miss */
    MISS_RIGHT = 0x9B,
    PLAIN_LOOK = 0x31,          /* colours and drawing order of the sprites */
    OTHER_LOOK = 0x39,
    KIND_1 = 1,
    KIND_2 = 2,
    KIND_DAMAGE = 3,
    KIND_MISS = 5
};

/* Clears the numbers' sprites and brings the colours they use. */
static void prepare_numbers(void)
{
    for (u16 left = NUMBER_BYTES; left != 0; left--) {
        wr8(number_sprites + left - 1, OFF_SCREEN);
    }
    for (u16 left = FIGHTERS; left != 0; left--) {
        wr8(number_ninth_bits + left - 1, 0);
    }
    wr8(colour_loop_on, 0);
    wr8(colour_loop_on + 1, 0);
    wr8(colour_loop_on + 2, 0);
    wr8(colour_loop_on + 3, 0);
    for (u16 i = 0; i < WINDOW_SHADES; i++) {
        wr8(shown_sprite_palettes + i, rd8(window_colour_copy + i));
    }
    for (u16 i = 0; i < WINDOW_SHADES; i++) {
        wr8(shown_sprite_palettes + 128 + i, rd8(window_colour_copy + 8 + i));
    }
}

/* Finds the place a fighter's number starts from: his own, or the middle of a large enemy's body. */
static void find_place(u16 fighter)
{
    u8 place;

    if (rd8(fighter_has_body_middle + fighter) == 0) {
        wr8(gfx_work_9, rd8(fighter_x + fighter));
        wr8(gfx_work_9 + 1, rd8(fighter_y + fighter));
        return;
    }
    place = rd8(fighter_x + fighter);
    wr8(gfx_work_9, place + rd8(fighter_body_dx + fighter));
    place = rd8(fighter_y + fighter);
    wr8(gfx_work_9 + 1, place + rd8(fighter_body_dy + fighter));
}

/* Turns the amount into tiles and counts the empty places before its first digit. */
static u16 make_digits(u16 record)
{
    u16 high;

    wr16(number_to_print, rd16(number_records + record));
    high = BattleGfxNumberTiles();
    wr8(gfx_work_11, 0);
    if (rd8(printed_digits) == NO_DIGIT) {
        inc8(gfx_work_11);
        if (rd8(printed_digits + 1) == NO_DIGIT) {
            inc8(gfx_work_11);
            if (rd8(printed_digits + 2) == NO_DIGIT) {
                inc8(gfx_work_11);
            }
        }
    }
    return high;
}

/* Writes one digit's sprite and takes the bits away that keep it off the screen. */
static void put_digit(u16 sprite, u32 tile, u32 column, u8 other_digits)
{
    u8 value;

    wr8(number_sprites + 2 + sprite, rd8(tile));
    value = rd8(gfx_work_9);
    wr8(number_sprites + sprite, value + rd8(column));
    wr8(number_sprites + 1 + sprite, rd8(gfx_work_9 + 1));
    wr8(number_sprites + 3 + sprite, rd8(gfx_work_10));
    value = rd8(gfx_work_3);
    wr8(gfx_work_3, value & other_digits);
}

/* Lays the four sprites of a fighter's number out, centred by how many digits it has. */
static void place_digits(u16 high, u16 fighter)
{
    u16 columns = W(HI(high), rd8(gfx_work_11) << 2);
    u16 sprite;

    wr8(gfx_work_11, rd8(digit_columns + columns));
    wr8(script_command_mode, rd8(digit_columns + 1 + columns));
    wr8(gfx_work_7, rd8(digit_columns + 2 + columns));
    wr8(gfx_work_7 + 1, rd8(digit_columns + 3 + columns));
    wr8(gfx_work_3, 0x55);
    sprite = rd16(gfx_work_2);
    if (rd8(printed_digits) != NO_DIGIT) {
        put_digit(sprite, printed_digits, gfx_work_11, 0xFC);
    }
    sprite += 4;
    if (rd8(printed_digits + 1) != NO_DIGIT || rd8(printed_digits) != NO_DIGIT) {
        put_digit(sprite, printed_digits + 1, script_command_mode, 0xF3);
    }
    sprite += 4;
    if (rd8(printed_digits + 2) != NO_DIGIT || rd8(printed_digits + 1) != NO_DIGIT
        || rd8(printed_digits) != NO_DIGIT) {
        put_digit(sprite, printed_digits + 2, gfx_work_7, 0xCF);
    }
    sprite += 4;
    put_digit(sprite, printed_digits + 3, gfx_work_7 + 1, 0x3F);
    sprite += 4;
    wr16(gfx_work_2, sprite);
    wr8(number_ninth_bits + fighter, rd8(gfx_work_3));
    wr8(number_sprite_marks + fighter, 1);
}

/* Makes one fighter's number, or leaves its sprites empty if he has none. */
static u16 make_number(u16 high, u16 fighter)
{
    u16 record;
    u8 kind;

    wr8(gfx_work_10, PLAIN_LOOK);
    find_place(fighter);
    record = rd16(gfx_work_1);
    kind = rd8(shown_number_kinds + record);
    if (kind == 0) {
        u8 sprite = rd8(gfx_work_2);

        wr8(gfx_work_2, sprite + 0x10);
        return high;
    }
    if (kind == KIND_MISS) {
        wr8(number_digit_tiles, NO_DIGIT);
        wr8(printed_digits, NO_DIGIT);
        wr8(printed_digits + 1, NO_DIGIT);
        wr8(printed_digits + 2, MISS_LEFT);
        wr8(printed_digits + 3, MISS_RIGHT);
        wr8(gfx_work_11, 2);
    } else {
        if (kind == KIND_1) {
            wr8(gfx_work_10, OTHER_LOOK);
        } else if (kind != KIND_DAMAGE) {
            wr8(shadow_off + fighter, 1);
            if (rd8(shown_number_kinds + record) == KIND_2) {
                wr8(gfx_work_10, OTHER_LOOK);
            }
        }
        high = make_digits(record);
    }
    place_digits(high, fighter);
    return high;
}

/*
 * @routine C1:5ADB BattleGfxScriptNumbers
 * WHAT IT DOES: The six commands of the script that show the numbers of damage and healing over all
 * fighters. The script stays at the command until they have jumped and gone.
 * HOW: It takes three steps. In the first frame the sprites are cleared and the colours set, in the second
 * the numbers are made, after that it waits for the frame's work, which moves them. An
 * action can hit up to six times; each command takes its own set of amounts and kinds.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptNumbers(u16 a)
{
    u16 high = a;
    u8 hit;

    if (rd8(numbers_shown) == 0) {
        inc8(numbers_shown);
        prepare_numbers();
        return BattleGfxScriptAdvance(0);
    }
    if (rd8(numbers_shown) != 1) {
        if (rd8(numbers_bounce) != 0) {
            return BattleGfxScriptAdvance(0);
        }
        wr8(numbers_shown, 0);
        return BattleGfxScriptAdvance(W(HI(high), 1));
    }
    wr8(number_bounce_step, 0);
    inc8(numbers_shown);
    hit = rd8(anim_script_command) & 0x07;
    wr8(number_hit, hit);
    wr16(gfx_work_1, W(HI(high), rd8(number_set_offsets + W(HI(high), hit))));
    wr16(gfx_work_2, 0);
    wr16(gfx_work_8, 0);
    high = 0;
    for (u16 fighter = 0; fighter < FIGHTERS; fighter++) {
        u16 record;

        high = make_number(high, fighter);
        record = rd16(gfx_work_1);
        wr16(gfx_work_1, (u16)(record + 4));
    }
    wr8(numbers_bounce, 1);
    return BattleGfxScriptAdvance(0);
}
