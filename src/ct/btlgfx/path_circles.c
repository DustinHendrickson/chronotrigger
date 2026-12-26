/*
 * Paths round a middle, along an angle, and the shaking on the spot, for figures and for effect sprites.
 *
 * An angle is a byte: 0 right, $40 down, $80 left, $C0 up. The way down is its sine times a size, the way
 * across the sine a quarter turn further on. Scratch holds the mover's number and twice the number, and the
 * size for the sums.
 */
#include "ct.h"

enum { QUARTER_TURN = 0x40, HALF_TURN = 0x80 };

/* Sine of an angle times the size in scratch. A keeps its high byte on the way there. */
static u16 sine_times(u16 a, u8 angle)
{
    return BattleGfxPathSine((u16)((a & 0xFF00) | angle)).a;
}

/* Turns a mover's angle on by its step. */
static u8 turn_on(u32 angle, u32 step)
{
    u8 now = rd8(angle);

    now = (u8)(now + rd8(step));
    wr8(angle, now);
    return now;
}

/* Takes one from a word kept as two bytes. True when nothing is left. */
static bool last_frame(u32 left)
{
    bool carry = true;
    u8 part;

    part = sub8(rd8(left), 1, &carry);
    wr8(left, part);
    part = sub8(rd8(left + 1), 0, &carry);
    wr8(left + 1, part);
    return (part | rd8(left)) == 0;
}

/* Has a mover come to the screen's edge? Its place counts in sixteenths. */
static bool at_edge(u32 place, u8 last)
{
    struct r_a8_z tile = BattleGfxScreenTile(rd8(place));

    return tile.z || tile.a == last;
}

/*
 * @routine CF:F194 BattleGfxFigureFlyOut
 * WHAT IT DOES: Moves a figure along an angle away from where it began, until it comes to the screen's edge
 * or its frames are used up.
 * HOW: The distance grows each frame by the figure's speed. The edge is the first and last sixteenth of the
 * screen, the last but one downwards.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the figure in scratch. Exit: a, high byte 0 after a step, else as it
 * came.
 */
u16 BattleGfxFigureFlyOut(u16 a)
{
    u16 figure = rd16(mover_now);
    u8 way;

    if (rd8(fighter_motion_over + figure) != 0) {
        return a;
    }
    if (at_edge(fighter_y + figure, 0x0E) || at_edge(fighter_x + figure, 0x0F)
        || dec8(fighter_steps_left + figure) == 0) {
        wr8(fighter_motion_over + figure, 1);
        return a;
    }
    way = turn_on(fighter_walked + figure, fighter_speed + figure);
    wr8(gfx_scratch_00, way);
    way = rd8(fighter_walk_heading + figure);
    wr8(fighter_heading + figure, way);
    a = sine_times(a, way);
    wr8(mover_place, LO(a));
    figure = rd16(mover_now);
    a = sine_times(a, (u8)(rd8(fighter_walk_heading + figure) + QUARTER_TURN));
    wr8(mover_place + 1, LO(a));
    figure = rd16(mover_now);
    way = rd8(fighter_from_y + figure);
    wr8(fighter_y + figure, (u8)(way + rd8(mover_place)));
    way = rd8(fighter_from_x + figure);
    wr8(fighter_x + figure, (u8)(way + rd8(mover_place + 1)));
    return a;
}

/*
 * @routine CF:F1F8 BattleGfxFigureCircle
 * WHAT IT DOES: Moves a figure round a circle about its own place.
 * HOW: The circle goes into the figure's offsets, so its place and its shadow stay. When the frames are used
 * up it counts as arrived.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the figure in scratch. Exit: a, high byte 0 after a step, else as it
 * came.
 */
u16 BattleGfxFigureCircle(u16 a)
{
    u16 figure = rd16(mover_now);

    if (rd8(fighter_motion_over + figure) != 0) {
        return a;
    }
    wr8(gfx_scratch_00, rd8(fighter_circle_radius + figure));
    a = sine_times(a, turn_on(fighter_circle_angle + figure, fighter_circle_turn + figure));
    wr8(fighter_shift_y + figure, LO(a));
    a = sine_times(a, (u8)(rd8(fighter_circle_angle + figure) + QUARTER_TURN));
    wr8(fighter_shift_x + figure, LO(a));
    if (last_frame(fighter_circle_steps + rd16(mover_word_offset))) {
        inc8(fighter_motion_over + figure);
    }
    return a;
}

/*
 * @routine CF:F354 BattleGfxFigureOval
 * WHAT IT DOES: Moves a figure round a flat circle about its own place, half as high as it is wide.
 * HOW: As for the circle, with half the size for the way down.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the figure in scratch. Exit: a, high byte 0 after a step, else as it
 * came.
 */
u16 BattleGfxFigureOval(u16 a)
{
    u16 figure = rd16(mover_now);

    if (rd8(fighter_motion_over + figure) != 0) {
        return a;
    }
    wr8(gfx_scratch_00, rd8(fighter_circle_radius + figure) >> 1);
    a = sine_times(a, turn_on(fighter_circle_angle + figure, fighter_circle_turn + figure));
    wr8(fighter_shift_y + figure, LO(a));
    wr8(gfx_scratch_00, rd8(fighter_circle_radius + figure));
    a = sine_times(a, (u8)(rd8(fighter_circle_angle + figure) + QUARTER_TURN));
    wr8(fighter_shift_x + figure, LO(a));
    if (last_frame(fighter_circle_steps + rd16(mover_word_offset))) {
        inc8(fighter_motion_over + figure);
    }
    return a;
}

/*
 * @routine CF:F39F BattleGfxShake
 * WHAT IT DOES: Shakes a figure on the spot, and with it the second part of an enemy that is made of two.
 * HOW: The shake itself is the next routine's. When the first enemy shakes and is one of those pairs, its
 * offsets are copied to the seventh enemy. The effects' table of paths names this routine too, but it always
 * works on the figures' tables.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the figure in scratch. Exit: a, high byte 0 when it moved out, else as
 * it came.
 */
u16 BattleGfxShake(u16 a)
{
    enum { FIRST_ENEMY = 3 };

    a = BattleGfxShakeFigure(a);
    if (rd8(mover_now) == FIRST_ENEMY && rd8(joined_enemy_mark) != 0) {
        wr8(fighter_shift_x + 9, rd8(fighter_shift_x + 3));
        wr8(fighter_shift_y + 9, rd8(fighter_shift_y + 3));
    }
    return a;
}

/*
 * @routine CF:F3BA BattleGfxShakeFigure
 * WHAT IT DOES: Shakes one figure: out along an angle and back, over and over, until its time is up.
 * HOW: One countdown is for the whole shake, another for the frames of each half. A flag turns over at each
 * half. At the end the offsets are 0 and the figure is off its path.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the figure in scratch. Exit: a, high byte 0 when it moved out, else as
 * it came.
 */
u16 BattleGfxShakeFigure(u16 a)
{
    u16 figure = rd16(mover_now);
    u8 back;

    if (dec8(fighter_shake_frames + figure) == 0) {
        wr8(fighter_shift_x + figure, 0);
        wr8(fighter_shift_y + figure, 0);
        wr8(fighter_moving + figure, 0);
        return a;
    }
    if (dec8(fighter_shake_countdown + figure) != 0) {
        return a;
    }
    wr8(fighter_shake_countdown + figure, rd8(fighter_shake_delay + figure));
    wr8(gfx_scratch_00, rd8(fighter_shake_width + figure));
    back = rd8(fighter_shake_side + figure) ^ 0x01;
    wr8(fighter_shake_side + figure, back);
    if (back != 0) {
        wr8(fighter_shift_x + figure, 0);
        wr8(fighter_shift_y + figure, 0);
        return a;
    }
    figure = rd16(mover_now);
    a = sine_times(a, rd8(fighter_heading + figure));
    wr8(fighter_shift_y + figure, LO(a));
    a = sine_times(a, (u8)(rd8(fighter_heading + figure) + QUARTER_TURN));
    wr8(fighter_shift_x + figure, LO(a));
    return a;
}

/*
 * @routine CF:F61F BattleGfxEffectFlyOut
 * WHAT IT DOES: Moves an effect sprite along an angle away from where it began, until it comes to the
 * screen's edge or its frames are used up.
 * HOW: The same as for a figure, with places that are words.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the effect in scratch. Exit: a, high byte 0 after a step, else as it
 * came.
 */
u16 BattleGfxEffectFlyOut(u16 a)
{
    u16 effect = rd16(mover_now);
    u16 word = rd16(mover_word_offset);
    u8 way;

    if (rd8(sprite_motion_over + effect) != 0) {
        return a;
    }
    if (at_edge(sprite_y + word, 0x0E) || at_edge(sprite_x + word, 0x0F)
        || dec8(sprite_steps_left + effect) == 0) {
        wr8(sprite_motion_over + effect, 1);
        return a;
    }
    way = turn_on(sprite_walked + effect, sprite_speed + effect);
    wr8(gfx_scratch_00, way);
    way = rd8(sprite_walk_heading + effect);
    wr8(sprite_heading + effect, way);
    a = sine_times(a, way);
    wr8(mover_place, LO(a));
    effect = rd16(mover_now);
    a = sine_times(a, (u8)(rd8(sprite_walk_heading + effect) + QUARTER_TURN));
    wr8(mover_place + 1, LO(a));
    effect = rd16(mover_now);
    word = rd16(mover_word_offset);
    way = rd8(sprite_from_y + effect);
    wr8(sprite_y + word, (u8)(way + rd8(mover_place)));
    wr8(sprite_y + 1 + word, 0);
    way = rd8(sprite_from_x + effect);
    wr8(sprite_x + word, (u8)(way + rd8(mover_place + 1)));
    wr8(sprite_x + 1 + word, 0);
    return a;
}

/* Puts an effect at the middle of its circle plus the two ways in scratch, and counts the frame. */
static void place_on_circle(u16 effect)
{
    u16 word = rd16(mover_word_offset);
    u8 middle;

    middle = rd8(sprite_circle_x + effect);
    wr8(sprite_x + word, (u8)(middle + rd8(mover_place + 1)));
    middle = rd8(sprite_circle_y + effect);
    wr8(sprite_y + word, (u8)(middle + rd8(mover_place)));
    if (last_frame(sprite_circle_steps + word)) {
        inc8(sprite_motion_over + effect);
    }
}

/*
 * @routine CF:F68D BattleGfxEffectCircle
 * WHAT IT DOES: Moves an effect sprite round a circle about a middle of its own.
 * HOW: Turns its angle on and works out both ways. When the frames are used up it counts as arrived. Only the
 * low bytes of its place are written.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the effect in scratch. Exit: a, high byte 0 after a step, else as it
 * came.
 */
u16 BattleGfxEffectCircle(u16 a)
{
    u16 effect = rd16(mover_now);

    if (rd8(sprite_motion_over + effect) != 0) {
        return a;
    }
    wr8(gfx_scratch_00, rd8(sprite_circle_radius + effect));
    a = sine_times(a, turn_on(sprite_circle_angle + effect, sprite_circle_turn + effect));
    wr8(mover_place, LO(a));
    a = sine_times(a, (u8)(rd8(sprite_circle_angle + effect) + QUARTER_TURN));
    wr8(mover_place + 1, LO(a));
    place_on_circle(effect);
    return a;
}

/*
 * @routine CF:F7FC BattleGfxEffectOrbit
 * WHAT IT DOES: Lets an effect sprite go round a figure on a flat circle: before the figure on the near half,
 * behind it on the far half.
 * HOW: The table of links between effects and figures has eleven bytes for each effect. The link to its
 * figure gets the bit for before or for behind by the half turn the angle is in. The way down is half the way
 * across.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the effect in scratch. Exit: a, high byte 0 after a step, else as it
 * came.
 */
u16 BattleGfxEffectOrbit(u16 a)
{
    enum { FIGURES = 11, BEFORE = 0x80, BEHIND = 0x40, LINK = 0x3F };
    u8 number = rd8(mover_now);
    u16 effect = (u16)((a & 0xFF00) | number);
    u16 link;
    u8 half;

    wr8(gfx_scratch_00, number);
    if (rd8(sprite_motion_over + effect) != 0) {
        return a;
    }
    wr8(wave_sine, FIGURES);
    wr8(first_side_slope, 0);
    a = BattleGfxPathMultiply().a;
    number = rd8(wave_product);
    number = (u8)(number + rd8(sprite_order_fighter + effect));
    link = (u16)((a & 0xFF00) | number);
    half = rd8(sprite_circle_angle + effect) < HALF_TURN ? BEFORE : BEHIND;
    wr8(sprite_order_marks + link, (rd8(sprite_order_marks + link) & LINK) | half);

    wr8(gfx_scratch_00, rd8(sprite_circle_radius + effect) >> 1);
    a = sine_times(a, turn_on(sprite_circle_angle + effect, sprite_circle_turn + effect));
    wr8(mover_place, LO(a));
    wr8(gfx_scratch_00, rd8(sprite_circle_radius + effect));
    a = sine_times(a, (u8)(rd8(sprite_circle_angle + effect) + QUARTER_TURN));
    wr8(mover_place + 1, LO(a));
    place_on_circle(effect);
    return a;
}
