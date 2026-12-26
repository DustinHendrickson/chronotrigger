/*
 * The animation scripts' commands that start a fighter's or a sprite's own animation, wait for it, or
 * show a single picture of it, and those that set how fast a figure moves.
 */
#include "ct.h"

enum {
    TARGETS_PART = 4,           /* the part of a script that is for all targets at once */
    FIRST_SPRITE = 8,           /* the parts from here on are for sprites */
    PLAY_ONCE = 1,
    PLAY_ON = 2,
    FIRST_SPEED = 8             /* the first of the eight commands that set a speed */
};

static u16 advance(u16 high, u8 length)
{
    return BattleGfxScriptAdvance(W(HI(high), length));
}

static u8 script_byte(u16 offset)
{
    return rd8(rd24(anim_script_pointer) + offset);
}

/* The fighter a part of the script is for. */
static u16 fighter_of(u16 high, u8 part)
{
    return W(HI(high), rd8(action_fighters + W(HI(high), part)));
}

/*
 * @routine C1:4D04 BattleGfxScriptPlay
 * WHAT IT DOES: The script's command that starts an animation which goes on over and over.
 * HOW: Runs on into the common part.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptPlay(u16 a, u16 y)
{
    wr8(gfx_work_11, PLAY_ON);
    return BattleGfxScriptStartAnimation(a, y);
}

/* Starts the animation for the fighter in the working place. */
static void play_for_fighter(u16 high)
{
    u8 fighter = rd8(gfx_work_6);
    u16 at = W(HI(high), fighter << 1);
    u16 list = W(HI(high), (u8)(fighter << 1) + rd8(gfx_work_6));
    u16 steps, place;

    wr8(fighter_picture_lists + at, rd8(battler_movement_pointers + list));
    wr8(fighter_picture_lists + 1 + at, rd8(battler_movement_pointers + 1 + list));
    wr8(fighter_time_lists + at, rd8(battler_duration_pointers + list));
    wr8(fighter_time_lists + 1 + at, rd8(battler_duration_pointers + 1 + list));
    steps = (u16)(W(HI(high), rd8(gfx_work_1)) << 2);
    wr16(gfx_work_2, steps);
    wr16(fighter_time_lists + at, (u16)(steps + rd16(fighter_time_lists + at)));
    place = rd16(gfx_work_2);
    wr16(fighter_picture_lists + at, (u16)(place + rd16(fighter_picture_lists + at)));
    at = rd8(gfx_work_6);
    wr8(fighter_animation + at, rd8(gfx_work_11));
    wr8(fighter_picture_time + at, 0);
    wr8(fighter_animation_step + at, 0xFF);
    wr8(fighter_animation_facing + at, 0xFF);
}

/*
 * @routine C1:4D08 BattleGfxScriptStartAnimation
 * WHAT IT DOES: Starts an animation for whoever this part of the script is for.
 * HOW: The operand is the animation. For a fighter it is the place in his lists of times and pictures,
 * four steps to a number; for a sprite it picks one of the sixteen lists of frames. The step before
 * the first is set, so the first picture comes with the next frame. An animation that goes on moves
 * the script on too, and its next command is run at once; one that is played once leaves that to who
 * called.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte zero.
 */
u16 BattleGfxScriptStartAnimation(u16 a, u16 y)
{
    u8 part;

    wr8(gfx_work_1, script_byte((u16)(y + 1)));
    part = rd8(anim_script_slot);
    if (part >= FIRST_SPRITE) {
        u16 sprite = rd16(script_sprite);
        u16 list = W(HI(a), rd8(gfx_work_1));

        wr8(sprite_frame_list_marks + sprite, rd8(frame_list_marks + list));
        sprite = W(HI(a), rd8(script_sprite) << 1);
        list = W(HI(a), rd8(gfx_work_1) << 1);
        wr8(sprite_frame_lists + sprite, rd8(frame_lists + list));
        wr8(sprite_frame_lists + 1 + sprite, rd8(frame_lists + 1 + list));
        sprite = rd16(script_sprite);
        wr8(sprite_animation + sprite, rd8(gfx_work_11));
        wr8(sprite_picture_time + sprite, 0);
        wr8(sprite_animation_step + sprite, 0xFF);
        wr8(sprite_facing_before + sprite, 0xFF);
    } else if (part == TARGETS_PART) {
        wr16(gfx_work_10, 0);
        for (;;) {
            u8 fighter = rd8(action_targets + rd16(gfx_work_10));

            if (fighter & 0x80) {
                break;
            }
            wr8(gfx_work_6, fighter);
            play_for_fighter(0);
            inc8(gfx_work_10);
        }
    } else {
        wr8(gfx_work_6, rd8(action_fighters + rd16(anim_script_slot)));
        play_for_fighter(a);
    }
    if (rd8(gfx_work_11) == PLAY_ONCE) {
        return 0;
    }
    inc8(script_run_on);
    return advance(0, 2);
}

/* Is any target's animation still running? */
static bool target_plays(void)
{
    for (u16 i = 0;; i++) {
        u8 fighter = rd8(action_targets + i);

        if (fighter & 0x80) {
            return false;
        }
        if (rd8(fighter_animation + fighter) != 0) {
            return true;
        }
    }
}

/*
 * @routine C1:4E22 BattleGfxScriptPlayOnce
 * WHAT IT DOES: The script's command that plays an animation once and goes on when it is over.
 * HOW: A mark tells whether it has been started. A sprite is shown while its animation runs and
 * is taken away afterwards. For all targets the mark is the first one's, and it is not taken
 * back when they are through, so a second such command in the same action does not start.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptPlayOnce(u16 a, u16 y)
{
    u8 part = rd8(anim_script_slot);
    u16 who;

    if (part >= FIRST_SPRITE) {
        u16 high;

        who = rd16(script_sprite);
        if (rd8(sprite_played_once + who) == 0) {
            inc8(sprite_played_once + who);
            wr8(gfx_work_11, PLAY_ONCE);
            high = BattleGfxScriptStartAnimation(a, y);
            wr8(gfx_work_11, PLAY_ONCE);
            return BattleGfxScriptCountSpriteShown(high);
        }
        if (rd8(sprite_animation + who) != 0) {
            return a;
        }
        wr8(sprite_played_once + who, 0);
        wr8(sprite_shown + who, 0);
        return advance(a, 2);
    }

    who = part == TARGETS_PART ? W(HI(a), rd8(action_targets)) : fighter_of(a, part);
    if (rd8(fighter_played_once + who) == 0) {
        inc8(fighter_played_once + who);
        wr8(gfx_work_11, PLAY_ONCE);
        return BattleGfxScriptStartAnimation(a, y);
    }
    if (part == TARGETS_PART) {
        return target_plays() ? 0 : advance(0, 2);
    }
    if (rd8(fighter_animation + who) != 0) {
        return a;
    }
    wr8(fighter_played_once + who, 0);
    return advance(a, 2);
}

/*
 * @routine C1:4EA2 BattleGfxScriptShowFirst
 * WHAT IT DOES: The script's command that shows the first picture of an animation and stays with it.
 * HOW: As playing once, with a number one more than the step that is wanted. Three commands do this.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptShowFirst(u16 a, u16 y)
{
    u8 part = rd8(anim_script_slot);
    u16 who;

    if (part >= FIRST_SPRITE) {
        return BattleGfxScriptShowFirstSprite(a, y);
    }
    who = part == TARGETS_PART ? W(HI(a), rd8(action_targets)) : fighter_of(a, part);
    if (rd8(fighter_single_step + who) == 0) {
        inc8(fighter_single_step + who);
        wr8(gfx_work_11, PLAY_ONCE);
        return BattleGfxScriptStartAnimation(a, y);
    }
    if (part == TARGETS_PART) {
        who = W(HI(a), rd8(action_targets));
    }
    if (rd8(fighter_animation + who) != 0) {
        return a;
    }
    wr8(fighter_single_step + who, 0);
    return advance(a, 2);
}

/*
 * @routine C1:4EF6 BattleGfxScriptLeftOver
 * WHAT IT DOES: Nothing. Nothing calls it; it is what is left of an older branch.
 * HOW: Only returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScriptLeftOver(void)
{
}

/*
 * @routine C1:4EF7 BattleGfxScriptShowFirstSprite
 * WHAT IT DOES: The same for a sprite of the effect.
 * HOW: Starts it, and goes on once the sprite's animation has stopped.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptShowFirstSprite(u16 a, u16 y)
{
    u16 sprite = rd16(script_sprite);

    if (rd8(sprite_single_step + sprite) == 0) {
        inc8(sprite_single_step + sprite);
        wr8(gfx_work_11, PLAY_ONCE);
        (void)BattleGfxScriptStartAnimation(a, y);
        return BattleGfxScriptAdvance(0);
    }
    if (rd8(sprite_animation + sprite) != 0) {
        return a;
    }
    wr8(sprite_single_step + sprite, 0);
    return advance(a, 2);
}

/*
 * @routine C1:577D BattleGfxScriptShowStep
 * WHAT IT DOES: The script's command that shows one step of an animation and stays with it.
 * HOW: The first operand is the animation, the second one more than the step. For all targets the
 * first one's mark is not taken back, so the command works once in an action. For a sprite it goes
 * wrong, as in the original: the animation is started as one that goes on, which moves the script on by
 * two of the command's three bytes, and the last is then taken for a command.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptShowStep(u16 a, u16 y)
{
    u8 part;
    u16 who;

    wr16(gfx_work_2, y);
    wr8(gfx_work_1, script_byte((u16)(y + 2)));
    y = rd16(gfx_work_2);
    part = rd8(anim_script_slot);
    if (part >= FIRST_SPRITE) {
        who = rd16(script_sprite);
        if (rd8(sprite_single_step + who) == 0) {
            wr8(sprite_single_step + who, rd8(gfx_work_1));
            wr8(gfx_work_11, PLAY_ON);
            (void)BattleGfxScriptStartAnimation(a, y);
            return BattleGfxScriptAdvance(0);
        }
        if (rd8(sprite_animation + who) != 0) {
            return a;
        }
        wr8(sprite_single_step + who, 0);
        return advance(a, 3);
    }

    who = part == TARGETS_PART ? W(HI(a), rd8(action_targets)) : fighter_of(a, part);
    if (rd8(fighter_single_step + who) == 0) {
        wr8(fighter_single_step + who, rd8(gfx_work_1));
        wr8(gfx_work_11, PLAY_ONCE);
        return BattleGfxScriptStartAnimation(a, y);
    }
    if (part == TARGETS_PART) {
        return target_plays() ? 0 : advance(0, 3);
    }
    if (rd8(fighter_animation + who) != 0) {
        return a;
    }
    wr8(fighter_single_step + who, 0);
    return advance(a, 3);
}

/*
 * @routine C1:4F1A BattleGfxScriptOwnSpeed
 * WHAT IT DOES: The script's command that lets a fighter, or all targets, move at their own speed again.
 * HOW: Copies two numbers: the dots of a step, and the frames between two steps. For a sprite it does
 * nothing.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptOwnSpeed(u16 a)
{
    u16 high = a;
    u8 part = rd8(anim_script_slot);

    if (part == TARGETS_PART) {
        high = 0;
        for (u16 i = 0;; i++) {
            u8 fighter = rd8(action_targets + i);

            if (fighter & 0x80) {
                break;
            }
            wr8(fighter_step_delay + fighter, rd8(fighter_usual_delay + fighter));
            wr8(fighter_speed + fighter, rd8(fighter_usual_speed + fighter));
        }
    } else if (part < FIRST_SPRITE) {
        u16 fighter = fighter_of(high, part);

        wr8(fighter_speed + fighter, rd8(fighter_usual_speed + fighter));
        wr8(fighter_step_delay + fighter, rd8(fighter_usual_delay + fighter));
    }
    return advance(high, 1);
}

/* Which of the eight speeds this command sets. */
static u16 speed_number(u16 high)
{
    return W(HI(high), rd8(anim_script_command) - FIRST_SPEED);
}

/*
 * @routine C1:4F54 BattleGfxScriptSpeed
 * WHAT IT DOES: The eight commands of the script that set one of eight speeds, slow to fast.
 * HOW: The command's number picks the frames between two steps and the dots of a step from two tables.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptSpeed(u16 a)
{
    u16 high = a;
    u8 part = rd8(anim_script_slot);
    u16 speed, who;

    if (part >= FIRST_SPRITE) {
        who = rd16(script_sprite);
        speed = speed_number(high);
        wr8(sprite_step_delay + who, rd8(speed_delays + speed));
        wr8(sprite_speed + who, rd8(speed_dots + speed));
    } else if (part == TARGETS_PART) {
        high = 0;
        wr16(gfx_work_1, 0);
        for (;;) {
            u8 fighter = rd8(action_targets + rd16(gfx_work_1));

            if (fighter & 0x80) {
                break;
            }
            speed = speed_number(high);
            wr8(fighter_step_delay + fighter, rd8(speed_delays + speed));
            wr8(fighter_speed + fighter, rd8(speed_dots + speed));
            inc8(gfx_work_1);
        }
    } else {
        who = fighter_of(high, part);
        speed = speed_number(high);
        wr8(fighter_step_delay + who, rd8(speed_delays + speed));
        wr8(fighter_speed + who, rd8(speed_dots + speed));
    }
    return advance(high, 1);
}
