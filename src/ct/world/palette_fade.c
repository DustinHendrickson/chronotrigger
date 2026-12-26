/* Changing 16 colours of the world map, at once or fading over from the old ones. */
#include "ct.h"

/* The colours as the vertical blank sends them, and how many objects work on each line of 16. */
enum { PALETTE = 0x0920, COLOURS = 16, PICTURE_COLOURS = 0x02 };

/* A fade takes 32 steps, whatever the distance is. */
enum { FADE_STEPS = 0x20 };

/* An object's fields: its slot's address in low work RAM is added. */
enum {
    OBJECT_STATE = world_object_state, OBJECT_FRAMES = world_object_frames,
    /* While the colours fade, the first part of the slot is used otherwise than for a picture. */
    FADE_STEP = world_try_x,
    FADE_LINE = world_object_script,               /* 16 bits, which line of 16 colours */
    FADE_FRAMES = world_object_script_bank,             /* frames for each step */
    FADE_SOURCE = world_object_animation, FADE_SOURCE_BANK = world_object_animation_bank,
    FADE_TARGET = world_other_y_or_animation_wait,             /* the line's address in work RAM */
    /* What the script's command left for the object it starts. */
    ORDER_LINE = world_matrix_d_or_command_state, ORDER_FRAMES = world_middle_x_or_object_goal,
    ORDER_SOURCE = world_object_new_colours, ORDER_SOURCE_BANK = world_object_new_colours_bank
};

/* From these places in the slot on: a count for each colour's red, green and blue. A count
   from 1 to 31 goes up, one with the top bit goes down; 0 is a part that stays. */
enum { COUNTS_RED = 0x10, COUNTS_SIZE = 0x10, COUNT_DOWN = 0x80, COUNT_MASK = 0x3F };

/*
 * @routine C2:10CD WorldScriptColours
 * WHAT IT DOES: World script command 4: changes 16 colours, at once or slowly.
 * HOW: The command holds the address of the colours, which line of 16 they replace, and the
 * frames for each of the 32 steps, 0 for at once. They go into the slot, from where the new
 * object gets them as it starts as a copy.
 * WAITS: no.
 * Entry: the script at $58, the slot at $4E. Exit: a, 6 bytes on; x and carry as starting an
 * object leaves them; zero clear.
 */
struct r_a16_x16_c_z WorldScriptColours(void)
{
    u16 object = rd16(world_current_object);
    struct r_x16_c started;

    wr16(ORDER_SOURCE + object, rd16(rd24(world_script) + 1));
    wr8(ORDER_SOURCE_BANK + object, rd8(rd24(world_script) + 3));
    wr8(ORDER_LINE + object, rd8(rd24(world_script) + 4));
    wr8(world_matrix_d_high + object, 0);
    wr8(ORDER_FRAMES + object, rd8(rd24(world_script) + 5));
    started = WorldStartObject(at_WorldColoursRun);
    return (struct r_a16_x16_c_z){ 6, started.x, started.c, false };
}

/*
 * @routine C2:1DB5 WorldClearColours
 * WHAT IT DOES: Makes all 256 colours black and says that no object works on them.
 * HOW: Clears the copy of the palette in work RAM and the 16 counts behind it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldClearColours(void)
{
    int at;

    for (at = 0; at != 0x200; at += 2) {
        wr16(world_colours + at, 0);
    }
    for (at = 0; at != 0x10; at += 2) {
        wr16(world_colour_fades + at, 0);
    }
}

/*
 * @routine C2:1DD4 WorldColoursRun
 * WHAT IT DOES: The routine of the object that changes 16 colours: at once, or it starts one
 * that fades.
 * HOW: If the command asked for frames, a fading object is started and this one is over.
 * Otherwise the colours are copied through the port to work RAM and sent in the next vertical
 * blank; the object stays one frame more, counted as working on that line, so that a fade of
 * the same line sees it and gives up.
 * WAITS: no.
 * Entry: x, the object's slot. Exit: carry set when it is over.
 */
bool WorldColoursRun(u16 x)
{
    u16 at;

    if (rd8(OBJECT_STATE + x) != 0) {
        dec8(world_colour_fades + rd8(ORDER_LINE + x));
        return true;
    }
    if (rd8(ORDER_FRAMES + x) != 0) {
        (void)WorldStartObject(at_WorldFadeRun);
        return true;
    }
    inc8(OBJECT_STATE + x);
    inc8(world_colour_fades + rd16(ORDER_LINE + x));
    wr16(WMADDL, (u16)((rd8(ORDER_LINE + x) << 5) + PALETTE));
    wr16(world_object_tiles, rd16(ORDER_SOURCE + x));
    wr8(WMADDH, 0);
    wr8(world_object_x_fraction, rd8(ORDER_SOURCE_BANK + x));
    for (at = 0; at < 2 * COLOURS; at++) {
        wr8(WMDATA, rd8(rd24(world_object_tiles) + at));
    }
    set8(world_picture_flags, PICTURE_COLOURS);
    return false;
}

/*
 * @routine C2:1E38 WorldFadeRun
 * WHAT IT DOES: The routine of the object that fades 16 colours into others.
 * HOW: Its state picks one of three routines: start, a step, the end.
 * WAITS: no.
 * Entry: x, the object's slot. Exit: carry set when it is over.
 */
bool WorldFadeRun(u16 x)
{
    u16 index = (u8)(rd8(OBJECT_STATE + x) << 1);

    return WorldColourFadeState(index, index);
}

/*
 * @routine C2:1E47 WorldFadeStart
 * WHAT IT DOES: Starts a fade: works out how far each colour has to go.
 * HOW: What the command left is moved to the front of the slot first, because the counts for
 * the 16 colours fill the rest of it. The line is counted as worked on.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: carry clear: the object stays.
 */
bool WorldFadeStart(void)
{
    u16 object = rd16(world_current_object);
    u16 line;
    bool carry;

    inc8(OBJECT_STATE + object);
    line = rd16(ORDER_LINE + object);
    inc8(world_colour_fades + line);
    object = rd16(world_current_object);
    wr8(FADE_FRAMES + object, rd8(ORDER_FRAMES + object));
    wr8(FADE_SOURCE_BANK + object, rd8(ORDER_SOURCE_BANK + object));
    wr16(FADE_LINE + object, line);
    wr16(FADE_SOURCE + object, rd16(ORDER_SOURCE + object));
    wr16(OBJECT_FRAMES + object, 0);
    wr16(FADE_STEP + object, 0);
    line = rd16(FADE_LINE + object);
    carry = line >> 11 & 1;             /* the last bit shifted out; 0 for the lines there are */
    wr16(FADE_TARGET + object, add16((u16)(line << 5), PALETTE, &carry));
    WorldFadeCounts(object);
    return false;
}

/*
 * @routine C2:1E86 WorldFadeStep
 * WHAT IT DOES: One frame of a fade: after the frames asked for, all 16 colours take a step.
 * HOW: If another object has begun to work on the same colours this one is over. After 32
 * steps the state moves on to the end.
 * WAITS: no.
 * Entry: a, whose high byte goes on to the end's routine; the slot at $4E. Exit: carry set
 * when it is over.
 */
bool WorldFadeStep(u16 a)
{
    u16 object = rd16(world_current_object);
    u16 line = rd16(FADE_LINE + object);
    u8 value = rd8(world_colour_fades + line);

    if (value != 1) {
        return WorldFadeEnd(W(HI(a), value));
    }
    value = rd8(OBJECT_FRAMES + object);
    if (value < rd8(FADE_FRAMES + object)) {
        return false;
    }
    WorldFadeColours(object);
    object = rd16(world_current_object);
    wr8(OBJECT_FRAMES + object, 0);
    set8(world_picture_flags, PICTURE_COLOURS);
    inc8(FADE_STEP + object);
    if (rd8(FADE_STEP + object) == FADE_STEPS) {
        inc8(OBJECT_STATE + object);
    }
    return false;
}

/*
 * @routine C2:1EB5 WorldFadeEnd
 * WHAT IT DOES: The end of a fade: the object no longer counts as working on its colours.
 * HOW: Takes 1 from the count of the line.
 * WAITS: no.
 * Entry: a, whose high byte (0 in the game) joins the line's number; the slot at $4E.
 * Exit: carry set: the object is over.
 */
bool WorldFadeEnd(u16 a)
{
    u16 object = rd16(world_current_object);
    u16 line = W(HI(a), rd8(FADE_LINE + object));

    dec8(world_colour_fades + line);
    return true;
}

/* Points $10, $13 and $16 at the slot's counts for red, green and blue. */
static void point_at_counts(void)
{
    u16 counts = (u16)(rd16(world_current_object) + COUNTS_RED);

    wr16(world_object_tiles, counts);
    counts += COUNTS_SIZE;
    wr16(world_tile_kinds_pointer, counts);
    counts += COUNTS_SIZE;
    wr16(world_object_y_fraction, counts);
}

/* On to the next colour's counts. */
static void next_counts(void)
{
    inc16(world_object_tiles);
    inc16(world_tile_kinds_pointer);
    inc16(world_object_y_fraction);
}

/*
 * @routine C2:1EC0 WorldFadeCounts
 * WHAT IT DOES: Fills the slot's 48 counts: how each part of the 16 colours has to change.
 * HOW: Goes through the colours that are there now and the ones wanted, side by side.
 * WAITS: no.
 * Entry: x, the slot, also at $4E. Exit: nothing.
 */
void WorldFadeCounts(u16 x)
{
    point_at_counts();
    wr16(world_other_y_or_animation_wait, rd16(FADE_TARGET + x));
    wr16(world_trail_try, rd16(FADE_SOURCE + x));
    wr8(world_work_1b, rd8(FADE_SOURCE_BANK + x));
    wr8(world_argument_1, COLOURS);
    do {
        wr16(world_look_x, rd16(AT(0x00, rd16(world_other_y_or_animation_wait))));
        wr16(world_look_y_or_script_wait, rd16(rd24(world_trail_try)));
        WorldFadeCountColour();
        next_counts();
        inc16(world_other_y_or_animation_wait);
        inc16(world_other_y_or_animation_wait);
        inc16(world_trail_try);
        inc16(world_trail_try);
    } while (dec8(world_argument_1) != 0);
}

/* The count for a part that has to change by `difference`: as it is for up; for down 31 more
   than the distance, with the top bit. */
static u8 count_for(u8 difference, bool up)
{
    if (difference == 0) {
        return 0;
    }
    if (up) {
        return difference;
    }
    difference = (u8)((difference ^ 0xFF) + 1);
    return (u8)(difference + 0x1F) | COUNT_DOWN;
}

/*
 * @routine C2:1F11 WorldFadeCountColour
 * WHAT IT DOES: Works out the three counts of one colour of a fade.
 * HOW: Red, green and blue are five bits each. A distance up is the count itself; one down
 * is 31 more and has the top bit set. The steps then count towards the table that says when a
 * part changes.
 * WAITS: no.
 * Entry: the colour there is at $08, the one wanted at $0A; where the counts go at $10, $13
 * and $16. Exit: nothing.
 */
void WorldFadeCountColour(void)
{
    u8 part, now, count;
    u16 wide, wide_now, at;

    wr8(world_other_x, rd8(world_look_x) & 0x1F);
    part = rd8(world_look_y_or_script_wait) & 0x1F;
    now = rd8(world_other_x);
    count = count_for((u8)(part - now), part >= now);
    at = rd16(world_object_tiles);
    wr8(AT(0x00, at), count);

    wr16(world_other_x, rd16(world_look_x) & 0x03E0);
    wide = rd16(world_look_y_or_script_wait) & 0x03E0;
    wide_now = rd16(world_other_x);
    count = count_for((u8)((u16)(wide - wide_now) >> 5), wide >= wide_now);
    at = rd16(world_tile_kinds_pointer);
    wr8(AT(0x00, at), count);

    wr8(world_other_x, (rd8(world_object_script_bank) & 0x7C) >> 2);
    part = (rd8(world_object_animation) & 0x7C) >> 2;
    now = rd8(world_other_x);
    count = count_for((u8)(part - now), part >= now);
    at = rd16(world_object_y_fraction);
    wr8(AT(0x00, at), count);
}

/*
 * @routine C2:1F85 WorldFadeColours
 * WHAT IT DOES: Takes all 16 colours of a fade one step on.
 * HOW: Each colour is changed at $08 by its three counts and put back.
 * WAITS: no.
 * Entry: x, the slot, also at $4E. Exit: nothing.
 */
void WorldFadeColours(u16 x)
{
    point_at_counts();
    wr16(world_trail_try, rd16(FADE_TARGET + x));
    wr8(world_argument_1, COLOURS);
    do {
        u16 colour;

        wr16(world_look_x, rd16(AT(0x00, rd16(world_trail_try))));
        WorldFadeColour(0);
        colour = rd16(world_trail_try);
        wr16(AT(0x00, colour), rd16(world_look_x));
        next_counts();
        inc16(world_trail_try);
        inc16(world_trail_try);
    } while (dec8(world_argument_1) != 0);
}

/* Whether a part of the colour changes at this count, by the table of 64: from 32 on it does. */
static bool changes_at(u8 count, u8 high)
{
    u8 step = count & COUNT_DOWN ? count & COUNT_MASK : count;

    return rd8(world_fade_from_half + W(high, step)) != 0;
}

/* The count's own step, up or down. */
static void count_on(u16 at, u8 count)
{
    if (count & COUNT_DOWN) {
        dec8(AT(0x00, at));
    } else {
        inc8(AT(0x00, at));
    }
}

/*
 * @routine C2:1FCC WorldFadeColour
 * WHAT IT DOES: One step of a fade for one colour.
 * HOW: Each part has a count that moves by 1 every step, up from the distance or down from
 * the distance and 31. A table of 64 bytes says for each number whether the part changes by 1:
 * it does from 32 on. So a part that gets brighter changes in the last steps of the 32 and
 * one that gets darker in the first ones, each as many times as it has to.
 * WAITS: no.
 * Entry: a, whose high byte (0 in the game) joins the table's index until green has changed;
 * the colour at $08; the three counts' places at $10, $13 and $16. Exit: the colour at $08.
 */
void WorldFadeColour(u16 a)
{
    u8 high = HI(a);
    u16 at = rd16(world_object_tiles);
    u8 count = rd8(AT(0x00, at));

    if (count != 0) {
        if (changes_at(count, high)) {
            if (count & COUNT_DOWN) {
                dec8(world_look_x);
            } else {
                inc8(world_look_x);
            }
        }
        count_on(at, count);
    }

    at = rd16(world_tile_kinds_pointer);
    count = rd8(AT(0x00, at));
    if (count != 0) {
        if (changes_at(count, high)) {
            u16 colour = rd16(world_look_x);

            wr16(world_look_x, (u16)(count & COUNT_DOWN ? colour - 0x20 : colour + 0x20));
            high = 0;
        }
        count_on(at, count);
    }

    at = rd16(world_object_y_fraction);
    count = rd8(AT(0x00, at));
    if (count != 0) {
        if (changes_at(count, high)) {
            u8 upper = rd8(world_object_script_bank);

            wr8(world_object_script_bank, (u8)(count & COUNT_DOWN ? upper - 4 : upper + 4));
        }
        count_on(at, count);
    }
}
