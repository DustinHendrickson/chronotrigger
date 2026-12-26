/*
 * Paths in a straight line, with and without leaps on the way, for figures and for effect sprites.
 *
 * A mover's way is a speed across and one down, added up each frame as 8.8 numbers; the whole parts are added
 * to the place it started from. A leap is a height with a rising speed that gravity takes from. At the top it
 * begins to fall, ever faster, and when the speed runs over it bounces with a speed of its own. The game
 * takes twice the height, unless the mover asks for the single one.
 *
 * Scratch holds the mover's number, twice and four times the number, and what the sums hand on.
 */
#include "ct.h"

/* The tables of a leap: words, and pairs of words for speed and height. */
struct leap {
    u32 speed;
    u32 speed_high;
    u32 height;
    u32 height_high;
    u32 gravity;
    u32 falling;
    u32 bounce;
};

static const struct leap figure_leap = { fighter_rise, fighter_rise + 2, fighter_height, fighter_height + 2,
    fighter_gravity, fighter_falling, fighter_first_rise };
static const struct leap effect_leap = { sprite_rise, sprite_rise + 2, sprite_height, sprite_height + 2,
    sprite_gravity, sprite_falling, sprite_first_rise };

/* The tables of a straight way: speeds and the ways gone, all words. */
struct line {
    u32 speed_across;
    u32 way_across;
    u32 speed_down;
    u32 way_down;
};

static const struct line figure_line = { fighter_step_x, fighter_moved_x, fighter_step_y, fighter_moved_y };
static const struct line effect_line = { sprite_step_x, sprite_moved_x, sprite_step_y, sprite_moved_y };

/* One frame further along the line. */
static void go_along(const struct line *line)
{
    u16 word = rd16(mover_word_offset);
    u16 sum;

    sum = rd16(line->speed_across + word);
    sum = (u16)(sum + rd16(line->way_across + word));
    wr16(line->way_across + word, sum);
    sum = rd16(line->speed_down + word);
    sum = (u16)(sum + rd16(line->way_down + word));
    wr16(line->way_down + word, sum);
}

/* The mover's speed changes by gravity; at the top and at a bounce it turns round. Tells whether it reached
   the top. */
static bool turn_leap(const struct leap *leap, u16 word, u16 pair)
{
    u16 speed;
    u16 gravity;

    if (rd16(leap->falling + word) == 0) {
        speed = rd16(leap->speed + pair);
        gravity = rd16(leap->gravity + word);
        wr16(leap->speed + pair, (u16)(speed - gravity));
        if (speed < gravity) {
            wr16(leap->speed + pair, 0);
            wr16(leap->speed_high + pair, 0);
            wr16(leap->falling + word, 1);
            return true;
        }
        return false;
    }
    speed = rd16(leap->speed + pair);
    gravity = rd16(leap->gravity + word);
    wr16(leap->speed + pair, (u16)(speed + gravity));
    if (speed + gravity > 0xFFFF) {
        wr16(leap->speed + pair, rd16(leap->bounce + word));
        wr16(leap->speed_high + pair, 0);
        wr16(leap->falling + word, 0);
    }
    return false;
}

/* Steps of the leap, as many as the scratch count says; arrived is the table to count the top of the leap in,
   or 0. The height's whole part goes to scratch. */
static void leap_on(const struct leap *leap, u32 arrived)
{
    u16 word = rd16(mover_word_offset);
    u16 pair = rd16(mover_long_offset);
    u16 speed;
    u16 height;
    bool carry;

    do {
        if (turn_leap(leap, word, pair) && arrived != 0) {
            inc16(arrived + rd16(mover_now));
        }
        if (rd16(leap->falling + word) == 0) {
            carry = false;
            speed = rd16(leap->speed + pair);
            height = rd16(leap->height + pair);
            wr16(leap->height + pair, add16(speed, height, &carry));
            speed = rd16(leap->speed_high + pair);
            height = rd16(leap->height_high + pair);
            wr16(leap->height_high + pair, add16(speed, height, &carry));
        } else {
            carry = true;
            height = rd16(leap->height + pair);
            speed = rd16(leap->speed + pair);
            wr16(leap->height + pair, sub16(height, speed, &carry));
            height = rd16(leap->height_high + pair);
            speed = rd16(leap->speed_high + pair);
            wr16(leap->height_high + pair, sub16(height, speed, &carry));
        }
    } while (dec16(mover_place) != 0);
    wr16(wave_product, rd16(leap->height_high + pair));
}

/* A figure's place: where it started plus the whole part of the way gone. */
static void place_figure(void)
{
    u16 figure = rd16(mover_now);
    u16 word = rd16(mover_word_offset);
    u8 way;

    way = rd8(fighter_moved_x + 1 + word);
    wr8(fighter_x + figure, (u8)(way + rd8(fighter_from_x + figure)));
    way = rd8(fighter_moved_y + 1 + word);
    wr8(fighter_y + figure, (u8)(way + rd8(fighter_from_y + figure)));
}

/* The same for an effect, across alone. Places of effects are words. */
static void place_effect_across(void)
{
    u16 effect = rd16(mover_now);
    u16 word = rd16(mover_word_offset);
    u8 way = rd8(sprite_moved_x + 1 + word);

    wr8(sprite_x + word, (u8)(way + rd8(sprite_from_x + effect)));
    wr8(sprite_x + 1 + word, 0);
}

/* How far down an effect is without its leap. */
static u8 effect_down(void)
{
    u16 effect = rd16(mover_now);
    u8 way = rd8(sprite_moved_y + 1 + rd16(mover_word_offset));

    return (u8)(way + rd8(sprite_from_y + effect));
}

/*
 * @routine CF:F03E BattleGfxFigureLine
 * WHAT IT DOES: Moves a figure one frame along a straight line.
 * HOW: When the frames of the way are used up it marks the figure as arrived.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the figure in scratch. Exit: a, high byte 0 after a step, else as it
 * came.
 */
u16 BattleGfxFigureLine(u16 a)
{
    u16 figure = rd16(mover_now);

    if (rd8(fighter_motion_over + figure) != 0) {
        return a;
    }
    if (rd8(fighter_line_steps + figure) != 0) {
        a = 0;
        go_along(&figure_line);
        place_figure();
        if (dec8(fighter_line_steps + figure) != 0) {
            return a;
        }
    }
    wr8(fighter_motion_over + figure, 1);
    return a;
}

/*
 * @routine CF:F087 BattleGfxFigureLeapLine
 * WHAT IT DOES: Moves a figure one frame along a straight line while it leaps, upwards or downwards.
 * HOW: The height becomes the figure's offset, so that its shadow stays on the ground. When the frames of the
 * way are used up the offset is taken away and the figure marked as arrived.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the figure in scratch. Exit: a, high byte 0 after a step, else as it
 * came.
 */
u16 BattleGfxFigureLeapLine(u16 a)
{
    u16 figure = rd16(mover_now);
    u16 word;
    u8 height;

    if (rd8(fighter_motion_over + figure) != 0) {
        return a;
    }
    if (rd8(fighter_leap_steps + figure) != 0) {
        a = 0;
        go_along(&figure_line);
        wr16(mover_place, rd8(fighter_speed + figure));
        leap_on(&figure_leap, 0);
        place_figure();
        word = rd16(mover_word_offset);
        if (rd8(fighter_leap_downwards + figure) == 0) {
            if (rd8(fighter_leap_height + word) != 0) {
                height = (u8)-rd8(wave_product);
            } else {
                height = (u8)-rd8(wave_product);
                height = (u8)(height - rd8(wave_product));
            }
        } else {
            if (rd8(fighter_leap_height + word) != 0) {
                height = rd8(wave_product);
            } else {
                height = rd8(wave_product);
                height = (u8)(height + rd8(wave_product));
            }
        }
        wr8(fighter_shift_y + figure, height);
        if (dec8(fighter_leap_steps + figure) != 0) {
            return a;
        }
    }
    wr8(fighter_shift_y + figure, 0);
    wr8(fighter_motion_over + figure, 1);
    return a;
}

/* Is the mover near its goal? Both places are in scratch already. */
static bool is_near(u8 limit)
{
    wr8(mover_near_limit, limit);
    BattleGfxIsNear();
    return rd8(mover_near_goal) != 0;
}

/*
 * @routine CF:F23D BattleGfxFigureLeapTo
 * WHAT IT DOES: Lets a figure leap onto its goal, bounce there and come down on it.
 * HOW: Four steps of the leap a frame. While falling it looks whether the goal is near: first within 16
 * points and between 1 and 24 up, which counts as arrived once and starts the second stage, then exactly on
 * it. The top of each leap counts as arrived too. The single height is worked out when asked for, but the
 * double one is always stored over it: a jump is missing in the original.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the figure in scratch. Exit: a, high byte 0 after a step, else as it
 * came.
 */
u16 BattleGfxFigureLeapTo(u16 a)
{
    enum { WIDE = 0x10, EXACT = 1, LOW_ENOUGH = 0xE8, STEPS = 4 };
    u16 word = rd16(mover_word_offset);
    u16 figure;
    u8 height;

    if (rd8(fighter_falling + word) != 0) {
        figure = rd16(mover_now);
        wr8(mover_place, rd8(fighter_x + figure));
        wr8(mover_place + 1, rd8(fighter_y + figure));
        wr8(mover_goal, rd8(fighter_goal_x + figure));
        wr8(mover_goal + 1, rd8(fighter_goal_y + figure));
        if (rd8(fighter_leap_part + figure) == 0) {
            if (is_near(WIDE) && rd8(fighter_shift_y + figure) >= LOW_ENOUGH) {
                inc8(fighter_motion_over + figure);
                inc8(fighter_leap_part + figure);
                return a;
            }
        } else if (is_near(EXACT)) {
            inc8(fighter_motion_over + figure);
            return a;
        }
    }

    go_along(&figure_line);
    wr16(mover_place, STEPS);
    leap_on(&figure_leap, fighter_motion_over);
    place_figure();
    figure = rd16(mover_now);
    word = rd16(mover_word_offset);
    if (rd8(fighter_leap_height + word) != 0) {
        wr8(fighter_shift_y + figure, (u8)-rd8(wave_product));
    }
    height = (u8)-rd8(wave_product);
    height = (u8)(height - rd8(wave_product));
    wr8(fighter_shift_y + figure, height);
    return 0;
}

/*
 * @routine CF:F4B2 BattleGfxEffectLine
 * WHAT IT DOES: Moves an effect sprite one frame along a straight line.
 * HOW: When the frames of the way are used up it marks the effect as arrived.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the effect in scratch. Exit: a, high byte 0 after a step, else as it
 * came.
 */
u16 BattleGfxEffectLine(u16 a)
{
    u16 effect = rd16(mover_now);
    u16 word;

    if (rd8(sprite_motion_over + effect) != 0) {
        return a;
    }
    if (rd8(sprite_line_steps + effect) != 0) {
        a = 0;
        go_along(&effect_line);
        place_effect_across();
        word = rd16(mover_word_offset);
        wr8(sprite_y + word, effect_down());
        wr8(sprite_y + 1 + word, 0);
        if (dec8(sprite_line_steps + effect) != 0) {
            return a;
        }
    }
    wr8(sprite_motion_over + effect, 1);
    return a;
}

/*
 * @routine CF:F503 BattleGfxEffectLeapLine
 * WHAT IT DOES: Moves an effect sprite one frame along a straight line while it leaps, upwards or downwards.
 * HOW: An effect has no shadow, so the height goes right into its place. When the frames of the way are used
 * up it is marked as arrived.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the effect in scratch. Exit: a, high byte 0 after a step, else as it
 * came.
 */
u16 BattleGfxEffectLeapLine(u16 a)
{
    u16 effect = rd16(mover_now);
    u16 word;
    u8 down;

    if (rd8(sprite_motion_over + effect) != 0) {
        return a;
    }
    if (rd8(sprite_leap_steps + effect) != 0) {
        a = 0;
        go_along(&effect_line);
        wr16(mover_place, rd8(sprite_speed + effect));
        leap_on(&effect_leap, 0);
        place_effect_across();
        word = rd16(mover_word_offset);
        if (rd8(sprite_leap_downwards + effect) == 0) {
            if (rd8(sprite_leap_height + word) != 0) {
                down = effect_down();
                down = (u8)(down - rd8(wave_product));
            } else {
                down = effect_down();
                down = (u8)(down - rd8(wave_product));
                down = (u8)(down - rd8(wave_product));
            }
        } else {
            if (rd8(sprite_leap_height + word) != 0) {
                down = effect_down();
                down = (u8)(down + rd8(wave_product));
            } else {
                down = effect_down();
                down = (u8)(down + rd8(wave_product));
                down = (u8)(down + rd8(wave_product));
            }
        }
        wr8(sprite_y + word, down);
        wr8(sprite_y + 1 + word, 0);
        if (dec8(sprite_leap_steps + effect) != 0) {
            return a;
        }
    }
    wr8(sprite_motion_over + effect, 1);
    return a;
}

/*
 * @routine CF:F6E2 BattleGfxEffectLeapTo
 * WHAT IT DOES: Lets an effect sprite leap onto its goal, bounce there and come down on it.
 * HOW: Four steps of the leap a frame. While falling it looks whether the goal is near: first within 24
 * points, which counts as arrived once and starts the second stage, then exactly on it. The top of each leap
 * counts as arrived too.
 * WAITS: no.
 * Entry: a, high byte used (0 in use); the effect in scratch. Exit: a, high byte 0 after a step, else as it
 * came.
 */
u16 BattleGfxEffectLeapTo(u16 a)
{
    enum { WIDE = 0x18, EXACT = 1, STEPS = 4 };
    u16 word = rd16(mover_word_offset);
    u16 effect;
    u8 down;

    if (rd8(sprite_falling + word) != 0) {
        effect = rd16(mover_now);
        wr8(mover_place, rd8(sprite_x + word));
        wr8(mover_place + 1, rd8(sprite_y + word));
        wr8(mover_goal, rd8(sprite_goal_x + effect));
        wr8(mover_goal + 1, rd8(sprite_goal_y + effect));
        if (rd8(sprite_leap_part + effect) == 0) {
            if (is_near(WIDE)) {
                inc8(sprite_motion_over + effect);
                inc8(sprite_leap_part + effect);
                return a;
            }
        } else if (is_near(EXACT)) {
            inc8(sprite_motion_over + effect);
            return a;
        }
    }

    go_along(&effect_line);
    wr16(mover_place, STEPS);
    leap_on(&effect_leap, sprite_motion_over);
    place_effect_across();
    word = rd16(mover_word_offset);
    if (rd8(sprite_leap_height + word) != 0) {
        down = effect_down();
        down = (u8)(down - rd8(wave_product));
    } else {
        down = effect_down();
        down = (u8)(down - rd8(wave_product));
        down = (u8)(down - rd8(wave_product));
    }
    wr8(sprite_y + word, down);
    wr8(sprite_y + 1 + word, 0);
    return 0;
}
