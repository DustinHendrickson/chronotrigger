/*
 * The animation scripts' commands that change colours: single lines of the effect's sprites, lines that go
 * round in a loop, and fighters that take on or flicker in the effect's colours.
 */
#include "ct.h"

enum {
    TARGETS_PART = 4,
    FIRST_SPRITE = 8,
    FIRST_ENEMY = 3,
    EFFECT_LINE = 8,            /* the line of colours a fighter is drawn in while an effect colours him */
    COLOUR_SET = 24,            /* bytes of such a set of colours */
    FIRST_LOOP_START = 0x61,    /* the first of the four commands that start a loop */
    FIRST_LOOP_STOP = 0x65      /* the first of the four that stop one */
};

static u16 advance(u16 high, u8 length)
{
    return BattleGfxScriptAdvance(W(HI(high), length));
}

/* The next command is run in the same frame. */
static u16 advance_at_once(u16 high, u8 length)
{
    inc8(script_run_on);
    return advance(high, length);
}

static u8 script_byte(u16 offset)
{
    return rd8(rd24(anim_script_pointer) + offset);
}

static u16 fighter_of(u16 high, u8 part)
{
    return W(HI(high), rd8(action_fighters + W(HI(high), part)));
}

/* Copies a run of colours to one of the lines, counting in the working byte. */
static void copy_colours(u32 from, u16 line, u8 count)
{
    wr8(gfx_work_2, count);
    for (u16 i = 0;; i++) {
        wr8(shown_sprite_palettes + 2 + line + i, rd8(from + i));
        dec8(gfx_work_2);
        if (rd8(gfx_work_2) == 0) {
            break;
        }
    }
}

/*
 * @routine C1:5D1D BattleGfxScriptColours
 * WHAT IT DOES: The script's command that puts new colours into one of the lines for sprites.
 * HOW: The operand picks an entry in the action's list of colours: the number of a set, and the half line
 * it goes to. With the top bit of the second byte it is a set of seven colours, else one of
 * three.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptColours(u16 a, u16 y)
{
    u16 entry = (u16)(W(HI(a), script_byte((u16)(y + 1))) << 1);
    u16 line, number;
    u8 where;

    entry = (u16)(entry + rd16(action_colour_list));
    where = rd8(enemy_animation_bank + 1 + entry);
    wr8(gfx_work_2, where);
    line = (u16)((where & 0x07) << 3);
    where = rd8(gfx_work_2);
    number = rd8(enemy_animation_bank + entry);
    wr16(gfx_work_1, (u16)(number << 1));
    if (where & 0x80) {
        u16 offset, sixfold;

        wr16(gfx_work_2, (u16)(number << 2));
        sixfold = (u16)(number << 2);
        sixfold = (u16)(sixfold + rd16(gfx_work_1));
        wr16(gfx_work_3, sixfold);
        offset = (u16)(rd16(gfx_work_2) << 1);
        offset = (u16)(offset + rd16(gfx_work_3));
        copy_colours(large_colour_sets + offset, line, 14);
    } else {
        u16 offset = (u16)(number << 2);

        offset = (u16)(offset + rd16(gfx_work_1));
        copy_colours(small_colour_sets + offset, line, 6);
    }
    return advance_at_once(0, 2);
}

/*
 * @routine C1:5D93 BattleGfxScriptStartColourLoop
 * WHAT IT DOES: The four commands of the script that start one of four colour loops.
 * HOW: The operands are the frames for each step, and the first and last entry of the action's list of
 * colours that the loop goes through. The frame's work does the rest.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptStartColourLoop(u16 a, u16 y)
{
    u16 loop = W(HI(a), rd8(anim_script_command) - FIRST_LOOP_START);

    wr8(colour_loop_periods + loop, script_byte((u16)(y + 1)));
    wr8(colour_loop_first + loop, script_byte((u16)(y + 2)));
    wr8(colour_loop_last + loop, script_byte((u16)(y + 3)));
    wr8(colour_loop_countdowns + loop, 1);
    wr8(colour_loop_on + loop, 1);
    wr8(colour_loop_steps + loop, 0xFF);
    return advance_at_once(a, 4);
}

/*
 * @routine C1:5DC1 BattleGfxScriptStopColourLoop
 * WHAT IT DOES: The four commands of the script that stop one of the colour loops.
 * HOW: Takes the loop's mark away; the colours stay as they are.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptStopColourLoop(u16 a)
{
    u16 loop = W(HI(a), rd8(anim_script_command) - FIRST_LOOP_STOP);

    wr8(colour_loop_on + loop, 0);
    return advance_at_once(a, 1);
}

/*
 * @routine C1:5DD3 BattleGfxScriptColourFighters
 * WHAT IT DOES: The script's command that draws a fighter, or all targets, in a set of colours of the
 * effect, such as all in one shade.
 * HOW: The operand is the set. Runs on into the common part.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptColourFighters(u16 a, u16 y)
{
    wr8(gfx_work_1, script_byte((u16)(y + 1)));
    wr8(gfx_work_11, 2);
    return BattleGfxScriptSetFighterColours(a);
}

/* Notes an enemy who is drawn as part of the background and needs the colours there as well. */
static void note_background_enemy(u16 fighter)
{
    if (rd8(special_enemy_kind) != 0 && rd8(special_enemy_parts + fighter) != 0) {
        inc8(gfx_work_2);
    }
}

/* Repeats the set of colours over the background's lines from the enemy's first line on. */
static void colour_background(void)
{
    u16 to = (u16)(rd8(special_enemy_colours) << 1);

    for (;;) {
        u16 from = rd16(gfx_work_3);

        wr16(gfx_work_4, COLOUR_SET / 2);
        do {
            wr16(shown_palettes + to, rd16(fighter_colour_sets + from));
            from += 2;
            to += 2;
            if (to == 0x0100) {
                return;
            }
            dec16(gfx_work_4);
        } while (rd16(gfx_work_4) != 0);
    }
}

/*
 * @routine C1:5DDC BattleGfxScriptSetFighterColours
 * WHAT IT DOES: The common part: brings a set of the effect's colours and has the fighters drawn in it.
 * HOW: The fighters change to a line of colours kept for this, which is filled with the set and white.
 * Special enemies that are drawn as background get the set there too, over and over up to the end of
 * the background's lines. The part for a sprite does what the one for all targets does.
 * WAITS: no.
 * Entry: A's high byte; the set and the command's length in the working places. Exit: A's high byte.
 */
u16 BattleGfxScriptSetFighterColours(u16 a)
{
    u16 high = a;
    u16 from, eightfold;
    u8 part;

    wr8(gfx_work_2, 0);
    part = rd8(anim_script_slot);
    if (part < TARGETS_PART) {
        u16 fighter = fighter_of(high, part);

        if (LO(fighter) >= FIRST_ENEMY) {
            note_background_enemy(fighter);
        }
        wr8(battler_palettes + fighter, EFFECT_LINE);
    } else {
        high = 0;
        for (u16 i = 0;; i++) {
            u8 fighter = rd8(action_targets + i);

            if (fighter & 0x80) {
                break;
            }
            note_background_enemy(fighter);
            wr8(battler_palettes + fighter, EFFECT_LINE);
        }
    }
    eightfold = (u16)(W(HI(high), rd8(gfx_work_1)) << 3);
    wr16(gfx_work_1, eightfold);
    from = (u16)(eightfold << 1);
    from = (u16)(from + rd16(gfx_work_1));
    wr16(gfx_work_3, from);
    for (u16 i = 0; i < COLOUR_SET; i++) {
        wr8(shown_sprite_palettes + 130 + i, rd8(fighter_colour_sets + (u16)(from + i)));
    }
    for (u16 i = COLOUR_SET; i < COLOUR_SET + 6; i++) {
        wr8(shown_sprite_palettes + 130 + i, 0xFF);
    }
    if (rd8(gfx_work_2) != 0) {
        colour_background();
    }
    return advance_at_once(0, rd8(gfx_work_11));
}

/*
 * @routine C1:5E87 BattleGfxScriptOwnColours
 * WHAT IT DOES: The script's command that draws a fighter, or all targets, in their own colours again.
 * HOW: Runs on into the common part.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptOwnColours(u16 a)
{
    wr8(gfx_work_11, 1);
    return BattleGfxScriptGiveColoursBack(a);
}

/*
 * @routine C1:5E8B BattleGfxScriptGiveColoursBack
 * WHAT IT DOES: The common part: gives the fighters their own line of colours back.
 * HOW: In a battle with a special enemy the background's colours are brought back too when a single enemy
 * is meant; for all targets that is left out.
 * WAITS: no.
 * Entry: A's high byte; the command's length in the working byte. Exit: A's high byte.
 */
u16 BattleGfxScriptGiveColoursBack(u16 a)
{
    u16 high = a;
    u8 part = rd8(anim_script_slot);

    if (part < TARGETS_PART) {
        u16 fighter = fighter_of(high, part);
        bool background = LO(fighter) >= FIRST_ENEMY && rd8(special_enemy_kind) != 0;

        wr8(battler_palettes + fighter, rd8(fighter_palettes + fighter));
        if (background) {
            u16 at = (u16)(W(HI(high), rd8(special_enemy_colours)) << 1);

            do {
                wr16(shown_palettes + at, rd16(screen_palettes + at));
                at += 2;
            } while (at != 0x0100);
            high = 0;
        }
    } else {
        high = 0;
        for (u16 i = 0;; i++) {
            u8 fighter = rd8(action_targets + i);

            if (fighter & 0x80) {
                break;
            }
            wr8(battler_palettes + fighter, rd8(fighter_palettes + fighter));
        }
    }
    return advance(high, rd8(gfx_work_11));
}

/*
 * @routine C1:5EDF BattleGfxScriptStartColourRound
 * WHAT IT DOES: The script's command that lets the effect's colours on the fighters go round, so that they
 * run over the figures.
 * HOW: The operand is the frames for each step. If one of those hit is a special enemy drawn as
 * background and in the effect's colours, the background's colours go round too.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptStartColourRound(u16 a, u16 y)
{
    u16 high = a;

    wr8(colour_round_period, script_byte((u16)(y + 1)));
    wr8(colour_round_countdown, 1);
    wr8(colour_round_on, 1);
    if (rd8(special_enemy_kind) != 0) {
        high = 0;
        for (u16 i = 0;; i++) {
            u8 fighter = rd8(first_two_targets + i);

            if (fighter & 0x80) {
                break;
            }
            if (rd8(special_enemy_parts + fighter) != 0 && rd8(battler_palettes + fighter) == EFFECT_LINE) {
                inc8(background_colours_round);
                break;
            }
        }
    }
    return advance(high, 2);
}

/*
 * @routine C1:5F13 BattleGfxScriptFlicker
 * WHAT IT DOES: The script's command that lets a fighter, or all targets, change to and fro between their
 * own colours and a set of the effect's, until the script's first variable is 0.
 * HOW: The first operand is the set, the second the frames between two changes. Each fighter has a
 * countdown and a mark for which colours he is in. The script stays at the command meanwhile. For
 * a sprite it is passed over.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptFlicker(u16 a, u16 y)
{
    u16 fighter;
    u8 part, mark;

    wr8(gfx_work_11, 3);
    if (rd8(script_variables) == 0) {
        return BattleGfxScriptGiveColoursBack(a);
    }
    wr8(gfx_work_1, script_byte((u16)(y + 1)));
    wr8(gfx_work_8, script_byte((u16)(y + 2)));
    part = rd8(anim_script_slot);
    if (part >= FIRST_SPRITE) {
        return BattleGfxFlickerPassOver(a);
    }
    if (part == TARGETS_PART) {
        return BattleGfxFlickerTargets();
    }
    fighter = fighter_of(a, part);
    if (rd8(flicker_countdown + fighter) != 0) {
        dec8(flicker_countdown + fighter);
        return BattleGfxFlickerWait();
    }
    wr8(flicker_countdown + fighter, rd8(gfx_work_8));
    wr8(gfx_work_11, 0);
    mark = rd8(flicker_side + fighter) ^ 1;
    wr8(flicker_side + fighter, mark);
    if (mark == 0) {
        return BattleGfxFlickerOwn(a);
    }
    return BattleGfxScriptSetFighterColours(a);
}

/*
 * @routine C1:5F57 BattleGfxFlickerLeftOver
 * WHAT IT DOES: Nothing calls it: a branch that is left over.
 * HOW: Goes on to staying at the command.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxFlickerLeftOver(void)
{
    (void)BattleGfxFlickerWait();
}

/*
 * @routine C1:5F59 BattleGfxFlickerOwn
 * WHAT IT DOES: The half of the flicker that shows a single fighter in his own colours.
 * HOW: Passes on to the giving back of colours.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxFlickerOwn(u16 a)
{
    return BattleGfxScriptGiveColoursBack(a);
}

/*
 * @routine C1:5F5C BattleGfxFlickerWait
 * WHAT IT DOES: The end of the flicker for a single fighter in a frame without a change.
 * HOW: Passes on to staying at the command.
 * WAITS: no.
 * Entry: nothing. Exit: A's high byte.
 */
u16 BattleGfxFlickerWait(void)
{
    return BattleGfxFlickerStay();
}

/*
 * @routine C1:5F5E BattleGfxFlickerTargets
 * WHAT IT DOES: The flicker for all targets.
 * HOW: Begins with the first of them.
 * WAITS: no.
 * Entry: nothing. Exit: A's high byte.
 */
u16 BattleGfxFlickerTargets(void)
{
    wr16(gfx_work_7, 0);
    return BattleGfxFlickerTarget(0);
}

/*
 * @routine C1:5F62 BattleGfxFlickerTarget
 * WHAT IT DOES: Counts one target's countdown down, and changes the colours when it is over.
 * HOW: While he only counts, the next target gets his turn. A change is made for all targets together, and
 * those behind the one whose countdown was over are not counted down in that frame.
 * WAITS: no.
 * Entry: A's high byte; which target is in a working place. Exit: A's high byte.
 */
u16 BattleGfxFlickerTarget(u16 a)
{
    u16 target = rd16(gfx_work_7);
    u8 number = rd8(action_targets + target);
    u16 fighter = W(HI(a), number);
    u8 mark;

    if (number & 0x80) {
        return BattleGfxFlickerStay();
    }
    if (rd8(flicker_countdown + fighter) != 0) {
        dec8(flicker_countdown + fighter);
        return BattleGfxFlickerNextTarget(a);
    }
    wr8(flicker_countdown + fighter, rd8(gfx_work_8));
    wr8(gfx_work_11, 0);
    mark = rd8(flicker_side + fighter) ^ 1;
    wr8(flicker_side + fighter, mark);
    if (mark == 0) {
        return BattleGfxFlickerTargetsOwn(a);
    }
    return BattleGfxScriptSetFighterColours(a);
}

/*
 * @routine C1:5F88 BattleGfxFlickerTargetsLeftOver
 * WHAT IT DOES: Nothing calls it: a branch that is left over.
 * HOW: Goes on to staying at the command.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxFlickerTargetsLeftOver(void)
{
    (void)BattleGfxFlickerStay();
}

/*
 * @routine C1:5F8A BattleGfxFlickerTargetsOwn
 * WHAT IT DOES: The half of the flicker that shows all targets in their own colours.
 * HOW: Passes on to the giving back of colours.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxFlickerTargetsOwn(u16 a)
{
    return BattleGfxScriptGiveColoursBack(a);
}

/*
 * @routine C1:5F8D BattleGfxFlickerNextTarget
 * WHAT IT DOES: Goes on to the next target of the flicker.
 * HOW: Counts the working place up and goes back.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxFlickerNextTarget(u16 a)
{
    inc8(gfx_work_7);
    return BattleGfxFlickerTarget(a);
}

/*
 * @routine C1:5F91 BattleGfxFlickerStay
 * WHAT IT DOES: Stays at the flicker command for another frame.
 * HOW: Moves the script on by nothing.
 * WAITS: no.
 * Entry: nothing. Exit: A's high byte.
 */
u16 BattleGfxFlickerStay(void)
{
    return BattleGfxScriptAdvance(0);
}

/*
 * @routine C1:5F95 BattleGfxFlickerPassOver
 * WHAT IT DOES: Passes over the flicker command in a sprite's part of the script.
 * HOW: Moves the script on by the command's length.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxFlickerPassOver(u16 a)
{
    return advance(a, 3);
}

/*
 * @routine C1:5F9A BattleGfxScriptStopColourRound
 * WHAT IT DOES: The script's command that stops the going round of the effect's colours on the fighters.
 * HOW: Takes the marks for the figures and for the background away.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptStopColourRound(u16 a)
{
    wr8(colour_round_on, 0);
    wr8(background_colours_round, 0);
    return advance(a, 1);
}
