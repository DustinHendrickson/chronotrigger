/* The shaded ground of the dialogue window: a colour for each of its lines, light above the middle and dark
   below. */
#include "ct.h"

enum {
    SHADES = 8,              /* steps from the plain ground to the lightest or the darkest */
    ADD_TO_BG1 = 0x01,       /* the colour mixing: the fixed colour is added */
    TAKE_FROM_BG1 = 0x81,    /* or taken away */
    PLAIN = 0xE0,            /* the fixed colour: all three parts, and how strong; this one is nothing */
    PAST_DARKEST = 0xE9
};

/* Lines of one shade, up to the offset kept in `end`. The original compares for equal only. */
static u8 put_shade(u32 shades, u8 at, u32 end, u32 strength, u8 mixing)
{
    while (at != rd8(end)) {
        wr8(shades + 1 + at, rd8(strength));
        wr8(shades + at, mixing);
        at = (u8)(at + 2);
    }
    return at;
}

static void move_end(u32 end, u32 by)
{
    u8 offset = rd8(end);

    offset = (u8)(offset + rd8(by));
    wr8(end, offset);
}

/* Two bytes for each line, the mixing and the fixed colour. Four working bytes, two apart, hold where the
   run of a shade ends, the size of a run, what the division leaves over, and the shade. */
static void put_shades(u32 shades, u8 lines, u32 work)
{
    u32 end = work, run = work + 2, left_over = work + 4, strength = work + 6;
    u8 at = 0, shade, bytes;

    wr8(WRDIVL, lines);
    wr8(WRDIVH, 0);
    wr8(WRDIVB, SHADES);
    bytes = (u8)(rd8(RDDIVL) << 1);
    wr8(end, bytes);
    wr8(run, bytes);
    wr8(left_over, (u8)(rd8(RDMPYL) << 1));
    shade = PLAIN + SHADES;
    do {
        wr8(strength, shade);
        at = put_shade(shades, at, end, strength, ADD_TO_BG1);
        move_end(end, run);
        shade = (u8)(rd8(strength) - 1);
    } while (shade != PLAIN);
    move_end(end, left_over);
    while (at != rd8(end)) {
        wr8(shades + 1 + at, PLAIN);
        wr8(shades + at, TAKE_FROM_BG1);
        at = (u8)(at + 2);
    }
    wr8(strength, PLAIN);
    for (;;) {
        move_end(end, run);
        shade = rd8(strength);
        if (shade == PAST_DARKEST) {
            return;
        }
        wr8(strength, (u8)(shade + 1));
        at = put_shade(shades, at, end, strength, TAKE_FROM_BG1);
    }
}

/*
 * @routine FD:D52D FieldMakeDialogueShades
 * WHAT IT DOES: Works out the shades of the dialogue window's ground, line by line, for both sets of line
 * tables.
 * HOW: Half the window, 40 lines, is divided by the 8 shades: each shade gets 5 lines. From the top the
 * lightest shade fades to nothing, then the darkness grows to the bottom. The list comes out 90 lines long,
 * more than the window's 80. It is copied for the second set.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldMakeDialogueShades(void)
{
    put_shades(dialogue_shades_one, 40, field_scratch_count);
    move_up(dialogue_shades_two, dialogue_shades_one, 0x100);
}

/*
 * @routine FD:D7AD FieldMakeDialogueShadesOld
 * WHAT IT DOES: An older form of the routine that shades the dialogue window's ground: for the lines the
 * window has open now, and for the first set of tables only. Nothing is known to call it.
 * HOW: The same steps with half the open window's lines in place of 40, the table 8 bytes lower and in the
 * first bank of work RAM. With a number of lines that 8 does not divide, the lines left over get no colour.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldMakeDialogueShadesOld(void)
{
    put_shades(old_dialogue_shades_one, rd8(dialogue_window_open_lines), old_shade_work);
}

/*
 * @routine FD:D848 FieldMakeDialogueShadesOldTwo
 * WHAT IT DOES: The same older form for the second set of tables. Nothing is known to call it.
 * HOW: As the one before, 200 bytes higher.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldMakeDialogueShadesOldTwo(void)
{
    put_shades(old_dialogue_shades_two, rd8(dialogue_window_open_lines), old_shade_work);
}
